// align_test.cpp —— in_place 的存储对齐检查（测试侧 storage 联合 + 超对齐类型）
// 仅被测侧（cxx14）：vtest::storage<T> 定义在 tests/unit/variadic/oracle 下。
#include <cstdio>
#include <cstddef>
#include <new>
#include <cxx14/cxx14.hpp>
#include "variadic_test_util.hpp"

int main()
{
  int fails = 0;
  printf("alignof(storage<long double>)=%ld alignof(long double)=%ld\n",
         (long)__alignof__(vtest::storage<long double>),
         (long)__alignof__(long double));
  printf("alignof(storage<Target-like 8>)=%ld\n", (long)__alignof__(vtest::storage<double>));
  // 1) vtest::storage<long double> 的对齐（union 仅含 double/void*/long/bool + char 数组）
  {
    vtest::storage<long double> s;
    typedef long double LD;
    LD *p = ::new (static_cast<void *>(&s)) LD(1.5L);
    std::size_t addr = reinterpret_cast<std::size_t>(p);
    std::size_t al = sizeof(LD);
    printf("storage<long double>: addr%%%zu=%zu (expect 0)\n", al, addr % al);
    if (addr % al != 0)
      ++fails;
    p->~LD();
  }
  // 2) 普通类型（int/double）不误报
  {
    typedef double D;
    vtest::storage<D> s;
    D *p = ::new (static_cast<void *>(&s)) D(2.5);
    printf("storage<double>: addr%%8=%zu\n",
           reinterpret_cast<std::size_t>(p) % sizeof(D));
    p->~D();
  }
  printf("SUMMARY fail=%d\n", fails);
  return fails ? 1 : 0;
}
