#include <cxx14/container/container.hpp>
#include <cxx14/memory/memory.hpp>

int main()
{
  cxx14::allocator<int> __a;
  cxx14::stack<int> __s(__a, 0);
  (void)__s;
  return 0;
}
