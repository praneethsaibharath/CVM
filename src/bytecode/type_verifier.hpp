#pragma once
#include "bytecode/verifier.hpp"
#include "runtime/vm.hpp"
namespace cvm {
enum class SlotType { Uninitialized, Integer, Boolean, Unknown };
struct TypeProof {
    std::map<std::size_t,std::vector<SlotType>> operands;
    bool precise=true;
    std::optional<Diagnostic> error;
};
TypeProof verify_types(const Chunk&,const Globals& initial={});
}
