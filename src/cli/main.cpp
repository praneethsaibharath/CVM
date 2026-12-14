#include "cli/repl.hpp"
#include "cli/file_runner.hpp"
#include <iostream>

int main(int argc,char** argv) {
    cvm::RunOptions options;
    std::string path;
    bool save=false;
    for(int i=1;i<argc;++i) {
        std::string arg=argv[i];
        if(arg=="--ast") options.ast=true;
        else if(arg=="--bytecode") options.bytecode=true;
        else if(arg=="--opt-level" && i+1<argc) {
            std::string level=argv[++i];
            if(level!="0" && level!="1" && level!="2") { std::cerr<<"Invalid optimization level\n"; return 64; }
            options.optimization.level=level[0]-'0';
        }
        else if(arg=="--threaded") options.dispatch.threaded=true;
        else if(arg=="--compile") save=true;
        else if(arg=="--dataflow") options.optimization.dataflow=true;
        else if(arg=="--register-vm") options.registers=true;
        else if(arg=="--raw-slots") {options.dispatch.raw=true;options.reg_options.raw=true;}
        else if(arg=="--cache-top") {options.dispatch.cache_top=true;options.reg_options.cache_top=true;}
        else if(arg=="--wide") options.optimization.wide=true;
        else if(arg=="--arena") options.optimization.arena=true;
        else if(arg=="--fast-stack") options.dispatch.fast=true;
        else if(arg=="--stats") options.stats=true;
        else if(arg=="--trace") options.dispatch.trace=&std::cerr;
        else if(arg=="--dump-passes") options.optimization.dump=&std::cerr;
        else if(arg=="--profile") options.profile=true;
        else if(arg=="--indexed") options.dispatch.indexed=true;
        else if(arg=="--no-fusion") options.optimization.fusion=false;
        else if(arg=="--no-fold") options.optimization.fold=false;
        else if(arg=="--no-dead") options.optimization.dead=false;
        else if(arg=="--no-identities") options.optimization.identities=false;
        else if(arg=="--no-propagate") options.optimization.propagate=false;
        else if(arg=="--no-peephole") options.optimization.peephole=false;
        else if(arg=="--no-pool") options.optimization.pool=false;
        else if(arg=="--no-small") options.optimization.small=false;
        else if(!arg.starts_with("-") && path.empty()) path=arg;
        else { std::cerr<<"Usage: cvm [--ast] [--bytecode] [file]\n"; return 64; }
    }
    if(save) {
        if(path.empty() || path.ends_with(".cvmc")) return 64;
        return cvm::compile_file(path,path.ends_with(".cvm")?path+"c":path+".cvmc",std::cerr,options);
    }
    if(path.empty()) return cvm::repl(std::cin,std::cout,std::cerr,options);
    return cvm::run_file(path,std::cin,std::cout,std::cerr,options);
}
