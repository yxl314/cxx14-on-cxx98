#include <cxx14/variadic/variadic.hpp>

struct NegTwoArgTarget
{
  int v;
  NegTwoArgTarget(int, int) : v(0) {}
};

int main()
{
  typedef CXX14_TYPELIST(int) one;
  cxx14::variadic::construct<NegTwoArgTarget, one>::apply(1, 2);
  return 0;
}
