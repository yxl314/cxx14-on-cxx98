#include <cxx14/error/error.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int error_probe()
{
  cxx14::error_code code;
  return !code ? 1 : 0;
}

}
