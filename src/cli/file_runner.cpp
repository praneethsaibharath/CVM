#include "cli/file_runner.hpp"
#include "bytecode/serialization.hpp"
#include "bytecode/disassembler.hpp"
#include "runtime/register_vm.hpp"
#include <fstream>
#include <iterator>
namespace cvm {
int compile_file(const std::string& path,const std::string& destination,std::ostream& err,RunOptions options) {
    std::ifstream file(path,std::ios::binary);
    if(!file) {err<<"Cannot open "<<path<<'\n';return 66;}
    Source source(std::string{std::istreambuf_iterator<char>(file),{}});
    auto compilation=compile(source,{},options.optimization);
    if(compilation.error) {err<<render_diagnostic(source,*compilation.error);return 65;}
    try {
        std::ofstream output(destination,std::ios::binary);
        serialize(output,source,compilation.chunk);output.close();
        if(!output) throw std::runtime_error("bytecode write failed");
    } catch(const std::exception& e) {err<<e.what()<<'\n';return 74;}
    return 0;
}
int run_file(const std::string& path,std::istream& in,std::ostream& out,std::ostream& err,RunOptions options) {
    std::ifstream file(path,std::ios::binary);
    if(!file) { err<<"Cannot open "<<path<<'\n'; return 66; }
    if(path.ends_with(".cvmc")) {
        try {
            auto image=deserialize(file); Globals globals;
            if(options.bytecode) err<<disassemble(image.chunk);
            auto result=options.registers?execute_registers(translate_registers(image.chunk),globals,in,out,options.reg_options):
                execute(image.chunk,globals,in,out,nullptr,options.dispatch);
            if(result.error) {err<<render_diagnostic(image.source,*result.error);return 70;}
            if(result.value) out<<format_value(*result.value)<<'\n';
            return 0;
        } catch(const std::exception& e) {err<<e.what()<<'\n';return 65;}
    }
    std::string text{std::istreambuf_iterator<char>(file),{}};
    auto status=Session{}.submit(Source(std::move(text)),in,out,err,options);
    if(status==Status::Success) return 0;
    return status==Status::RuntimeError ? 70 : 65;
}
}
