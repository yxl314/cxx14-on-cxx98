#include <cxx14/tuple/tuple.hpp>

void case_cat_rvalue()
{
  cxx14::tuple<int> t(1);
  (void)cxx14::tuple_cat(cxx14::move(t));
}
