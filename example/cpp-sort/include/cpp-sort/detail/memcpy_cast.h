/*
 * Copyright (c) 2017 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_DETAIL_MEMCPY_CAST_H_
#define CPPSORT_DETAIL_MEMCPY_CAST_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <cstring>
#include <memory>
#include <type_traits>
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<typename To, typename From>
    auto memcpy_cast(const From& value)
        -> To
    {
        static_assert(cxx14::is_trivially_copyable<From>::value, "");
        static_assert(cxx14::is_trivially_copyable<To>::value, "");
        static_assert(sizeof(From) == sizeof(To), "");

        To result;
        std::memcpy(cxx14::addressof(result),
                    cxx14::addressof(value),
                    sizeof(From));
        return result;
    }
}}

#endif // CPPSORT_DETAIL_MEMCPY_CAST_H_
