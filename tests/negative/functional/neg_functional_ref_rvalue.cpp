#include <cxx14/functional/functional.hpp>

int main()
{
  cxx14::reference_wrapper<int> __r = cxx14::ref(42);
  return __r.get();
}
