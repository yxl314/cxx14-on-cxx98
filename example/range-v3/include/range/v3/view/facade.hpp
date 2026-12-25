#ifndef RANGES_V3_VIEW_FACADE_HPP
#define RANGES_V3_VIEW_FACADE_HPP

#include <range/v3/detail/cxx14_compat.hpp>

#include <type_traits>
#include <utility>

#include <meta/meta.hpp>

#include <concepts/concepts.hpp>

#include <range/v3/range_fwd.hpp>

#include <range/v3/iterator/basic_iterator.hpp>
#include <range/v3/iterator/default_sentinel.hpp>
#include <range/v3/iterator/traits.hpp>
#include <range/v3/view/interface.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    namespace detail
    {
        template<typename Derived>
        using begin_cursor_t = detail::decay_t<decltype(
            range_access::begin_cursor(cxx14::declval<Derived &>()))>;

        template<typename Derived>
        using end_cursor_t = detail::decay_t<decltype(
            range_access::end_cursor(cxx14::declval<Derived &>()))>;

        template<typename Derived>
        using facade_iterator_t = basic_iterator<begin_cursor_t<Derived>>;

        template<typename Derived>
        using facade_sentinel_t =
            meta::if_c<same_as<begin_cursor_t<Derived>, end_cursor_t<Derived>>,
                       facade_iterator_t<Derived>, end_cursor_t<Derived>>;
    }

    template<typename Derived, cardinality Cardinality>
    struct view_facade : view_interface<Derived, Cardinality>
    {
    protected:
        friend range_access;
        struct view_as_cursor : Derived
        {
            view_as_cursor() = default;
            explicit view_as_cursor(Derived const * derived)
              : Derived(*derived)
            {}
            explicit operator bool() = delete;
            explicit operator bool() const = delete;
        };
        constexpr view_as_cursor begin_cursor() const
        {
            return view_as_cursor{static_cast<Derived const *>(this)};
        }
        constexpr default_sentinel_t end_cursor() const
        {
            return {};
        }

    public:
        template(typename D = Derived)(
            requires same_as<D, Derived>)
        constexpr auto begin() -> detail::facade_iterator_t<D>
        {
            return detail::facade_iterator_t<D>{
                range_access::begin_cursor(*static_cast<Derived *>(this))};
        }
        template(typename D = Derived)(
            requires same_as<D, Derived>)
        constexpr auto begin() const -> detail::facade_iterator_t<D const>
        {
            return detail::facade_iterator_t<D const>{
                range_access::begin_cursor(*static_cast<Derived const *>(this))};
        }
        template(typename D = Derived)(
            requires same_as<D, Derived>)
        constexpr auto end() -> detail::facade_sentinel_t<D>
        {
            return static_cast<detail::facade_sentinel_t<D>>(
                range_access::end_cursor(*static_cast<Derived *>(this)));
        }
        template(typename D = Derived)(
            requires same_as<D, Derived>)
        constexpr auto end() const -> detail::facade_sentinel_t<D const>
        {
            return static_cast<detail::facade_sentinel_t<D const>>(
                range_access::end_cursor(*static_cast<Derived const *>(this)));
        }
    };

}

#include <range/v3/detail/epilogue.hpp>

#endif
