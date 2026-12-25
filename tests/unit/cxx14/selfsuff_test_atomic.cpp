#include <cxx14/atomic/atomic.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int atomic_probe()
{
  cxx14::atomic<int> value(1);
  value.fetch_add(2);
  return value.load() == 3 ? 1 : 0;
}

}
