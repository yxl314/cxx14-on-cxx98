#include <cxx14/utility/utility.hpp>

struct no_default_element {
  explicit no_default_element(int value) : value(value) {}
  int value;
};

void neg_utility_thread_local_no_default_ctor()
{
  thread_local cxx14::pair<no_default_element, int> value;
  (void)value;
}
