// 复现 4：make_shared 的就地构造用未限定的 placement new，命中类的 operator new
#include <cxx14/smart_ptr/smart_ptr.hpp>
struct A
{
  void *
  operator new(size_t n)
  {
    (void)n;
    return new char[sizeof(A)];
  }
  void
  operator delete(void *p, size_t)
  {
    delete[] (char *)p;
  }
};
int
main()
{
  cxx14::shared_ptr<A> p = cxx14::make_shared<A>();
  return p.get() != 0 ? 0 : 1;
}
