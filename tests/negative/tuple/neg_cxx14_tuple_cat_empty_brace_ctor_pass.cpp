#include <cxx14/tuple/tuple.hpp>

int main()
{
  const cxx14::tuple<int> t1(1);
  const cxx14::tuple<long> t2(2L);
  const cxx14::tuple<int, long> r = cxx14::tuple_cat(t1, t2, {});
  (void)r;
  return 0;
}
