#include <cxx14/utility/utility.hpp>

struct explicit_default_element
{
  explicit explicit_default_element() : value(0) {}
  int value;
};

void neg_cxx14_pair_default_ctor_explicit_element_copy_list()
{
  cxx14::pair<explicit_default_element, int> value = {};
  (void)value;
}
