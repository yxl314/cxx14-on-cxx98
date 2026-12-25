#include <cxx14/cstddef.hpp>

void neg_cstddef_max_align_t_not_polymorphic()
{
  cxx14::max_align_t value = {};
  (void)dynamic_cast<void *>(&value);
}
