#include <cxx14/memory/memory.hpp>

struct move_only
{
  int v;
  move_only() : v(0) { }
  explicit move_only(int x) : v(x) { }
  move_only(const move_only &) = delete;
  move_only &operator=(const move_only &) = delete;
  move_only(move_only &&o) noexcept : v(o.v) { o.v = -1; }
  move_only &operator=(move_only &&o) noexcept
  {
    v = o.v;
    o.v = -1;
    return *this;
  }
};

void case_move_only_lvalue()
{
  cxx14::allocator<move_only> a;
  move_only *p = a.allocate(1);
  move_only x(5);
  cxx14::allocator_traits<cxx14::allocator<move_only> >::construct(a, p, x);
}
