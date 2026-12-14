#pragma once
#include <iosfwd>
namespace cvm {
struct DispatchConfig { bool threaded{},indexed{},fast{}; std::ostream* trace{}; bool raw{},cache_top{}; };
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_MSC_VER)
inline constexpr bool has_threaded_dispatch=true;
#else
inline constexpr bool has_threaded_dispatch=false;
#endif
}
