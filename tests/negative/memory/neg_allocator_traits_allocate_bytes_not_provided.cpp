#include <cxx14/memory/memory.hpp>

void case_allocate_bytes()
{
  cxx14::allocator<int> a;
  (void)cxx14::allocator_traits<cxx14::allocator<int> >::allocate_bytes(
      a, 4);
}
