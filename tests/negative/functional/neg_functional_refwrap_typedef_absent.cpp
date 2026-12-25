#include <cxx14/functional/functional.hpp>

int main()
{
  typedef typename cxx14::reference_wrapper<int(int, long)>::argument_type __bad;
  (void)sizeof(__bad*);
  return 0;
}
