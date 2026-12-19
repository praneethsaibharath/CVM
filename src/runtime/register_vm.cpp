#include "runtime/register_vm.hpp"
#include "runtime/arithmetic.hpp"
#include "bytecode/verifier.hpp"
#include <istream>
#include <ostream>
#include <stdexcept>
namespace cvm {
RegisterProgram translate_registers(const Chunk& c) {
    auto v=verify(c);
    if(v.error) throw std::runtime_error(v.error->message);
    RegisterProgram p{c,{},v.max_depth};
    std::map<std::size_t,std::size_t> positions;
    for(auto [pc,depth]:v.depths) {
        positions.emplace(pc,p.instructions.size());
        auto d=decode(c,pc);
        const auto rhs=depth ? depth-1 : 0;
        const auto lhs=depth>=2 ? depth-2 : 0;
        std::size_t dest=depth,arity=0;
        switch(d.op) {
            case Op::Neg:case Op::Not:case Op::Increment:case Op::Decrement: dest=rhs;break;
            case Op::Add:case Op::Sub:case Op::Mul:case Op::Div:case Op::Mod:
            case Op::Equal:case Op::NotEqual:case Op::Less:case Op::LessEqual:
            case Op::Greater:case Op::GreaterEqual:dest=lhs;break;
            case Op::Call:
                arity=static_cast<std::size_t>(decode(c,d.next+d.operand).operand);
                dest=depth-arity;break;
            default:break;
        }
        p.instructions.push_back({d,pc,dest,lhs,rhs,0,arity});
    }
    for(auto& i:p.instructions) {
        auto d=i.decoded;
        if(d.op==Op::Jump || d.op==Op::JumpIfFalse || d.op==Op::Call)
            i.target=positions.at(d.next+d.operand);
    }
    return p;
}
namespace {
// The raw specialization admits straight-line integer regions only. Its proof
// checks every opcode and constant before allocating an untagged register file.
bool integer_region(const RegisterProgram& p) {
    for(const auto& i:p.instructions) {
        switch(i.decoded.op) {
            case Op::Const:
                if(!std::holds_alternative<std::int64_t>(p.chunk.constants.at(i.decoded.operand))) return false;
                break;
            case Op::Pop: case Op::Zero: case Op::One: case Op::PushI8:
            case Op::Add: case Op::Sub: case Op::Mul: case Op::Div: case Op::Mod:
            case Op::Neg: case Op::Increment: case Op::Decrement: case Op::Print: case Op::Input:
            case Op::LoadLocal: case Op::StoreLocal: case Op::Return: case Op::Halt: break;
            default:return false;
        }
    }
    return true;
}
template<bool raw,bool cached>
class Registers {
    using Slot=std::conditional_t<raw,std::int64_t,Value>;
    std::vector<Slot> slots;
    std::optional<std::size_t> top;
    Slot cache{};
public:
    explicit Registers(std::size_t count):slots(count) {}
    Value read(std::size_t index) const {
        if constexpr(cached) if(top==index) return cache;
        return slots.at(index);
    }
    void write(std::size_t index,Value value) {
        Slot slot;
        if constexpr(raw) slot=std::get<std::int64_t>(value); else slot=value;
        if constexpr(cached) {
            if(top && *top!=index) slots.at(*top)=cache;
            top=index;cache=slot;
        } else slots.at(index)=slot;
    }
};
template<bool raw,bool cached>
Execution run(const RegisterProgram& p,Globals& globals,std::istream& in,std::ostream& out) {
    using Bank=Registers<raw,cached>;
    struct Frame {std::size_t pc,destination; Bank registers;std::vector<std::optional<Value>> locals;};
    Bank r(p.registers);std::vector<std::optional<Value>> locals(p.chunk.locals);
    std::vector<Frame> frames;std::size_t ip=0;SourceSpan span{},top_level_site{};
    try {
        for(;;) {
            const auto& i=p.instructions.at(ip++);auto d=i.decoded;
            span=p.chunk.spans.at(i.pc);
            if(frames.empty()) top_level_site=span;
            switch(d.op) {
                case Op::Enter: case Op::Pop: break;
                case Op::Zero:case Op::One:r.write(i.destination,std::int64_t{d.op==Op::One});break;
                case Op::True:case Op::False:r.write(i.destination,d.op==Op::True);break;
                case Op::PushI8:r.write(i.destination,std::int64_t{d.operand>=128?d.operand-256:d.operand});break;
                case Op::Const:r.write(i.destination,p.chunk.constants.at(d.operand));break;
                case Op::LoadLocal:r.write(i.destination,locals.at(d.operand).value());break;
                case Op::StoreLocal:locals.at(d.operand)=r.read(i.rhs);break;
                case Op::LoadGlobal:r.write(i.destination,globals.at(p.chunk.names.at(d.operand)));break;
                case Op::DefineGlobal:
                    if(!globals.emplace(p.chunk.names.at(d.operand),r.read(i.rhs)).second)
                        throw std::runtime_error("duplicate global");
                    break;
                case Op::StoreGlobal:globals.at(p.chunk.names.at(d.operand))=r.read(i.rhs);break;
                case Op::Input:r.write(i.destination,read_integer(in));break;
                case Op::Print:out<<format_value(r.read(i.rhs))<<'\n';break;
                case Op::Jump:ip=i.target;break;
                case Op::JumpIfFalse:if(!std::get<bool>(r.read(i.rhs))) ip=i.target;break;
                case Op::Neg:case Op::Not:r.write(i.destination,unary(d.op,r.read(i.rhs)));break;
                case Op::Increment:case Op::Decrement:
                    r.write(i.destination,binary(d.op==Op::Increment?Op::Add:Op::Sub,r.read(i.rhs),std::int64_t{1}));break;
                case Op::Call: {
                    if(frames.size()>=4096) throw std::runtime_error("call depth limit exceeded");
                    std::vector<Value> args;
                    for(std::size_t k=0;k<i.arity;++k) args.push_back(function_integer(r.read(i.destination+k)));
                    frames.push_back({ip,i.destination,std::move(r),std::move(locals)});
                    r=Bank(p.registers);for(std::size_t k=0;k<args.size();++k) r.write(k,args[k]);locals.assign(p.chunk.locals,{});
                    ip=i.target;break;
                }
                case Op::Leave: {
                    if(frames.empty()) throw std::runtime_error("invalid function return");
                    auto result=function_integer(r.read(i.rhs));
                    auto frame=std::move(frames.back());frames.pop_back();ip=frame.pc;
                    r=std::move(frame.registers);r.write(frame.destination,result);locals=std::move(frame.locals);break;
                }
                case Op::Return:return {r.read(i.rhs),{},p.registers};
                case Op::Halt:return {{},{},p.registers};
                default:r.write(i.destination,binary(d.op,r.read(i.lhs),r.read(i.rhs)));break;
            }
        }
    } catch(const std::exception& e) {return {{},Diagnostic{span,e.what()},0,top_level_site};}
}
}
Execution execute_registers(const RegisterProgram& p,Globals& g,std::istream& in,std::ostream& out,RegisterOptions options) {
    if(options.raw && integer_region(p))
        return options.cache_top?run<true,true>(p,g,in,out):run<true,false>(p,g,in,out);
    return options.cache_top?run<false,true>(p,g,in,out):run<false,false>(p,g,in,out);
}
}
