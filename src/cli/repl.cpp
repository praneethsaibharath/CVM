#include "cli/repl.hpp"
#include <istream>
namespace cvm {
int repl(std::istream& in,std::ostream& out,std::ostream& err,RunOptions options) {
    Session session;
    std::string pending,line;
    while(std::getline(in,line)) {
        pending+=line;
        auto status=session.submit(Source(pending),in,out,err,options,true);
        if(status==Status::Incomplete) pending+='\n';
        else pending.clear();
    }
    if(!pending.empty()) { session.submit(Source(pending),in,out,err,options); return 65; }
    return 0;
}
}
