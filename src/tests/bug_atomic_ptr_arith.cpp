// 回归测试：atomic<T*> 指针算术的“合法/非法”边界（bug 修复 #1）。
//
// 背景：GCC 把“函数指针算术”当 GNU 扩展只给 -Wpointer-arith 警告而不报错，
// 因此 atomic<void (*)()>::fetch_add / ++ / += 等原先在 GCC 上能编译通过，
// 违反 C++14 [atomics.types.pointer]（T* + n 仅对完整对象类型合法）。
// 修复：detail::is_complete_object_type 用 sizeof 的 SFINAE 探测，在
// add_offset 的 static_check 处拒绝 void / 函数 / 不完整类型。
// 本文件覆盖“应当合法”的一面；非法面见
// src/tests/negative/neg_atomic_ptr_*.cpp。

#include <cxx14/atomic/atomic.hpp>
#include <cstdio>

namespace
{
int g_checks = 0;
int g_fails = 0;
#define CHECK(cond)                                                            \
  do                                                                           \
    {                                                                          \
      ++g_checks;                                                              \
      if (!(cond))                                                             \
        {                                                                      \
          std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
          ++g_fails;                                                           \
        }                                                                      \
    }                                                                          \
  while (0)

int
target(int x)
{
  return x + 1;
}

struct Incomplete; // 只用于指针：load/store/CAS 合法，算术非法（负向用例）
} // namespace

int
main()
{
  // 1) 完整对象类型：指针算术全部合法，负偏移/回退正确
  {
    static int arr[16];
    for (int i = 0; i < 16; ++i)
      arr[i] = i;
    cxx14::atomic<int *> p(&arr[8]);
    CHECK(p.load() == &arr[8]);
    CHECK(p.fetch_add(3) == &arr[8]);
    CHECK(p.load() == &arr[11]);
    CHECK(p.fetch_sub(5) == &arr[11]);
    CHECK(p.load() == &arr[6]);
    CHECK(p.fetch_add(-2) == &arr[6]);
    CHECK(p.load() == &arr[4]);
    CHECK((p += 2) == &arr[6]);
    CHECK((p -= 3) == &arr[3]);
    CHECK(++p == &arr[4]);
    CHECK(p-- == &arr[4]);
    CHECK(p.load() == &arr[3]);
    CHECK(p.fetch_sub(0) == &arr[3]);
    CHECK(p.load() == &arr[3]);
  }

  // 2) 数组元素指针：T = int[3] 是完整对象类型，算术合法（按元素缩放）
  {
    static int arr[4][3];
    cxx14::atomic<int (*)[3]> p(&arr[0]);
    CHECK(p.fetch_add(2) == &arr[0]);
    CHECK(p.load() == &arr[2]);
    CHECK(p.fetch_sub(1) == &arr[2]);
    CHECK(p.load() == &arr[1]);
  }

  // 3) 函数指针：load/store/exchange/CAS 合法（函数指针是 trivially copyable）
  {
    int (*fp)(int) = &target;
    cxx14::atomic<int (*)(int)> a(fp);
    CHECK(a.load() == &target);
    CHECK(a.exchange(static_cast<int (*)(int)>(0)) == &target);
    CHECK(a.load() == 0);
    a.store(fp);
    CHECK(a.load() == fp);
    int (*expected)(int) = fp;
    CHECK(a.compare_exchange_strong(expected, static_cast<int (*)(int)>(0)));
    CHECK(a.load() == 0);
    CHECK(!a.compare_exchange_strong(expected, fp)); // expected 更新为当前值 0
    CHECK(expected == 0);
  }

  // 4) 不完整类型指针：load/store/CAS 合法（不需要 sizeof(T)）
  {
    cxx14::atomic<Incomplete *> a(static_cast<Incomplete *>(0));
    CHECK(a.load() == 0);
    Incomplete *expected = 0;
    CHECK(a.compare_exchange_strong(expected, static_cast<Incomplete *>(0)));
    CHECK(a.exchange(static_cast<Incomplete *>(0)) == 0);
  }

  // 5) 空指针算术：空指针 + 0 合法（无未定义行为）
  {
    cxx14::atomic<int *> p(static_cast<int *>(0));
    CHECK(p.fetch_add(0) == 0);
    CHECK(p.load() == 0);
    CHECK(p.fetch_sub(0) == 0);
    CHECK(p.load() == 0);
  }

  // 6) const 元素类型的指针算术（const int*）
  {
    static int arr[4];
    cxx14::atomic<const int *> p(&arr[0]);
    CHECK(p.fetch_add(1) == &arr[0]);
    CHECK(p.load() == &arr[1]);
  }

  std::printf(
    "== bug_atomic_ptr_arith: %d checks, %d failures ==\n", g_checks, g_fails);
  return g_fails ? 1 : 0;
}
