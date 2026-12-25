#include <cxx14/functional/functional.hpp>

struct NegWidget
{
  int add(int __a, int __b) const { return __a + __b; }
};

int main()
{
  NegWidget __w;
  int __a = 1;
  int __r = cxx14::mem_fn(&NegWidget::add)(__w, __a);
  return __r;
}
