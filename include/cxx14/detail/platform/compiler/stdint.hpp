#ifndef CXX14_DETAIL_PLATFORM_COMPILER_STDINT_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_STDINT_HPP 1

#include <cstddef>

#if !defined(__STDC_LIMIT_MACROS)
# define CXX14_DETAIL_STDINT_LIMIT_MACROS_DEFINED 1
# define __STDC_LIMIT_MACROS 1
#endif
#if !defined(__STDC_CONSTANT_MACROS)
# define CXX14_DETAIL_STDINT_CONSTANT_MACROS_DEFINED 1
# define __STDC_CONSTANT_MACROS 1
#endif

#include <stdint.h>

#if defined(CXX14_DETAIL_STDINT_LIMIT_MACROS_DEFINED)
# undef __STDC_LIMIT_MACROS
# undef CXX14_DETAIL_STDINT_LIMIT_MACROS_DEFINED
#endif
#if defined(CXX14_DETAIL_STDINT_CONSTANT_MACROS_DEFINED)
# undef __STDC_CONSTANT_MACROS
# undef CXX14_DETAIL_STDINT_CONSTANT_MACROS_DEFINED
#endif

namespace cxx14
{
namespace detail
{

typedef ::int8_t int8_t;
typedef ::int16_t int16_t;
typedef ::int32_t int32_t;
typedef ::int64_t int64_t;
typedef ::uint8_t uint8_t;
typedef ::uint16_t uint16_t;
typedef ::uint32_t uint32_t;
typedef ::uint64_t uint64_t;

typedef ::int_least8_t int_least8_t;
typedef ::int_least16_t int_least16_t;
typedef ::int_least32_t int_least32_t;
typedef ::int_least64_t int_least64_t;
typedef ::uint_least8_t uint_least8_t;
typedef ::uint_least16_t uint_least16_t;
typedef ::uint_least32_t uint_least32_t;
typedef ::uint_least64_t uint_least64_t;
typedef ::int_fast8_t int_fast8_t;
typedef ::int_fast16_t int_fast16_t;
typedef ::int_fast32_t int_fast32_t;
typedef ::int_fast64_t int_fast64_t;
typedef ::uint_fast8_t uint_fast8_t;
typedef ::uint_fast16_t uint_fast16_t;
typedef ::uint_fast32_t uint_fast32_t;
typedef ::uint_fast64_t uint_fast64_t;

typedef ::intptr_t intptr_t;
typedef ::uintptr_t uintptr_t;

typedef ::intmax_t intmax_t;
typedef ::uintmax_t uintmax_t;

}
}

#endif
