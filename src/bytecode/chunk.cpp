#include "bytecode/chunk.hpp"
#include <stdexcept>
namespace cvm {
unsigned width(Op op) {
    switch(op) {
#define CVM_OPCODE(name,code,size) case Op::name: return size;
#include "bytecode/opcodes.def"
#undef CVM_OPCODE
    }
    throw std::runtime_error("unknown opcode");
}
const char* mnemonic(Op op) {
    switch(op) {
#define CVM_OPCODE(name,code,size) case Op::name: return #name;
#include "bytecode/opcodes.def"
#undef CVM_OPCODE
    }
    throw std::runtime_error("unknown opcode");
}
Decoded decode(const Chunk& c,std::size_t pc) {
    if(pc>=c.code.size()) throw std::runtime_error("instruction pointer outside chunk");
    auto op=static_cast<Op>(c.code[pc]);
    if(c.code[pc]==0xF0) {
        if(c.code.size()-pc<4) throw std::runtime_error("truncated wide instruction");
        op=static_cast<Op>(c.code[pc+1]);
        if(width(op)!=2 || op==Op::PushI8) throw std::runtime_error("invalid wide instruction");
        return {op,c.code[pc+2]+256*c.code[pc+3],pc+4};
    }
    auto n=width(op);
    if(n>c.code.size()-pc) throw std::runtime_error("truncated instruction");
    int arg=n>1 ? c.code[pc+1] : 0;
    if(n==3) {
        arg+=256*c.code[pc+2];
        if(arg>=32768) arg-=65536;
    }
    return {op,arg,pc+n};
}
}
