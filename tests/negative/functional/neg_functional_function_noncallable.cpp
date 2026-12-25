#include <cxx14/functional/functional.hpp>

struct NegVoid0
{
  void operator()() const {}
};

int main()
{
  cxx14::function<int(int)> __f((NegVoid0()));
  return __f ? 1 : 0;
}
