#include "bytecode/assembler.hpp"
#include "core/diagnostic.hpp"
namespace cvm {
Chunk assemble(Assembly a,bool wide) {
    std::vector<std::size_t> offsets;
    std::size_t pc=0;
    for(const auto& i:a.instructions) { offsets.push_back(pc); pc+=(wide && width(i.op)==2 && i.operand>255) ? 4 : width(i.op); }
    auto& c=a.chunk;
    for(const auto& i:a.instructions) {
        auto start=c.code.size();
        c.spans.emplace(start,i.span);
        if(wide && width(i.op)==2 && i.operand>255) {
            if(i.operand>65535 || i.op==Op::PushI8) throw Diagnostic{i.span,"wide operand exceeds range"};
            c.code.insert(c.code.end(),{0xF0,static_cast<std::uint8_t>(i.op),
                static_cast<std::uint8_t>(i.operand),static_cast<std::uint8_t>(i.operand>>8)});
            continue;
        }
        c.code.push_back(static_cast<std::uint8_t>(i.op));
        if(width(i.op)==2) {
            if(i.operand>255) throw Diagnostic{i.span,"operand index exceeds 255"};
            c.code.push_back(static_cast<std::uint8_t>(i.operand));
        } else if(width(i.op)==3) {
            auto target=offsets.at(a.labels.at(i.operand));
            auto delta=static_cast<std::int64_t>(target)-static_cast<std::int64_t>(start+3);
            if(delta < -32768 || delta > 32767) throw Diagnostic{i.span,"branch displacement out of range"};
            auto bits=static_cast<std::uint16_t>(delta);
            c.code.push_back(static_cast<std::uint8_t>(bits));
            c.code.push_back(static_cast<std::uint8_t>(bits>>8));
        }
    }
    return std::move(c);
}
}
