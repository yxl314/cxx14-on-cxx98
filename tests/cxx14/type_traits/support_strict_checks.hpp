#ifndef CXX14_TESTS_CXX14_TYPE_TRAITS_SUPPORT_STRICT_CHECKS_HPP
#define CXX14_TESTS_CXX14_TYPE_TRAITS_SUPPORT_STRICT_CHECKS_HPP 1

#include <cxx14/type_traits/type_traits.hpp>

#include <type_traits>

namespace cxx14_test_strict
{

template <typename A, typename B>
struct same_type : ::std::false_type
{
};

template <typename A>
struct same_type<A, A> : ::std::true_type
{
};

}

#define STRICT_TYPE_EQ(TRAIT, ...)                                       \
  static_assert(                                                         \
      ::cxx14_test_strict::same_type<                                    \
          ::cxx14::TRAIT<__VA_ARGS__>::type,                             \
          ::std::TRAIT<__VA_ARGS__>::type>::value,                       \
      #TRAIT "::type 与 std 不一致")

#define STRICT_VALUE_EQ(TRAIT, ...)                                      \
  static_assert(                                                         \
      ::cxx14::TRAIT<__VA_ARGS__>::value                                 \
          == ::std::TRAIT<__VA_ARGS__>::value,                           \
      #TRAIT " 的值与 std 不一致")

#endif
