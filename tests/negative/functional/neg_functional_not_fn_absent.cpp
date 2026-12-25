#include <cxx14/functional/functional.hpp>

struct NegLess
{
  bool operator()(int __a, int __b) const { return __a < __b; }
};

int main()
{
  NegLess __less;
  bool __r = cxx14::not_fn(__less)(1, 2);
  return __r ? 0 : 1;
}
