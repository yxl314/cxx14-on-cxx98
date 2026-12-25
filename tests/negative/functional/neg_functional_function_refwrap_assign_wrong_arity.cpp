#include <cxx14/functional/functional.hpp>

struct NegNullaryCallable
{
  typedef int result_type;
  int operator()() const { return 1; }
};

int main()
{
  cxx14::function<int(int)> __f;
  NegNullaryCallable __n;
  __f = cxx14::ref(__n);
  return __f ? 1 : 0;
}
