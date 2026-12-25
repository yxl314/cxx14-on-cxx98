#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::promise<int> p;
  cxx14::promise<int> q;
  p = q;
  return 0;
}
