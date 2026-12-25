#include <cxx14/atomic/atomic.hpp>

void neg_atomic_flag_not_polymorphic()
{
  cxx14::atomic_flag value;
  (void)dynamic_cast<void *>(&value);
}
