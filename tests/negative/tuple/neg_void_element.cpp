#include <cxx14/tuple/tuple.hpp>

void case_void_element()
{
  cxx14::tuple<void> t;
  (void)t;
}
