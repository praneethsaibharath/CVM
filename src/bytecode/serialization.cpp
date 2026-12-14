#include "bytecode/serialization.hpp"
#include "bytecode/type_verifier.hpp"
#include <sstream>
#include <bit>
#include <istream>
#include <ostream>
#include <set>
#include <stdexcept>
namespace cvm {
namespace {
void write_number(std::ostream& out,std::uint64_t v,int bytes=4) {
    if(bytes==4 && v>UINT32_MAX) throw std::runtime_error("section too large");
    for(int i=0;i<bytes;++i) {out.put(static_cast<char>(v&255));v>>=8;}
    if(!out) throw std::runtime_error("bytecode write failed");
}
std::uint64_t number(std::istream& in,int bytes=4) {
    std::uint64_t v=0;
    for(int i=0;i<bytes;++i) {
        int ch=in.get();if(ch<0) throw std::runtime_error("truncated image");
        v|=static_cast<std::uint64_t>(ch)<<(8*i);
    }
    return v;
}
void blob(std::ostream& out,std::string_view s) {
    write_number(out,s.size());out.write(s.data(),static_cast<std::streamsize>(s.size()));
}
std::string blob(std::istream& in) {
    auto n=number(in);std::string s;
    for(std::size_t i=0;i<n;++i) {
        int ch=in.get();if(ch<0) throw std::runtime_error("truncated image");s.push_back(static_cast<char>(ch));
    }
    return s;
}
void validate(const Chunk& c,std::size_t size) {
    if(c.locals>65536 || c.constants.size()>65536 || c.names.size()>65536)
        throw std::runtime_error("invalid table size");
    std::set<std::string> names(c.names.begin(),c.names.end());
    if(names.size()!=c.names.size()) throw std::runtime_error("duplicate name in table");
    for(auto [pc,span]:c.spans) {
        (void)pc;
        if(span.begin>span.end || span.end>size) throw std::runtime_error("invalid source span");
    }
    if(auto check=verify_types(c);check.error) throw std::runtime_error(check.error->message);
}
}
static void encode(std::ostream& out,const Source& source,const Chunk& c) {
    validate(c,source.text().size());out.write("CVMC",4);write_number(out,1,2);
    blob(out,source.text());write_number(out,c.locals);write_number(out,c.constants.size());
    for(auto v:c.constants) {
        write_number(out,v.index(),1);
        if(auto i=std::get_if<std::int64_t>(&v)) write_number(out,std::bit_cast<std::uint64_t>(*i),8);
        else write_number(out,std::get<bool>(v),1);
    }
    write_number(out,c.names.size());for(auto& name:c.names) blob(out,name);
    write_number(out,c.code.size());
    for(auto b:c.code) write_number(out,b,1);
    write_number(out,c.spans.size());
    for(auto [pc,span]:c.spans) {write_number(out,pc);write_number(out,span.begin);write_number(out,span.end);}
}
static Image decode_image(std::istream& in) {
    if(number(in)!=0x434d5643 || number(in,2)!=1) throw std::runtime_error("incompatible bytecode image");
    Image image{Source(blob(in)),{}};auto& c=image.chunk;
    c.locals=number(in);
    auto count=number(in);if(count>65536) throw std::runtime_error("invalid constant count");
    for(std::size_t i=0;i<count;++i) {
        auto tag=number(in,1);
        if(tag==0) c.constants.emplace_back(std::bit_cast<std::int64_t>(number(in,8)));
        else if(tag==1) {
            auto b=number(in,1);if(b>1) throw std::runtime_error("invalid Boolean");c.constants.emplace_back(b!=0);
        } else throw std::runtime_error("invalid constant tag");
    }
    count=number(in);if(count>65536) throw std::runtime_error("invalid name count");
    for(std::size_t i=0;i<count;++i) c.names.push_back(blob(in));
    auto bytes=blob(in);c.code.assign(bytes.begin(),bytes.end());count=number(in);
    if(count>bytes.size()) throw std::runtime_error("invalid source map size");
    for(std::size_t i=0;i<count;++i) {
        auto pc=number(in);SourceSpan span{static_cast<std::size_t>(number(in)),static_cast<std::size_t>(number(in))};
        if(!c.spans.emplace(pc,span).second) throw std::runtime_error("duplicate source map entry");
    }
    if(in.peek()!=std::char_traits<char>::eof()) throw std::runtime_error("trailing image data");
    validate(c,image.source.text().size());return image;
}
namespace {
std::uint32_t checksum(std::string_view bytes) {
    std::uint32_t h=2166136261u;for(unsigned char b:bytes) {h^=b;h*=16777619u;}return h;
}
}
void serialize(std::ostream& out,const Source& source,const Chunk& c) {
    std::ostringstream body(std::ios::binary);encode(body,source,c);auto bytes=body.str();
    if(bytes.size()>64*1024*1024) throw std::runtime_error("image too large");
    out.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));write_number(out,checksum(bytes));
}
Image deserialize(std::istream& in) {
    std::string bytes;
    char buffer[8192];
    while(in.read(buffer,sizeof buffer) || in.gcount()>0) {
        bytes.append(buffer,static_cast<std::size_t>(in.gcount()));
        if(bytes.size()>64*1024*1024+4) throw std::runtime_error("image too large");
    }
    if(in.bad() || bytes.size()<10) throw std::runtime_error("truncated image");
    if(bytes.compare(0,4,"CVMC")!=0 || bytes[4]!=1 || bytes[5]!=0)
        throw std::runtime_error("incompatible bytecode image");
    auto end=bytes.size()-4;std::uint32_t stored=0;
    for(unsigned i=0;i<4;++i) stored|=std::uint32_t(static_cast<unsigned char>(bytes[end+i]))<<(8*i);
    bytes.resize(end);
    if(checksum(bytes)!=stored) throw std::runtime_error("image checksum mismatch");
    std::istringstream body(bytes,std::ios::binary);return decode_image(body);
}
}
