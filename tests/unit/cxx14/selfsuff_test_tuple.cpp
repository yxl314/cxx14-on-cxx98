#include <cxx14/tuple/tuple.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int tuple_probe()
{
  cxx14::tuple<int, char> values(1, 'a');
  return cxx14::get<0>(values) == 1 && cxx14::get<1>(values) == 'a'
             && cxx14::tuple_size<cxx14::tuple<int, char> >::value == 2
             ? 1 : 0;
}

}
