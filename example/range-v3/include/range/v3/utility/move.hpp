#ifndef RANGES_V3_UTILITY_MOVE_HPP
#define RANGES_V3_UTILITY_MOVE_HPP

#include <range/v3/detail/cxx14_compat.hpp>

#include <type_traits>

#include <meta/meta.hpp>

#include <range/v3/range_fwd.hpp>

#include <range/v3/utility/static_const.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    namespace aux
    {
        struct move_fn : move_tag
        {
            template<typename T>
            constexpr meta::_t<ranges::cxx14_port::remove_reference<T>> && operator()(T && t) const
                noexcept
            {
                return static_cast<meta::_t<ranges::cxx14_port::remove_reference<T>> &&>(t);
            }

            template<typename T>
            friend constexpr decltype(auto) operator|(T && t, move_fn move) noexcept
            {
                return move(t);
            }
        };

        RANGES_INLINE_VARIABLE(move_fn, move)

        template<typename R>
        using move_t =
            meta::if_c<ranges::cxx14_port::is_reference<R>::value, meta::_t<ranges::cxx14_port::remove_reference<R>> &&,
                       detail::decay_t<R>>;
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
