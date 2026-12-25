#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>

struct Engine
{
  unsigned long operator()(unsigned long) const { return 0; }
};

int main()
{
  cxx14::vector<int> values(4, 7);
  cxx14::shuffle(values.begin(), values.end(), Engine());
  return 0;
}
