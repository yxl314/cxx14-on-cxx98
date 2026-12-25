#include <cxx14/container/container.hpp>
#include <cxx14/memory/memory.hpp>

int main()
{
  cxx14::allocator<int> __a;
  cxx14::deque<int> __s;
  cxx14::queue<int> __q(__s, __a, 0);
  cxx14::queue<int> __q2(__q, __a, 0);
  return 0;
}
