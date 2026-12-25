#ifndef RANGES_V3_RANGE_DANGLING_HPP
#define RANGES_V3_RANGE_DANGLING_HPP

#include <utility>

#include <concepts/concepts.hpp>

#include <range/v3/range_fwd.hpp>

#include <range/v3/range/access.hpp>
#include <range/v3/range/concepts.hpp>
#include <range/v3/utility/static_const.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    struct dangling
    {
        dangling() = default;
        template(typename T)(
            requires not_same_as_<T, dangling>)
        constexpr dangling(T &&)
        {}
    };

    namespace detail
    {
        template(class R, class U)(
            requires range<R>)
            using maybe_dangling_ =
                meta::conditional_t<detail::_borrowed_range<R>, U, dangling>;
    }

    template<typename Rng>
    using borrowed_iterator_t = detail::maybe_dangling_<Rng, iterator_t<Rng>>;

    template<typename Rng>
    using safe_iterator_t RANGES_DEPRECATED(
        "Please use ranges::borrowed_iterator_t instead.") = borrowed_iterator_t<Rng>;

    struct _sanitize_fn
    {
        template<typename T>
        constexpr T && operator()(T && t) const noexcept
        {
            return static_cast<T &&>(t);
        }
    };

    using sanitize_fn RANGES_DEPRECATED(
        "The sanitize function is unneeded and deprecated.") = _sanitize_fn;

    namespace
    {
        RANGES_DEPRECATED("The sanitize function is unneeded and deprecated.")
        constexpr auto & sanitize = static_const<_sanitize_fn>::value;
    }

    namespace cpp20
    {
        using ranges::dangling;
        using ranges::borrowed_iterator_t;

        template<typename Rng>
        using safe_iterator_t RANGES_DEPRECATED(
            "Please use ranges::borrowed_iterator_t instead.") = borrowed_iterator_t<Rng>;
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
