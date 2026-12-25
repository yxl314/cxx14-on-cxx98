#ifndef RANGES_V3_ALGORITHM_AUX_LOWER_BOUND_N_HPP
#define RANGES_V3_ALGORITHM_AUX_LOWER_BOUND_N_HPP

#include <range/v3/range_fwd.hpp>

#include <range/v3/algorithm/aux_/partition_point_n.hpp>
#include <range/v3/functional/comparisons.hpp>
#include <range/v3/functional/identity.hpp>
#include <range/v3/functional/invoke.hpp>
#include <range/v3/iterator/traits.hpp>
#include <range/v3/utility/static_const.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    namespace detail
    {
        template<typename Pred, typename Val>
        struct lower_bound_predicate
        {
            Pred & pred_;
            Val & val_;

            template<typename T>
            constexpr bool operator()(T && t) const
            {
                return invoke(pred_, static_cast<T &&>(t), val_);
            }
        };

        template<typename Pred, typename Val>
        constexpr lower_bound_predicate<Pred, Val> make_lower_bound_predicate(Pred & pred,
                                                                              Val & val)
        {
            return {pred, val};
        }
    }

    namespace aux
    {
        struct lower_bound_n_fn
        {
            template(typename I, typename V, typename C = less, typename P = identity)(
                requires forward_iterator<I> AND
                    indirect_strict_weak_order<C, V const *, projected<I, P>>)
            constexpr I operator()(I first,
                                   iter_difference_t<I> d,
                                   V const & val,
                                   C pred = C{},
                                   P proj = P{}) const
            {
                return partition_point_n(std::move(first),
                                         d,
                                         detail::make_lower_bound_predicate(pred, val),
                                         std::move(proj));
            }
        };

        RANGES_INLINE_VARIABLE(lower_bound_n_fn, lower_bound_n)
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
