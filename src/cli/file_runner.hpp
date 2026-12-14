#pragma once
#include "runtime/session.hpp"
namespace cvm { int compile_file(const std::string&,const std::string&,std::ostream&,RunOptions);
int run_file(const std::string&,std::istream&,std::ostream&,std::ostream&,RunOptions); }
