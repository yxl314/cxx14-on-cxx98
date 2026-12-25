#include <cxx14/functional/functional.hpp>

namespace
{

struct move_only_functor
{
  typedef int result_type;
  int *p;

  explicit move_only_functor(int __v) : p(new int(__v)) {}
  ~move_only_functor() { delete p; }

  move_only_functor(const cxx14::tag<move_only_functor> &__o) : p(__o.get().p)
  {
    __o.get().p = 0;
  }
  int operator()(int __x) const { return *p + __x; }

private:
  move_only_functor(const move_only_functor &);
  move_only_functor &operator=(const move_only_functor &);
};

typedef cxx14::_Bind<move_only_functor(cxx14::_Placeholder<1>)> binder_type;

}

int main()
{
  move_only_functor __f(1);
  binder_type __b(cxx14::bind(cxx14::move(__f), cxx14::placeholders::_1));
  binder_type __b2(__b);
  (void)__b2;
  return 0;
}
