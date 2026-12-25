#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::mutex a;
  cxx14::mutex b;
  b = a;
  b.unlock();
  return 0;
}
