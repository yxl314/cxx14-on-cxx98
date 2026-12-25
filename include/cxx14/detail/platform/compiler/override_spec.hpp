#ifndef CXX14_DETAIL_PLATFORM_COMPILER_OVERRIDE_SPEC_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_OVERRIDE_SPEC_HPP 1

#include <cxx14/detail/platform/compiler/type_traits_language.hpp>
#include <cxx14/detail/platform/compiler/version.hpp>

#if CXX14_TT_CXX14
#  define CXX14_DETAIL_OVERRIDE override
#  define CXX14_DETAIL_FINAL final
#else
#  define CXX14_DETAIL_OVERRIDE
#  define CXX14_DETAIL_FINAL
#endif

#if CXX14_COMPILER_GNU_BEFORE_4007
#  define CXX14_DETAIL_IS_FINAL(_Tp) 0
#else
#  define CXX14_DETAIL_IS_FINAL(_Tp) __is_final(_Tp)
#endif

#endif
