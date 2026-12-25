#ifndef RANGES_V3_ACTION_REVERSE_HPP
#define RANGES_V3_ACTION_REVERSE_HPP

#include <range/v3/range_fwd.hpp>

#include <range/v3/action/action.hpp>
#include <range/v3/algorithm/reverse.hpp>
#include <range/v3/iterator/concepts.hpp>
#include <range/v3/range/traits.hpp>
#include <range/v3/utility/static_const.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    namespace actions
    {
        struct reverse_fn
        {
            template(typename Rng)(
                requires bidirectional_range<Rng> AND permutable<iterator_t<Rng>>)
            Rng operator()(Rng && rng) const
            {
                ranges::reverse(rng);
                return static_cast<Rng &&>(rng);
            }
        };

        RANGES_INLINE_VARIABLE(action_closure<reverse_fn>, reverse)
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
