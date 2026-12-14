#include "core/interner.hpp"
namespace cvm {
std::size_t Interner::intern(const std::string& name) {
    return names_.try_emplace(name,names_.size()).first->second;
}
}
