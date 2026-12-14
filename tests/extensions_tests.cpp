#include "bytecode/serialization.hpp"
#include "core/pipeline.hpp"
#include "runtime/register_vm.hpp"
#include "runtime/session.hpp"
#include "compiler/dataflow.hpp"
#include <sstream>
#include "bytecode/type_verifier.hpp"
#include <tuple>
#include <fstream>
#include <iterator>
std::string generated_program(unsigned);
using namespace cvm;
auto observations(const Chunk& c,bool registers,DispatchConfig config={}) {
    Globals g;std::istringstream in("17\n19\n");std::ostringstream out;
    auto r=registers?execute_registers(translate_registers(c),g,in,out):execute(c,g,in,out,nullptr,config);
    return std::tuple(r.value,out.str(),g,r.error?r.error->message:std::string{},
        r.error?r.error->span.begin:0,r.error?r.error->span.end:0,in.peek());
}
bool compare(std::string text) {
    Source s(std::move(text));auto baseline=compile(s);
    if(baseline.error) return false;
    auto expected=observations(baseline.chunk,false);
    for(int level:{0,1,2}) {
        OptimizationOptions o{level};o.dataflow=true;
        auto c=compile(s,{},o);
        if(c.error || expected!=observations(c.chunk,true)) return false;
        for(bool raw:{false,true}) for(bool cached:{false,true}) {
            DispatchConfig d;d.raw=raw;d.cache_top=cached;
            if(expected!=observations(c.chunk,false,d)) return false;
        }
    }
    return true;
}
int main(int argc,char** argv) {
    if(argc!=2) return 1;
    Session session;std::istringstream empty;std::ostringstream stdout_text,stderr_text;
    if(session.submit(Source("fn add(x,y){return x+y;}"),empty,stdout_text,stderr_text)!=Status::Success ||
       session.submit(Source("add(2,3)"),empty,stdout_text,stderr_text)!=Status::Success ||
       stdout_text.str()!="5\n") return 1;
    for(auto name:{"arithmetic","booleans","variables","branches","loops","input"}) {
        std::ifstream file(std::string(argv[1])+"/"+name+".cvm");
        if(!file || !compare(std::string{std::istreambuf_iterator<char>(file),{}})) return 1;
    }
    for(unsigned seed=0;seed<200;++seed) if(!compare(generated_program(seed))) return 1;
    for(auto src:{"fn fac(n){if(n==0){return 1;}return n*fac(n-1);} fac(7)",
        "fn odd(n){if(n==0){return 0;}return even(n-1);}fn even(n){if(n==0){return 1;}return odd(n-1);}even(12)",
        "fn f(x,y){return x-y;}fn twice(n){let keep=n;return f(f(n,2),keep);}twice(9)",
        "fn zero(){return 0;}zero()", "false or (true and false)", "let n=2;print n;1/0"}) {
        if(!compare(src)) return 1;
    }
    for(auto [code,want]:std::vector<std::pair<std::string,int>>{
        {"fn f(n){if(n<2){return 1;}return n*f(n-1);}f(6)",720},
        {"fn sub(x,y){return x-y;}sub(input,input)",-2},
        {"fn a(n){if(n==0){return 1;}return b(n-1);}fn b(n){if(n==0){return 0;}return a(n-1);}a(8)",1}}) {
        auto c=compile(Source(code));if(c.error || std::get<0>(observations(c.chunk,false))!=Value{std::int64_t{want}}) return 1;
    }
    // A reused local can hold different types sequentially. A reachable join
    // with conflicting operand types cannot serve as a raw-stack proof.
    Chunk reused;reused.locals=1;reused.code={28,11,0,29,11,0,10,0,20};
    for(std::size_t pc=0;pc<reused.code.size();pc=decode(reused,pc).next) reused.spans[pc]={};
    auto proof=verify_types(reused);
    if(proof.error || !proof.precise || proof.operands.at(8).back()!=SlotType::Boolean) return 1;
    Chunk mixed;mixed.code={29,18,4,0,28,17,1,0,29,20};
    for(std::size_t pc=0;pc<mixed.code.size();pc=decode(mixed,pc).next) mixed.spans[pc]={};
    if(!verify_types(mixed).error) return 1;
    auto dead=compile(Source("{let x=input; x=2; print x;}"));
    if(dead.error || analyze_locals(dead.chunk).dead_stores.empty()) return 1;
    for(auto src:{"fn fib(n){if(n<2){return n;} return fib(n-1)+fib(n-2);} fib(9)",
        "{let x=input;let y=x+1;y=5;print y;} 34"}) {
        Source source(src);
        for(int level:{0,1,2}) {
            OptimizationOptions options{level};options.dataflow=true;
            auto comp=compile(source,{},options);
            if(comp.error) return 1;
            std::ostringstream file;serialize(file,source,comp.chunk);
            std::istringstream bytes(file.str());auto image=deserialize(bytes);
            auto reg=translate_registers(image.chunk);
            for(bool cache:{false,true}) {
                Globals g;std::istringstream in("4");std::ostringstream out;
                auto rr=execute_registers(reg,g,in,out,{true,cache});
                Globals gs;std::istringstream is("4");std::ostringstream os;
                auto sr=execute(image.chunk,gs,is,os,nullptr,{true,true,true});
                if(rr.error || sr.error || rr.value!=Value{std::int64_t{34}} ||
                   rr.value!=sr.value || g!=gs || out.str()!=os.str()) return 1;
            }
            auto blob=file.str();
            auto version=blob;version[4]=99;auto corrupted=blob;corrupted[12]^=1;
            for(auto bad:{version,corrupted,blob.substr(0,blob.size()-1),std::string("BAD!")+blob.substr(4),blob+"x"}) {
                try {std::istringstream stream(bad);deserialize(stream);return 1;}
                catch(const std::runtime_error&) {}
            }
        }
    }
    return 0;
}
