#include <cxx14/tuple/tuple.hpp>

int main()
{
  cxx14::tuple<int> t(1, {});
  (void)t;
  return 0;
}
