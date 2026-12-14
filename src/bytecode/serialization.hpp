#pragma once
#include "bytecode/chunk.hpp"
#include <iosfwd>
namespace cvm {
struct Image { Source source; Chunk chunk; };
void serialize(std::ostream&,const Source&,const Chunk&);
Image deserialize(std::istream&);
}
