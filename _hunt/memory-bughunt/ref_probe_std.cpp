// 对照：同样的非 const 左值引用构造在 C++14 std::allocator_traits 下可编译并绑定原对象。
#include <memory>
#include <cstdio>
#include <new>
struct MinimalAlloc
{
  typedef int value_type;
  int* allocate(std::size_t n) { return static_cast<int*>(::operator new(n * sizeof(int))); }
  void deallocate(int* p, std::size_t) { ::operator delete(p); }
};
struct TakesRef { int& r; TakesRef(int& x) : r(x) { } };
int main()
{
  typedef std::allocator_traits<MinimalAlloc> Tr;
  MinimalAlloc a;
  int x = 5;
  TakesRef* p = static_cast<TakesRef*>(::operator new(sizeof(TakesRef)));
  Tr::construct(a, p, x);          // std: 完美转发 int&
  const bool ok = (&p->r == &x);
  Tr::destroy(a, p);
  ::operator delete(p);
  std::printf("STD_REF_PROBE ok=%d\n", ok ? 1 : 0);
  return ok ? 0 : 1;
}
