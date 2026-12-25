#include <cxx14/concurrency/concurrency.hpp>

int f() { return 0; }

int main()
{
  cxx14::packaged_task<int()> a(&f);
  cxx14::packaged_task<int()> b;
  a = b;
  return 0;
}
