#include <cxx14/tuple/tuple.hpp>

void tuple_apply_case()
{
  cxx14::tuple<int> t(1);
  (void)cxx14::apply(&tuple_apply_case, t);
}
