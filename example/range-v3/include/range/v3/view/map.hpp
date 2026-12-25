#ifndef RANGES_V3_VIEW_MAP_HPP
#define RANGES_V3_VIEW_MAP_HPP

#include <range/v3/detail/cxx14_compat.hpp>

#include <utility>

#include <meta/meta.hpp>

#include <concepts/concepts.hpp>

#include <range/v3/range_fwd.hpp>

#include <range/v3/utility/static_const.hpp>
#include <range/v3/view/transform.hpp>
#include <range/v3/view/view.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    namespace detail
    {
        template<typename T>
        constexpr T & get_first_second_helper(T & t, ranges::cxx14_port::true_type) noexcept
        {
            return t;
        }

        template(typename T)(
            requires move_constructible<T>)
        constexpr T get_first_second_helper(T & t, ranges::cxx14_port::false_type)
            noexcept(ranges::cxx14_port::is_nothrow_move_constructible<T>::value)
        {
            return std::move(t);
        }

        template<typename P, typename E>
        using get_first_second_tag = meta::bool_<ranges::cxx14_port::is_lvalue_reference<P>::value ||
                                                 ranges::cxx14_port::is_lvalue_reference<E>::value>;

        struct get_first
        {
            template<typename Pair>
            constexpr auto CPP_auto_fun(operator())(Pair &&p)(const)
            (
                return get_first_second_helper(
                    p.first,
                    get_first_second_tag<Pair, decltype(p.first)>{})
            )
        };

        struct get_second
        {
            template<typename Pair>
            constexpr auto CPP_auto_fun(operator())(Pair &&p)(const)
            (
                return get_first_second_helper(
                    p.second,
                    get_first_second_tag<Pair, decltype(p.second)>{})
            )
        };

        template<typename T>
        CPP_concept kv_pair_like_ =
            invocable<get_first const &, T> &&
            invocable<get_second const &, T>;
    }

    namespace views
    {
        struct keys_fn
        {
            template(typename Rng)(
                requires viewable_range<Rng> AND input_range<Rng> AND
                    detail::kv_pair_like_<range_reference_t<Rng>>)
            keys_range_view<all_t<Rng>> operator()(Rng && rng) const
            {
                return {all(static_cast<Rng &&>(rng)), detail::get_first{}};
            }
        };

        struct values_fn
        {
            template(typename Rng)(
                requires viewable_range<Rng> AND input_range<Rng> AND
                    detail::kv_pair_like_<range_reference_t<Rng>>)
            values_view<all_t<Rng>> operator()(Rng && rng) const
            {
                return {all(static_cast<Rng &&>(rng)), detail::get_second{}};
            }
        };

        RANGES_INLINE_VARIABLE(view_closure<keys_fn>, keys)

        RANGES_INLINE_VARIABLE(view_closure<values_fn>, values)
    }

    template<typename Rng>
    RANGES_INLINE_VAR constexpr bool enable_borrowed_range<keys_range_view<Rng>> =
        enable_borrowed_range<Rng>;
    template<typename Rng>
    RANGES_INLINE_VAR constexpr bool enable_borrowed_range<values_view<Rng>> =
        enable_borrowed_range<Rng>;

    namespace cpp20
    {
        namespace views
        {
            using ranges::views::keys;
            using ranges::views::values;
        }
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
