#ifndef RANGES_V3_ACTION_JOIN_HPP
#define RANGES_V3_ACTION_JOIN_HPP

#include <vector>

#include <meta/meta.hpp>

#include <range/v3/range_fwd.hpp>

#include <range/v3/action/action.hpp>
#include <range/v3/action/concepts.hpp>
#include <range/v3/action/push_back.hpp>
#include <range/v3/iterator/concepts.hpp>
#include <range/v3/iterator/traits.hpp>
#include <range/v3/utility/static_const.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    namespace actions
    {
        template<typename Rng>
        using join_action_value_t_ =
            meta::if_c<(bool)ranges::container<range_value_t<Rng>>,
                       range_value_t<Rng>,
                       std::vector<range_value_t<range_value_t<Rng>>>>;

        struct join_fn
        {
            template(typename Rng)(
                requires input_range<Rng> AND input_range<range_value_t<Rng>> AND
                    semiregular<join_action_value_t_<Rng>>)
            join_action_value_t_<Rng> operator()(Rng && rng) const
            {
                join_action_value_t_<Rng> ret;
                auto last = ranges::end(rng);
                for(auto it = begin(rng); it != last; ++it)
                    push_back(ret, *it);
                return ret;
            }
        };

        RANGES_INLINE_VARIABLE(action_closure<join_fn>, join)
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
