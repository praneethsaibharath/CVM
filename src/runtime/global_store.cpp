#include "runtime/global_store.hpp"
#include <stdexcept>
namespace cvm {
IndexedGlobals::IndexedGlobals(const Chunk& c,const Globals& globals):names_(c.names),slots_(names_.size()) {
    for(std::size_t i=0;i<names_.size();++i) {
        auto found=globals.find(names_[i]);
        if(found!=globals.end()) slots_[i]=found->second;
    }
}
Value IndexedGlobals::load(std::size_t i) const { return slots_.at(i).value(); }
void IndexedGlobals::store(std::size_t i,Value value,bool define) {
    auto& slot=slots_.at(i);
    if(slot.has_value()==define) throw std::runtime_error(define?"duplicate global":"undefined global");
    slot=value;
}
void IndexedGlobals::commit(Globals& globals) const {
    for(std::size_t i=0;i<slots_.size();++i) if(slots_[i]) globals[names_[i]]=*slots_[i];
}
}
