#include "runtime/arithmetic.hpp"
#include <limits>
#include <stdexcept>
namespace cvm {
namespace {
constexpr auto lo=std::numeric_limits<std::int64_t>::min();
constexpr auto hi=std::numeric_limits<std::int64_t>::max();
void overflow(bool bad) { if(bad) throw std::runtime_error("integer overflow"); }
}
Value unary(Op op,Value v) {
    if(op==Op::Not) return !std::get<bool>(v);
    if(op!=Op::Neg) throw std::runtime_error("invalid unary operation");
    auto a=std::get<std::int64_t>(v);
    overflow(a==lo); return -a;
}
Value binary(Op op,Value x,Value y) {
    if(op==Op::Equal || op==Op::NotEqual) {
        if(x.index()!=y.index()) throw std::runtime_error("invalid operand tags");
        return (x==y)==(op==Op::Equal);
    }
    auto a=std::get<std::int64_t>(x), b=std::get<std::int64_t>(y);
    switch(op) {
        case Op::Add: overflow((b>0 && a>hi-b)||(b<0 && a<lo-b)); return a+b;
        case Op::Sub: overflow((b<0 && a>hi+b)||(b>0 && a<lo+b)); return a-b;
        case Op::Mul:
            if(a>0) overflow(b>hi/a || b<lo/a);
            if(a<0 && b>0) overflow(a<lo/b);
            if(a<0 && b<0) overflow(a<hi/b);
            return a*b;
        case Op::Div: case Op::Mod:
            if(b==0) throw std::runtime_error(op==Op::Div ? "division by zero" : "modulo by zero");
            overflow(a==lo && b==-1); return op==Op::Div ? a/b : a%b;
        case Op::Less: return a<b;
        case Op::LessEqual: return a<=b;
        case Op::Greater: return a>b;
        case Op::GreaterEqual: return a>=b;
        default: throw std::runtime_error("invalid binary operation");
    }
}
}
