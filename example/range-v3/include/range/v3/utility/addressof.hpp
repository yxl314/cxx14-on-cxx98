#ifndef RANGES_V3_UTILITY_ADDRESSOF_HPP
#define RANGES_V3_UTILITY_ADDRESSOF_HPP

#include <range/v3/detail/cxx14_compat.hpp>

#include <memory>
#include <type_traits>

#include <concepts/concepts.hpp>

#include <range/v3/range_fwd.hpp>

#include <range/v3/detail/config.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    namespace detail
    {
#ifdef __cpp_lib_addressof_constexpr
        using cxx14::addressof;
#else
        namespace check_addressof
        {
            inline ignore_t operator&(ignore_t)
            {
                return {};
            }
            template<typename T>
            auto addressof(T & t)
            {
                return &t;
            }
        }

        template<typename T>
        constexpr bool has_bad_addressof()
        {
            return !cxx14::is_scalar<T>::value &&
                   !RANGES_IS_SAME(decltype(check_addressof::addressof(*(T *)nullptr)),
                                   ignore_t);
        }

        template(typename T)(
            requires(has_bad_addressof<T>()))
        T * addressof(T & arg) noexcept
        {
            return cxx14::addressof(arg);
        }

        template(typename T)(
            requires (!has_bad_addressof<T>()))
        constexpr T * addressof(T & arg) noexcept
        {
            return &arg;
        }

        template<typename T>
        T const * addressof(T const &&) = delete;
#endif
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
