#include <cxx14/functional/functional.hpp>

struct NegWidget
{
  int add(int __a, int __b) const { return __a + __b; }
};

int main()
{
  NegWidget __w;
  int __r = cxx14::invoke(&NegWidget::add, __w);
  return __r;
}
