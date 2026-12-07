// shared_ptr<T[]> 边界（C++14 标准形态不提供，本库 B3 实现细节：裸数组指针 delete[]）
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cstdio>
static int dtors = 0;
struct A { ~A() { ++dtors; } };
int main()
{
  int fails = 0;
  {
    cxx14::shared_ptr<int[]> p(new int[3]);
    if (!p || p.use_count() != 1) { ++fails; std::printf("FAIL ctor\n"); }
    cxx14::shared_ptr<int[]> q(p);
    if (p.use_count() != 2) { ++fails; std::printf("FAIL copy count\n"); }
    cxx14::weak_ptr<int[]> w(p);
    if (w.expired()) { ++fails; std::printf("FAIL weak\n"); }
    q.reset();
  }
  {
    cxx14::unique_ptr<A[]> u(new A[4]);
    cxx14::shared_ptr<A[]> sp(cxx14::move(u));
    if (!sp) { ++fails; std::printf("FAIL from unique\n"); }
  }
  if (dtors != 4) { ++fails; std::printf("FAIL delete[] dtors=%d\n", dtors); }
  std::printf("SUMMARY array_sp failures=%d dtors=%d\n", fails, dtors);
  return fails ? 1 : 0;
}
