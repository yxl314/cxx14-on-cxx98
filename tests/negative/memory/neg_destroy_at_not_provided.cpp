#include <cxx14/memory/memory.hpp>

void case_destroy_at()
{
  int x = 1;
  cxx14::destroy_at(&x);
}
