#include <cxx14/move/move.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int move_probe()
{
  int value = 5;
  const int copy = cxx14::move(value);
  return copy == 5 && value == 5 ? 1 : 0;
}

}
