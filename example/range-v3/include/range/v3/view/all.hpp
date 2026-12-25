#ifndef RANGES_V3_VIEW_ALL_HPP
#define RANGES_V3_VIEW_ALL_HPP

#include <range/v3/detail/cxx14_compat.hpp>

#include <type_traits>

#include <meta/meta.hpp>

#include <range/v3/range_fwd.hpp>

#include <range/v3/range/access.hpp>
#include <range/v3/range/concepts.hpp>
#include <range/v3/range/primitives.hpp>
#include <range/v3/utility/static_const.hpp>
#include <range/v3/view/ref.hpp>
#include <range/v3/view/subrange.hpp>
#include <range/v3/view/view.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    namespace views
    {
        struct all_fn
        {
        private:
            template<typename T>
            static constexpr auto from_range_(T && t, ranges::cxx14_port::true_type, detail::ignore_t,
                                              detail::ignore_t)
            {
                return static_cast<T &&>(t);
            }

            template<typename T>
            static constexpr auto from_range_(T && t, ranges::cxx14_port::false_type, ranges::cxx14_port::true_type,
                                              detail::ignore_t)
            {
                return ranges::views::ref(t);
            }

            template<typename T>
            static constexpr auto from_range_(T && t, ranges::cxx14_port::false_type, ranges::cxx14_port::false_type,
                                              ranges::cxx14_port::true_type)
            {
                return make_subrange(static_cast<T &&>(t));
            }

        public:
            template(typename T)(
                requires range<T &> AND viewable_range<T>)
            constexpr auto operator()(T && t) const
            {
                return all_fn::from_range_(static_cast<T &&>(t),
                                           meta::bool_<view_<uncvref_t<T>>>{},
                                           ranges::cxx14_port::is_lvalue_reference<T>{},
                                           meta::bool_<borrowed_range<T>>{});
            }

            template<typename T>
            RANGES_DEPRECATED("Passing a reference_wrapper to views::all is deprecated.")
            constexpr ref_view<T> operator()(std::reference_wrapper<T> r) const
            {
                return ranges::views::ref(r.get());
            }
        };

        RANGES_INLINE_VARIABLE(view_closure<all_fn>, all)

        template<typename Rng>
        using all_t = decltype(all(std::declval<Rng>()));
    }

    template<typename Rng>
    struct identity_adaptor : Rng
    {
        CPP_assert(view_<Rng>);

        identity_adaptor() = default;
        constexpr explicit identity_adaptor(Rng const & rng)
          : Rng(rng)
        {}
        constexpr explicit identity_adaptor(Rng && rng)
          : Rng(detail::move(rng))
        {}
    };

    namespace cpp20
    {
        namespace views
        {
            using ranges::views::all;
            using ranges::views::all_t;
        }
        template(typename Rng)(
            requires viewable_range<Rng>)
        using all_view RANGES_DEPRECATED(
            "Please use ranges::cpp20::views::all_t instead.") =
                ranges::views::all_t<Rng>;
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
