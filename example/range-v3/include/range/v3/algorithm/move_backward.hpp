#ifndef RANGES_V3_ALGORITHM_MOVE_BACKWARD_HPP
#define RANGES_V3_ALGORITHM_MOVE_BACKWARD_HPP

#include <utility>

#include <range/v3/range_fwd.hpp>

#include <range/v3/algorithm/result_types.hpp>
#include <range/v3/iterator/concepts.hpp>
#include <range/v3/iterator/operations.hpp>
#include <range/v3/iterator/traits.hpp>
#include <range/v3/range/access.hpp>
#include <range/v3/range/concepts.hpp>
#include <range/v3/range/dangling.hpp>
#include <range/v3/range/traits.hpp>
#include <range/v3/utility/static_const.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    template<typename I, typename O>
    using move_backward_result = detail::in_out_result<I, O>;

    RANGES_FUNC_BEGIN(move_backward)

        template(typename I, typename S, typename O)(
            requires bidirectional_iterator<I> AND sentinel_for<S, I> AND
            bidirectional_iterator<O> AND indirectly_movable<I, O>)
        constexpr move_backward_result<I, O> RANGES_FUNC(move_backward)(I first, S end_, O out)
        {
            I i = ranges::next(first, end_), last = i;
            while(first != i)
                *--out = iter_move(--i);
            return {last, out};
        }

        template(typename Rng, typename O)(
            requires bidirectional_range<Rng> AND bidirectional_iterator<O> AND
            indirectly_movable<iterator_t<Rng>, O>)
        constexpr move_backward_result<borrowed_iterator_t<Rng>, O>
        RANGES_FUNC(move_backward)(Rng && rng, O out)
        {
            return (*this)(begin(rng), end(rng), std::move(out));
        }

    RANGES_FUNC_END(move_backward)

    namespace cpp20
    {
        using ranges::move_backward;
        using ranges::move_backward_result;
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
