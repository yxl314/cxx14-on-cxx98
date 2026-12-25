#include <cxx14/tuple/tuple.hpp>

void case_element_oob()
{
  typedef cxx14::tuple<int> T;
  typedef cxx14::tuple_element<3, T>::type bad;
  (void)sizeof(bad);
}
