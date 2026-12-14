#include "bytecode/verifier.hpp"
#include <stdexcept>
namespace cvm {
Verification verify(const Chunk& c) {
    SourceSpan span{};
    std::size_t maximum=0;
    std::map<std::size_t,std::size_t> depths{{0,0}};
    try {
        std::map<std::size_t,Decoded> code;
        for(std::size_t pc=0;pc<c.code.size();) {
            auto d=decode(c,pc);
            if(!c.spans.contains(pc)) throw std::runtime_error("missing source span");
            span=c.spans.at(pc);
            auto index=static_cast<std::size_t>(d.operand);
            if(d.op==Op::Const && index>=c.constants.size()) throw std::runtime_error("invalid constant index");
            if((d.op==Op::LoadLocal || d.op==Op::StoreLocal) && index>=c.locals)
                throw std::runtime_error("invalid local index");
            if((d.op==Op::LoadGlobal || d.op==Op::DefineGlobal || d.op==Op::StoreGlobal) && index>=c.names.size())
                throw std::runtime_error("invalid global index");
            code.emplace(pc,d); pc=d.next;
        }
        if(code.empty() || c.spans.size()!=code.size()) throw std::runtime_error("invalid source map");
        std::map<std::size_t,std::size_t> region;
        std::size_t entry=0;
        for(auto& [pc,d]:code) {
            if(d.op==Op::Enter) {
                if(pc==0) throw std::runtime_error("function at program entry");
                entry=pc;depths.emplace(pc,static_cast<std::size_t>(d.operand));
            }
            region[pc]=entry;
        }
        for(const auto& [pc,d]:code) {
            span=c.spans.at(pc);
            if(d.op==Op::Call && (!code.contains(d.next+d.operand) || code.at(d.next+d.operand).op!=Op::Enter))
                throw std::runtime_error("invalid function target");
            if((d.op==Op::Leave && region.at(pc)==0) ||
               ((d.op==Op::Return || d.op==Op::Halt) && region.at(pc)!=0))
                throw std::runtime_error("invalid frame termination");
            if((d.op==Op::Jump || d.op==Op::JumpIfFalse) && !code.contains(d.next+d.operand))
                throw std::runtime_error("invalid jump target");
        }
        std::vector<std::size_t> pending{0};
        for(auto [pc,depth]:depths) {maximum=std::max(maximum,depth);if(pc!=0) pending.push_back(pc);}
        while(!pending.empty()) {
            auto pc=pending.back(); pending.pop_back(); span=c.spans.at(pc);
            auto d=code.at(pc); auto depth=depths.at(pc);
            unsigned pops=0,pushes=0;
            switch(d.op) {
                case Op::Zero: case Op::One: case Op::True: case Op::False: case Op::PushI8:
                case Op::Const: case Op::LoadLocal: case Op::LoadGlobal: case Op::Input: pushes=1; break;
                case Op::Pop: case Op::StoreLocal: case Op::DefineGlobal: case Op::StoreGlobal:
                case Op::Print: case Op::JumpIfFalse: case Op::Leave: case Op::Return: pops=1; break;
                case Op::Call: pops=static_cast<unsigned>(code.at(d.next+d.operand).operand);pushes=1;break;
                case Op::Increment: case Op::Decrement:
                case Op::Neg: case Op::Not: pops=1; pushes=1; break;
                case Op::Enter: case Op::Jump: case Op::Halt: break;
                default: pops=2; pushes=1; break;
            }
            if(depth<pops) throw std::runtime_error("stack underflow");
            depth=depth-pops+pushes; maximum=std::max(maximum,depth);
            auto visit=[&](std::size_t dest) {
                if(!code.contains(dest)) throw std::runtime_error("fallthrough outside chunk");
                if(region.at(pc)!=region.at(dest) || code.at(dest).op==Op::Enter)
                    throw std::runtime_error("branch crosses function boundary");
                auto [it,added]=depths.emplace(dest,depth);
                if(added) pending.push_back(dest);
                else if(it->second!=depth) throw std::runtime_error("inconsistent stack depth");
            };
            if(d.op==Op::Halt || d.op==Op::Return || d.op==Op::Leave) {
                if(depth!=0) throw std::runtime_error("invalid terminal stack");
                continue;
            }
            if(d.op==Op::Jump || d.op==Op::JumpIfFalse) visit(d.next+d.operand);
            if(d.op!=Op::Jump) visit(d.next);
        }
    } catch(const std::exception& e) { return {0,Diagnostic{span,e.what()}}; }
    return {maximum,{},std::move(depths)};
}
}
