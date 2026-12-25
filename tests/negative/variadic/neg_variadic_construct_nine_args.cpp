#include <cxx14/variadic/variadic.hpp>

struct NegNineTarget
{
  int v;
  NegNineTarget(int, int, int, int, int, int, int, int, int) : v(0) {}
};

typedef cxx14::typelist<
    int, cxx14::typelist<
             int, cxx14::typelist<
                      int, cxx14::typelist<
                               int, cxx14::typelist<
                                        int, cxx14::typelist<
                                                 int, cxx14::typelist<
                                                          int, cxx14::typelist<
                                                                   int,
                                                                   cxx14::typelist<
                                                                       int> > > > > > > > >
    nine;

int main()
{
  cxx14::variadic::construct<NegNineTarget, nine>::apply(1, 2, 3, 4, 5, 6, 7,
                                                         8, 9);
  return 0;
}
