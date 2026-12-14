#pragma once
#include <memory>
#include <memory_resource>
namespace cvm {
struct AstAllocationStats { std::size_t nodes{},upstream_allocations{},upstream_bytes{}; };
class AstArena {
    class Upstream final : public std::pmr::memory_resource {
        AstAllocationStats* stats_;
        void* do_allocate(std::size_t size,std::size_t alignment) override {
            auto* p=std::pmr::new_delete_resource()->allocate(size,alignment);
            if(stats_) {++stats_->upstream_allocations;stats_->upstream_bytes+=size;}
            return p;
        }
        void do_deallocate(void* p,std::size_t size,std::size_t alignment) override {
            std::pmr::new_delete_resource()->deallocate(p,size,alignment);
        }
        bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {return this==&other;}
    public:
        explicit Upstream(AstAllocationStats* stats):stats_(stats){}
    } upstream_;
    std::pmr::monotonic_buffer_resource memory_{&upstream_};
public:
    explicit AstArena(AstAllocationStats* stats):upstream_(stats){}
    void* allocate(std::size_t n,std::size_t align) {return memory_.allocate(n,align);}
};
template<class T> struct NodeDeleter {
    std::shared_ptr<AstArena> arena;
    void operator()(T* value) const {
        if(arena) std::destroy_at(value);
        else delete value;
    }
};
template<class T> using AstPtr=std::unique_ptr<T,NodeDeleter<T>>;
template<class T> AstPtr<T> make_node(const std::shared_ptr<AstArena>& arena,T value) {
    if(!arena) return AstPtr<T>(new T(std::move(value)));
    auto* storage=static_cast<T*>(arena->allocate(sizeof(T),alignof(T)));
    return AstPtr<T>(std::construct_at(storage,std::move(value)),NodeDeleter<T>{arena});
}
}
