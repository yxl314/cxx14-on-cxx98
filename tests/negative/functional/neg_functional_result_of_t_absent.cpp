#include <cxx14/functional/functional.hpp>

struct NegResultFunctor
{
  typedef int result_type;
  int operator()() const { return 0; }
};

int main()
{
  typedef cxx14::result_of_t<NegResultFunctor()> __res;
  __res::type *__p = 0;
  (void)__p;
  return 0;
}
