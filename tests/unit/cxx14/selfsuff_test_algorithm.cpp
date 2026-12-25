#include <cxx14/algorithm/algorithm.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int algorithm_probe()
{
  int values[3] = { 3, 1, 2 };
  cxx14::sort(values, values + 3);
  return cxx14::count(values, values + 3, 2) == 1
             && values[0] == 1 && values[2] == 3 ? 1 : 0;
}

}
