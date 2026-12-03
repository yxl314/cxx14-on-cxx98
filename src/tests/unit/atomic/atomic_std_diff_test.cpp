// C++14 差分测试：cxx14::atomic（task-40 按 GCC 6.4 <atomic> 源改造）与真实
// std::atomic 的可观察语义对照。
//
// T1 单序政策（task-54）：cxx14::atomic **不再提供** memory_order 枚举、order
// 形参、*_explicit 家族与栅栏（有意偏离标准，见 docs/cxx14差分-04-并发套件.md
// D20–D27）。因此本差分只比对「默认操作」的可观察语义：本库默认 = seq_cst，
// 与 std::atomic 的默认操作同义；带序接口无法也不应做逐项对照。
//
// 运行方式（el6 g++-9，必须 -std=c++14 或更高）：
//   /usr/local/bin/g++-9 -std=c++14 -pedantic-errors -Wall -Wextra -pthread
//       -I src/include -o /tmp/t src/tests/unit/atomic/atomic_std_diff_test.cpp && /tmp/t
//
// 本文件在两种标准档下都必须真实执行（零容忍：不存在“跳过即通过”）：
//   * C++11+（开发机手动/差分档）：与真实 std::atomic 做逐项可观察语义对照；
//   * C++98（CI/matrix 默认档，本库主口径）：真实 std::atomic 不可用，改为对
//     cxx14::atomic 的默认（seq_cst）操作做确定性语义断言——同样会真实执行，
//     不得打印跳过后返回 0 来充当通过。
#include <gtest/gtest.h>
#include <cxx14/atomic/atomic.hpp>

#if __cplusplus >= 201103L && defined(__GNUC__) && (__GNUC__ >= 4 || defined(__clang__))
# include <atomic>
# define CXX14_HAVE_STD_ATOMIC_DIFF 1
#else
# define CXX14_HAVE_STD_ATOMIC_DIFF 0
#endif

namespace
{
#if CXX14_HAVE_STD_ATOMIC_DIFF

// ---------------------------------------------------------------------------
// 同一份操作脚本跑两遍：一遍在 cxx14::atomic，一遍在 std::atomic，逐项比对。
// ---------------------------------------------------------------------------
struct Trace
{
  int v[32];
  int n;
  Trace() : n(0) { }
  void push(int x) { if (n < 32) v[n++] = x; }
  bool operator==(const Trace &o) const
  {
    if (n != o.n)
      return false;
    for (int i = 0; i < n; ++i)
      if (v[i] != o.v[i])
        return false;
    return true;
  }
};

template <typename A>
Trace
run_int_script()
{
  Trace t;
  A a(5);
  t.push(a.load());
  a.store(10);
  t.push(a.load());
  t.push(a.exchange(20));
  t.push(a.load());

  int e = 20;
  t.push(a.compare_exchange_strong(e, 30));
  t.push(a.load());
  e = 999;
  t.push(a.compare_exchange_strong(e, 40));
  t.push(e);            // 失败写回
  t.push(a.load());

  e = 30;
  t.push(a.compare_exchange_weak(e, 31));
  t.push(a.load());

  t.push(a.fetch_add(4));
  t.push(a.fetch_sub(2));
  t.push(a.fetch_and(0x3F));
  t.push(a.fetch_or(0x40));
  t.push(a.fetch_xor(0x01));
  t.push(a.load());

  t.push(++a);          // 前加返回新值
  t.push(a--);          // 后减返回旧值
  t.push((a += 3));
  t.push((a -= 1));
  t.push((a &= 0xFF));
  t.push((a |= 0x100));
  t.push((a ^= 0x0F));
  t.push(a.load());

  t.push(a.is_lock_free() ? 1 : 0);
  return t;
}

template <typename A>
Trace
run_pointer_script()
{
  static int arr[8];
  Trace t;
  A p(&arr[0]);
  t.push((int)(p.load() - &arr[0]));
  t.push((int)(p.fetch_add(2) - &arr[0]));
  t.push((int)(p.load() - &arr[0]));
  t.push((int)(++p - &arr[0]));
  t.push((int)(p-- - &arr[0]));
  t.push((int)(p.load() - &arr[0]));
  t.push((int)((p += 3) - &arr[0]));
  t.push((int)((p -= 1) - &arr[0]));
  t.push((int)(p.fetch_sub(1) - &arr[0]));
  t.push((int)(p.load() - &arr[0]));
  int *e = &arr[5];
  t.push(p.compare_exchange_strong(e, &arr[6]));
  t.push((int)(p.load() - &arr[0]));
  t.push(p.is_lock_free() ? 1 : 0);
  return t;
}

template <typename A>
Trace
run_flag_script()
{
  Trace t;
  A f; // std::atomic_flag 默认未初始化；两库都按"先 clear"使用
  f.clear();
  t.push(f.test_and_set() ? 1 : 0);
  t.push(f.test_and_set() ? 1 : 0);
  f.clear();
  t.push(f.test_and_set() ? 1 : 0);
  f.clear();
  t.push(f.test_and_set() ? 1 : 0);
  f.clear();
  t.push(f.test_and_set() ? 1 : 0);
  return t;
}

#endif // CXX14_HAVE_STD_ATOMIC_DIFF
} // namespace

TEST(AtomicStdDiff, main_cases)
{

#if CXX14_HAVE_STD_ATOMIC_DIFF
  // 1) 整型全套成员语义
  {
    Trace ours = run_int_script<cxx14::atomic<int> >();
    Trace theirs = run_int_script<std::atomic<int> >();
    EXPECT_TRUE(ours == theirs);
  }

  // 2) 指针特化
  {
    Trace ours = run_pointer_script<cxx14::atomic<int *> >();
    Trace theirs = run_pointer_script<std::atomic<int *> >();
    EXPECT_TRUE(ours == theirs);
  }

  // 3) atomic_flag
  {
    Trace ours = run_flag_script<cxx14::atomic_flag>();
    Trace theirs = run_flag_script<std::atomic_flag>();
    EXPECT_TRUE(ours == theirs);
  }

  // 4) 自由函数语义
  {
    cxx14::atomic<int> a(1);
    std::atomic<int> b(1);
    EXPECT_TRUE(cxx14::atomic_fetch_add(&a, 5) == std::atomic_fetch_add(&b, 5));
    EXPECT_TRUE(cxx14::atomic_load(&a) == std::atomic_load(&b));
    int ea = 6, eb = 6;
    EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&a, &ea, 9)
          == std::atomic_compare_exchange_strong(&b, &eb, 9));
    EXPECT_TRUE(cxx14::atomic_load(&a) == std::atomic_load(&b));

    cxx14::atomic<int *> pa(0);
    std::atomic<int *> pb(0);
    EXPECT_TRUE((cxx14::atomic_fetch_add(&pa, 0) == std::atomic_fetch_add(&pb, 0)));
  }

  // 5) bool 特化（无 fetch_*/++/--，只有 load/store/exchange/CAS）
  {
    cxx14::atomic<bool> a(true);
    std::atomic<bool> b(true);
    EXPECT_TRUE(a.load() == b.load());
    a.store(false);
    b.store(false);
    EXPECT_TRUE(a.load() == b.load());
    EXPECT_TRUE(a.exchange(true) == b.exchange(true));
    bool ea = true, eb = true;
    EXPECT_TRUE(a.compare_exchange_strong(ea, false)
          == b.compare_exchange_strong(eb, false));
    EXPECT_TRUE(a.load() == b.load());
  }

  // 6) kill_dependency 属 C 类不提供（只配合 memory_order_consume 有意义，
  //    本库不提供 consume 与强序 API），不做差分。

#else
  // -----------------------------------------------------------------------
  // C++98 口径：无真实 std::atomic 可差分，改为对 cxx14::atomic 默认操作做
  // 确定性语义断言（单线程、无内存序参数）。任何一条失败都是真实缺陷。
  // -----------------------------------------------------------------------

  // 1) 整型语义：load/store/exchange/CAS/fetch_*/复合赋值
  {
    cxx14::atomic<int> a(5);
    EXPECT_TRUE(a.load() == 5);
    a.store(10);
    EXPECT_TRUE(a.load() == 10);
    EXPECT_TRUE(a.exchange(20) == 10);
    EXPECT_TRUE(a.load() == 20);

    int e = 20;
    EXPECT_TRUE(a.compare_exchange_strong(e, 30) == true);
    EXPECT_TRUE(a.load() == 30);
    e = 999;
    EXPECT_TRUE(a.compare_exchange_strong(e, 40) == false);
    EXPECT_TRUE(e == 30);          // 失败时 expected 写回当前值
    EXPECT_TRUE(a.load() == 30);

    EXPECT_TRUE(a.fetch_add(4) == 30);
    EXPECT_TRUE(a.load() == 34);
    EXPECT_TRUE(a.fetch_sub(2) == 34);
    EXPECT_TRUE(a.load() == 32);
    EXPECT_TRUE(a.fetch_and(0x3F) == 32);
    EXPECT_TRUE(a.load() == 32);
    EXPECT_TRUE(a.fetch_or(0x40) == 32);
    EXPECT_TRUE(a.load() == 96);
    EXPECT_TRUE(a.fetch_xor(0x01) == 96);
    EXPECT_TRUE(a.load() == 97);

    EXPECT_TRUE(++a == 98);
    EXPECT_TRUE(a.load() == 98);
    EXPECT_TRUE(a-- == 98);
    EXPECT_TRUE(a.load() == 97);
    EXPECT_TRUE((a += 3) == 100);
    EXPECT_TRUE(a.load() == 100);
    EXPECT_TRUE((a -= 1) == 99);
    EXPECT_TRUE((a &= 0xFF) == 99);
    EXPECT_TRUE((a |= 0x100) == 355);
    EXPECT_TRUE((a ^= 0x0F) == 364);
    EXPECT_TRUE(a.load() == 364);
  }

  // 2) 指针特化：地址运算与返回旧值语义
  {
    static int arr[8];
    cxx14::atomic<int *> p(&arr[0]);
    EXPECT_TRUE(p.load() == &arr[0]);
    EXPECT_TRUE(p.fetch_add(2) == &arr[0]);
    EXPECT_TRUE(p.load() == &arr[2]);
    EXPECT_TRUE(++p == &arr[3]);
    EXPECT_TRUE(p-- == &arr[3]);
    EXPECT_TRUE(p.load() == &arr[2]);
    EXPECT_TRUE((p += 3) == &arr[5]);
    EXPECT_TRUE((p -= 1) == &arr[4]);
    EXPECT_TRUE(p.fetch_sub(1) == &arr[4]);
    EXPECT_TRUE(p.load() == &arr[3]);
    int *ep = &arr[5];
    EXPECT_TRUE(p.compare_exchange_strong(ep, &arr[6]) == false);
    EXPECT_TRUE(ep == &arr[3]);
    EXPECT_TRUE(p.load() == &arr[3]);
  }

  // 3) atomic_flag：clear / test_and_set
  {
    cxx14::atomic_flag f;
    f.clear();
    EXPECT_TRUE(f.test_and_set() == false);
    EXPECT_TRUE(f.test_and_set() == true);
    f.clear();
    EXPECT_TRUE(f.test_and_set() == false);
  }

  // 4) 自由函数语义
  {
    cxx14::atomic<int> a(1);
    EXPECT_TRUE(cxx14::atomic_fetch_add(&a, 5) == 1);
    EXPECT_TRUE(cxx14::atomic_load(&a) == 6);
    int e = 6;
    EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&a, &e, 9) == true);
    EXPECT_TRUE(cxx14::atomic_load(&a) == 9);
  }

  // 5) bool 特化
  {
    cxx14::atomic<bool> a(true);
    EXPECT_TRUE(a.load() == true);
    a.store(false);
    EXPECT_TRUE(a.load() == false);
    EXPECT_TRUE(a.exchange(true) == false);
    bool e = true;
    EXPECT_TRUE(a.compare_exchange_strong(e, false) == true);
    EXPECT_TRUE(a.load() == false);
  }
#endif

}

