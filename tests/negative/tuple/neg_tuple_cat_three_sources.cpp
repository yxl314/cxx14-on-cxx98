#include <cxx14/tuple/tuple.hpp>

void case_cat_three()
{
  cxx14::tuple<int> a(1), b(2), c(3);
  (void)cxx14::tuple_cat(a, b, c);
}
