#include <cxx14/tuple/tuple.hpp>

void case_compare_arity_mismatch()
{
  cxx14::tuple<int, char, int> a(1, 'x', 2);
  cxx14::tuple<int, char, int, int> b(1, 'x', 2, 9);
  (void)(a == b);
  (void)(a != b);
  (void)(a < b);
  (void)(a > b);
  (void)(a <= b);
  (void)(a >= b);
}
