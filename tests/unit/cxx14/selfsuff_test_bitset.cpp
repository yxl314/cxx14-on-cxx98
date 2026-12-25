#include <cxx14/bitset/bitset.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int bitset_probe()
{
  cxx14::bitset<8> bits(3);
  return bits.count() == 2 && bits.test(0) ? 1 : 0;
}

}
