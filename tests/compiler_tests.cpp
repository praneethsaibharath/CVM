#include "core/pipeline.hpp"
#include "bytecode/disassembler.hpp"
#include "runtime/vm.hpp"
#include <sstream>
using namespace cvm;
int main() {
    Source src("let n=5000; while(0<n){n=n-1;} {let n=7;print n;} if(false){print input;}else{print 3;} n");
    auto c=compile(src);
    if(c.error) return 1;
    Globals g; std::istringstream in("9"); std::ostringstream out;
    auto r=execute(c.chunk,g,in,out);
    if(r.error || r.value!=Value{std::int64_t{0}} || r.peak>2 || out.str()!="7\n3\n" || in.peek()!='9') return 1;
    auto loop=compile(Source("while(false){}"));
    if(disassemble(loop.chunk)!="0 Const 0\n2 JumpIfFalse 3\n5 Jump -8\n8 Halt\n" ||
       loop.chunk.spans.at(5).begin!=0) return 1;
    std::string many;
    for(int n=0;n<257;++n) many+="1;";
    if(!compile(Source(many)).error) return 1;
    auto nest=compile(Source("let n=0;while(n<2){let i=0;while(i<3){i=i+1;}n=n+i;}n"));
    Globals fresh;
    return nest.error || execute(nest.chunk,fresh,in,out).value!=Value{std::int64_t{3}};
}
