#include <cxx14/memory/memory.hpp>

void case_void_allocator_allocate()
{
  cxx14::allocator<void> a;
  (void)a.allocate(1);
}
