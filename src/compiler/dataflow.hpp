#pragma once
#include "compiler/cfg.hpp"
#include "bytecode/instruction.hpp"
#include <set>
namespace cvm {
struct Liveness {
    std::map<std::size_t,std::set<unsigned>> live_in,live_out;
    std::set<std::size_t> dead_stores;
};
Liveness analyze_locals(const Chunk&);
void eliminate_dead_stores(Assembly&);
}
