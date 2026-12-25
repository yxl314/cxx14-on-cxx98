#include <cxx14/utility/utility.hpp>

struct no_default_element
{
  explicit no_default_element(int value);
};

void neg_cxx98_pair_default_ctor_no_default_element()
{
  cxx14::pair<no_default_element, int> value;
  (void)value;
}
