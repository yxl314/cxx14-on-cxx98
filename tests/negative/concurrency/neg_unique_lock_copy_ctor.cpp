#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::mutex m;
  cxx14::unique_lock<cxx14::mutex> a(m);
  cxx14::unique_lock<cxx14::mutex> b(a);
  return 0;
}
