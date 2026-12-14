#pragma once
#include "frontend/types.hpp"
#include <string>
#include <unordered_map>
namespace cvm {
using Symbols = std::unordered_map<std::string,Type>;
struct Binding {
    Type type;
    std::string name;
    bool local;
    std::size_t slot;
};
const Type* find_global(const Symbols&,const std::string&);
}
