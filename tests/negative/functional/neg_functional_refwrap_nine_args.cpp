#include <cxx14/functional/functional.hpp>

struct NegNineCallable
{
  typedef int result_type;
  int operator()(int, int, int, int, int, int, int, int, int) const
  { return 0; }
};

int main()
{
  NegNineCallable __c;
  cxx14::reference_wrapper<NegNineCallable> __w(__c);
  int __a = 1;
  return __w(__a, __a, __a, __a, __a, __a, __a, __a, __a);
}
