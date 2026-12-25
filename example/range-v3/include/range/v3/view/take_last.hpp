#ifndef RANGES_V3_VIEW_TAKE_LAST_HPP
#define RANGES_V3_VIEW_TAKE_LAST_HPP

#include <concepts/concepts.hpp>

#include <range/v3/range_fwd.hpp>

#include <range/v3/functional/bind_back.hpp>
#include <range/v3/range/concepts.hpp>
#include <range/v3/range/operations.hpp>
#include <range/v3/view/drop_exactly.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{

    namespace views
    {
        struct take_last_base_fn
        {
            template(typename Rng)(
                requires viewable_range<Rng> AND sized_range<Rng>)
            auto operator()(Rng && rng, range_difference_t<Rng> n) const
            {
                auto sz = ranges::distance(rng);
                return drop_exactly(static_cast<Rng &&>(rng), sz > n ? sz - n : 0);
            }
        };

        struct take_last_fn : take_last_base_fn
        {
            using take_last_base_fn::operator();

            template(typename Int)(
                requires detail::integer_like_<Int>)
            constexpr auto operator()(Int n) const
            {
                return make_view_closure(bind_back(take_last_base_fn{}, n));
            }
        };

        RANGES_INLINE_VARIABLE(take_last_fn, take_last)
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
