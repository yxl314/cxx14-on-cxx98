#include <cxx14/container/container.hpp>
#include <cxx14/memory/memory.hpp>

int main()
{
  cxx14::allocator<int> __a;
  cxx14::queue<int> __q(__a, 0);
  (void)__q;
  return 0;
}
