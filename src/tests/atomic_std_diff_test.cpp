// C++14 差分测试：cxx14::atomic（task-40 按 GCC 6.4 <atomic> 源改造）与真实
// std::atomic 的可观察语义对照。
//
// 运行方式（el6 g++-9，必须 -std=c++14 或更高）：
//   /usr/local/bin/g++-9 -std=c++14 -pedantic-errors -Wall -Wextra -pthread
//       -I src/include -o /tmp/t src/tests/atomic_std_diff_test.cpp && /tmp/t
//
// 在 -std=c++98（CI 门禁的默认档）下，本文件退化为"跳过"（本库是 C++98 库，
// 真实 std::atomic 不可用），因此不影响 el6_ci 的 54+ 自测。
#include <cxx14/atomic/atomic.hpp>

#include <cstdio>

#if __cplusplus >= 201103L && defined(__GNUC__) && (__GNUC__ >= 4 || defined(__clang__))
# include <atomic>
# define CXX14_HAVE_STD_ATOMIC_DIFF 1
#else
# define CXX14_HAVE_STD_ATOMIC_DIFF 0
#endif

namespace
{
#if CXX14_HAVE_STD_ATOMIC_DIFF
int g_checks = 0;
int g_fails = 0;

#define CHECK(cond)                                                            \
  do                                                                           \
    {                                                                          \
      ++g_checks;                                                              \
      if (!(cond))                                                             \
        {                                                                      \
          std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);           \
          ++g_fails;                                                           \
        }                                                                      \
    }                                                                          \
  while (0)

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

int
main()
{
#if CXX14_HAVE_STD_ATOMIC_DIFF
  // 1) 整型全套成员语义
  {
    Trace ours = run_int_script<cxx14::atomic<int> >();
    Trace theirs = run_int_script<std::atomic<int> >();
    CHECK(ours == theirs);
  }

  // 2) 指针特化
  {
    Trace ours = run_pointer_script<cxx14::atomic<int *> >();
    Trace theirs = run_pointer_script<std::atomic<int *> >();
    CHECK(ours == theirs);
  }

  // 3) atomic_flag
  {
    Trace ours = run_flag_script<cxx14::atomic_flag>();
    Trace theirs = run_flag_script<std::atomic_flag>();
    CHECK(ours == theirs);
  }

  // 4) 内存序枚举取值一致（自由函数互操作的前提）
  CHECK((int)cxx14::memory_order_relaxed == (int)std::memory_order_relaxed);
  CHECK((int)cxx14::memory_order_consume == (int)std::memory_order_consume);
  CHECK((int)cxx14::memory_order_acquire == (int)std::memory_order_acquire);
  CHECK((int)cxx14::memory_order_release == (int)std::memory_order_release);
  CHECK((int)cxx14::memory_order_acq_rel == (int)std::memory_order_acq_rel);
  CHECK((int)cxx14::memory_order_seq_cst == (int)std::memory_order_seq_cst);

  // 5) 自由函数语义
  {
    cxx14::atomic<int> a(1);
    std::atomic<int> b(1);
    CHECK(cxx14::atomic_fetch_add(&a, 5) == std::atomic_fetch_add(&b, 5));
    CHECK(cxx14::atomic_load(&a) == std::atomic_load(&b));
    int ea = 6, eb = 6;
    CHECK(cxx14::atomic_compare_exchange_strong(&a, &ea, 9)
          == std::atomic_compare_exchange_strong(&b, &eb, 9));
    CHECK(cxx14::atomic_load(&a) == std::atomic_load(&b));

    cxx14::atomic<int *> pa(0);
    std::atomic<int *> pb(0);
    CHECK((cxx14::atomic_fetch_add(&pa, 0) == std::atomic_fetch_add(&pb, 0)));
  }

  // 6) bool 特化（无 fetch_*/++/--，只有 load/store/exchange/CAS）
  {
    cxx14::atomic<bool> a(true);
    std::atomic<bool> b(true);
    CHECK(a.load() == b.load());
    a.store(false);
    b.store(false);
    CHECK(a.load() == b.load());
    CHECK(a.exchange(true) == b.exchange(true));
    bool ea = true, eb = true;
    CHECK(a.compare_exchange_strong(ea, false)
          == b.compare_exchange_strong(eb, false));
    CHECK(a.load() == b.load());
  }

  // 7) 栅栏编译+无副作用
  cxx14::atomic_thread_fence(cxx14::memory_order_seq_cst);
  std::atomic_thread_fence(std::memory_order_seq_cst);
  cxx14::atomic_signal_fence(cxx14::memory_order_seq_cst);
  std::atomic_signal_fence(std::memory_order_seq_cst);
  CHECK(cxx14::kill_dependency(3) == std::kill_dependency(3));

  std::printf("== atomic_std_diff_test: %d checks, %d failures ==\n", g_checks,
              g_fails);
  return g_fails ? 1 : 0;
#else
  std::printf("== atomic_std_diff_test: SKIP（需要 C++11+ 与真实 std::atomic） ==\n");
  return 0; // C++98 档跳过；C++98 语义覆盖由 atomic_gcc_source_test 承担
#endif
}
