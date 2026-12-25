#include <cxx14/container/container.hpp>

int main()
{
  cxx14::unordered_set<int> s;
  return s.contains(1) ? 1 : 0;
}
