#include "runtime/vm.hpp"
#include "runtime/arithmetic.hpp"
#include "bytecode/disassembler.hpp"
#include <limits>
#include <sstream>
using namespace cvm;
Execution run(Chunk c,std::string input,std::string& output) {
    for(std::size_t pc=0;pc<c.code.size();) {
        c.spans[pc]={pc,pc+1};
        try { pc=decode(c,pc).next; } catch(...) { break; }
    }
    Globals g; std::istringstream in(input); std::ostringstream out;
    auto r=execute(c,g,in,out); output=out.str(); return r;
}
int main() {
    std::string out;
    Chunk c{{15,1,0,8,18,3,0,1,1,16,19},{std::int64_t{3},std::int64_t{7}},{},0,{}};
    if(run(c,"2",out).error || out!="7\n" || run(c,"3",out).error || !out.empty()) return 1;
    if(disassemble(c).find("4 JumpIfFalse 3")==std::string::npos) return 1;
    c.code={1,0,13,0,12,0,11,0,10,0,1,1,3,14,0,12,0,20}; c.names={"n"}; c.locals=1;
    if(run(c,"",out).value!=Value{std::int64_t{10}}) return 1;
    c.constants={std::int64_t{3},std::int64_t{0},std::int64_t{1}};
    c.code={1,0,11,0,10,0,1,1,25,18,10,0,10,0,1,2,4,11,0,17,238,255,19};
    if(run(c,"",out).error) return 1;
    for(auto code:std::vector<std::vector<std::uint8_t>>{{1},{2,19},{17,255,255},{0}}) {
        c.code=code; if(!run(c,"",out).error) return 1;
    }
    auto min=std::numeric_limits<std::int64_t>::min();
    auto max=std::numeric_limits<std::int64_t>::max();
    for(auto op:{Op::Add,Op::Sub,Op::Mul,Op::Div,Op::Mod}) {
        try {
            binary(op,op==Op::Add?max:min,std::int64_t{op==Op::Add || op==Op::Sub?1:-1});
            return 1;
        } catch(const std::runtime_error&) {}
    }
    c.code={15,20};
    for(auto str:{"","x","99999999999999999999999"}) if(!run(c,str,out).error) return 1;
    c.code={1,0,1,1,6,20}; c.constants={min,std::int64_t{0}};
    return !run(c,"",out).error;
}
