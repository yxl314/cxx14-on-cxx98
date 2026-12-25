#include <cxx14/concurrency/concurrency.hpp>

void nine_args(int, int, int, int, int, int, int, int, int) { }

int main()
{
  cxx14::once_flag flag;
  cxx14::call_once(flag, nine_args, 0, 1, 2, 3, 4, 5, 6, 7, 8);
  return 0;
}
