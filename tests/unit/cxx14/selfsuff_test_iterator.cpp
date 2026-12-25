#include <cxx14/iterator/iterator.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int iterator_probe()
{
  int values[3] = { 1, 2, 3 };
  return cxx14::distance(values, values + 3) == 3
             && *cxx14::next(values, 1) == 2 ? 1 : 0;
}

}
