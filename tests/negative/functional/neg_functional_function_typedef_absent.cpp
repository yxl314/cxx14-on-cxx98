#include <cxx14/functional/functional.hpp>

int main()
{
  typedef typename cxx14::function<int(int, long)>::argument_type __bad;
  (void)sizeof(__bad*);
  return 0;
}
