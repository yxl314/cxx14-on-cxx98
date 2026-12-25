#include <cxx14/functional/functional.hpp>

int main()
{
  cxx14::function<int()> __f(cxx14::allocator_arg, cxx14::allocator<int>());
  return __f ? 1 : 0;
}
