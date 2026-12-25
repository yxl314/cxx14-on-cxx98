#include <cxx14/functional/functional.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int functional_probe()
{
  return cxx14::plus<int>()(2, 3) == 5 && cxx14::less<int>()(1, 2) ? 1 : 0;
}

}
