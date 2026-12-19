#pragma once
#include "core/diagnostic.hpp"
#include "runtime/dispatch_config.hpp"
#include "bytecode/chunk.hpp"
#include <iosfwd>
#include <optional>
#include <unordered_map>
namespace cvm {
using Globals=std::unordered_map<std::string,Value>;
struct Execution {
    std::optional<Value> value;
    std::optional<Diagnostic> error;
    std::size_t peak{};
    SourceSpan top_level_site{};
};
Value read_integer(std::istream&);
struct Profile;
Execution execute(const Chunk&,Globals&,std::istream&,std::ostream&,Profile* = nullptr,DispatchConfig = {});
}
