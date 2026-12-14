#pragma once
#include "runtime/value.hpp"
#include <optional>
#include <vector>
namespace cvm {
struct CallFrame {
    std::size_t resume;
    std::vector<Value> operands;
    std::vector<std::optional<Value>> locals;
    std::size_t sp;
    std::vector<std::int64_t> raw;
    std::optional<Value> cached;
};
}
