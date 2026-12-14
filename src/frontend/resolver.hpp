#pragma once
#include "core/symbols.hpp"
#include "frontend/parser.hpp"
namespace cvm {
struct Resolution {
    Symbols globals;
    std::unordered_map<std::size_t,Binding> bindings; // Identifier byte offsets.
    std::size_t local_count{};
    std::optional<Diagnostic> error;
};
Resolution resolve(const Program&,const Symbols& initial = {});
}
