#include <cxx14/container/container.hpp>
#include <cxx14/memory/memory.hpp>

int main()
{
  cxx14::allocator<int> __a;
  cxx14::deque<int> __s;
  cxx14::less<int> __cmp;
  cxx14::priority_queue<int> __q1(__a, 0);
  cxx14::priority_queue<int> __q2(__cmp, __a, 0);
  cxx14::priority_queue<int> __q3(__cmp, __s, __a, 0);
  cxx14::priority_queue<int> __q4(__q3, __a, 0);
  return 0;
}
