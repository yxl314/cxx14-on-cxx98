#include <cxx14/tuple/tuple.hpp>

struct no_default
{
  no_default() = delete;
};

int main()
{
  cxx14::tuple<no_default> t;
  (void)t;
  return 0;
}
