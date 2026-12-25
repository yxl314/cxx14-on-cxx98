#include <cxx14/functional/functional.hpp>

struct S
{
  int f(int);
};

int main()
{
  typedef typename decltype(cxx14::mem_fn(&S::f))::argument_type __bad;
  (void)sizeof(__bad*);
  return 0;
}
