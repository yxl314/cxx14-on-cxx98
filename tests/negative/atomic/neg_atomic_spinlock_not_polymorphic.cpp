#include <cxx14/atomic/atomic.hpp>

void neg_atomic_spinlock_not_polymorphic()
{
  cxx14::spinlock value;
  (void)dynamic_cast<void *>(&value);
}
