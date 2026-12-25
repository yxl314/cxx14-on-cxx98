#include <cxx14/concurrency/concurrency.hpp>

int main()
{
  cxx14::once_flag a;
  cxx14::once_flag b;
  b = a;
  return 0;
}
