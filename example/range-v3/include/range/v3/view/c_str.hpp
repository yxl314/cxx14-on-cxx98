#ifndef RANGES_V3_VIEW_C_STR_HPP
#define RANGES_V3_VIEW_C_STR_HPP

#include <range/v3/detail/cxx14_compat.hpp>

#include <type_traits>

#include <range/v3/range_fwd.hpp>

#include <range/v3/iterator/unreachable_sentinel.hpp>
#include <range/v3/utility/static_const.hpp>
#include <range/v3/view/delimit.hpp>
#include <range/v3/view/subrange.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    namespace detail
    {
        template<typename T>
        struct is_char_type_ : ranges::cxx14_port::false_type
        {};

        template<>
        struct is_char_type_<char> : ranges::cxx14_port::true_type
        {};

        template<>
        struct is_char_type_<wchar_t> : ranges::cxx14_port::true_type
        {};

        template<>
        struct is_char_type_<char16_t> : ranges::cxx14_port::true_type
        {};

        template<>
        struct is_char_type_<char32_t> : ranges::cxx14_port::true_type
        {};

        template<typename T>
        using is_char_type = is_char_type_<meta::_t<cxx14::remove_cv<T>>>;
    }

    namespace views
    {
        struct c_str_fn
        {
            template(typename Char, std::size_t N)(
                requires detail::is_char_type<Char>::value)
            ranges::subrange<Char *> operator()(Char (&sz)[N]) const
            {
                return {&sz[0], &sz[N - 1]};
            }

            template(typename Char)(
                requires detail::is_char_type<Char>::value)
            ranges::delimit_view<
                ranges::subrange<Char *, ranges::unreachable_sentinel_t>,
                meta::_t<cxx14::remove_cv<Char>>>
            operator()(Char * sz) const volatile
            {
                using ch_t = meta::_t<cxx14::remove_cv<Char>>;
                return ranges::views::delimit(sz, ch_t(0));
            }
        };

        RANGES_INLINE_VARIABLE(c_str_fn, c_str)
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
