#include <cxx14/cxx14.hpp>

struct umbrella_neg_override_system_error : cxx14::system_error
{
  int what() const noexcept override
  { return 0; }
};
