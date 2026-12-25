#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::condition_variable a;
  cxx14::condition_variable b(a);
  return 0;
}
