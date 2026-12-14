#pragma once
#include "core/source.hpp"
#include "runtime/value.hpp"
#include <map>
namespace cvm {
enum class Op : std::uint8_t {
#define CVM_OPCODE(name,code,width) name=code,
#include "bytecode/opcodes.def"
#undef CVM_OPCODE
};
unsigned width(Op);
const char* mnemonic(Op);
struct Chunk {
    std::vector<std::uint8_t> code;
    std::vector<Value> constants;
    std::vector<std::string> names;
    std::size_t locals{};
    std::map<std::size_t,SourceSpan> spans;
};
struct Decoded { Op op; int operand; std::size_t next; };
Decoded decode(const Chunk&,std::size_t);
}
