#include <cxx14/algorithm/algorithm.hpp>
#include <list>

int main()
{
  std::list<int> values(3, 1);
  cxx14::nth_element(values.begin(), values.begin(), values.end());
  return 0;
}
