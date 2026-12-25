#ifndef RANGES_V3_ACTION_TRANSFORM_HPP
#define RANGES_V3_ACTION_TRANSFORM_HPP

#include <range/v3/range_fwd.hpp>

#include <range/v3/action/action.hpp>
#include <range/v3/algorithm/transform.hpp>
#include <range/v3/functional/bind_back.hpp>
#include <range/v3/functional/identity.hpp>
#include <range/v3/iterator/concepts.hpp>
#include <range/v3/iterator/traits.hpp>
#include <range/v3/utility/static_const.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    namespace actions
    {
        struct transform_fn
        {
            template(typename F, typename P = identity)(
                requires (!range<F>))
            constexpr auto operator()(F fun, P proj = P{}) const
            {
                return make_action_closure(
                    bind_back(transform_fn{}, std::move(fun), std::move(proj)));
            }

            template(typename Rng, typename F, typename P = identity)(
                requires input_range<Rng> AND copy_constructible<F> AND
                    indirectly_writable<
                        iterator_t<Rng>,
                        indirect_result_t<F &, projected<iterator_t<Rng>, P>>>)
            Rng operator()(Rng && rng, F fun, P proj = P{}) const
            {
                ranges::transform(rng, begin(rng), std::move(fun), std::move(proj));
                return static_cast<Rng &&>(rng);
            }
        };

        RANGES_INLINE_VARIABLE(transform_fn, transform)
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
