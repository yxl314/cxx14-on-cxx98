#include <cxx14/functional/functional.hpp>

struct NegInvokeFunctor
{
  int operator()(int __x) const { return __x; }
};

int main()
{
  NegInvokeFunctor __f;
  int __a = 1;
  int __r = cxx14::__invoke(__f, __a);
  return __r;
}
