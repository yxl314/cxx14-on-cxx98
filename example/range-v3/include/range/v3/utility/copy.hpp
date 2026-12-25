#ifndef RANGES_V3_UTILITY_COPY_HPP
#define RANGES_V3_UTILITY_COPY_HPP

#include <concepts/concepts.hpp>

#include <range/v3/range_fwd.hpp>

#include <range/v3/utility/static_const.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    namespace aux
    {
        struct copy_fn : copy_tag
        {
            template(typename T)(
                requires constructible_from<detail::decay_t<T>, T>)
            constexpr auto operator()(T && t) const -> detail::decay_t<T>
            {
                return static_cast<T &&>(t);
            }

            template<typename T>
            friend constexpr auto operator|(T && t, copy_fn)
                -> CPP_broken_friend_ret(detail::decay_t<T>)(
                    requires constructible_from<detail::decay_t<T>, T>)
            {
                return static_cast<T &&>(t);
            }
        };

        RANGES_INLINE_VARIABLE(copy_fn, copy)
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
