#include <cxx14/cstdint.hpp>

#include <stdint.h>

#include <cstring>

#include "unit/cxx14/support_cstdint.hpp"

namespace
{

#define CSTDINT_TEST_STRINGIZE_RAW(x) #x
#define CSTDINT_TEST_STRINGIZE(x) CSTDINT_TEST_STRINGIZE_RAW(x)
#define CSTDINT_TEST_MACRO_DEFINED(expr) \
  (std::strcmp(#expr, CSTDINT_TEST_STRINGIZE(expr)) != 0)

}

namespace cxx14_test_cstdint
{

int lib_header_first_probe()
{
  cxx14::uint64_t lib64 = 0;
  ::uint64_t host64 = lib64;
  lib64 = host64;

  if (INT8_MAX != 127)
    return 0;
  if (UINT32_MAX != 4294967295U)
    return 0;
  if (!CSTDINT_TEST_MACRO_DEFINED((INT64_MAX)))
    return 0;
  if (!CSTDINT_TEST_MACRO_DEFINED((INT64_MIN)))
    return 0;
  if (!CSTDINT_TEST_MACRO_DEFINED((UINT64_MAX)))
    return 0;
  if (!CSTDINT_TEST_MACRO_DEFINED((INTMAX_MAX)))
    return 0;
  if (!CSTDINT_TEST_MACRO_DEFINED((UINTMAX_MAX)))
    return 0;
  return 1;
}

}
