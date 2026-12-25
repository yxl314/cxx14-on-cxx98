#include <cxx14/algorithm/algorithm.hpp>
#include <list>

int main()
{
  std::list<int> values(3, 1);
  cxx14::stable_sort(values.begin(), values.end());
  return 0;
}
