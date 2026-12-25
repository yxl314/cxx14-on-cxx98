#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/memory/memory.hpp>

int f() { return 0; }

int main()
{
  cxx14::packaged_task<int()> task(&f);
  cxx14::allocator<int> alloc;
  cxx14::packaged_task<int()> copy(cxx14::allocator_arg, alloc, task);
  return 0;
}
