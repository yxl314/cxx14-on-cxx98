#include <cxx14/functional/functional.hpp>

struct NegNotCallable
{
  int value;
};

int main()
{
  cxx14::function<int()> __f;
  NegNotCallable __n;
  __f = cxx14::ref(__n);
  return __f ? 1 : 0;
}
