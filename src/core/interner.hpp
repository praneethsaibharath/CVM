#pragma once
#include <string>
#include <unordered_map>
namespace cvm {
class Interner {
    std::unordered_map<std::string,std::size_t> names_;
public:
    std::size_t intern(const std::string&);
};
}
