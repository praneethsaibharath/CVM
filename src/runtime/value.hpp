#pragma once
#include <cstdint>
#include <string>
#include <variant>
namespace cvm {
using Value=std::variant<std::int64_t,bool>;
inline std::string format_value(Value v) {
    if(auto i=std::get_if<std::int64_t>(&v)) return std::to_string(*i);
    return std::get<bool>(v) ? "true" : "false";
}
}
