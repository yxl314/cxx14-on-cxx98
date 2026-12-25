#include <cxx14/concurrency/concurrency.hpp>

cxx14::launch make_launch()
{
  return 1;
}

int main()
{
  return static_cast<int>(make_launch());
}
