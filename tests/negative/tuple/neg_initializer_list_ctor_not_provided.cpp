#include <cxx14/tuple/tuple.hpp>

void case_init_list()
{
  cxx14::tuple<int> t = {1};
  (void)t;
}
