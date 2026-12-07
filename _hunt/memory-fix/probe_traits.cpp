#include <cxx14/memory/memory.hpp>
#include <cstdio>

struct TakesRef { explicit TakesRef(int& v) : r(v) {} int& r; };
struct TakesVolRef { explicit TakesVolRef(volatile int& v) : r(v) {} volatile int& r; };
struct TwoRefs { TwoRefs(int& a, int& b) : x(a), y(b) {} int& x; int& y; };
struct MixedRefs { MixedRefs(int& a, const int& b) : x(a), y(b) {} int& x; const int& y; };

int main()
{
  int x = 7, y = 8;
  cxx14::allocator<TakesRef> a;
  TakesRef* p = a.allocate(1);
  cxx14::allocator_traits<cxx14::allocator<TakesRef> >::construct(a, p, x);
  int ok1 = (&p->r == &x);
  cxx14::allocator_traits<cxx14::allocator<TakesRef> >::destroy(a, p);
  a.deallocate(p, 1);

  volatile int vx = 9;
  cxx14::allocator<TakesVolRef> av;
  TakesVolRef* pv = av.allocate(1);
  cxx14::allocator_traits<cxx14::allocator<TakesVolRef> >::construct(av, pv, vx);
  int ok2 = (&pv->r == &vx);
  cxx14::allocator_traits<cxx14::allocator<TakesVolRef> >::destroy(av, pv);
  av.deallocate(pv, 1);

  cxx14::allocator<TwoRefs> a2;
  TwoRefs* p2 = a2.allocate(1);
  cxx14::allocator_traits<cxx14::allocator<TwoRefs> >::construct(a2, p2, x, y);
  int ok3 = (&p2->x == &x && &p2->y == &y);
  cxx14::allocator_traits<cxx14::allocator<TwoRefs> >::destroy(a2, p2);
  a2.deallocate(p2, 1);

  cxx14::allocator<MixedRefs> a3;
  MixedRefs* p3 = a3.allocate(1);
  cxx14::allocator_traits<cxx14::allocator<MixedRefs> >::construct(a3, p3, x, y);
  int ok4 = (&p3->x == &x && &p3->y == &y);
  cxx14::allocator_traits<cxx14::allocator<MixedRefs> >::destroy(a3, p3);
  a3.deallocate(p3, 1);

  printf("traits %d %d %d %d\n", ok1, ok2, ok3, ok4);
  return !(ok1 && ok2 && ok3 && ok4);
}
