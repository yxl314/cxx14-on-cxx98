#include <cxx14/memory/memory.hpp>
#include <cxx14/tuple/tuple.hpp>

void case_alloc_ctor()
{
  cxx14::allocator<int> a;
  cxx14::tuple<int> t(cxx14::allocator_arg, a, 1);
  (void)t;
}
