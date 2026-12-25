#include <cxx14/memory/memory.hpp>

void case_void_allocator_construct()
{
  cxx14::allocator<void> a;
  int *p = 0;
  a.construct(p, 1);
}
