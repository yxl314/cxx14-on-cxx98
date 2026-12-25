#include <cxx14/memory/memory.hpp>

void case_to_address()
{
  int x = 1;
  int *p = &x;
  (void)cxx14::to_address(p);
}
