#include <cxx14/tuple/tuple.hpp>

void case_get_type_missing()
{
  cxx14::tuple<int, double> t(1, 2.5);
  (void)cxx14::get<char>(t);
}
