#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::packaged_task<int(int, int, int, int, int, int, int, int, int)> t;
  return t.valid() ? 1 : 0;
}
