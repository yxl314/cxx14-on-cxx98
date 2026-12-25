#include <cxx14/container/container.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int container_probe()
{
  cxx14::vector<int> values;
  values.push_back(1);
  values.push_back(2);
  return values.size() == 2 && values[1] == 2 ? 1 : 0;
}

}
