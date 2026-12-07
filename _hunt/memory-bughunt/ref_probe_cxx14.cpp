// 证据：cxx14::allocator_traits::construct / make_shared 对非 const 左值引用目标构造
// 失败（std 正常）。此 TU 期望编译失败（-DHUNT_EXPECT_FAIL 时脚本按失败计 PASS）。
#include <cxx14/memory/memory.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
struct TakesRef { int& r; TakesRef(int& x) : r(x) { } };
struct MinimalAlloc
{
  typedef int value_type;
  int* allocate(std::size_t n) { return static_cast<int*>(::operator new(n * sizeof(int))); }
  void deallocate(int* p, std::size_t) { ::operator delete(p); }
};
int main()
{
  int x = 5;
  // 1) allocator_traits::construct(a, p, x) —— std 可编译并绑定原对象
  MinimalAlloc a;
  TakesRef* p = static_cast<TakesRef*>(::operator new(sizeof(TakesRef)));
  cxx14::allocator_traits<MinimalAlloc>::construct(a, p, x);
  ::operator delete(p);
  // 2) make_shared<T>(x) —— std 可编译并绑定原对象
  cxx14::shared_ptr<TakesRef> sp = cxx14::make_shared<TakesRef>(x);
  return (&sp.get()->r == &x) ? 0 : 1;
}
