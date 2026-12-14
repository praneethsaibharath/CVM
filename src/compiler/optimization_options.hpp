#pragma once
#include <iosfwd>
namespace cvm {
struct OptimizationOptions {
    int level{};
    std::ostream* dump{};
    bool fusion=true;
    bool wide{},arena{},dataflow{};
    bool fold=true,dead=true,identities=true,propagate=true,peephole=true,pool=true,small=true;
};
}
