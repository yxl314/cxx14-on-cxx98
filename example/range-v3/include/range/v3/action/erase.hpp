#ifndef RANGES_V3_ACTION_ERASE_HPP
#define RANGES_V3_ACTION_ERASE_HPP

#include <utility>

#include <range/v3/range_fwd.hpp>

#include <range/v3/action/insert.hpp>
#include <range/v3/utility/static_const.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    namespace adl_erase_detail
    {
        template(typename Cont, typename I, typename S)(
            requires lvalue_container_like<Cont> AND forward_iterator<I> AND
                sentinel_for<S, I>)
        auto erase(Cont && cont, I first, S last)
            -> decltype(unwrap_reference(cont).erase(first, last))
        {
            return unwrap_reference(cont).erase(first, last);
        }

        struct erase_fn
        {
            template(typename Rng, typename I, typename S)(
                requires range<Rng> AND forward_iterator<I> AND sentinel_for<S, I>)
            auto operator()(Rng && rng, I first, S last) const
                -> decltype(erase((Rng &&) rng, first, last))
            {
                return erase(static_cast<Rng &&>(rng), first, last);
            }
        };
    }

    RANGES_INLINE_VARIABLE(adl_erase_detail::erase_fn, erase)

    namespace actions
    {
        using ranges::erase;
    }

    template<typename Rng, typename I, typename S>
    CPP_requires(erasable_range_,
        requires(Rng && rng, I first, S last)
        (
            ranges::erase((Rng &&) rng, first, last)
        )
    );
    template<typename Rng, typename I, typename S>
    CPP_concept erasable_range =
        range<Rng> && CPP_requires_ref(ranges::erasable_range_, Rng, I, S);
}

#include <range/v3/detail/epilogue.hpp>

#endif
