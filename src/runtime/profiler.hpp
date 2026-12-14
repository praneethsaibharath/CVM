#pragma once
#include "bytecode/chunk.hpp"
#include <optional>
namespace cvm {
struct Profile {
    std::size_t instructions{};
    std::map<Op,std::size_t> counts;
    std::map<std::pair<Op,Op>,std::size_t> pairs;
    std::optional<Op> previous;
    void record(Op);
    std::string report() const;
};
}
