#ifndef RANGES_V3_ACTION_DROP_WHILE_HPP
#define RANGES_V3_ACTION_DROP_WHILE_HPP

#include <range/v3/range_fwd.hpp>

#include <range/v3/action/action.hpp>
#include <range/v3/action/erase.hpp>
#include <range/v3/algorithm/find_if_not.hpp>
#include <range/v3/functional/bind_back.hpp>
#include <range/v3/iterator/concepts.hpp>
#include <range/v3/iterator/traits.hpp>
#include <range/v3/utility/static_const.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    namespace actions
    {
        struct drop_while_fn
        {
            template(typename Fun)(
                requires (!range<Fun>))
            constexpr auto operator()(Fun fun) const
            {
                return make_action_closure(bind_back(drop_while_fn{}, std::move(fun)));
            }

            template(typename Rng, typename Fun)(
                requires forward_range<Rng> AND
                    indirect_unary_predicate<Fun, iterator_t<Rng>> AND
                        erasable_range<Rng &, iterator_t<Rng>, iterator_t<Rng>>)
            Rng operator()(Rng && rng, Fun fun) const
            {
                ranges::actions::erase(
                    rng, begin(rng), find_if_not(begin(rng), end(rng), std::move(fun)));
                return static_cast<Rng &&>(rng);
            }
        };

        RANGES_INLINE_VARIABLE(drop_while_fn, drop_while)
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
