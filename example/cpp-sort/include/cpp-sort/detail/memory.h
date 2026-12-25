#ifndef CPPSORT_DETAIL_MEMORY_H_
#define CPPSORT_DETAIL_MEMORY_H_

#include <cstddef>
#include <limits>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>
#include "type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{

    template<typename T>
    auto destroy_at(T* ptr)
        -> void
    {
        static_assert(not cxx14::is_array<T>::value, "destroy_at() does no handle arrays");
        ptr->~T();
    }

    template<typename ForwardIterator>
    auto destroy(ForwardIterator first, ForwardIterator last)
        -> void
    {
        for (; first != last; ++first) {
            detail::destroy_at(cxx14::addressof(*first));
        }
    }

    template<typename ForwardIterator, typename Size>
    auto destroy_n(ForwardIterator first, Size n)
        -> void
    {
        for (; n > 0; --n) {
            detail::destroy_at(cxx14::addressof(*first));
            ++first;
        }
    }

    struct operator_deleter
    {
        operator_deleter() = default;

#ifdef __cpp_sized_deallocation
        std::size_t size = 0;

        constexpr explicit operator_deleter(std::size_t size) noexcept:
            size(size)
        {}

        inline auto operator()(void* pointer) const noexcept
            -> void
        {
            ::operator delete(pointer, size);
        }
#else
        constexpr explicit operator_deleter(std::size_t) noexcept {}

        inline auto operator()(void* pointer) const noexcept
            -> void
        {
            ::operator delete(pointer);
        }
#endif
    };

    struct destruct_n_trivial
    {
        explicit constexpr destruct_n_trivial(std::size_t) noexcept {}

        constexpr auto operator++() noexcept
            -> void
        {}

        constexpr auto operator()(void*) noexcept
            -> void
        {}
    };

    template<typename T>
    struct destruct_n_impl
    {
        explicit constexpr destruct_n_impl(std::size_t s) noexcept:
            size(s)
        {}

        constexpr auto operator++() noexcept
            -> void
        {
            ++size;
        }

        constexpr auto operator()(T* pointer) noexcept
            -> void
        {
            detail::destroy_n(pointer, size);
        }

        std::size_t size;
    };

    template<typename T>
    using destruct_n = conditional_t<
        cxx14::is_trivially_destructible<T>::value,
        destruct_n_trivial,
        destruct_n_impl<T>
    >;

    template<typename T>
    auto get_temporary_buffer(std::ptrdiff_t count, std::ptrdiff_t min_count) noexcept
        -> cxx14::pair<T*, std::ptrdiff_t>
    {
        cxx14::pair<T*, std::ptrdiff_t> res(nullptr, 0);

        constexpr ptrdiff_t max = std::numeric_limits<std::ptrdiff_t>::max() / sizeof(T);
        if (count > max) {
            count = max;
        }

        while (count > min_count) {
            res.first = static_cast<T*>(::operator new(count * sizeof(T), std::nothrow));
            if (res.first) {
                res.second = count;
                break;
            }
            count /= 2;
        }
        return res;
    }

    template<typename T>
    auto return_temporary_buffer(T* ptr, std::size_t count) noexcept
        -> void
    {
#ifdef __cpp_sized_deallocation
        ::operator delete(ptr, count * sizeof(T));
#else
        (void)count;
        ::operator delete(ptr);
#endif
    }

    template<typename T>
    class temporary_buffer
    {
        public:

            using pointer = T*;
            using element_type = T;

            temporary_buffer() = default;
            temporary_buffer(const temporary_buffer&) = delete;

            temporary_buffer(temporary_buffer&& other) noexcept:
                buffer(other.buffer),
                buffer_size(other.buffer_size)
            {
                other.buffer = nullptr;
                other.buffer_size = 0;
            }

            constexpr temporary_buffer(std::nullptr_t) noexcept {}

            explicit temporary_buffer(std::ptrdiff_t count) noexcept
            {
                auto tmp = get_temporary_buffer<T>(count, 0);
                buffer = tmp.first;
                buffer_size = tmp.second;
            }

            ~temporary_buffer() noexcept
            {
                return_temporary_buffer<T>(buffer, buffer_size);
            }

            temporary_buffer& operator=(const temporary_buffer&) = delete;

            auto operator=(temporary_buffer&& other) noexcept
                -> temporary_buffer&
            {
                using std::swap;
                swap(buffer, other.buffer);
                swap(buffer_size, other.buffer_size);
                return *this;
            }

            auto data() const noexcept
                -> pointer
            {
                return buffer;
            }

            auto size() const noexcept
                -> std::ptrdiff_t
            {
                return buffer_size;
            }

            auto try_grow(std::ptrdiff_t count) noexcept
                -> bool
            {
                auto tmp = get_temporary_buffer<T>(count, buffer_size);
                if (not tmp.first) {
                    return false;
                }
                return_temporary_buffer(buffer, buffer_size);
                buffer = tmp.first;
                buffer_size = tmp.second;
                return true;
            }

        private:

            T* buffer = nullptr;
            std::ptrdiff_t buffer_size = 0;
    };
}}

#endif
