#include <random>
#include <string>
std::string generated_program(unsigned seed) {
    std::mt19937 rng(seed);
    const char* ops[]={"+","-","*","%","/"};
    std::string text="let n="+std::to_string(rng()%8)+";let x=input;while(n>0){";
    for(unsigned i=0;i<3;++i) {
        auto op=ops[rng()%5]; auto k=rng()%9;
        text+="x=x"+std::string(op)+std::to_string(k)+";";
    }
    return text+"n=n-1;}print x;x";
}
