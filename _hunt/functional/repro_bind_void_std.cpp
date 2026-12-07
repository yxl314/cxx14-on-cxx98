#include <functional>
struct F { typedef int result_type; int operator()(int x) const { return x; } };
int main()
{
  std::function<void(int)> f = std::bind<void>(F(), std::placeholders::_1);
  f(1);
  return 0;
}
