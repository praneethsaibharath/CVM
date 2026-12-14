#include "core/pipeline.hpp"
#include "frontend/lexer.hpp"
#include "bytecode/assembler.hpp"
#include "runtime/vm.hpp"
#include "runtime/profiler.hpp"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <sstream>
using namespace cvm;
template<class F> void measure(const char* name,F action) {
    std::vector<double> us;
    for(int i=0;i<15;++i) {
        auto start=std::chrono::steady_clock::now();
        action();
        us.push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count());
    }
    std::sort(us.begin(),us.end()); std::cout<<name<<" "<<us[7]<<" us\n";
}
int main(int argc,char** argv) {
    OptimizationOptions options;
    if(argc>1) options.level=std::stoi(argv[1]);
    DispatchConfig dispatch;
    for(int i=2;i<argc;++i) {
        std::string_view arg=argv[i];
        if(arg=="threaded") dispatch.threaded=true;
        if(arg=="arena") options.arena=true;
        if(arg=="fast") dispatch.fast=true;
        if(arg=="indexed") dispatch.indexed=true;
        if(arg=="unfused") options.fusion=false;
    }
    if(argc>2 && std::string_view(argv[2])=="slots") {
        Source workload("let n=10000;let s=0;while(n>0){if(n%2==0){s=s+n;}else{s=s-1;}n=n-1;}s");
        auto c=compile(workload,{},options);
        if(c.error) return 1;
        for(bool raw:{false,true}) for(bool cached:{false,true}) {
            DispatchConfig mode;mode.fast=true;mode.raw=raw;mode.cache_top=cached;
            std::cout<<"raw "<<raw<<" cache "<<cached<<" payload_bytes "<<(raw?sizeof(std::int64_t):sizeof(Value))<<'\n';
            measure("vm",[&]{
                Globals g;std::istringstream in;std::ostringstream out;
                auto result=execute(c.chunk,g,in,out,nullptr,mode);
                if(result.value!=Value{std::int64_t{25000000}}) throw std::runtime_error("slot result mismatch");
            });
        }
        return 0;
    }
    std::string generated;
    for(int i=0;i<10000;++i) generated+="print input;\n";
    Source large(std::move(generated));
    auto tokens=lex(large).tokens; auto parsed=parse(large,tokens,options.arena);
    if(argc>2 && std::string_view(argv[2])=="allocations") {
        for(bool pooled:{false,true}) {
            AstAllocationStats stats;
            auto measured=parse(large,tokens,pooled,&stats);
            if(measured.error) return 1;
            std::cout<<(pooled?"arena":"heap")<<" nodes "<<stats.nodes<<" allocations "<<stats.upstream_allocations
                     <<" bytes "<<stats.upstream_bytes<<'\n';
            measure("parser",[&]{if(parse(large,tokens,pooled).error) throw std::runtime_error("parse failed");});
        }
        return 0;
    }
    auto resolved=resolve(parsed.program);
    measure("lexer",[&]{if(lex(large).tokens.size()!=tokens.size()) throw 1;});
    measure("parser",[&]{if(parse(large,tokens,options.arena).error) throw 1;});
    measure("compiler",[&]{if(assemble(lower(parsed.program,resolved,{large.text().size(),large.text().size()})).code.empty()) throw 1;});
    struct Case {const char* name;const char* source;};
    for(auto item:std::vector<Case>{
        {"count","let n=10000;while(n>0){n=n-1;}n"},
        {"nested","let s=0;let i=0;while(i<50){let j=0;while(j<50){s=s+i*j;j=j+1;}i=i+1;}s"},
        {"prime","let n=2;let count=0;while(n<150){let d=2;let p=true;while(d*d<=n){if(n%d==0){p=false;}d=d+1;}if(p){count=count+1;}n=n+1;}count"},
        {"collatz","let n=97;let k=0;while(n!=1){if(n%2==0){n=n/2;}else{n=3*n+1;}k=k+1;}k"},
        {"gcd","let a=1071;let b=462;while(b!=0){let r=a%b;a=b;b=r;}a"},
        {"digits","let n=123456789;let s=0;while(n>0){s=s+n%10;n=n/10;}s"},
        {"constants","2*(3+4)+5*(6+7)-8/2"}}) {
        Source s(item.source); auto c=compile(s,{},options);
        auto run=[&](const Chunk& chunk,Profile* profile=nullptr){
            Globals g; std::istringstream in; std::ostringstream out;
            auto r=execute(chunk,g,in,out,profile,dispatch); if(!r.value || r.error) throw 1;
            return format_value(*r.value);
        };
        std::cout<<item.name<<" result "; Profile profile;
        std::cout<<run(c.chunk,&profile)<<" instructions "<<profile.instructions<<" bytes "<<c.chunk.code.size()<<"\n";
        if(argc>2 && std::string_view(argv[2])=="pairs") std::cout<<profile.report();
        measure("vm",[&]{run(c.chunk);});
        measure("end-to-end",[&]{run(compile(s,{},options).chunk);});
    }
}
