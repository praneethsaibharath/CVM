#pragma once
#include "compiler/compiler.hpp"
#include "compiler/optimization_options.hpp"
namespace cvm {
struct Compilation {
    Chunk chunk;
    Program program;
    std::optional<Diagnostic> error;
    bool incomplete{};
};
Compilation compile(const Source&,const Symbols& initial={},OptimizationOptions={});
}
