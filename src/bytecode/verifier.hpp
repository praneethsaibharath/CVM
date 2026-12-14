#pragma once
#include "core/diagnostic.hpp"
#include "bytecode/chunk.hpp"
#include <optional>
namespace cvm {
struct Verification { std::size_t max_depth{}; std::optional<Diagnostic> error; std::map<std::size_t,std::size_t> depths{}; };
Verification verify(const Chunk&);
}
