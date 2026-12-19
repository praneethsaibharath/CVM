#include "runtime/session.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace cvm;

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void return_frame() {
    RegisterProgram program{};
    program.chunk.spans[0] = {2, 3};
    program.instructions.push_back({{Op::Leave, 0, 1}, 0, 0, 0, 0, 0, 0});
    Globals globals;
    std::stringstream io;
    for (bool cache : {false, true}) {
        auto result = execute_registers(program, globals, io, io, {true, cache});
        require(result.error && result.error->message == "invalid function return" &&
                result.error->span.begin == 2, "missing caller diagnostic");
    }
}

void session_case(RunOptions options) {
    Session session;
    std::ostringstream out, errors;
    std::istringstream in;
    auto submit = [&](std::string text) {
        return session.submit(Source(std::move(text)), in, out, errors, options);
    };
    require(submit("1/0; let late=42; fn f(){return late;}") == Status::RuntimeError,
            "expected failure before declarations");
    require(submit("2") == Status::Success && out.str()=="2\n", "failed submission poisoned next input");
    out.str("");
    require(submit("fn trap(){return 1/0;}") == Status::Success, "define trap");
    require(submit("let x=41;fn ok(){return x+1;}fn early(){return late();}"
                   "trap();let y=5;fn late(){return y;}") == Status::RuntimeError, "expected trap");
    require(submit("ok()") == Status::Success && out.str() == "42\n", "lost completed declaration");
    require(submit("late()") == Status::CompileError, "saved unreached function");
    require(submit("early()") == Status::CompileError, "saved invalid forward dependency");
    require(submit("2") == Status::Success && out.str()=="42\n2\n", "poisoned session");
}

void function_types(RunOptions options) {
    for (auto script : {"fn f(x){print x;return 0;} print 7; f(external)",
                        "fn f(){return external;} print 7; f()"}) {
        Source source(script);
        auto compilation = compile(source, {{"external", Type::Integer}}, options.optimization);
        require(!compilation.error, "valid external signature rejected");
        Globals globals{{"external", true}};
        std::istringstream in;
        std::ostringstream out;
        auto& chunk = compilation.chunk;
        auto result = options.registers
            ? execute_registers(translate_registers(chunk), globals, in, out, options.reg_options)
            : execute(chunk, globals, in, out, nullptr, options.dispatch);
        require(result.error && result.error->message == "invalid operand type", "boundary type unchecked");
        require(out.str()=="7\n" && !result.value, "incorrect side effects on type error");
    }
}


}

int main(int argc, char** argv) {
    try {
        require(argc==2, "expected a test name");
        std::string_view name(argv[1]);
        if (name=="CVM_003_return_frame") return return_frame(), 0;
        for (int level : {0,1,2}) for (int mode=0; mode<36; ++mode) {
            RunOptions options;
            options.optimization.level=level;
            options.registers=mode>=32;
            options.reg_options={bool(mode&1),bool(mode&2)};
            options.dispatch={bool(mode&1),bool(mode&2),bool(mode&4),nullptr,bool(mode&8),bool(mode&16)};
            if (name=="CVM_005_session") session_case(options);
            else if (name=="CVM_006_call_types") function_types(options);
            else throw std::runtime_error("unknown test name");
        }
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
