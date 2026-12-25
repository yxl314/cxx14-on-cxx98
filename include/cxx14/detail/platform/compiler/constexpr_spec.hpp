#ifndef CXX14_DETAIL_PLATFORM_COMPILER_CONSTEXPR_SPEC_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_CONSTEXPR_SPEC_HPP 1

#include <cxx14/detail/platform/compiler/type_traits_language.hpp>

#if CXX14_TT_CXX14
#  define CXX14_DETAIL_CONSTEXPR constexpr
#else
#  define CXX14_DETAIL_CONSTEXPR
#endif

#endif
