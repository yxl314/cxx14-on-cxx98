// 复现 1：shared_ptr 的 operator< 未走 std::less，导致 std::less<T*> 定制被绕过
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <functional>
struct A
{
};
namespace std
{
template <>
struct less<A *> : binary_function<A *, A *, bool>
{
  static int count;
  bool
  operator()(A *l, A *r)
  {
    ++count;
    return l < r;
  }
};
int less<A *>::count = 0;
}
int
main()
{
  cxx14::shared_ptr<A> p1, p2;
  (void)(p1 < p2); // 期望通过 std::less<A*> 比较，count 应为 1
  return std::less<A *>::count == 1 ? 0 : 1;
}
