#include <cxx14/tuple/tuple.hpp>

void case_fwd_rvalue()
{
  (void)cxx14::forward_as_tuple(1);
}
