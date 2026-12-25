#include <cxx14/tuple/tuple.hpp>

void case_ref_from_rvalue()
{
  cxx14::tuple<int &> t(1);
  (void)t;
}
