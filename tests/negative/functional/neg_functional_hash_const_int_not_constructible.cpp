#include <cxx14/functional/functional.hpp>

int main()
{
  cxx14::hash<const int> __h;
  return static_cast<int>(__h(1));
}
