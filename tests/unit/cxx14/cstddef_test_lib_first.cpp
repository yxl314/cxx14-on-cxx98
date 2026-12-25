#include <cxx14/cstddef.hpp>

#include <stddef.h>

#include "unit/cxx14/support_cstddef.hpp"

namespace cxx14_test_cstddef
{

int lib_header_first_probe()
{
  cxx14::size_t lib_size = 0;
  size_t host_size = lib_size;
  lib_size = host_size;

  cxx14::ptrdiff_t lib_diff = 0;
  ptrdiff_t host_diff = lib_diff;
  lib_diff = host_diff;

  struct pod_type
  {
    char first;
    long second;
  };
  if (offsetof(pod_type, first) != 0)
    return 0;
  if (offsetof(pod_type, second) == 0)
    return 0;
  return 1;
}

}
