#include <cxx14/container/container.hpp>

int main()
{
  cxx14::container::allocator<int> __a;
  cxx14::deque<int> __d;
  cxx14::stack<int> __s0(__a, {});
  cxx14::stack<int> __s1(__d, __a, {});
  cxx14::stack<int> __s2(__s0, __a, {});
  (void)__s0; (void)__s1; (void)__s2;
  return 0;
}
