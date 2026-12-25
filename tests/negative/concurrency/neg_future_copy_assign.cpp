#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::future<int> f;
  cxx14::future<int> g;
  f = g;
  return 0;
}
