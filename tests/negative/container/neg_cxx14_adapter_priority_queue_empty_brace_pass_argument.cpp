#include <cxx14/container/container.hpp>

int main()
{
  cxx14::container::allocator<int> __a;
  cxx14::vector<int> __v;
  cxx14::priority_queue<int> __q0(cxx14::less<int>(), __a, {});
  cxx14::priority_queue<int> __q1(cxx14::less<int>(), __v, __a, {});
  cxx14::priority_queue<int> __q2(__q0, __a, {});
  (void)__q0; (void)__q1; (void)__q2;
  return 0;
}
