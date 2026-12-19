#include "runtime/vm.hpp"
#include "runtime/call_frame.hpp"
#include "bytecode/type_verifier.hpp"
#include "runtime/global_store.hpp"
#include "bytecode/verifier.hpp"
#include "runtime/profiler.hpp"
#include "runtime/arithmetic.hpp"
#include <charconv>
#include <istream>
#include <ostream>
#include <stdexcept>
namespace cvm {
Value read_integer(std::istream& in) {
    std::string line;
    if(!std::getline(in,line)) throw std::runtime_error("unexpected end of input");
    if(!in.eof() && line.ends_with('\r')) line.pop_back();
    auto first=line.find_first_not_of(" \t"),last=line.find_last_not_of(" \t");
    std::string_view digits=line;
    if(first==std::string::npos) throw std::runtime_error("invalid integer input");
    digits=digits.substr(first,last-first+1);
    auto magnitude=digits;
    if(magnitude.front()=='+' || magnitude.front()=='-') magnitude.remove_prefix(1);
    if(magnitude.empty() || magnitude.find_first_not_of("0123456789")!=std::string_view::npos)
        throw std::runtime_error("invalid integer input");
    if(digits.front()=='+') digits.remove_prefix(1);
    std::int64_t v{};
    if(std::from_chars(digits.data(),digits.data()+digits.size(),v).ec!=std::errc{})
        throw std::runtime_error("integer input out of range");
    return v;
}
template<bool profiling>
static Execution run(const Chunk& c,Globals& globals,std::istream& in,std::ostream& out,Profile* profile,DispatchConfig config, IndexedGlobals* indexed) {
    SourceSpan span{};
    Execution result;
    try {
        std::vector<bool> boundary(c.code.size());
        for(std::size_t pc=0;pc<c.code.size();) {
            boundary[pc]=true;
            if(!c.spans.contains(pc)) throw std::runtime_error("missing source span");
            pc=decode(c,pc).next;
        }
        std::vector<Value> stack;
        std::vector<std::optional<Value>> locals(c.locals);
        std::size_t sp=0;
        std::vector<CallFrame> frames;
        TypeProof proof;
        if(config.raw) {
            proof=verify_types(c);
            // External globals can change between submissions. Keep their tags
            // at runtime when they are needed to establish a function contract.
            if(proof.error) {result.error=proof.error;return result;}
            config.raw=proof.precise;
        }
        const bool fixed=config.fast || config.raw || config.cache_top;
        std::optional<Value> cached;
        std::vector<std::int64_t> raw;
        const std::vector<SlotType>* types=nullptr;
        if(fixed) {
            auto check=verify(c);
            if(check.error) {result.error=check.error;return result;}
            if(config.raw) raw.resize(check.max_depth);else stack.resize(check.max_depth);
        }
        auto write=[&](std::size_t index,Value value) {
            if(config.raw) raw[index]=std::holds_alternative<bool>(value)?std::get<bool>(value):std::get<std::int64_t>(value);
            else stack[index]=value;
        };
        auto read=[&](std::size_t index)->Value {
            if(config.raw) return types->at(index)==SlotType::Boolean?Value{raw[index]!=0}:Value{raw[index]};
            return stack[index];
        };
        auto push=[&](Value value) {
            if(config.cache_top) {
                if(cached) write(sp-1,*cached);
                cached=value;++sp;
            } else if(fixed) write(sp++,value);
            else stack.push_back(value);
        };
        auto pop=[&]() {
            if(cached) {auto value=*cached;cached.reset();--sp;return value;}
            if(fixed) return read(--sp);
            if(stack.empty()) throw std::runtime_error("stack underflow");
            auto v=stack.back(); stack.pop_back(); return v;
        };
        std::size_t pc=0;
        for(;;) {
            auto d=decode(c,pc);
            if constexpr(profiling) profile->record(d.op);
            if(config.raw) types=&proof.operands.at(pc);
            if(config.trace) {
                *config.trace<<pc<<' '<<mnemonic(d.op)<<" [";
                auto depth=fixed?sp:stack.size();
                for(std::size_t i=0;i<depth;++i) *config.trace<<(i?", ":"")<<format_value(cached && i+1==depth?*cached:read(i));
                *config.trace<<"]\n";
            }
            span=c.spans.at(pc);
            if(frames.empty()) result.top_level_site=span;
            pc=d.next;
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_MSC_VER)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpedantic"
            if(config.threaded) {
                static void* const handlers[] = {nullptr,
#define CVM_OPCODE(name,number,width) &&handle_##name,
#include "bytecode/opcodes.def"
#undef CVM_OPCODE
                };
                goto *handlers[static_cast<unsigned>(d.op)];
            }
#pragma GCC diagnostic pop
#define CVM_CASE(name) case Op::name: handle_##name:
#else
            (void)config;
#define CVM_CASE(name) case Op::name:
#endif
            switch(d.op) {
                CVM_CASE(Enter) break;
                CVM_CASE(Call) {
                    if(frames.size()>=4096) throw std::runtime_error("call depth limit exceeded");
                    auto target=static_cast<std::int64_t>(pc)+d.operand;
                    if(target<0 || static_cast<std::size_t>(target)>=boundary.size() || !boundary[target] ||
                       decode(c,target).op!=Op::Enter) throw std::runtime_error("invalid function target");
                    auto arity=static_cast<std::size_t>(decode(c,target).operand);
                    std::vector<Value> args(arity);
                    for(auto it=args.rbegin();it!=args.rend();++it) *it=function_integer(pop());
                    auto slots=config.raw?raw.size():stack.size();
                    frames.push_back({pc,std::move(stack),std::move(locals),sp,std::move(raw),std::move(cached)});
                    cached.reset();stack.clear();raw.clear();
                    if(config.raw) raw.resize(slots);else if(fixed) stack.resize(slots);
                    sp=0;locals.assign(c.locals,{});for(auto arg:args) push(arg);pc=static_cast<std::size_t>(target);break;
                }
                CVM_CASE(Leave) {
                    auto value=function_integer(pop());
                    if(frames.empty() || (fixed ? sp!=0 : !stack.empty()))
                        throw std::runtime_error("invalid function return");
                    auto frame=std::move(frames.back());frames.pop_back();
                    stack=std::move(frame.operands);locals=std::move(frame.locals);sp=frame.sp;
                    raw=std::move(frame.raw);cached=std::move(frame.cached);
                    pc=frame.resume;push(value);break;
                }
                CVM_CASE(Increment) CVM_CASE(Decrement)
                    push(binary(d.op==Op::Increment?Op::Add:Op::Sub,pop(),std::int64_t{1})); break;
                CVM_CASE(Const) push(c.constants.at(d.operand)); break;
                CVM_CASE(Zero) CVM_CASE(One) push(std::int64_t{d.op==Op::One}); break;
                CVM_CASE(True) CVM_CASE(False) push(d.op==Op::True); break;
                CVM_CASE(PushI8) push(std::int64_t{d.operand>=128 ? d.operand-256 : d.operand}); break;
                CVM_CASE(Pop) pop(); break;
                CVM_CASE(Neg) CVM_CASE(Not) push(unary(d.op,pop())); break;
                CVM_CASE(LoadLocal) push(locals.at(d.operand).value()); break;
                CVM_CASE(StoreLocal) locals.at(d.operand)=pop(); break;
                CVM_CASE(LoadGlobal) push(indexed?indexed->load(d.operand):globals.at(c.names.at(d.operand))); break;
                CVM_CASE(DefineGlobal)
                    if(indexed) {indexed->store(d.operand,pop(),true);break;}
                    if(!globals.emplace(c.names.at(d.operand),pop()).second)
                        throw std::runtime_error("duplicate global");
                    break;
                CVM_CASE(StoreGlobal)
                    if(indexed) indexed->store(d.operand,pop(),false);
                    else globals.at(c.names.at(d.operand))=pop();
                    break;
                CVM_CASE(Input) push(read_integer(in)); break;
                CVM_CASE(Print) out<<format_value(pop())<<'\n'; break;
                CVM_CASE(Jump) CVM_CASE(JumpIfFalse) {
                    auto target=static_cast<std::int64_t>(pc)+d.operand;
                    if(target<0 || static_cast<std::size_t>(target)>=boundary.size() || !boundary[target])
                        throw std::runtime_error("invalid jump target");
                    if(d.op==Op::Jump || !std::get<bool>(pop())) pc=static_cast<std::size_t>(target);
                    break;
                }
                CVM_CASE(Halt) CVM_CASE(Return)
                    if(d.op==Op::Return) result.value=pop();
                    if(fixed ? sp!=0 : !stack.empty()) throw std::runtime_error("invalid terminal stack");
                    return result;
                CVM_CASE(Add) CVM_CASE(Sub) CVM_CASE(Mul) CVM_CASE(Div) CVM_CASE(Mod)
                CVM_CASE(Less) CVM_CASE(Equal) CVM_CASE(NotEqual) CVM_CASE(LessEqual)
                CVM_CASE(Greater) CVM_CASE(GreaterEqual) {
                    auto right=pop(); auto left=pop(); push(binary(d.op,left,right)); break;
                }
            }
            result.peak=std::max(result.peak,fixed?sp:stack.size());
        }
    } catch(const std::exception& e) { result.value.reset(); result.error=Diagnostic{span,e.what()}; }
    return result;
}
Execution execute(const Chunk& c,Globals& g,std::istream& in,std::ostream& out,Profile* p,DispatchConfig config) {
    std::optional<IndexedGlobals> indexed;
    if(config.indexed) indexed.emplace(c,g);
    auto* store=indexed?&*indexed:nullptr;
    if(p) p->previous.reset();
    auto result=p?run<true>(c,g,in,out,p,config,store):run<false>(c,g,in,out,nullptr,config,store);
    if(indexed) indexed->commit(g);
    return result;
}
}
