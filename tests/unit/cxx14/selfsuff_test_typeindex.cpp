#include <cxx14/typeindex/typeindex.hpp>

#include <typeinfo>
#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int typeindex_probe()
{
  const cxx14::type_index integer_type(typeid(int));
  const cxx14::type_index integer_type_again(typeid(int));
  const cxx14::type_index character_type(typeid(char));
  return integer_type == integer_type_again
             && !(integer_type == character_type) ? 1 : 0;
}

}
