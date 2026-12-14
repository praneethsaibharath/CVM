#include "compiler/dataflow.hpp"
#include "bytecode/assembler.hpp"
namespace cvm {
Liveness analyze_locals(const Chunk& c) {
    const auto blocks=build_cfg(c);
    Liveness data;
    bool changed;
    do {
        changed=false;
        data.dead_stores.clear();
        for(auto it=blocks.rbegin();it!=blocks.rend();++it) {
            std::set<unsigned> live;
            for(auto dest:it->successors) {
                auto& next=data.live_in[dest];live.insert(next.begin(),next.end());
            }
            data.live_out[it->begin]=live;
            std::vector<std::size_t> instructions;
            for(auto pc=it->begin;pc<it->end;pc=decode(c,pc).next) instructions.push_back(pc);
            for(auto pos=instructions.rbegin();pos!=instructions.rend();++pos) {
                auto d=decode(c,*pos);
                if(d.op==Op::LoadLocal) live.insert(d.operand);
                if(d.op==Op::StoreLocal && !live.erase(d.operand)) data.dead_stores.insert(*pos);
            }
            if(data.live_in[it->begin]!=live) {data.live_in[it->begin]=std::move(live);changed=true;}
        }
    } while(changed);
    return data;
}
void eliminate_dead_stores(Assembly& a) {
    auto c=assemble(a,true);auto data=analyze_locals(c);
    std::size_t pc=0;
    for(auto& i:a.instructions) {
        if(data.dead_stores.contains(pc)) {i.op=Op::Pop;i.operand=0;}
        pc=decode(c,pc).next;
    }
}
}
