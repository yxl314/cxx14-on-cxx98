#ifndef CXX14_DETAIL_PLATFORM_SUPPORT_PAIR_TRAITS_HPP
#define CXX14_DETAIL_PLATFORM_SUPPORT_PAIR_TRAITS_HPP 1

#include <cxx14/type_traits/type_traits.hpp>

namespace cxx14
{
namespace detail
{

template <typename _Tp, bool = is_function<_Tp>::value>
struct __pair_param_impl
{
    typedef const _Tp &type;
};

template <typename _Tp>
struct __pair_param_impl<_Tp, true>
{
    typedef _Tp &type;
};

template <typename _Tp>
struct __pair_param
{
    typedef typename __pair_param_impl<_Tp>::type type;
};

template <typename _Tp>
struct __pair_param<_Tp &>
{
    typedef _Tp &type;
};

template <typename _Tp>
struct __pair_lref
{
    typedef _Tp &type;
};

template <typename _Tp>
struct __pair_lref<_Tp &>
{
    typedef _Tp &type;
};

}
}

#endif
