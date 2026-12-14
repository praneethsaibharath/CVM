#include "compiler/peephole.hpp"
#include <algorithm>
#include <set>
namespace cvm {
void optimize_instructions(Assembly& a,OptimizationOptions options) {
    if(!options.level) return;
    if(options.level>=2 && options.peephole) {
        bool changed;
        do {
            changed=false;
            std::vector<Instruction> output;
            std::vector<std::size_t> remap(a.instructions.size()+1);
            std::set<std::size_t> targets(a.labels.begin(),a.labels.end());
            for(std::size_t i=0;i<a.instructions.size();++i) {
                remap[i]=output.size();
                auto ins=a.instructions[i];
                if(ins.op==Op::Jump && a.labels.at(ins.operand)==i+1) { changed=true; continue; }
                if(ins.op==Op::Const && i+1<a.instructions.size() && !targets.contains(i+1) &&
                    a.instructions[i+1].op==Op::Pop) {
                    remap[++i]=output.size(); changed=true; continue;
                }
                output.push_back(ins);
            }
            remap.back()=output.size();
            for(auto& label:a.labels) label=remap.at(label);
            a.instructions=std::move(output);
        } while(changed);
    }
    std::vector<Value> pool;
    for(auto& ins:a.instructions) {
        if(ins.op!=Op::Const) continue;
        auto v=a.chunk.constants.at(ins.operand);
        if(options.small) {
            if(auto b=std::get_if<bool>(&v)) {ins.op=*b?Op::True:Op::False;continue;}
            auto n=std::get<std::int64_t>(v);
            if(n==0 || n==1) {ins.op=n?Op::One:Op::Zero;continue;}
            if(n>=-128 && n<=127) {ins.op=Op::PushI8;ins.operand=static_cast<std::uint8_t>(n);continue;}
        }
        auto it=options.pool?std::find(pool.begin(),pool.end(),v):pool.end();
        ins.operand=static_cast<std::size_t>(it-pool.begin());
        if(it==pool.end()) pool.push_back(v);
    }
    a.chunk.constants=std::move(pool);
}
}
