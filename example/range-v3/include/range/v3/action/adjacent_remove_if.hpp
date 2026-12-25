#ifndef RANGES_V3_ACTION_ADJACENT_REMOVE_IF_HPP
#define RANGES_V3_ACTION_ADJACENT_REMOVE_IF_HPP

#include <utility>

#include <range/v3/range_fwd.hpp>

#include <range/v3/action/action.hpp>
#include <range/v3/action/erase.hpp>
#include <range/v3/algorithm/adjacent_remove_if.hpp>
#include <range/v3/functional/bind_back.hpp>
#include <range/v3/functional/identity.hpp>
#include <range/v3/range/traits.hpp>
#include <range/v3/utility/static_const.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    namespace actions
    {
        struct adjacent_remove_if_fn
        {
            template(typename Pred, typename Proj = identity)(
                requires (!range<Pred>))
            constexpr auto operator()(Pred pred, Proj proj = {}) const
            {
                return make_action_closure(
                    bind_back(adjacent_remove_if_fn{}, std::move(pred), std::move(proj)));
            }

            template(typename Rng, typename Pred, typename Proj = identity)(
                requires forward_range<Rng> AND
                    erasable_range<Rng, iterator_t<Rng>, sentinel_t<Rng>> AND
                    indirect_relation<Pred, projected<iterator_t<Rng>, Proj>> AND
                    permutable<iterator_t<Rng>>)
            Rng operator()(Rng && rng, Pred pred, Proj proj = {}) const
            {
                auto i = adjacent_remove_if(rng, std::move(pred), std::move(proj));
                erase(rng, std::move(i), end(rng));
                return static_cast<Rng &&>(rng);
            }
        };

        RANGES_INLINE_VARIABLE(adjacent_remove_if_fn, adjacent_remove_if)
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
