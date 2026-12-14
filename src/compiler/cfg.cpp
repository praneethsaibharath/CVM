#include "compiler/cfg.hpp"
#include <set>
namespace cvm {
std::vector<BasicBlock> build_cfg(const Chunk& c) {
    std::set<std::size_t> starts{0,c.code.size()};
    for(std::size_t pc=0;pc<c.code.size();) {
        auto d=decode(c,pc);
        if(d.op==Op::Enter) starts.insert(pc);
        if(d.op==Op::Jump || d.op==Op::JumpIfFalse || d.op==Op::Call)
            starts.insert(d.next+d.operand);
        if(d.op==Op::Jump || d.op==Op::JumpIfFalse || d.op==Op::Call ||
           d.op==Op::Halt || d.op==Op::Return || d.op==Op::Leave) starts.insert(d.next);
        pc=d.next;
    }
    std::vector<BasicBlock> blocks;
    for(auto it=starts.begin();*it<c.code.size();++it) {
        BasicBlock b{*it,*std::next(it),{}};
        for(auto pc=b.begin;pc<b.end;) {
            auto d=decode(c,pc);pc=d.next;
            if(pc!=b.end) continue;
            if(d.op==Op::Jump || d.op==Op::JumpIfFalse) b.successors.push_back(d.next+d.operand);
            if(d.op!=Op::Jump && d.op!=Op::Return && d.op!=Op::Leave && d.op!=Op::Halt)
                b.successors.push_back(pc);
        }
        blocks.push_back(std::move(b));
    }
    return blocks;
}
}
