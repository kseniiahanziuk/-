#ifndef UNIQUE_PTR_HPP
#define UNIQUE_PTR_HPP

#include <cassert>
#include <concepts>
#include <memory>
#include <type_traits>
#include <utility>

template <typename T>
class UniquePtr
{
    using allocator_type = std::allocator<T>;
    using traits = std::allocator_traits<allocator_type>;

    // True when the argument pack is a single UniquePtr (of any value category)
    // Such calls must go to the copy/move constructors and not to the forwarding one
    template <typename... Args>
    static constexpr bool is_self =
        sizeof...(Args) == 1 && (std::same_as<std::remove_cvref_t<Args>, UniquePtr> && ...);

public:
    // Empty pointer, owns nothing.
    UniquePtr() noexcept = default;

    // Every argument reaches T's constructor with its original value category 
    // (lvalue stays lvalue, rvalue stays rvalue),
    // so T copies what it was given as lvalue and moves what it was given as rvalue
    template <typename... Args>
        requires (sizeof...(Args) > 0) && (!is_self<Args...>) && std::constructible_from<T, Args...>
    explicit UniquePtr(Args&&... args)
    {
        T* raw = traits::allocate(alloc_, 1);
        try {
            traits::construct(alloc_, raw, std::forward<Args>(args)...);
        } catch (...) {
            traits::deallocate(alloc_, raw, 1); // T was never built, only give the memory back
            throw;
        }
        ptr_ = raw;
    }

    ~UniquePtr()
    {
        reset();
    }

    UniquePtr(const UniquePtr&) = delete; // ownership is unique: no copies
    UniquePtr& operator=(const UniquePtr&) = delete;

    UniquePtr(UniquePtr&& other) noexcept
        : ptr_{other.detach()}
    {
    }

    UniquePtr& operator=(UniquePtr&& other) noexcept
    {
        if (this != &other) {
            reset(other.detach());
        }
        return *this;
    }

    T& operator*() const
    {
        assert(ptr_ != nullptr && "dereferencing an empty UniquePtr");
        return *ptr_;
    }

    T* get() const noexcept
    {
        return ptr_;
    }

    // Gives up ownership without destroying anything. The caller becomes responsible
    // for the object; it was made by std::allocator<T>, so it must be freed the same
    // way (destroy + deallocate) or handed back to some UniquePtr<T> via reset().
    [[nodiscard]] T* detach() noexcept
    {
        return std::exchange(ptr_, nullptr);
    }

    // Destroys the currently owned object (if any) and takes ownership of `replacement`.
    // `replacement` must be nullptr or a pointer previously obtained from detach().
    void reset(T* replacement = nullptr) noexcept
    {
        T* old = std::exchange(ptr_, replacement);
        if (old != nullptr && old != replacement) {
            traits::destroy(alloc_, old);
            traits::deallocate(alloc_, old, 1);
        }
    }

private:
    [[no_unique_address]] allocator_type alloc_{};
    T* ptr_{nullptr};
};

#endif
