#pragma once
#include <cstdint>
#include <string>
#include <stdexcept>
#include <variant>
namespace cvm {
using Value=std::variant<std::int64_t,bool>;
inline std::int64_t function_integer(Value value) {
    if (auto integer = std::get_if<std::int64_t>(&value)) return *integer;
    throw std::runtime_error("invalid operand type");
}
inline std::string format_value(Value v) {
    if(auto i=std::get_if<std::int64_t>(&v)) return std::to_string(*i);
    return std::get<bool>(v) ? "true" : "false";
}
}
