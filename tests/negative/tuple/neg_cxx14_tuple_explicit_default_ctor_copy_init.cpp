#include <cxx14/tuple/tuple.hpp>

struct explicit_default
{
  explicit explicit_default() { }
};

int main()
{
  cxx14::tuple<explicit_default> t = {};
  (void)t;
  return 0;
}
