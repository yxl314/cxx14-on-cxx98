#include <cxx14/functional/functional.hpp>
struct F { typedef int result_type; int operator()(int x) const { return x; } };
int main()
{
  cxx14::function<void(int)> f = cxx14::bind<void>(F(), cxx14::placeholders::_1);
  f(1);
  return 0;
}
