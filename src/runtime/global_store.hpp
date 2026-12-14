#pragma once
#include "runtime/vm.hpp"
namespace cvm {
class IndexedGlobals {
    const std::vector<std::string>& names_;
    std::vector<std::optional<Value>> slots_;
public:
    IndexedGlobals(const Chunk&,const Globals&);
    Value load(std::size_t) const;
    void store(std::size_t,Value,bool define);
    void commit(Globals&) const;
};
}
