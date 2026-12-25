#include <cxx14/container/container.hpp>

int main()
{
  cxx14::container::allocator<int> __a;
  cxx14::deque<int> __d;
  cxx14::queue<int> __q0(__a, {});
  cxx14::queue<int> __q1(__d, __a, {});
  cxx14::queue<int> __q2(__q0, __a, {});
  (void)__q0; (void)__q1; (void)__q2;
  return 0;
}
