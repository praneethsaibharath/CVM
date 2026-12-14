#include "bytecode/disassembler.hpp"
#include <sstream>
namespace cvm {
std::string disassemble(const Chunk& c) {
    std::ostringstream out;
    for(std::size_t pc=0;pc<c.code.size();) {
        auto d=decode(c,pc);
        out<<pc<<" "<<mnemonic(d.op);
        if(width(d.op)>1) out<<" "<<d.operand;
        out<<'\n'; pc=d.next;
    }
    return out.str();
}
}
