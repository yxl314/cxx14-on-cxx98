#include <cxx14/tuple/tuple.hpp>

struct ExplicitOnly
{
  int v;
  explicit ExplicitOnly(int __x) : v(__x) {}
};

void case_tuple_explicit_element_ctor()
{
  cxx14::tuple<ExplicitOnly> t = cxx14::make_tuple(1);
  (void)t;
}
