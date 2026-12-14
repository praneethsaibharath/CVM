#pragma once
#include "runtime/vm.hpp"
namespace cvm {
struct RegisterInstruction {
    Decoded decoded;
    std::size_t pc, destination, lhs, rhs, target, arity;
};
struct RegisterProgram {
    Chunk chunk;
    std::vector<RegisterInstruction> instructions;
    std::size_t registers{};
};
RegisterProgram translate_registers(const Chunk&);
struct RegisterOptions { bool raw{},cache_top{}; };
Execution execute_registers(const RegisterProgram&,Globals&,std::istream&,std::ostream&,RegisterOptions={});
}
