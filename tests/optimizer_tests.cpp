#include "core/pipeline.hpp"
#include "bytecode/disassembler.hpp"
using namespace cvm;
int main() {
    Source s("if(false){print input;} 2*(3+4)");
    auto c=compile(s,{},OptimizationOptions{1});
    if(c.error || disassemble(c.chunk)!="0 PushI8 14\n2 Return\n") return 1;
    auto trap=compile(Source("0*(1/0)"),{},OptimizationOptions{2});
    if(trap.error || disassemble(trap.chunk).find("Div")==std::string::npos) return 1;
    auto discard=compile(Source("41; 5"),{},OptimizationOptions{2});
    return discard.error || disassemble(discard.chunk)!="0 PushI8 5\n2 Return\n";
}
