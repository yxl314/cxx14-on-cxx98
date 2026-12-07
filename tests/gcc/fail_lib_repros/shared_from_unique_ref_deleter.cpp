// 复现 3：shared_ptr 从带引用删除器的 unique_ptr 构造时形成“引用的引用”
#include <cxx14/smart_ptr/smart_ptr.hpp>
struct A
{
};
struct D
{
  int count;
  void
  operator()(A *p)
  {
    delete p;
    ++count;
  }
};
int
main()
{
  D d = D();
  cxx14::unique_ptr<A, D &> up(new A, d);
  cxx14::shared_ptr<A> sp(cxx14::move(up));
  return sp.get() != 0 ? 0 : 1;
}
