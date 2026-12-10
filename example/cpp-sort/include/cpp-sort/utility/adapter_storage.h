/*
 * Copyright (c) 2018-2024 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_UTILITY_ADAPTER_STORAGE_H_
#define CPPSORT_UTILITY_ADAPTER_STORAGE_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <type_traits>
#include <utility>
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace utility
{
    //
    // Storage for adapters that adapt only one sorter at a
    // time: it will contain nothing if the sorter is empty
    // and default-constructible, and a copy of the sorter
    // passed at construction time otherwise
    //
    // It can be called like the sorter it wraps with operator(),
    // which should be hidden by the adapter's own operator()
    // despite inheritance
    //

    template<
        typename Sorter,
        bool = cxx14::is_empty<Sorter>::value && cxx14::is_default_constructible<Sorter>::value
    >
    struct adapter_storage;

    template<typename Sorter>
    struct adapter_storage<Sorter, true>
    {
        adapter_storage() = default;
        explicit constexpr adapter_storage(const Sorter&) noexcept {}

        template<typename... Args>
        constexpr auto operator()(Args&&... args) const
#ifdef __cpp_lib_is_invocable
            noexcept(cxx14::is_nothrow_default_constructible<Sorter>::value &&
                     std::is_nothrow_invocable_v<Sorter, Args...>)
#else
            noexcept(noexcept(Sorter{}(static_cast<Args&&>(args)...)))
#endif
            -> decltype(Sorter{}(static_cast<Args&&>(args)...))
        {
            return Sorter{}(static_cast<Args&&>(args)...);
        }

        static constexpr auto get()
            noexcept(cxx14::is_nothrow_default_constructible<Sorter>::value)
            -> Sorter
        {
            return Sorter{};
        }
    };

    template<typename Sorter>
    struct adapter_storage<Sorter, false>
    {
        Sorter sorter;

        adapter_storage() = default;

        explicit constexpr adapter_storage(const Sorter& sorter)
            noexcept(cxx14::is_nothrow_copy_constructible<Sorter>::value):
            sorter(sorter)
        {}

        explicit constexpr adapter_storage(Sorter&& sorter)
            noexcept(cxx14::is_nothrow_move_constructible<Sorter>::value):
            sorter(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter))
        {}

        template<typename... Args>
        constexpr auto operator()(Args&&... args) const
#ifdef __cpp_lib_is_invocable
            noexcept(std::is_nothrow_invocable_v<Sorter, Args...>)
#else
            noexcept(noexcept(sorter(static_cast<Args&&>(args)...)))
#endif
            -> decltype(sorter(static_cast<Args&&>(args)...))
        {
            return sorter(static_cast<Args&&>(args)...);
        }

        template<typename... Args>
        constexpr auto operator()(Args&&... args)
#ifdef __cpp_lib_is_invocable
            noexcept(std::is_nothrow_invocable_v<Sorter, Args...>)
#else
            noexcept(noexcept(sorter(static_cast<Args&&>(args)...)))
#endif
            -> decltype(sorter(static_cast<Args&&>(args)...))
        {
            return sorter(static_cast<Args&&>(args)...);
        }

        constexpr auto get() & noexcept
            -> Sorter&
        {
            return static_cast<Sorter&>(sorter);
        }

        constexpr auto get() const& noexcept
            -> const Sorter&
        {
            return static_cast<const Sorter&>(sorter);
        }

        constexpr auto get() && noexcept
            -> Sorter&&
        {
            return static_cast<Sorter&&>(sorter);
        }

        constexpr auto get() const&& noexcept
            -> const Sorter&&
        {
            return static_cast<const Sorter&&>(sorter);
        }
    };
}}

#endif // CPPSORT_UTILITY_ADAPTER_STORAGE_H_
