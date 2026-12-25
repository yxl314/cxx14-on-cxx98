#include <cxx14/concurrency/concurrency.hpp>

struct C { void add(int) { } };

int main()
{
  C c;
  cxx14::thread t(&C::add, &c);
  t.join();
  return 0;
}
