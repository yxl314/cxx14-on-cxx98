#include <cxx14/atomic/atomic.hpp>

void neg_atomic_int_not_polymorphic()
{
  cxx14::atomic<int> value;
  (void)dynamic_cast<void *>(&value);
}
