#pragma once
#include "bytecode/chunk.hpp"
namespace cvm {
struct BasicBlock {
    std::size_t begin,end;
    std::vector<std::size_t> successors;
};
std::vector<BasicBlock> build_cfg(const Chunk&);
}
