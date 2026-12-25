#include <cxx14/concurrency/concurrency.hpp>

void noop() { }

int main()
{
  cxx14::thread a(noop);
  cxx14::thread b;
  b = a;
  b.join();
  a.join();
  return 0;
}
