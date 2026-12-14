#include "bytecode/type_verifier.hpp"
#include <algorithm>
#include <stdexcept>
namespace cvm {
namespace {
using T=SlotType;
struct State {std::vector<T> operands,locals,globals;};
T tag(const Value& value) {return std::holds_alternative<bool>(value)?T::Boolean:T::Integer;}
void require_type(T actual,T expected) {
    if(actual!=expected && actual!=T::Unknown) throw std::runtime_error("invalid operand type");
}
}
TypeProof verify_types(const Chunk& c,const Globals& initial) {
    TypeProof proof;
    auto structural=verify(c);
    if(structural.error) {proof.error=structural.error;return proof;}
    SourceSpan span{};
    try {
        State start{{},std::vector<T>(c.locals,T::Uninitialized),std::vector<T>(c.names.size(),T::Unknown)};
        // Limit analysis storage before constructing per-instruction states for imported images.
        constexpr std::size_t budget=32*1024*1024;
        auto cells=c.locals+c.names.size()+structural.max_depth+1;
        if(structural.depths.size()>budget/cells) throw std::runtime_error("type analysis capacity exceeded");
        for(std::size_t i=0;i<c.names.size();++i) {
            auto it=initial.find(c.names[i]);if(it!=initial.end()) start.globals[i]=tag(it->second);
        }
        std::map<std::size_t,State> states;
        std::vector<std::size_t> queue;
        auto visit=[&](std::size_t pc,const State& s) {
            auto [it,added]=states.try_emplace(pc,s);
            bool changed=added;
            if(!added) {
                auto merge=[&](std::vector<T>& target,const std::vector<T>& incoming,bool operand) {
                    if(target.size()!=incoming.size()) throw std::runtime_error("incompatible stack shape");
                    for(std::size_t i=0;i<target.size();++i) {
                        if(target[i]==incoming[i]) continue;
                        if(operand && target[i]!=T::Unknown && incoming[i]!=T::Unknown)
                            throw std::runtime_error("incompatible types at join");
                        auto joined=target[i]==T::Uninitialized || incoming[i]==T::Uninitialized ?
                            T::Uninitialized:T::Unknown;
                        if(joined!=target[i]) {target[i]=joined;changed=true;}
                    }
                };
                merge(it->second.operands,s.operands,true);merge(it->second.locals,s.locals,false);
                merge(it->second.globals,s.globals,false);
            }
            if(changed) queue.push_back(pc);
        };
        visit(0,start);
        for(auto [pc,depth]:structural.depths) if(decode(c,pc).op==Op::Enter) {
            auto frame=start;frame.operands.assign(depth,T::Integer);visit(pc,frame);
        }
        while(!queue.empty()) {
            auto pc=queue.back();queue.pop_back();auto state=states.at(pc);
            auto& stack=state.operands;span=c.spans.at(pc);auto d=decode(c,pc);
            proof.operands[pc]=stack;
            if(std::find(stack.begin(),stack.end(),T::Unknown)!=stack.end()) proof.precise=false;
            auto pop=[&] {auto type=stack.back();stack.pop_back();return type;};
            auto integer=[&]{require_type(pop(),T::Integer);};
            switch(d.op) {
                case Op::Enter:break;
                case Op::Const:stack.push_back(tag(c.constants.at(d.operand)));break;
                case Op::True:case Op::False:stack.push_back(T::Boolean);break;
                case Op::Zero:case Op::One:case Op::PushI8:case Op::Input:stack.push_back(T::Integer);break;
                case Op::Pop:case Op::Print:pop();break;
                case Op::LoadGlobal:stack.push_back(state.globals.at(d.operand));break;
                case Op::DefineGlobal:case Op::StoreGlobal:{
                    auto t=pop();auto& dest=state.globals.at(d.operand);
                    if(dest!=T::Unknown) require_type(t,dest);
                    dest=t;break;
                }
                case Op::StoreLocal:state.locals.at(d.operand)=pop();break;
                case Op::LoadLocal:{
                    auto type=state.locals.at(d.operand);
                    if(type==T::Uninitialized) throw std::runtime_error("uninitialized local");
                    stack.push_back(type);break;
                }
                case Op::Neg:case Op::Increment:case Op::Decrement:integer();stack.push_back(T::Integer);break;
                case Op::Not:require_type(pop(),T::Boolean);stack.push_back(T::Boolean);break;
                case Op::Less:case Op::LessEqual:case Op::Greater:case Op::GreaterEqual:
                    integer();integer();stack.push_back(T::Boolean);break;
                case Op::Equal:case Op::NotEqual:{
                    auto rhs=pop(),lhs=pop();if(lhs!=T::Unknown) require_type(rhs,lhs);
                    stack.push_back(T::Boolean);break;
                }
                case Op::Add:case Op::Sub:case Op::Mul:case Op::Div:case Op::Mod:
                    integer();integer();stack.push_back(T::Integer);break;
                case Op::Jump:visit(d.next+d.operand,state);continue;
                case Op::JumpIfFalse:require_type(pop(),T::Boolean);visit(d.next+d.operand,state);break;
                case Op::Call:{
                    auto arity=decode(c,d.next+d.operand).operand;
                    for(int i=0;i<arity;++i) integer();
                    stack.push_back(T::Integer);break;
                }
                case Op::Leave:integer();continue;
                case Op::Return:case Op::Halt:continue;
            }
            visit(d.next,state);
        }
    } catch(const std::exception& e) {proof.error=Diagnostic{span,e.what()};proof.precise=false;}
    return proof;
}
}
