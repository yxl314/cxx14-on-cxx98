#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::shared_timed_mutex m;
  cxx14::shared_lock<cxx14::shared_timed_mutex> a(m);
  cxx14::shared_lock<cxx14::shared_timed_mutex> b(m);
  a = b;
  return 0;
}
