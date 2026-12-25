#ifndef RANGES_V3_RANGE_OPERATIONS_HPP
#define RANGES_V3_RANGE_OPERATIONS_HPP

#include <stdexcept>

#include <range/v3/range_fwd.hpp>

#include <range/v3/iterator/operations.hpp>
#include <range/v3/range/access.hpp>
#include <range/v3/range/concepts.hpp>
#include <range/v3/range/traits.hpp>
#include <range/v3/utility/static_const.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    struct at_fn
    {
        template(typename Rng)(
            requires random_access_range<Rng> AND sized_range<Rng> AND
                borrowed_range<Rng>)
        constexpr range_reference_t<Rng>
        operator()(Rng && rng, range_difference_t<Rng> n) const
        {
            check_throw(rng, n);
            return ranges::begin(rng)[n];
        }

    private:
        template<typename Rng>
        static constexpr void check_throw(Rng && rng, range_difference_t<Rng> n)
        {
            (n < 0 || n >= ranges::distance(rng)) ? throw std::out_of_range("ranges::at")
                                                  : void(0);
        }
    };

    RANGES_INLINE_VARIABLE(at_fn, at)

    struct index_fn
    {
        template(typename Rng, typename Int)(
            requires random_access_range<Rng> AND integral<Int> AND borrowed_range<Rng>)
        constexpr range_reference_t<Rng> operator()(Rng && rng, Int n) const
        {
            using D = range_difference_t<Rng>;
            RANGES_EXPECT(0 <= static_cast<D>(n));
            RANGES_EXPECT(!(bool)sized_range<Rng> ||
                          static_cast<D>(n) < ranges::distance(rng));
            return ranges::begin(rng)[static_cast<D>(n)];
        }
    };

    RANGES_INLINE_VARIABLE(index_fn, index)

    struct back_fn
    {
        template(typename Rng)(
            requires common_range<Rng> AND bidirectional_range<Rng> AND
                borrowed_range<Rng>)
        constexpr range_reference_t<Rng> operator()(Rng && rng) const
        {
            return *prev(end(rng));
        }
    };

    RANGES_INLINE_VARIABLE(back_fn, back)

    struct front_fn
    {
        template(typename Rng)(
            requires forward_range<Rng> AND borrowed_range<Rng>)
        constexpr range_reference_t<Rng> operator()(Rng && rng) const
        {
            return *begin(rng);
        }
    };

    RANGES_INLINE_VARIABLE(front_fn, front)
}

#include <range/v3/detail/epilogue.hpp>

#endif
