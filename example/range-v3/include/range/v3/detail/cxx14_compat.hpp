#ifndef RANGES_V3_DETAIL_CXX14_COMPAT_HPP
#define RANGES_V3_DETAIL_CXX14_COMPAT_HPP

#include <cxx14/cxx14.hpp>

#include <tuple>

#if __cplusplus >= 201103L

namespace cxx14
{
template <bool B, class T = void>
using enable_if_t = typename enable_if<B, T>::type;

template <class T>
using remove_cv_t = typename remove_cv<T>::type;

template <class T>
using remove_const_t = typename remove_const<T>::type;

template <class T>
using remove_volatile_t = typename remove_volatile<T>::type;

template <class T>
using remove_pointer_t = typename remove_pointer<T>::type;

template <class T>
using remove_extent_t = typename remove_extent<T>::type;

template <class T>
using remove_all_extents_t = typename remove_all_extents<T>::type;

template <class T>
using add_const_t = typename add_const<T>::type;

template <class T>
using add_volatile_t = typename add_volatile<T>::type;

template <class T>
using add_cv_t = typename add_cv<T>::type;

template <class T>
using make_signed_t = typename make_signed<T>::type;

template <class T>
using make_unsigned_t = typename make_unsigned<T>::type;

template <bool B, class T, class F>
using conditional_t = typename conditional<B, T, F>::type;

template <class... T>
using common_type_t = typename common_type<T...>::type;

template <class T>
using underlying_type_t = typename underlying_type<T>::type;
}

namespace ranges
{
namespace cxx14_port
{
template <typename T, T V>
using integral_constant = cxx14::integral_constant<T, V>;
typedef integral_constant<bool, true> true_type;
typedef integral_constant<bool, false> false_type;

template <typename T>
using is_reference = cxx14::is_reference<T>;
template <typename T>
using is_lvalue_reference = cxx14::is_lvalue_reference<T>;
template <typename T>
using is_rvalue_reference = cxx14::is_rvalue_reference<T>;
template <typename T>
using is_function = cxx14::is_function<T>;

template <typename T>
using remove_reference = cxx14::remove_reference<T>;
template <typename T>
using add_lvalue_reference = cxx14::add_lvalue_reference<T>;
template <typename T>
using add_rvalue_reference = cxx14::add_rvalue_reference<T>;
template <typename T>
using add_pointer = cxx14::add_pointer<T>;
template <typename T>
using decay = cxx14::decay<T>;

template <typename From, typename To>
using is_convertible = cxx14::is_convertible<From, To>;
template <typename T, typename... Args>
using is_constructible = cxx14::is_constructible<T, Args...>;
template <typename T, typename U>
using is_assignable = cxx14::is_assignable<T, U>;
template <typename T, typename... Args>
using is_nothrow_constructible = cxx14::is_nothrow_constructible<T, Args...>;
template <typename T, typename U>
using is_nothrow_assignable = cxx14::is_nothrow_assignable<T, U>;

template <typename T>
using is_move_constructible =
    is_constructible<T, typename add_rvalue_reference<T>::type>;
template <typename T>
using is_move_assignable = is_assignable<typename add_lvalue_reference<T>::type,
                                         typename add_rvalue_reference<T>::type>;
template <typename T>
using is_nothrow_move_constructible =
    is_nothrow_constructible<T, typename add_rvalue_reference<T>::type>;
template <typename T>
using is_nothrow_move_assignable =
    is_nothrow_assignable<typename add_lvalue_reference<T>::type,
                          typename add_rvalue_reference<T>::type>;

template <typename T>
struct is_copy_constructible
    : is_constructible<
          T, typename add_lvalue_reference<typename cxx14::add_const<T>::type>::type>
{
};
template <typename T>
struct is_copy_assignable
    : is_assignable<
          typename add_lvalue_reference<T>::type,
          typename add_lvalue_reference<typename cxx14::add_const<T>::type>::type>
{
};
template <typename T>
struct is_nothrow_copy_constructible
    : is_nothrow_constructible<
          T, typename add_lvalue_reference<typename cxx14::add_const<T>::type>::type>
{
};
template <typename T>
struct is_nothrow_copy_assignable
    : is_nothrow_assignable<
          typename add_lvalue_reference<T>::type,
          typename add_lvalue_reference<typename cxx14::add_const<T>::type>::type>
{
};

template <typename T>
using is_void = cxx14::is_void<T>;
template <typename T>
using is_arithmetic = cxx14::is_arithmetic<T>;
template <typename T>
using is_default_constructible = cxx14::is_default_constructible<T>;
template <typename T>
using is_nothrow_default_constructible = cxx14::is_nothrow_default_constructible<T>;

template <typename T>
using is_destructible = cxx14::is_destructible<T>;
template <typename T>
using is_nothrow_destructible = cxx14::is_nothrow_destructible<T>;

template <typename T, ::std::size_t N>
auto tuple_size_is_probe(int) -> integral_constant<bool, (T::value == N)>;
template <typename T, ::std::size_t N>
auto tuple_size_is_probe(...) -> false_type;
template <typename T, ::std::size_t N>
struct tuple_size_is : decltype(tuple_size_is_probe<T, N>(0))
{
};

template <typename T>
using remove_reference_t = typename remove_reference<T>::type;
template <typename T>
using decay_t = typename decay<T>::type;
template <typename T>
using add_pointer_t = typename add_pointer<T>::type;
template <typename T>
using add_lvalue_reference_t = typename add_lvalue_reference<T>::type;
template <typename T>
using add_rvalue_reference_t = typename add_rvalue_reference<T>::type;
}
}

#endif

#endif
