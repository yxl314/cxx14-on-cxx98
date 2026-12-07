// 对照探针（宿主 std，C++14）：std::allocator_traits::construct / std::make_shared /
// std::allocate_shared 对 T(int&)/T(volatile int&) 的引用保真行为。
#include <memory>
#include <cstdio>

struct TakesRef { explicit TakesRef(int& v) : r(v) {} int& r; };
struct TakesVolRef { explicit TakesVolRef(volatile int& v) : r(v) {} volatile int& r; };

int main()
{
  int fails = 0;
  int x = 7;
  {
    std::allocator<TakesRef> a;
    TakesRef* p = a.allocate(1);
    std::allocator_traits<std::allocator<TakesRef> >::construct(a, p, x);
    if (&p->r != &x) { std::printf("FAIL traits int&\n"); ++fails; }
    std::allocator_traits<std::allocator<TakesRef> >::destroy(a, p);
    a.deallocate(p, 1);
  }
  {
    volatile int vx = 9;
    std::allocator<TakesVolRef> a;
    TakesVolRef* p = a.allocate(1);
    std::allocator_traits<std::allocator<TakesVolRef> >::construct(a, p, vx);
    if (&p->r != &vx) { std::printf("FAIL traits volatile int&\n"); ++fails; }
    std::allocator_traits<std::allocator<TakesVolRef> >::destroy(a, p);
    a.deallocate(p, 1);
  }
  {
    std::shared_ptr<TakesRef> sp = std::make_shared<TakesRef>(x);
    if (&sp->r != &x) { std::printf("FAIL std::make_shared int&\n"); ++fails; }
    std::allocator<TakesRef> a;
    std::shared_ptr<TakesRef> ap = std::allocate_shared<TakesRef>(a, x);
    if (&ap->r != &x) { std::printf("FAIL std::allocate_shared int&\n"); ++fails; }
  }
  {
    volatile int vx = 9;
    std::shared_ptr<TakesVolRef> sp = std::make_shared<TakesVolRef>(vx);
    if (&sp->r != &vx) { std::printf("FAIL std::make_shared volatile int&\n"); ++fails; }
  }
  std::printf("std14 ref_probe fails=%d\n", fails);
  return fails != 0;
}
