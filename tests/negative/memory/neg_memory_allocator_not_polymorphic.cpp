#include <cxx14/memory/memory.hpp>

int main()
{
  cxx14::allocator<int> __a;
  void* __p = dynamic_cast<void*>(&__a);
  (void)__p;
  return 0;
}
