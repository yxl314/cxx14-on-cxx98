#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::shared_timed_mutex a;
  cxx14::shared_timed_mutex b(a);
  return 0;
}
