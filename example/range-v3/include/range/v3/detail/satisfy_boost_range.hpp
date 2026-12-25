#ifndef RANGES_V3_DETAIL_SATISFY_BOOST_RANGE_HPP
#define RANGES_V3_DETAIL_SATISFY_BOOST_RANGE_HPP

#include <meta/meta.hpp>

#include <range/v3/range_fwd.hpp>

#include <range/v3/range/concepts.hpp>
#include <range/v3/range/traits.hpp>

#ifndef RANGES_DOXYGEN_INVOKED
namespace boost
{
    template<typename T, typename U>
    struct range_mutable_iterator;

    template<typename T, typename U>
    struct range_const_iterator;

    template<typename T>
    struct range_value;

    template<typename T>
    struct range_size;
}

#define RANGES_SATISFY_BOOST_RANGE(view_name)                                           \
    namespace boost                                                                     \
    {                                                                                   \
        template<typename... Ts>                                                        \
        struct range_mutable_iterator<                                                  \
            view_name<Ts...>,                                                           \
            ::meta::if_c<(bool)::ranges::common_range<view_name<Ts...>>>>               \
        {                                                                               \
            using type = ::ranges::iterator_t<view_name<Ts...>>;                        \
        };                                                                              \
        template<typename... Ts>                                                        \
        struct range_const_iterator<                                                    \
            view_name<Ts...>,                                                           \
            ::meta::if_c<(bool)::ranges::common_range<view_name<Ts...> const>>>         \
        {                                                                               \
            using type = ::ranges::iterator_t<view_name<Ts...> const>;                  \
        };                                                                              \
        template<typename... Ts>                                                        \
        struct range_value<view_name<Ts...>>                                            \
        {                                                                               \
            using type = ::ranges::range_value_t<view_name<Ts...>>;                     \
        };                                                                              \
        template<typename... Ts>                                                        \
        struct range_size<view_name<Ts...>>                                             \
          : ::meta::if_c<(bool)::ranges::common_range<view_name<Ts...>>,                \
                         ::meta::defer<::ranges::range_size_t, view_name<Ts...>>,       \
                         ::meta::nil_>                                                  \
        {};                                                                             \
        template<typename... Ts>                                                        \
        struct range_size<view_name<Ts...> const>                                       \
          : ::meta::if_c<(bool)::ranges::common_range<view_name<Ts...> const>,          \
                         ::meta::defer<::ranges::range_size_t, view_name<Ts...> const>, \
                         ::meta::nil_>                                                  \
        {};                                                                             \
    }
#else
#define RANGES_SATISFY_BOOST_RANGE(view_name)
#endif

#endif
