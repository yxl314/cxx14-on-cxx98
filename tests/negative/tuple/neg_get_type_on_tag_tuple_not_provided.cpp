#include <cxx14/tuple/tuple.hpp>

void case_get_type_tag()
{
  cxx14::tuple<int> t(1);
  (void)cxx14::get<int>(cxx14::move(t));
}
