#include <cxx14/container/container.hpp>

struct Nine
{
  Nine(int, int, int, int, int, int, int, int, int) { }
};

int main()
{
  cxx14::map<int, Nine> values;
  values.emplace(1, 2, 3, 4, 5, 6, 7, 8, 9);
  return 0;
}
