#include "core/pipeline.hpp"
#include "bytecode/verifier.hpp"
#include <sstream>
using namespace cvm;
int main() {
    auto c=compile(Source("let n=3;while(n>0){n=n-1;}n")).chunk;
    if(verify(c).error || verify(c).max_depth!=2) return 1;
    for(auto bytes:std::vector<std::vector<std::uint8_t>>{
        {0},{1},{1,200,20},{10,3,20},{12,250,20},{17,254,255,19},{2,19},
        {15,18,1,0,15,19},{15},{19,17,255,255}}) {
        c.code=bytes; c.spans.clear();
        for(std::size_t pc=0;pc<bytes.size();) {
            c.spans[pc]={pc,pc};
            try {pc=decode(c,pc).next;}catch(...){break;}
        }
        if(!verify(c).error) return 1;
    }
}
