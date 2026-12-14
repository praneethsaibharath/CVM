#pragma once
#include "core/pipeline.hpp"
#include "runtime/register_vm.hpp"
namespace cvm {
struct RunOptions { bool ast{},bytecode{}; OptimizationOptions optimization{}; DispatchConfig dispatch{}; bool stats{},profile{},registers{}; RegisterOptions reg_options{}; };
enum class Status { Success, CompileError, RuntimeError, Incomplete };
class Session {
    Globals globals_;
    struct SavedFunction { std::shared_ptr<const Source> origin; SourceSpan definition; };
    std::vector<SavedFunction> functions_;
public:
    Status submit(const Source&,std::istream&,std::ostream& output,std::ostream& diagnostics,
                  RunOptions={},bool allow_incomplete=false);
};
}
