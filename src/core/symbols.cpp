#include "core/symbols.hpp"
namespace cvm {
const Type* find_global(const Symbols& symbols,const std::string& name) {
    auto it = symbols.find(name);
    return it == symbols.end() ? nullptr : &it->second;
}
}
