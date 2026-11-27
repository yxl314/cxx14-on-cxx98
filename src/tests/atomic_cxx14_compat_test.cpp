// src/tests/atomic_cxx14_compat_test.cpp
// cxx14/atomic/atomic.hpp 的 C++14 公开面自测 TU（纯 C++98）。
//
// 定位：与 atomic_test.cpp（原有后端/多线程/引用计数自测）互补，本文件按
// GCC 6.4 libstdc++ 的 C++14 <atomic> 公开名逐项走查：
//   1) memory_order 全部枚举值、detail 内存序转换、fence；
//   2) atomic<T> 主模板：value_type / 构造 / 隐式读写 / load/store/exchange /
//      compare_exchange_weak/strong（单序与双序）/ fetch_* / ++ -- += -= &= |=
//      ^= / is_lock_free；volatile 两套重载；
//   3) atomic<bool>（无 fetch/算符的整型特例）；
//   4) atomic<T*>：value_type/difference_type、指针 fetch_add/sub、算术算符；
//   5) 非原生平凡可拷贝类型（POD 聚合 / 枚举 / 浮点）的
//   load/store/exchange/CAS； 6) atomic_flag：默认构造、ATOMIC_FLAG_INIT
//   直接初始化、test_and_set/clear； 7) 全部原子自由函数（含 volatile 形参与
//   _explicit 族）与 kill_dependency； 8) 类型别名全表、ATOMIC_*_LOCK_FREE
//   宏、ATOMIC_VAR_INIT/ATOMIC_FLAG_INIT； 9) 编译期性质：sizeof
//   保持、value_type/difference_type 精确。
//
// 编译：g++/clang++ -std=c++98 -Wall -Wextra -pedantic -I src/include
//           src/tests/atomic_cxx14_compat_test.cpp -pthread

#include <cxx14/atomic/atomic.hpp>

#include <cstdio>

namespace
{

int g_checks = 0;
int g_failures = 0;

#define CXX14_CHECK(cond)                                                      \
  do                                                                           \
    {                                                                          \
      ++g_checks;                                                              \
      if (!(cond))                                                             \
        {                                                                      \
          std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
          ++g_failures;                                                        \
        }                                                                      \
    }                                                                          \
  while (0)

// 编译期断言（C++98）：false 档类型不完整 → sizeof 处编译失败。
template <bool B>
struct static_ok;

template <>
struct static_ok<true>
{
};

#define CXX14_STATIC_OK(cond) ((void)sizeof(::static_ok<(bool)(cond)>))

template <typename T, typename U>
struct same_type
{
  enum
  {
    value = 0
  };
};

template <typename T>
struct same_type<T, T>
{
  enum
  {
    value = 1
  };
};

// 证明某个指针是 atomic<X>* 的别名（传参即做类型推导）。
template <typename T>
bool
is_atomic_type(cxx14::atomic<T> *)
{
  return true;
}

// 非原生平凡可拷贝类型。
struct Pod
{
  int a;
  int b;
};

enum Color
{
  color_red = 1,
  color_green = 2
};

// ---------------------------------------------------------------------------
// 1. memory_order / 内部转换 / fence
// ---------------------------------------------------------------------------
void
test_memory_order()
{
  CXX14_CHECK(cxx14::memory_order_relaxed != cxx14::memory_order_consume);
  CXX14_CHECK(cxx14::memory_order_consume != cxx14::memory_order_acquire);
  CXX14_CHECK(cxx14::memory_order_acquire != cxx14::memory_order_release);
  CXX14_CHECK(cxx14::memory_order_release != cxx14::memory_order_acq_rel);
  CXX14_CHECK(cxx14::memory_order_acq_rel != cxx14::memory_order_seq_cst);

  // 内部转换：枚举值必须逐一映射到编译器 __ATOMIC_*（pre47 补齐的也一致）。
  CXX14_CHECK(cxx14::detail::to_builtin_order(cxx14::memory_order_relaxed)
              == __ATOMIC_RELAXED);
  CXX14_CHECK(cxx14::detail::to_builtin_order(cxx14::memory_order_consume)
              == __ATOMIC_CONSUME);
  CXX14_CHECK(cxx14::detail::to_builtin_order(cxx14::memory_order_acquire)
              == __ATOMIC_ACQUIRE);
  CXX14_CHECK(cxx14::detail::to_builtin_order(cxx14::memory_order_release)
              == __ATOMIC_RELEASE);
  CXX14_CHECK(cxx14::detail::to_builtin_order(cxx14::memory_order_acq_rel)
              == __ATOMIC_ACQ_REL);
  CXX14_CHECK(cxx14::detail::to_builtin_order(cxx14::memory_order_seq_cst)
              == __ATOMIC_SEQ_CST);

  // 单序 CAS 的失败序推导（C++14 [atomics.types.operations.req]）。
  CXX14_CHECK(cxx14::detail::cas_failure_order(cxx14::memory_order_acq_rel)
              == cxx14::memory_order_acquire);
  CXX14_CHECK(cxx14::detail::cas_failure_order(cxx14::memory_order_release)
              == cxx14::memory_order_relaxed);
  CXX14_CHECK(cxx14::detail::cas_failure_order(cxx14::memory_order_seq_cst)
              == cxx14::memory_order_seq_cst);

  // 六档栅栏 + 默认实参版本。
  cxx14::atomic_thread_fence(cxx14::memory_order_relaxed);
  cxx14::atomic_thread_fence(cxx14::memory_order_consume);
  cxx14::atomic_thread_fence(cxx14::memory_order_acquire);
  cxx14::atomic_thread_fence(cxx14::memory_order_release);
  cxx14::atomic_thread_fence(cxx14::memory_order_acq_rel);
  cxx14::atomic_thread_fence(cxx14::memory_order_seq_cst);
  cxx14::atomic_thread_fence();
  cxx14::atomic_signal_fence(cxx14::memory_order_seq_cst);
  cxx14::atomic_signal_fence();
}

// ---------------------------------------------------------------------------
// 2. 编译期性质：value_type / difference_type / sizeof
// ---------------------------------------------------------------------------
void
test_compile_time_properties()
{
  CXX14_STATIC_OK((same_type<cxx14::atomic<int>::value_type, int>::value));
  CXX14_STATIC_OK((same_type<cxx14::atomic<long>::value_type, long>::value));
  CXX14_STATIC_OK((same_type<cxx14::atomic<int *>::value_type, int *>::value));
  CXX14_STATIC_OK((same_type<cxx14::atomic<Pod>::value_type, Pod>::value));
  CXX14_STATIC_OK((same_type<cxx14::atomic_bool::value_type, bool>::value));

  // C++14 整型特化（非 bool）有 difference_type = value_type；指针给
  // ptrdiff_t。
  CXX14_STATIC_OK((same_type<cxx14::atomic<int>::difference_type, int>::value));
  CXX14_STATIC_OK(
    (same_type<cxx14::atomic<long>::difference_type, long>::value));
  CXX14_STATIC_OK((same_type<cxx14::atomic_llong::difference_type,
                             cxx14::atomic_llong::value_type>::value));
  CXX14_STATIC_OK(
    (same_type<cxx14::atomic<int *>::difference_type, std::ptrdiff_t>::value));

  // sizeof(atomic<T>) 必须等于 sizeof(T)（EBO 空基类不改变布局）。
  CXX14_CHECK(sizeof(cxx14::atomic<int>) == sizeof(int));
  CXX14_CHECK(sizeof(cxx14::atomic<long>) == sizeof(long));
  CXX14_CHECK(sizeof(cxx14::atomic<char>) == sizeof(char));
  CXX14_CHECK(sizeof(cxx14::atomic<int *>) == sizeof(int *));
  CXX14_CHECK(sizeof(cxx14::atomic<Pod>) == sizeof(Pod));
  CXX14_CHECK(sizeof(cxx14::atomic<double>) == sizeof(double));
  CXX14_CHECK(sizeof(cxx14::atomic_flag) >= 1);
}

// ---------------------------------------------------------------------------
// 3. atomic<int> 成员全量（含 volatile 两套重载）
// ---------------------------------------------------------------------------
void
test_atomic_int_members()
{
  cxx14::atomic<int> a; // 默认构造：本库零初始化（文档化差异）
  CXX14_CHECK(a.load() == 0);

  cxx14::atomic<int> b(7);
  CXX14_CHECK(b.load() == 7);
  CXX14_CHECK(b.is_lock_free() == b.is_lock_free());

  b.store(11);
  CXX14_CHECK(b.load() == 11);
  CXX14_CHECK(b.exchange(13) == 11);
  CXX14_CHECK(b.load() == 13);

  int expected = 1;
  CXX14_CHECK(!b.compare_exchange_strong(expected, 21));
  CXX14_CHECK(expected == 13);
  expected = 13;
  CXX14_CHECK(b.compare_exchange_strong(expected, 21));
  CXX14_CHECK(b.load() == 21);

  expected = 99;
  CXX14_CHECK(!b.compare_exchange_weak(expected, 22));
  CXX14_CHECK(expected == 21);
  expected = 21;
  CXX14_CHECK(b.compare_exchange_weak(expected, 22));
  CXX14_CHECK(b.load() == 22);

  // 双序（_explicit）形态
  expected = 22;
  CXX14_CHECK(b.compare_exchange_strong(
    expected, 23, cxx14::memory_order_acq_rel, cxx14::memory_order_acquire));
  CXX14_CHECK(b.load() == 23);
  expected = 23;
  CXX14_CHECK(b.compare_exchange_weak(
    expected, 24, cxx14::memory_order_release, cxx14::memory_order_relaxed));
  CXX14_CHECK(b.load() == 24);

  // fetch_* 返回旧值
  CXX14_CHECK(b.fetch_add(6) == 24);
  CXX14_CHECK(b.load() == 30);
  CXX14_CHECK(b.fetch_sub(4) == 30);
  CXX14_CHECK(b.load() == 26);
  CXX14_CHECK(b.fetch_and(0x1F) == 26);
  CXX14_CHECK(b.load() == (26 & 0x1F));
  CXX14_CHECK(b.fetch_or(0x40) == (26 & 0x1F));
  CXX14_CHECK(b.load() == ((26 & 0x1F) | 0x40));
  CXX14_CHECK(b.fetch_xor(0x03) == ((26 & 0x1F) | 0x40));
  CXX14_CHECK(b.load() == (((26 & 0x1F) | 0x40) ^ 0x03));

  // 复合赋值 / 前后缀 ++ --：返回新值/旧值口径与 std 一致
  CXX14_CHECK((b += 10) == b.load());
  CXX14_CHECK((b -= 5) == b.load());
  CXX14_CHECK((b &= 0x7F) == b.load());
  CXX14_CHECK((b |= 0x01) == b.load());
  CXX14_CHECK((b ^= 0x02) == b.load());
  int before = b.load();
  CXX14_CHECK(++b == before + 1);
  CXX14_CHECK(b++ == before + 1);
  CXX14_CHECK(--b == before + 1);
  CXX14_CHECK(b-- == before + 1);
  CXX14_CHECK(b.load() == before);

  // 隐式读写
  int implicit = b;
  CXX14_CHECK(implicit == before);
  b = 5;
  CXX14_CHECK(b.load() == 5);

  // 显式 memory_order 的重载
  b.store(41, cxx14::memory_order_relaxed);
  CXX14_CHECK(b.load(cxx14::memory_order_acquire) == 41);
  CXX14_CHECK(b.exchange(42, cxx14::memory_order_acq_rel) == 41);
  CXX14_CHECK(b.fetch_add(1, cxx14::memory_order_seq_cst) == 42);
  CXX14_CHECK(b.fetch_sub(1, cxx14::memory_order_seq_cst) == 43);

  // volatile 两套重载
  volatile cxx14::atomic<int> &va = b;
  CXX14_CHECK(va.load() == 42);
  va.store(50);
  CXX14_CHECK(va.load() == 50);
  CXX14_CHECK(va.exchange(51) == 50);
  int expected2 = 51;
  CXX14_CHECK(va.compare_exchange_strong(expected2, 52));
  CXX14_CHECK(va.load() == 52);
  expected2 = 52;
  CXX14_CHECK(va.compare_exchange_strong(
    expected2, 53, cxx14::memory_order_acq_rel, cxx14::memory_order_acquire));
  expected2 = 99;
  CXX14_CHECK(!va.compare_exchange_weak(expected2, 54));
  CXX14_CHECK(expected2 == 53);
  expected2 = 53;
  CXX14_CHECK(va.compare_exchange_weak(
    expected2, 54, cxx14::memory_order_acq_rel, cxx14::memory_order_relaxed));
  CXX14_CHECK(va.fetch_add(1) == 54);
  CXX14_CHECK(va.fetch_sub(1) == 55);
  CXX14_CHECK(va.fetch_and(0x3F) == 54);
  CXX14_CHECK(va.fetch_or(0x80) == (54 & 0x3F));
  CXX14_CHECK(va.fetch_xor(0x01) == ((54 & 0x3F) | 0x80));
  CXX14_CHECK((va += 2) == va.load());
  CXX14_CHECK((va -= 2) == va.load());
  CXX14_CHECK((va &= 0x7F) == va.load());
  CXX14_CHECK((va |= 0x01) == va.load());
  CXX14_CHECK((va ^= 0x01) == va.load());
  int volatile_before = va.load();
  CXX14_CHECK(++va == volatile_before + 1);
  CXX14_CHECK(va++ == volatile_before + 1);
  CXX14_CHECK(--va == volatile_before + 1);
  CXX14_CHECK(va-- == volatile_before + 1);
  CXX14_CHECK(va.load() == volatile_before);
  int volatile_implicit = va;
  CXX14_CHECK(volatile_implicit == volatile_before);
  va = 7;
  CXX14_CHECK(va.load() == 7);
  CXX14_CHECK(va.is_lock_free() == b.is_lock_free());
}

// ---------------------------------------------------------------------------
// 4. atomic<bool>：有 load/store/exchange/CAS/operator bool，没有 fetch/算符
// ---------------------------------------------------------------------------
void
test_atomic_bool()
{
  cxx14::atomic<bool> flag(false);
  CXX14_CHECK(!flag.load());
  flag.store(true);
  CXX14_CHECK(flag.load());
  CXX14_CHECK(flag.exchange(false));
  CXX14_CHECK(!flag.load());

  bool expected = false;
  CXX14_CHECK(flag.compare_exchange_strong(expected, true));
  CXX14_CHECK(flag.load());
  expected = true;
  CXX14_CHECK(flag.compare_exchange_strong(
    expected, false, cxx14::memory_order_acq_rel, cxx14::memory_order_acquire));
  CXX14_CHECK(!flag.load());
  expected = true;
  CXX14_CHECK(!flag.compare_exchange_weak(expected, true));
  CXX14_CHECK(expected == false);

  bool implicit = flag; // operator bool
  CXX14_CHECK(implicit == false);
  flag = true;
  CXX14_CHECK(flag.load() == true);

  volatile cxx14::atomic<bool> *vflag = &flag;
  CXX14_CHECK(vflag->load() == true);
  vflag->store(false);
  CXX14_CHECK(flag.load() == false);
  CXX14_CHECK(vflag->is_lock_free() == flag.is_lock_free());
}

// ---------------------------------------------------------------------------
// 5. atomic<T*> 特化
// ---------------------------------------------------------------------------
void
test_atomic_pointer_members()
{
  int values[4] = { 10, 20, 30, 40 };
  cxx14::atomic<int *> p(&values[0]);
  CXX14_CHECK(p.load() == &values[0]);
  CXX14_CHECK(p.is_lock_free() == p.is_lock_free());

  p.store(&values[1]);
  CXX14_CHECK(p.load() == &values[1]);
  CXX14_CHECK(p.exchange(&values[2]) == &values[1]);
  CXX14_CHECK(p.load() == &values[2]);

  int *expected = &values[0];
  CXX14_CHECK(!p.compare_exchange_strong(expected, &values[3]));
  CXX14_CHECK(expected == &values[2]);
  expected = &values[2];
  CXX14_CHECK(p.compare_exchange_strong(expected, &values[3]));
  CXX14_CHECK(p.load() == &values[3]);

  expected = &values[3];
  CXX14_CHECK(p.compare_exchange_strong(expected,
                                        &values[0],
                                        cxx14::memory_order_acq_rel,
                                        cxx14::memory_order_acquire));
  CXX14_CHECK(p.fetch_add(1) == &values[0]);
  CXX14_CHECK(p.fetch_add(2) == &values[1]);
  CXX14_CHECK(p.fetch_sub(1) == &values[3]);
  CXX14_CHECK(p.load() == &values[2]);

  CXX14_CHECK((p += 1) == &values[3]);
  CXX14_CHECK((p -= 2) == &values[1]);
  CXX14_CHECK(++p == &values[2]);
  CXX14_CHECK(p-- == &values[2]);
  CXX14_CHECK(--p == &values[0]);

  int *implicit = p;
  CXX14_CHECK(implicit == &values[0]);
  p = &values[3];
  CXX14_CHECK(p.load() == &values[3]);

  // volatile 两套重载
  volatile cxx14::atomic<int *> &vp = p;
  CXX14_CHECK(vp.load() == &values[3]);
  vp.store(&values[1]);
  CXX14_CHECK(vp.load() == &values[1]);
  CXX14_CHECK(vp.exchange(&values[2]) == &values[1]);
  int *vexpected = &values[2];
  CXX14_CHECK(vp.compare_exchange_strong(vexpected, &values[0]));
  vexpected = &values[0]; // 成功路径不改写 expected，按新值继续
  CXX14_CHECK(vp.compare_exchange_weak(vexpected,
                                       &values[1],
                                       cxx14::memory_order_acq_rel,
                                       cxx14::memory_order_relaxed));
  vexpected = &values[0]; // 与当前值(&values[1])不等 → 失败并回写
  CXX14_CHECK(!vp.compare_exchange_weak(vexpected, &values[2]));
  CXX14_CHECK(vexpected == &values[1]);
  CXX14_CHECK(vp.fetch_add(1) == &values[1]);
  CXX14_CHECK(vp.fetch_sub(1) == &values[2]);
  CXX14_CHECK((vp += 1) == &values[2]);
  CXX14_CHECK((vp -= 1) == &values[1]);
  CXX14_CHECK(vp.load() == &values[1]);
  CXX14_CHECK(vp.is_lock_free() == p.is_lock_free());

  // void* 形制：只使用 load/store/exchange/CAS（算术见负向用例）。
  void *raw = &values[0];
  cxx14::atomic<void *> voidp(raw);
  CXX14_CHECK(voidp.load() == raw);
  void *vexpected2 = raw;
  CXX14_CHECK(
    voidp.compare_exchange_strong(vexpected2, static_cast<void *>(0)));
  CXX14_CHECK(voidp.load() == static_cast<void *>(0));
}

// ---------------------------------------------------------------------------
// 6. 非原生平凡可拷贝类型（POD 聚合 / 枚举 / 浮点）：锁路径
// ---------------------------------------------------------------------------
void
test_atomic_generic_types()
{
  Pod first = { 1, 2 };
  cxx14::atomic<Pod> pa; // 零初始化
  CXX14_CHECK(pa.load().a == 0);
  CXX14_CHECK(pa.load().b == 0);
  CXX14_CHECK(!pa.is_lock_free()); // 锁路，如实报 false

  pa.store(first);
  Pod loaded = pa.load();
  CXX14_CHECK(loaded.a == 1);
  CXX14_CHECK(loaded.b == 2);

  Pod second = { 3, 4 };
  Pod old = pa.exchange(second);
  CXX14_CHECK(old.a == 1);
  CXX14_CHECK(old.b == 2);
  CXX14_CHECK(pa.load().a == 3);

  Pod expected = { 3, 4 };
  Pod desired = { 5, 6 };
  CXX14_CHECK(pa.compare_exchange_strong(expected, desired));
  CXX14_CHECK(pa.load().a == 5);
  expected.a = 1;
  CXX14_CHECK(!pa.compare_exchange_strong(expected, desired));
  CXX14_CHECK(expected.a == 5);
  CXX14_CHECK(expected.b == 6);

  expected = pa.load();
  CXX14_CHECK(pa.compare_exchange_weak(
    expected, first, cxx14::memory_order_acq_rel, cxx14::memory_order_acquire));

  // volatile 形制的锁路类型
  volatile cxx14::atomic<Pod> &vpa = pa;
  CXX14_CHECK(vpa.load().a == 1);
  vpa.store(second);
  CXX14_CHECK(vpa.load().a == 3);
  (void)vpa.exchange(first);
  Pod vexpected = first;
  (void)vpa.compare_exchange_strong(vexpected, second);

  // 枚举：可用 load/store/exchange/CAS（std 主模板，无 fetch 族）
  cxx14::atomic<Color> color(color_red);
  CXX14_CHECK(color.load() == color_red);
  color.store(color_green);
  CXX14_CHECK(color.load() == color_green);
  CXX14_CHECK(color.exchange(color_red) == color_green);
  Color cexpected = color_red;
  CXX14_CHECK(color.compare_exchange_strong(cexpected, color_green));
  CXX14_CHECK(!color.is_lock_free());

  // 浮点：锁路；std 主模板允许 load/store/exchange/CAS
  cxx14::atomic<double> number(1.5);
  CXX14_CHECK(number.load() == 1.5);
  number.store(2.5);
  CXX14_CHECK(number.load() == 2.5);
  CXX14_CHECK(number.exchange(3.5) == 2.5);
  double dexp = 3.5;
  CXX14_CHECK(number.compare_exchange_strong(dexp, 4.5));
  CXX14_CHECK(number.load() == 4.5);
  CXX14_CHECK(!number.is_lock_free());
}

// ---------------------------------------------------------------------------
// 7. atomic_flag
// ---------------------------------------------------------------------------
void
test_atomic_flag()
{
  cxx14::atomic_flag flag; // 本库默认零初始化（文档化差异）
  CXX14_CHECK(!flag.test_and_set());
  CXX14_CHECK(flag.test_and_set());
  flag.clear(cxx14::memory_order_release);
  CXX14_CHECK(!flag.test_and_set(cxx14::memory_order_acq_rel));
  flag.clear();

  // ATOMIC_FLAG_INIT 的直接初始化用法
  cxx14::atomic_flag init_flag(ATOMIC_FLAG_INIT);
  CXX14_CHECK(!init_flag.test_and_set());

  // 由 bool 构造（true 表示已置位）
  cxx14::atomic_flag set_flag(true);
  CXX14_CHECK(set_flag.test_and_set());

  // volatile 成员重载
  volatile cxx14::atomic_flag *vflag = &flag;
  CXX14_CHECK(!vflag->test_and_set());
  CXX14_CHECK(vflag->test_and_set());
  vflag->clear();
  CXX14_CHECK(!vflag->test_and_set());

  // 自由函数（non/volatile 两套 + _explicit）；先清零再走一遍
  flag.clear();
  CXX14_CHECK(!cxx14::atomic_flag_test_and_set(&flag));
  CXX14_CHECK(cxx14::atomic_flag_test_and_set(&flag));
  cxx14::atomic_flag_clear(&flag);
  CXX14_CHECK(!cxx14::atomic_flag_test_and_set(&flag));
  cxx14::atomic_flag_clear(&flag);
  CXX14_CHECK(!cxx14::atomic_flag_test_and_set_explicit(
    &flag, cxx14::memory_order_acq_rel));
  CXX14_CHECK(cxx14::atomic_flag_test_and_set_explicit(
    &flag, cxx14::memory_order_seq_cst));
  cxx14::atomic_flag_clear_explicit(&flag, cxx14::memory_order_seq_cst);

  CXX14_CHECK(!cxx14::atomic_flag_test_and_set(vflag));
  CXX14_CHECK(cxx14::atomic_flag_test_and_set(vflag));
  cxx14::atomic_flag_clear(vflag);
  CXX14_CHECK(!cxx14::atomic_flag_test_and_set(vflag));
  cxx14::atomic_flag_clear_explicit(vflag, cxx14::memory_order_release);
  CXX14_CHECK(!cxx14::atomic_flag_test_and_set_explicit(
    vflag, cxx14::memory_order_acquire));
  cxx14::atomic_flag_clear_explicit(vflag, cxx14::memory_order_seq_cst);
}

// ---------------------------------------------------------------------------
// 8. 原子自由函数全族（含 volatile 形参与 _explicit 族）
// ---------------------------------------------------------------------------
void
test_free_functions()
{
  cxx14::atomic<int> a(1);
  CXX14_CHECK(cxx14::atomic_is_lock_free(&a) == a.is_lock_free());
  volatile cxx14::atomic<int> *va = &a;
  CXX14_CHECK(cxx14::atomic_is_lock_free(va) == a.is_lock_free());

  cxx14::atomic_init(&a, 10);
  CXX14_CHECK(cxx14::atomic_load(&a) == 10);
  cxx14::atomic_init(va, 11);
  CXX14_CHECK(cxx14::atomic_load(va) == 11);

  cxx14::atomic_store(&a, 20);
  CXX14_CHECK(cxx14::atomic_load(&a) == 20);
  cxx14::atomic_store_explicit(&a, 21, cxx14::memory_order_release);
  CXX14_CHECK(cxx14::atomic_load_explicit(&a, cxx14::memory_order_acquire)
              == 21);
  cxx14::atomic_store(va, 22);
  CXX14_CHECK(cxx14::atomic_load(va) == 22);
  cxx14::atomic_store_explicit(va, 23, cxx14::memory_order_relaxed);
  CXX14_CHECK(cxx14::atomic_load_explicit(va, cxx14::memory_order_relaxed)
              == 23);

  CXX14_CHECK(cxx14::atomic_exchange(&a, 30) == 23);
  CXX14_CHECK(
    cxx14::atomic_exchange_explicit(&a, 31, cxx14::memory_order_acq_rel) == 30);
  CXX14_CHECK(cxx14::atomic_exchange(va, 32) == 31);
  CXX14_CHECK(
    cxx14::atomic_exchange_explicit(va, 33, cxx14::memory_order_seq_cst) == 32);

  int expected = 33;
  CXX14_CHECK(cxx14::atomic_compare_exchange_strong(&a, &expected, 40));
  CXX14_CHECK(cxx14::atomic_load(&a) == 40);
  expected = 40;
  CXX14_CHECK(cxx14::atomic_compare_exchange_strong_explicit(
    &a,
    &expected,
    41,
    cxx14::memory_order_acq_rel,
    cxx14::memory_order_acquire));
  expected = 41;
  CXX14_CHECK(cxx14::atomic_compare_exchange_weak(&a, &expected, 42));
  CXX14_CHECK(cxx14::atomic_load(&a) == 42);
  expected = 42;
  CXX14_CHECK(
    cxx14::atomic_compare_exchange_weak_explicit(&a,
                                                 &expected,
                                                 43,
                                                 cxx14::memory_order_release,
                                                 cxx14::memory_order_relaxed));
  CXX14_CHECK(cxx14::atomic_load(&a) == 43);

  expected = 99;
  CXX14_CHECK(!cxx14::atomic_compare_exchange_strong(va, &expected, 44));
  CXX14_CHECK(expected == 43);
  expected = 43;
  CXX14_CHECK(cxx14::atomic_compare_exchange_strong_explicit(
    va,
    &expected,
    44,
    cxx14::memory_order_acq_rel,
    cxx14::memory_order_relaxed));
  expected = 44;
  CXX14_CHECK(cxx14::atomic_compare_exchange_weak(va, &expected, 45));
  CXX14_CHECK(cxx14::atomic_load(va) == 45);
  expected = 45;
  CXX14_CHECK(
    cxx14::atomic_compare_exchange_weak_explicit(va,
                                                 &expected,
                                                 46,
                                                 cxx14::memory_order_seq_cst,
                                                 cxx14::memory_order_seq_cst));

  CXX14_CHECK(cxx14::atomic_fetch_add(&a, 4) == 46);
  CXX14_CHECK(
    cxx14::atomic_fetch_add_explicit(&a, 4, cxx14::memory_order_seq_cst) == 50);
  CXX14_CHECK(cxx14::atomic_fetch_sub(&a, 4) == 54);
  CXX14_CHECK(
    cxx14::atomic_fetch_sub_explicit(&a, 4, cxx14::memory_order_seq_cst) == 50);
  CXX14_CHECK(cxx14::atomic_fetch_and(&a, 0x3F) == 46);
  CXX14_CHECK(
    cxx14::atomic_fetch_and_explicit(&a, 0x3F, cxx14::memory_order_seq_cst)
    == (46 & 0x3F));
  CXX14_CHECK(cxx14::atomic_fetch_or(&a, 0x80) == (46 & 0x3F));
  CXX14_CHECK(
    cxx14::atomic_fetch_or_explicit(&a, 0x80, cxx14::memory_order_seq_cst)
    == ((46 & 0x3F) | 0x80));
  CXX14_CHECK(cxx14::atomic_fetch_xor(&a, 0x01) == ((46 & 0x3F) | 0x80));
  CXX14_CHECK(
    cxx14::atomic_fetch_xor_explicit(&a, 0x01, cxx14::memory_order_seq_cst)
    == (((46 & 0x3F) | 0x80) ^ 0x01));

  int base = a.load();
  CXX14_CHECK(cxx14::atomic_fetch_add(va, 1) == base);
  CXX14_CHECK(a.load() == base + 1);
  base = a.load();
  CXX14_CHECK(
    cxx14::atomic_fetch_add_explicit(va, 1, cxx14::memory_order_relaxed)
    == base);
  CXX14_CHECK(a.load() == base + 1);
  base = a.load();
  CXX14_CHECK(cxx14::atomic_fetch_sub(va, 1) == base);
  CXX14_CHECK(a.load() == base - 1);
  base = a.load();
  CXX14_CHECK(
    cxx14::atomic_fetch_sub_explicit(va, 1, cxx14::memory_order_relaxed)
    == base);
  CXX14_CHECK(a.load() == base - 1);
  base = a.load();
  CXX14_CHECK(cxx14::atomic_fetch_and(va, 0x7F) == base);
  CXX14_CHECK(a.load() == (base & 0x7F));
  base = a.load();
  CXX14_CHECK(
    cxx14::atomic_fetch_or_explicit(va, 0x01, cxx14::memory_order_relaxed)
    == base);
  CXX14_CHECK(a.load() == (base | 0x01));
  base = a.load();
  CXX14_CHECK(cxx14::atomic_fetch_xor(va, 0x01) == base);
  CXX14_CHECK(a.load() == (base ^ 0x01));

  // 指针形制的 fetch_add/fetch_sub 自由函数（difference_type = ptrdiff_t）
  int values[3] = { 1, 2, 3 };
  cxx14::atomic<int *> p(&values[0]);
  CXX14_CHECK(cxx14::atomic_fetch_add(&p, 1) == &values[0]);
  CXX14_CHECK(p.load() == &values[1]);
  CXX14_CHECK(
    cxx14::atomic_fetch_add_explicit(&p, 1, cxx14::memory_order_seq_cst)
    == &values[1]);
  CXX14_CHECK(cxx14::atomic_fetch_sub(&p, 1) == &values[2]);
  CXX14_CHECK(
    cxx14::atomic_fetch_sub_explicit(&p, 1, cxx14::memory_order_seq_cst)
    == &values[1]);
  volatile cxx14::atomic<int *> *vp = &p;
  CXX14_CHECK(cxx14::atomic_fetch_add(vp, 0) == p.load());
  CXX14_CHECK(cxx14::atomic_load(vp) == p.load());
}

// ---------------------------------------------------------------------------
// 9. kill_dependency / 标准初始化宏 / 类型别名 / 无锁宏
// ---------------------------------------------------------------------------
void
test_misc_public_surface()
{
  int plain = 7;
  CXX14_CHECK(cxx14::kill_dependency(plain) == 7);
  int value = 3;
  int *pointer = &value;
  CXX14_CHECK(cxx14::kill_dependency(pointer) == &value);
  Pod pod = { 8, 9 };
  Pod copied = cxx14::kill_dependency(pod);
  CXX14_CHECK(copied.a == 8);
  CXX14_CHECK(copied.b == 9);

  // ATOMIC_VAR_INIT 的直接初始化用法
  cxx14::atomic<int> initialized(ATOMIC_VAR_INIT(77));
  CXX14_CHECK(initialized.load() == 77);

  // 类型别名全表（全部是 atomic<T> 的别名：用模板推导证明）
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_bool *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_char *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_schar *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_uchar *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_short *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_ushort *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_int *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_uint *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_long *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_ulong *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_llong *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_ullong *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_wchar_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_char16_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_char32_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_int_least8_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_uint_least8_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_int_least16_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_uint_least16_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_int_least32_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_uint_least32_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_int_least64_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_uint_least64_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_int_fast8_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_uint_fast8_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_int_fast16_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_uint_fast16_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_int_fast32_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_uint_fast32_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_int_fast64_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_uint_fast64_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_intptr_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_uintptr_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_size_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_ptrdiff_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_intmax_t *>(0)));
  CXX14_CHECK(is_atomic_type(static_cast<cxx14::atomic_uintmax_t *>(0)));

  // 别名的尺寸与底层标量一致
  CXX14_CHECK(sizeof(cxx14::atomic_bool) == sizeof(bool));
  CXX14_CHECK(sizeof(cxx14::atomic_int) == sizeof(int));
  CXX14_CHECK(sizeof(cxx14::atomic_llong) == 8);
  CXX14_CHECK(sizeof(cxx14::atomic_ullong) == 8);
  CXX14_CHECK(sizeof(cxx14::atomic_size_t) == sizeof(std::size_t));
  CXX14_CHECK(sizeof(cxx14::atomic_ptrdiff_t) == sizeof(std::ptrdiff_t));

  // ATOMIC_*_LOCK_FREE 宏：值域 0/1/2；本机（64 位 GCC/Clang）应为 2，
  // 老编译器回退值可能是保守的 1，故只断言值域与一致性方向。
  CXX14_CHECK(ATOMIC_BOOL_LOCK_FREE >= 0 && ATOMIC_BOOL_LOCK_FREE <= 2);
  CXX14_CHECK(ATOMIC_CHAR_LOCK_FREE >= 0 && ATOMIC_CHAR_LOCK_FREE <= 2);
  CXX14_CHECK(ATOMIC_CHAR16_T_LOCK_FREE >= 0 && ATOMIC_CHAR16_T_LOCK_FREE <= 2);
  CXX14_CHECK(ATOMIC_CHAR32_T_LOCK_FREE >= 0 && ATOMIC_CHAR32_T_LOCK_FREE <= 2);
  CXX14_CHECK(ATOMIC_WCHAR_T_LOCK_FREE >= 0 && ATOMIC_WCHAR_T_LOCK_FREE <= 2);
  CXX14_CHECK(ATOMIC_SHORT_LOCK_FREE >= 0 && ATOMIC_SHORT_LOCK_FREE <= 2);
  CXX14_CHECK(ATOMIC_INT_LOCK_FREE >= 0 && ATOMIC_INT_LOCK_FREE <= 2);
  CXX14_CHECK(ATOMIC_LONG_LOCK_FREE >= 0 && ATOMIC_LONG_LOCK_FREE <= 2);
  CXX14_CHECK(ATOMIC_LLONG_LOCK_FREE >= 0 && ATOMIC_LLONG_LOCK_FREE <= 2);
  CXX14_CHECK(ATOMIC_POINTER_LOCK_FREE >= 0 && ATOMIC_POINTER_LOCK_FREE <= 2);
}

// ---------------------------------------------------------------------------
// 10. 后端路径一致性（三套后端在可用时都按同一公开面工作）
// ---------------------------------------------------------------------------
void
test_backend_paths()
{
  typedef cxx14::detail::atomic_ops<cxx14::detail::atomic_backend_lock, int>
    lock_ops;
  int lock_value = 0;
  lock_ops::store(&lock_value, 1, cxx14::memory_order_seq_cst);
  CXX14_CHECK(lock_ops::fetch_or(&lock_value, 6, cxx14::memory_order_seq_cst)
              == 1);
  CXX14_CHECK(lock_ops::fetch_and(&lock_value, 2, cxx14::memory_order_seq_cst)
              == 7);
  CXX14_CHECK(lock_ops::fetch_xor(&lock_value, 1, cxx14::memory_order_seq_cst)
              == 2);
  CXX14_CHECK(lock_ops::load(&lock_value, cxx14::memory_order_seq_cst) == 3);

#if CXX14_HAS_SYNC_BUILTINS
  typedef cxx14::detail::atomic_ops<cxx14::detail::atomic_backend_sync, int>
    sync_ops;
  int sync_value = 0;
  sync_ops::store(&sync_value, 1, cxx14::memory_order_seq_cst);
  CXX14_CHECK(sync_ops::fetch_or(&sync_value, 6, cxx14::memory_order_seq_cst)
              == 1);
  CXX14_CHECK(sync_ops::fetch_and(&sync_value, 2, cxx14::memory_order_seq_cst)
              == 7);
  CXX14_CHECK(sync_ops::fetch_xor(&sync_value, 1, cxx14::memory_order_seq_cst)
              == 2);
  CXX14_CHECK(sync_ops::load(&sync_value, cxx14::memory_order_seq_cst) == 3);
#endif

#if CXX14_HAS_ATOMIC_BUILTINS
  typedef cxx14::detail::atomic_ops<cxx14::detail::atomic_backend_atomic, int>
    atomic_ops_type;
  int atomic_value = 0;
  atomic_ops_type::store(&atomic_value, 1, cxx14::memory_order_seq_cst);
  CXX14_CHECK(
    atomic_ops_type::fetch_or(&atomic_value, 6, cxx14::memory_order_seq_cst)
    == 1);
  CXX14_CHECK(
    atomic_ops_type::fetch_and(&atomic_value, 2, cxx14::memory_order_seq_cst)
    == 7);
  CXX14_CHECK(
    atomic_ops_type::fetch_xor(&atomic_value, 1, cxx14::memory_order_seq_cst)
    == 2);
  CXX14_CHECK(atomic_ops_type::load(&atomic_value, cxx14::memory_order_seq_cst)
              == 3);
#endif
}

} // namespace

int
main()
{
  std::printf("== cxx14 atomic C++14 公开面自测（C++98）==\n");
  std::printf("info: HAS_ATOMIC=%d HAS_SYNC=%d ALWAYS_LOCK_FREE=%d "
              "BACKEND=%d LOCK_FREE(int)=%d\n",
              CXX14_HAS_ATOMIC_BUILTINS,
              CXX14_HAS_SYNC_BUILTINS,
              CXX14_HAS_ATOMIC_ALWAYS_LOCK_FREE,
              CXX14_ATOMIC_BACKEND,
              ATOMIC_INT_LOCK_FREE);

  test_memory_order();
  test_compile_time_properties();
  test_atomic_int_members();
  test_atomic_bool();
  test_atomic_pointer_members();
  test_atomic_generic_types();
  test_atomic_flag();
  test_free_functions();
  test_misc_public_surface();
  test_backend_paths();

  std::printf("== %d checks, %d failures ==\n", g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
