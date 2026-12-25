#include <cxx14/tuple/tuple.hpp>

void case_cat_arity9()
{
  cxx14::tuple<int, int, int, int, int, int, int, int> a(1, 2, 3, 4, 5, 6, 7,
                                                          8);
  cxx14::tuple<int> b(9);
  (void)cxx14::tuple_cat(a, b);
}
