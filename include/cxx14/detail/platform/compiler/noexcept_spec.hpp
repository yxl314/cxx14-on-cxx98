#ifndef CXX14_DETAIL_PLATFORM_COMPILER_NOEXCEPT_SPEC_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_NOEXCEPT_SPEC_HPP 1

#include <cxx14/detail/platform/compiler/type_traits_language.hpp>
#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>

#if CXX14_TT_CXX11
#  define CXX14_DETAIL_NOEXCEPT noexcept
#else
#  define CXX14_DETAIL_NOEXCEPT throw()
#endif

#endif
