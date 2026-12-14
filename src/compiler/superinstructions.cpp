#include "compiler/superinstructions.hpp"
#include <set>
namespace cvm {
void fuse_instructions(Assembly& a) {
    std::set<std::size_t> entries(a.labels.begin(),a.labels.end());
    std::vector<std::size_t> offsets(a.instructions.size()+1);
    std::vector<Instruction> code;
    for(std::size_t i=0;i<a.instructions.size();++i) {
        offsets[i]=code.size();
        auto ins=a.instructions[i];
        if(ins.op==Op::One && i+1<a.instructions.size() && !entries.contains(i+1)) {
            auto second=a.instructions[i+1];
            if(second.op==Op::Add || second.op==Op::Sub) {
                offsets[++i]=code.size();
                ins={second.op==Op::Add?Op::Increment:Op::Decrement,0,second.span};
            }
        }
        code.push_back(ins);
    }
    offsets.back()=code.size();
    for(auto& label:a.labels) label=offsets.at(label);
    a.instructions=std::move(code);
}
}
