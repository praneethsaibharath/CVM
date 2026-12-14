#include "core/pipeline.hpp"
#include "compiler/dataflow.hpp"
#include "bytecode/disassembler.hpp"
#include <ostream>
#include "compiler/superinstructions.hpp"
#include "compiler/ast_optimizer.hpp"
#include "compiler/peephole.hpp"
#include "frontend/lexer.hpp"
#include "bytecode/assembler.hpp"
#include "bytecode/verifier.hpp"
namespace cvm {
Compilation compile(const Source& source,const Symbols& initial,OptimizationOptions options) {
    auto lexed=lex(source);
    if(!lexed.diagnostics.empty()) return {{},{},lexed.diagnostics.front(),false};
    auto p=parse(source,lexed.tokens,options.arena);
    if(p.error) return {{},{},p.error,p.incomplete};
    auto r=resolve(p.program,initial);
    if(r.error) return {{},{},r.error,false};
    try {
        auto dump=[&](const char* stage,const Assembly& ir) {
            if(options.dump) *options.dump<<stage<<'\n'<<disassemble(assemble(ir,true));
        };
        if(options.dump) dump("before AST passes",lower(p.program,r,lexed.tokens.back().span));
        optimize_ast(p.program,r,options);
        auto assembly=lower(p.program,r,lexed.tokens.back().span);
        dump("after AST passes",assembly);
        optimize_instructions(assembly,options);
        dump("after peephole",assembly);
        if(options.level>=2 && options.fusion) fuse_instructions(assembly);
        dump("after fusion",assembly);
        if(options.dataflow) eliminate_dead_stores(assembly);
        auto chunk=assemble(std::move(assembly),options.wide);
        if(auto checked=verify(chunk); checked.error) return {{},{},checked.error,false};
        return {std::move(chunk),std::move(p.program),{},false};
    } catch(const Diagnostic& e) { return {{},{},e,false}; }
}
}
