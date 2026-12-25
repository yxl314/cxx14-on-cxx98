#ifndef CXX14_DETAIL_PLATFORM_COMPILER_TYPE_TRAITS_LANGUAGE_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_TYPE_TRAITS_LANGUAGE_HPP 1

#include <cxx14/detail/platform/compiler/version.hpp>

#if defined(_MSVC_LANG)
# if _MSVC_LANG >= 201103L
#  define CXX14_TT_CXX11 1
# else
#  define CXX14_TT_CXX11 0
# endif
#elif CXX14_COMPILER_MSVC
# define CXX14_TT_CXX11 1
#elif defined(__cplusplus) && __cplusplus >= 201103L
# define CXX14_TT_CXX11 1
#else
# define CXX14_TT_CXX11 0
#endif

#if defined(_MSVC_LANG)
# if _MSVC_LANG >= 201402L
#  define CXX14_TT_CXX14 1
# else
#  define CXX14_TT_CXX14 0
# endif
#elif CXX14_COMPILER_MSVC
# define CXX14_TT_CXX14 1
#elif defined(__cplusplus) && __cplusplus >= 201402L
# define CXX14_TT_CXX14 1
#else
# define CXX14_TT_CXX14 0
#endif

#if CXX14_TT_CXX11 && CXX14_COMPILER_GNU && !CXX14_COMPILER_CLANG \
    && CXX14_COMPILER_VERSION >= 4007
# define CXX14_TT_CXX11_EXPR_PROBE 1
#else
# define CXX14_TT_CXX11_EXPR_PROBE 0
#endif

#if CXX14_TT_CXX11
# define CXX14_TT_CXX11_CONSTEXPR constexpr
#else
# define CXX14_TT_CXX11_CONSTEXPR
#endif

#endif
