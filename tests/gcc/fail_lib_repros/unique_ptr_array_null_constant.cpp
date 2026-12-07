// 复现 5：unique_ptr<T[]> 的构造函数不接受空指针常量 0（模板 Ctor 的 SFINAE
// 太严）
#include <cxx14/smart_ptr/smart_ptr.hpp>
void
vdel(int *p)
{
  delete[] p;
}
int
main()
{
  cxx14::unique_ptr<int[], void (*)(int *)> p(0,
                                              vdel); // nullptr 经适配后就是 0
  return p.get() == 0 ? 0 : 1;
}
