#ifndef RANGES_V3_ALGORITHM_SEARCH_N_HPP
#define RANGES_V3_ALGORITHM_SEARCH_N_HPP

#include <meta/meta.hpp>

#include <range/v3/range_fwd.hpp>

#include <range/v3/functional/comparisons.hpp>
#include <range/v3/functional/identity.hpp>
#include <range/v3/functional/invoke.hpp>
#include <range/v3/iterator/concepts.hpp>
#include <range/v3/iterator/operations.hpp>
#include <range/v3/iterator/traits.hpp>
#include <range/v3/range/access.hpp>
#include <range/v3/range/concepts.hpp>
#include <range/v3/range/primitives.hpp>
#include <range/v3/range/traits.hpp>
#include <range/v3/utility/static_const.hpp>
#include <range/v3/view/subrange.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{

    namespace detail
    {
        template<typename I, typename S, typename D, typename V, typename C, typename P>
        constexpr subrange<I> search_n_sized_impl(I const begin_, 
                                                  S last, 
                                                  D const d_, 
                                                  D cnt,
                                                  V const & val, 
                                                  C & pred, 
                                                  P & proj)
        {
            D d = d_;
            auto first = uncounted(begin_);
            while(true)
            {
                while(true)
                {
                    if(d < cnt)
                    {
                        auto e = ranges::next(recounted(begin_, std::move(first), d_ - d),
                                              std::move(last));
                        return {e, e};
                    }
                    if(invoke(pred, invoke(proj, *first), val))
                        break;
                    ++first;
                    --d;
                }
                auto m = first;
                D c = 0;
                while(true)
                {
                    if(++c == cnt)
                        return {recounted(begin_, std::move(first), d_ - d),
                                recounted(begin_, std::move(++m), d_ - d)};
                    ++m;
                    if(!invoke(pred,
                               invoke(proj, *m),
                               val))
                    {
                        first = next(std::move(m));
                        d -= (c + 1);
                        break;
                    }
                }
            }
        }

        template<typename I, typename S, typename D, typename V, typename C, typename P>
        constexpr subrange<I> search_n_impl(I first, 
                                            S last, 
                                            D cnt, 
                                            V const & val, 
                                            C & pred,
                                            P & proj)
        {
            while(true)
            {
                while(true)
                {
                    if(first == last)
                        return {first, first};
                    if(invoke(pred, invoke(proj, *first), val))
                        break;
                    ++first;
                }
                I m = first;
                D c = 0;
                while(true)
                {
                    if(++c == cnt)
                        return {first, ++m};
                    if(++m == last)
                        return {m, m};
                    if(!invoke(pred,
                               invoke(proj, *m),
                               val))
                    {
                        first = next(std::move(m));
                        break;
                    }
                }
            }
        }
    }

    RANGES_FUNC_BEGIN(search_n)

        template(typename I,
                 typename S,
                 typename V,
                 typename C = equal_to,
                 typename P = identity)(
            requires forward_iterator<I> AND sentinel_for<S, I> AND
                indirectly_comparable<I, V const *, C, P>)
        constexpr subrange<I> RANGES_FUNC(search_n)(I first,
                                                    S last,
                                                    iter_difference_t<I> cnt,
                                                    V const & val,
                                                    C pred = C{},
                                                    P proj = P{})
        {
            if(cnt <= 0)
                return {first, first};
            if(RANGES_CONSTEXPR_IF(sized_sentinel_for<S, I>))
                return detail::search_n_sized_impl(std::move(first),
                                                   std::move(last),
                                                   distance(first, last),
                                                   cnt,
                                                   val,
                                                   pred,
                                                   proj);
            else
                return detail::search_n_impl(
                    std::move(first), std::move(last), cnt, val, pred, proj);
        }

        template(typename Rng, typename V, typename C = equal_to, typename P = identity)(
            requires forward_range<Rng> AND
                indirectly_comparable<iterator_t<Rng>, V const *, C, P>)
        constexpr borrowed_subrange_t<Rng> RANGES_FUNC(search_n)(Rng && rng,
                                                                 iter_difference_t<iterator_t<Rng>> cnt,
                                                                 V const & val,
                                                                 C pred = C{},
                                                                 P proj = P{})
        {
            if(cnt <= 0)
                return subrange<iterator_t<Rng>>{begin(rng), begin(rng)};
            if(RANGES_CONSTEXPR_IF(sized_range<Rng>))
                return detail::search_n_sized_impl(
                    begin(rng), end(rng), distance(rng), cnt, val, pred, proj);
            else
                return detail::search_n_impl(begin(rng), end(rng), cnt, val, pred, proj);
        }

    RANGES_FUNC_END(search_n)

    namespace cpp20
    {
        using ranges::search_n;
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
