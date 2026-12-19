#include "runtime/session.hpp"
#include "cli/debug_output.hpp"
#include "runtime/profiler.hpp"
#include "frontend/ast_printer.hpp"
#include "frontend/lexer.hpp"
#include <algorithm>
#include "bytecode/disassembler.hpp"
#include <ostream>
namespace cvm {
Status Session::submit(const Source& source,std::istream& in,std::ostream& out,std::ostream& err,
                       RunOptions options,bool allow_incomplete) {
    Symbols symbols;
    for(const auto& [name,value]:globals_)
        symbols.emplace(name,std::holds_alternative<bool>(value)?Type::Boolean:Type::Integer);
    std::string prefix;
    for(const auto& fn:functions_) {prefix+=fn.origin->slice(fn.definition);prefix+='\n';}
    const auto base=prefix.size();
    std::optional<Source> combined;
    if(base) {prefix+=source.text();combined.emplace(std::move(prefix));}
    const auto& unit=combined?*combined:source;
    auto render=[&](Diagnostic d) {
        if(d.span.begin>=base) {
            d.span.begin-=base;d.span.end-=base;return render_diagnostic(source,d);
        }
        std::size_t offset=0;
        for(const auto& fn:functions_) {
            auto length=fn.definition.end-fn.definition.begin;
            if(d.span.begin<offset+length) {
                d.span={fn.definition.begin+(d.span.begin-offset),fn.definition.begin+(d.span.end-offset)};
                return render_diagnostic(*fn.origin,d);
            }
            offset+=length+1;
        }
        return render_diagnostic(unit,d);
    };
    auto c=compile(unit,symbols,options.optimization);
    if(c.error) {
        if(c.incomplete && allow_incomplete) return Status::Incomplete;
        err<<render(*c.error);
        return Status::CompileError;
    }
    if(options.ast) err<<print_ast(c.program)<<'\n';
    if(options.bytecode) err<<disassemble(c.chunk);
    if(options.stats) err<<compile_stats(c.chunk);
    Profile profile;
    auto r=options.registers?execute_registers(translate_registers(c.chunk),globals_,in,out,options.reg_options):execute(c.chunk,globals_,in,out,options.profile?&profile:nullptr,options.dispatch);
    if(options.profile) err<<profile.report();
    // A trap inside a callee belongs to the caller's top-level statement
    // when deciding which declarations this submission reached.
    std::shared_ptr<const Source> retained;
    const auto original_count=functions_.size();
    for(const auto& statement:c.program) {
        auto span=statement.definition_span;
        if(statement.kind!=StatementKind::Function || span.begin<base) continue;
        if(r.error && span.end>r.top_level_site.begin) continue;
        if(!retained) retained=std::make_shared<Source>(std::string(source.text()));
        functions_.push_back({retained,{span.begin-base,span.end-base}});
    }
    // A reached function can refer forward to an unreached function.
    // Remove definitions whose dependencies did not survive, including
    // transitive callers. Previously accepted definitions remain valid.
    if(r.error && functions_.size()>original_count) {
        Symbols committed;
        for(const auto& [name,value]:globals_)
            committed.emplace(name,std::holds_alternative<bool>(value)?Type::Boolean:Type::Integer);
        std::string definitions;
        for(const auto& fn:functions_) {
            definitions+=fn.origin->slice(fn.definition);
            definitions+='\n';
        }
        Source definitions_source(std::move(definitions));
        auto parsed=parse(definitions_source,lex(definitions_source).tokens);
        // Each slice came from a complete, successfully parsed declaration.
        while(functions_.size()>original_count) {
            auto resolution=resolve(parsed.program,committed);
            if(!resolution.error) break;
            const auto offset=resolution.error->span.begin;
            auto failed=std::find_if(parsed.program.begin(),parsed.program.end(),
                [offset](const Statement& fn) {
                    return fn.definition_span.begin<=offset && offset<fn.definition_span.end;
                });
            const auto index=static_cast<std::size_t>(failed-parsed.program.begin());
            if(failed==parsed.program.end() || index<original_count) {
                functions_.resize(original_count);
                break;
            }
            parsed.program.erase(failed);
            functions_.erase(functions_.begin()+index);
        }
    }
    if(r.error) { err<<render(*r.error); return Status::RuntimeError; }
    if(r.value) out<<format_value(*r.value)<<'\n';
    return Status::Success;
}
}
