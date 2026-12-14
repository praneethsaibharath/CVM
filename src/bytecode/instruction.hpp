#pragma once
#include "bytecode/chunk.hpp"
namespace cvm {
struct Instruction { Op op; std::size_t operand; SourceSpan span; };
struct Assembly {
    Chunk chunk;
    std::vector<Instruction> instructions;
    std::vector<std::size_t> labels; // Label ID -> instruction index.
};
}
