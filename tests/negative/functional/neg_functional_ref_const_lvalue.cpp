#include <cxx14/functional/functional.hpp>

int main()
{
  const int value = 5;
  cxx14::reference_wrapper<int> __r(value);
  return __r.get();
}
