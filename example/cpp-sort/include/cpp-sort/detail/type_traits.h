#ifndef CPPSORT_DETAIL_TYPE_TRAITS_H_
#define CPPSORT_DETAIL_TYPE_TRAITS_H_

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
template<typename T>
auto tag_of(T&& value)
    -> cxx14::tag<typename std::remove_reference<T>::type>
{
    return cxx14::tag<typename std::remove_reference<T>::type>(value);
}

    template<bool>
    struct conditional
    {
        template<typename T, typename U>
        using type = T;
    };

    template<>
    struct conditional<false>
    {
        template<typename T, typename U>
        using type = U;
    };

    template<bool B, typename T, typename U>
    using conditional_t = typename conditional<B>::template type<T, U>;

    template<bool>
    struct enable_if_impl {};

    template<>
    struct enable_if_impl<true>
    {
        template<typename T>
        using type = T;
    };

    template<bool B, typename T=void>
    using enable_if_t = typename enable_if_impl<B>::template type<T>;

    template<typename...>
    using void_t = void;

    struct nonesuch
    {
        nonesuch() = delete;
        ~nonesuch() = delete;
        nonesuch(nonesuch const&) = delete;
        void operator=(nonesuch const&) = delete;
    };

    template<
        typename Default,
        typename AlwaysVoid,
        template<typename...> class Op, typename... Args
    >
    struct detector
    {
        using value_t = cxx14::false_type;
        using type = Default;
    };

    template<
        typename Default,
        template<typename...> class Op,
        typename... Args
    >
    struct detector<Default, void_t<Op<Args...>>, Op, Args...>
    {
        using value_t = cxx14::true_type;
        using type = Op<Args...>;
    };

    template<template<typename...> class Op, typename... Args>
    using is_detected = typename detector<nonesuch, void, Op, Args...>::value_t;

    template<template<typename...> class Op, typename... Args >
    constexpr bool is_detected_v = is_detected<Op, Args...>::value;

    template<template<typename...> class Op, typename... Args>
    using detected_t = typename detector<nonesuch, void, Op, Args...>::type;

#ifdef __cpp_lib_is_invocable

    template<typename Func, typename... Args>
    using invoke_result = std::invoke_result<Func, Args...>;

    template<typename Func, typename... Args>
    using invoke_result_t = std::invoke_result_t<Func, Args...>;

#else

    template<typename Func, typename... Args>
    struct invoke_result:
        std::result_of<Func(Args...)>
    {};

    template<typename T, std::size_t N, typename... Args>
    struct invoke_result<T[N], Args...> {};

    template<typename Func, typename... Args>
    using invoke_result_t = typename invoke_result<Func, Args...>::type;

#endif

#ifdef __cpp_lib_is_invocable

    template<typename Func, typename... Args>
    using is_invocable = std::is_invocable<Func, Args...>;

    template<typename Func, typename... Args>
    constexpr bool is_invocable_v = std::is_invocable_v<Func, Args...>;

    template<typename Ret, typename Func, typename... Args>
    using is_invocable_r = std::is_invocable_r<Ret, Func, Args...>;

    template<typename Ret, typename Func, typename... Args>
    constexpr bool is_invocable_r_v = std::is_invocable_r_v<Ret, Func, Args...>;

#else

    template<typename Ret, typename, typename Func, typename... Args>
    struct is_invocable_impl:
        cxx14::false_type
    {};

    template<typename Func, typename... Args>
    struct is_invocable_impl<void, void_t<invoke_result_t<Func, Args...>>, Func, Args...>:
        cxx14::true_type
    {};

    template<typename Ret, typename Func, typename... Args>
    struct is_invocable_impl<Ret, void_t<invoke_result_t<Func, Args...>>, Func, Args...>:
        cxx14::is_convertible<invoke_result_t<Func, Args...>, Ret>
    {};

    template<typename Ret, typename T, std::size_t N, typename... Args>
    struct is_invocable_impl<Ret, void, T[N], Args...>:
        cxx14::false_type
    {};

    template<typename Func, typename... Args>
    struct is_invocable:
        is_invocable_impl<void, void, Func, Args...>
    {};

    template<typename Func, typename... Args>
    constexpr bool is_invocable_v = is_invocable<Func, Args...>::value;

    template<typename Ret, typename Func, typename... Args>
    struct is_invocable_r:
        is_invocable_impl<Ret, void, Func, Args...>
    {};

    template<typename Ret, typename Func, typename... Args>
    constexpr bool is_invocable_r_v = is_invocable_r<Ret, Func, Args...>::value;

#endif

    template<typename...>
    struct conjunction:
        cxx14::true_type
    {};

    template<typename Head>
    struct conjunction<Head>:
        Head
    {};

    template<typename Head, typename... Tail>
    struct conjunction<Head, Tail...>:
        conditional_t<Head::value != false, conjunction<Tail...>, Head>
    {};

    template<typename...>
    struct disjunction:
        cxx14::false_type
    {};

    template<typename Head>
    struct disjunction<Head>:
        Head
    {};

    template<typename Head, typename... Tail>
    struct disjunction<Head, Tail...>:
        conditional_t<Head::value != false, Head, disjunction<Tail...>>
    {};

    template<typename T>
    struct negation:
        cxx14::integral_constant<bool, not T::value>
    {};

    template<typename T>
    struct remove_cvref
    {
        using type = typename cxx14::remove_cv<std::remove_reference_t<T>>::type;
    };

    template<typename T>
    using remove_cvref_t = typename remove_cvref<T>::type;

    template<typename T>
    struct is_bounded_array:
        cxx14::false_type
    {};

    template<typename T, std::size_t N>
    struct is_bounded_array<T[N]>:
        cxx14::true_type
    {};

    template<typename T>
    constexpr bool is_bounded_array_v = is_bounded_array<T>::value;

#if defined(__SIZEOF_INT128__) && !defined(_LIBCPP_VERSION)
    template<typename T>
    struct is_integral:
        cxx14::is_integral<T>::type
    {};

    template<>
    struct is_integral<__int128_t>:
        cxx14::true_type
    {};

    template<>
    struct is_integral<__uint128_t>:
        cxx14::true_type
    {};

    template<typename T>
    struct is_signed:
        cxx14::is_signed<T>::type
    {};

    template<>
    struct is_signed<__int128_t>:
        cxx14::true_type
    {};

    template<typename T>
    struct is_unsigned:
        cxx14::is_unsigned<T>::type
    {};

    template<>
    struct is_unsigned<__uint128_t>:
        cxx14::true_type
    {};
#else
    using cxx14::is_integral;
    using cxx14::is_signed;
    using cxx14::is_unsigned;
#endif

    template<typename T, template<typename...> class Template>
    struct is_specialization_of:
        cxx14::false_type
    {};

    template<template<typename...> class Template, typename... Args>
    struct is_specialization_of<Template<Args...>, Template>:
        cxx14::true_type
    {};

    template<typename T, template<typename...> class Template>
    constexpr bool is_specialization_of_v = is_specialization_of<T, Template>::value;

    template<std::size_t N, typename... Types>
    using pack_element = typename cxx14::tuple_element<N, cxx14::tuple<Types...>>::type;

    template<std::size_t... Values>
    constexpr auto is_in_pack_impl(std::size_t value) noexcept
        -> bool
    {
        std::size_t arr[] = { Values... };
        for (std::size_t val: arr) {
            if (val == value) {
                return true;
            }
        }
        return false;
    }

    template<std::size_t Value, std::size_t... Values>
    constexpr bool is_in_pack = is_in_pack_impl<Values...>(Value);

    template<std::size_t Value>
    constexpr bool is_in_pack<Value> = false;

    template<typename Needle, typename... Haystack>
    struct index_of_impl;

    template<typename Needle>
    struct index_of_impl<Needle>
    {
        static constexpr int value = -1;
    };

    template<typename Needle, typename... Tail>
    struct index_of_impl<Needle, Needle, Tail...>
    {
        static constexpr int value = 0;
    };

    template<typename Needle, typename Head, typename... Tail>
    struct index_of_impl<Needle, Head, Tail...>
    {
        static constexpr int value = index_of_impl<Needle, Tail...>::value + 1;
    };

    template<typename Needle, typename... Haystack>
    constexpr int index_of = index_of_impl<Needle, Haystack...>::value;
}}

#endif
