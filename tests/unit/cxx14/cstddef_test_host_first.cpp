#include <stddef.h>

#include <cxx14/cstddef.hpp>

#include "unit/cxx14/support_cstddef.hpp"

namespace cxx14_test_cstddef
{

int host_header_first_probe()
{
  size_t host_size = 0;
  cxx14::size_t lib_size = host_size;
  host_size = lib_size;

  ptrdiff_t host_diff = 0;
  cxx14::ptrdiff_t lib_diff = host_diff;
  host_diff = lib_diff;

  cxx14::max_align_t aligned_value;
  aligned_value = cxx14::max_align_t();
  (void)aligned_value;
  return 1;
}

}
