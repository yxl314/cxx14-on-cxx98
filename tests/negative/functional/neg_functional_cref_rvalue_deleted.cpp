#include <cxx14/functional/functional.hpp>

int main()
{
  cxx14::reference_wrapper<const int> __r = cxx14::cref(42);
  return __r.get();
}
