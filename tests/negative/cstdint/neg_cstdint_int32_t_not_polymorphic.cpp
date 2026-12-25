#include <cxx14/cstdint.hpp>

void neg_cstdint_int32_t_not_polymorphic()
{
  cxx14::int32_t value = 0;
  (void)dynamic_cast<void *>(&value);
}
