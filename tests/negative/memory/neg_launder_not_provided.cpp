#include <cxx14/memory/memory.hpp>

void case_launder()
{
  int x = 1;
  (void)cxx14::launder(&x);
}
