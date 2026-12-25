#include <cxx14/functional/functional.hpp>

struct NegNoResult
{
  int operator()(int __x) const { return __x; }
};

int main()
{
  typedef cxx14::functional_contract::result_of<NegNoResult(int)> __res;
  typename __res::type __v = 0;
  return (int)__v;
}
