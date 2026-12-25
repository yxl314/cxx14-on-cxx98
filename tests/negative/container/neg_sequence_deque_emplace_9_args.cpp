#include <cxx14/container/container.hpp>

struct Nine
{
  Nine(int, int, int, int, int, int, int, int, int) { }
};

int main()
{
  cxx14::deque<Nine> values;
  values.emplace(values.begin(), 1, 2, 3, 4, 5, 6, 7, 8, 9);
  return 0;
}
