#include <cxx14/atomic/atomic.hpp>

void neg_atomic_base_not_polymorphic()
{
  cxx14::CXX14_ATOMIC_BASE<int> value;
  (void)dynamic_cast<void *>(&value);
}
