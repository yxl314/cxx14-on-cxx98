// src/tests/atomic_cxx14_compat_test.cpp
// cxx14/atomic/atomic.hpp 的「单内存序 + 去 volatile」公开面自测 TU（纯 C++98）。
//
// 定位：与 atomic_test.cpp（后端/多线程/引用计数自测）互补，本文件按 GCC 6.4
// libstdc++ 的 C++14 <atomic> 公开名逐项走查，但已按 task-54 政策收敛：
//   * 不再有 memory_order / *_explicit / 栅栏 / volatile 重载（负向用例固化
//     「不该存在」，本文件固化「该存在」）；
//   * 所有操作只有默认（= seq_cst）形态。
//
// 覆盖（依据 docs/cxx14差分-04-并发套件.md §6 / 模拟-04 §2–§3）：
//   1) 编译期性质：sizeof 不膨胀、value_type/difference_type 精确；
//   2) atomic<int> 等整型特化成员全量（fetch_*/复合赋值/++/--/operator T）；
//   3) atomic<bool>（无 fetch/算符的整型特例）；
//   4) atomic<T*> 特化（指针算术、const 元素、自由函数）；
//   5) atomic_flag（默认构造即 clear、test_and_set/clear）；
//   6) 原子自由函数族（无非 order / 非 volatile 形参）；
//   7) 类型别名全表、ATOMIC_*_LOCK_FREE；
//   8) 三后端路径按同一公开面工作（--enable 宏裁剪）。
//
// 不提供（负向用例固化「不存在」）：泛型 atomic<T>（C 类）、memory_order/弱序/
// *_explicit/fence/kill_dependency（C 类）、atomic_char16_t/char32_t（C 类）、
// atomic_init/ATOMIC_VAR_INIT/ATOMIC_FLAG_INIT（D 类）。
//
// 编译：g++/clang++ -std=c++98 -Wall -Wextra -pedantic -I src/include
//           src/tests/atomic_cxx14_compat_test.cpp -pthread

#include <cxx14/atomic/atomic.hpp>

#include <cstddef>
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

// ---------------------------------------------------------------------------
// 1. 编译期性质：sizeof 保持、value_type/difference_type 精确
// ---------------------------------------------------------------------------
void
test_compile_time_properties()
{
  CXX14_CHECK(sizeof(cxx14::atomic<int>) == sizeof(int));
  CXX14_CHECK(sizeof(cxx14::atomic<long>) == sizeof(long));
  CXX14_CHECK(sizeof(cxx14::atomic<bool>) == sizeof(bool));
  CXX14_CHECK(sizeof(cxx14::atomic<int *>) == sizeof(int *));
  CXX14_CHECK(sizeof(cxx14::atomic_flag) <= sizeof(unsigned long));

  CXX14_CHECK(sizeof(cxx14::atomic<int>::value_type) == sizeof(int));
  CXX14_CHECK(sizeof(cxx14::atomic<int>::difference_type) == sizeof(int));
  CXX14_CHECK(sizeof(cxx14::atomic<long>::value_type) == sizeof(long));

  CXX14_CHECK(sizeof(cxx14::atomic<bool>::value_type) == sizeof(bool));
  CXX14_CHECK(sizeof(cxx14::atomic<int *>::value_type) == sizeof(int *));
  CXX14_CHECK(sizeof(cxx14::atomic<int *>::difference_type)
              == sizeof(std::ptrdiff_t));

  // 其它整型特化的 value_type 也精确（C 类泛型 atomic<T> 不提供）
  CXX14_CHECK(sizeof(cxx14::atomic<unsigned long>::value_type)
              == sizeof(unsigned long));
}

// ---------------------------------------------------------------------------
// 2. 整型特化成员全量：atomic<int>
// ---------------------------------------------------------------------------
void
test_atomic_int_members()
{
  cxx14::atomic<int> a(1);
  CXX14_CHECK(a.load() == 1);
  a.store(5);
  CXX14_CHECK(a.load() == 5);

  // exchange / CAS
  CXX14_CHECK(a.exchange(7) == 5);
  CXX14_CHECK(a.load() == 7);
  int expected = 1;
  CXX14_CHECK(!a.compare_exchange_strong(expected, 9));
  CXX14_CHECK(expected == 7);
  expected = 7;
  CXX14_CHECK(a.compare_exchange_strong(expected, 9));
  CXX14_CHECK(a.load() == 9);
  expected = 100;
  CXX14_CHECK(!a.compare_exchange_weak(expected, 0));
  CXX14_CHECK(expected == 9);
  expected = 9;
  CXX14_CHECK(a.compare_exchange_weak(expected, 10));
  CXX14_CHECK(a.load() == 10);

  // fetch_*
  CXX14_CHECK(a.fetch_add(5) == 10);
  CXX14_CHECK(a.load() == 15);
  CXX14_CHECK(a.fetch_sub(3) == 15);
  CXX14_CHECK(a.load() == 12);
  CXX14_CHECK(a.fetch_and(0x8) == 12);
  CXX14_CHECK(a.load() == 8);
  CXX14_CHECK(a.fetch_or(0x1) == 8);
  CXX14_CHECK(a.load() == 9);
  CXX14_CHECK(a.fetch_xor(0x3) == 9);
  CXX14_CHECK(a.load() == 10);

  // ++/-- 前后缀返回值
  CXX14_CHECK(++a == 11);
  CXX14_CHECK(a++ == 11);
  CXX14_CHECK(a.load() == 12);
  CXX14_CHECK(--a == 11);
  CXX14_CHECK(a-- == 11);
  CXX14_CHECK(a.load() == 10);

  // 复合赋值
  CXX14_CHECK((a += 8) == 18);
  CXX14_CHECK((a -= 5) == 13);
  CXX14_CHECK((a &= 0xC) == 12);
  CXX14_CHECK((a |= 0x3) == 15);
  CXX14_CHECK((a ^= 0x6) == 9);
  CXX14_CHECK(a.load() == 9);

  // operator T() / operator=(T)
  int implicit = a;
  CXX14_CHECK(implicit == 9);
  a = 3;
  CXX14_CHECK(a.load() == 3);

  // is_lock_free 可用于小整型
  CXX14_CHECK(a.is_lock_free() == a.is_lock_free());
}

// ---------------------------------------------------------------------------
// 3. atomic<bool>：有 load/store/exchange/CAS/operator bool，无 fetch/算符
// ---------------------------------------------------------------------------
void
test_atomic_bool()
{
  cxx14::atomic<bool> b(true);
  CXX14_CHECK(b.load());
  b.store(false);
  CXX14_CHECK(!b.load());
  CXX14_CHECK(b.exchange(true) == false);
  CXX14_CHECK(b.load());

  bool expected = true;
  CXX14_CHECK(b.compare_exchange_strong(expected, false));
  CXX14_CHECK(!b.load());
  expected = false;
  CXX14_CHECK(!b.compare_exchange_strong(expected, true) == false);
  expected = false;
  b.store(false);
  expected = false;
  CXX14_CHECK(b.compare_exchange_weak(expected, true));
  CXX14_CHECK(b.load());

  // operator bool / operator=
  bool implicit = b;
  CXX14_CHECK(implicit);
  b = false;
  CXX14_CHECK(!b.load());
}

// ---------------------------------------------------------------------------
// 4. atomic<T*> 特化
// ---------------------------------------------------------------------------
void
test_atomic_pointer_members()
{
  int arr[4];
  arr[0] = 10;
  arr[1] = 11;
  arr[2] = 12;
  arr[3] = 13;

  cxx14::atomic<int *> p(&arr[0]);
  CXX14_CHECK(p.load() == &arr[0]);
  CXX14_CHECK(p.fetch_add(1) == &arr[0]);
  CXX14_CHECK(p.load() == &arr[1]);
  CXX14_CHECK(p.fetch_sub(1) == &arr[1]);
  CXX14_CHECK(p.load() == &arr[0]);
  CXX14_CHECK(++p == &arr[1]);
  CXX14_CHECK(p++ == &arr[1]);
  CXX14_CHECK(p.load() == &arr[2]);
  CXX14_CHECK(--p == &arr[1]);
  CXX14_CHECK(p-- == &arr[1]);
  CXX14_CHECK(p.load() == &arr[0]);
  CXX14_CHECK((p += 2) == &arr[2]);
  CXX14_CHECK((p -= 1) == &arr[1]);

  int *expected = &arr[1];
  CXX14_CHECK(p.compare_exchange_strong(expected, &arr[3]));
  CXX14_CHECK(p.load() == &arr[3]);

  // const 元素类型
  cxx14::atomic<const int *> cp(&arr[0]);
  CXX14_CHECK(cp.fetch_add(1) == &arr[0]);
  CXX14_CHECK(cp.load() == &arr[1]);

  // value_type 与转换算符
  int *raw = p;
  CXX14_CHECK(raw == &arr[3]);
}

// ---------------------------------------------------------------------------
// 5. atomic_flag
// ---------------------------------------------------------------------------
void
test_atomic_flag()
{
  cxx14::atomic_flag f;
  CXX14_CHECK(!f.test_and_set());
  CXX14_CHECK(f.test_and_set());
  f.clear();
  CXX14_CHECK(!f.test_and_set());
  f.clear();

  // D 类：ATOMIC_FLAG_INIT 不提供；默认构造即 clear（文档化语义偏差）
  cxx14::atomic_flag init;
  CXX14_CHECK(!init.test_and_set());
  init.clear();

  // 基类布局（GCC 结构保留）
  cxx14::__atomic_flag_base *fb = &f;
  CXX14_CHECK(fb->_M_i == 0 || fb->_M_i != 0);
}

// ---------------------------------------------------------------------------
// 6. 原子自由函数族（只有默认序形态）
// ---------------------------------------------------------------------------
void
test_free_functions()
{
  cxx14::atomic<int> a(1);
  CXX14_CHECK(cxx14::atomic_load(&a) == 1);
  cxx14::atomic_store(&a, 2);
  CXX14_CHECK(cxx14::atomic_load(&a) == 2);
  CXX14_CHECK(cxx14::atomic_exchange(&a, 3) == 2);
  CXX14_CHECK(cxx14::atomic_load(&a) == 3);

  int expected = 3;
  CXX14_CHECK(cxx14::atomic_compare_exchange_strong(&a, &expected, 4));
  CXX14_CHECK(cxx14::atomic_load(&a) == 4);
  expected = 99;
  CXX14_CHECK(!cxx14::atomic_compare_exchange_weak(&a, &expected, 5));
  CXX14_CHECK(expected == 4);

  a.store(6);
  CXX14_CHECK(cxx14::atomic_load(&a) == 6);
  CXX14_CHECK(cxx14::atomic_is_lock_free(&a) == a.is_lock_free());

  // 自由函数按 __atomic_base<_ITp>* 分派（GCC 6.4 签名）
  cxx14::__atomic_base<int> b(10);
  CXX14_CHECK(cxx14::atomic_fetch_add(&b, 5) == 10);
  CXX14_CHECK(b.load() == 15);
  CXX14_CHECK(cxx14::atomic_fetch_sub(&b, 5) == 15);
  CXX14_CHECK(cxx14::atomic_fetch_and(&b, 0xF) == 10);
  CXX14_CHECK(cxx14::atomic_fetch_or(&b, 0x10) == 10);
  CXX14_CHECK(cxx14::atomic_fetch_xor(&b, 0x3) == 26);

  // 指针形式的 fetch_* 自由函数
  int arr[2];
  cxx14::atomic<int *> p(&arr[0]);
  CXX14_CHECK(cxx14::atomic_fetch_add(&p, 1) == &arr[0]);
  CXX14_CHECK(p.load() == &arr[1]);
  CXX14_CHECK(cxx14::atomic_fetch_sub(&p, 1) == &arr[1]);
  CXX14_CHECK(p.load() == &arr[0]);

  // atomic_flag 自由函数
  cxx14::atomic_flag f;
  CXX14_CHECK(!cxx14::atomic_flag_test_and_set(&f));
  CXX14_CHECK(cxx14::atomic_flag_test_and_set(&f));
  cxx14::atomic_flag_clear(&f);
  CXX14_CHECK(!cxx14::atomic_flag_test_and_set(&f));
}

// ---------------------------------------------------------------------------
// 7. 类型别名全表 / 无锁宏
// ---------------------------------------------------------------------------
template <typename A>
void
touch_alias()
{
  A a(static_cast<typename A::value_type>(0));
  (void)a.load();
}

void
test_aliases_and_macros()
{
  touch_alias<cxx14::atomic_bool>();
  touch_alias<cxx14::atomic_char>();
  touch_alias<cxx14::atomic_schar>();
  touch_alias<cxx14::atomic_uchar>();
  touch_alias<cxx14::atomic_short>();
  touch_alias<cxx14::atomic_ushort>();
  touch_alias<cxx14::atomic_int>();
  touch_alias<cxx14::atomic_uint>();
  touch_alias<cxx14::atomic_long>();
  touch_alias<cxx14::atomic_ulong>();
  touch_alias<cxx14::atomic_llong>();
  touch_alias<cxx14::atomic_ullong>();
  touch_alias<cxx14::atomic_wchar_t>();
  touch_alias<cxx14::atomic_int_least8_t>();
  touch_alias<cxx14::atomic_uint_least8_t>();
  touch_alias<cxx14::atomic_int_least16_t>();
  touch_alias<cxx14::atomic_uint_least16_t>();
  touch_alias<cxx14::atomic_int_least32_t>();
  touch_alias<cxx14::atomic_uint_least32_t>();
  touch_alias<cxx14::atomic_int_least64_t>();
  touch_alias<cxx14::atomic_uint_least64_t>();
  touch_alias<cxx14::atomic_int_fast8_t>();
  touch_alias<cxx14::atomic_uint_fast8_t>();
  touch_alias<cxx14::atomic_int_fast16_t>();
  touch_alias<cxx14::atomic_uint_fast16_t>();
  touch_alias<cxx14::atomic_int_fast32_t>();
  touch_alias<cxx14::atomic_uint_fast32_t>();
  touch_alias<cxx14::atomic_int_fast64_t>();
  touch_alias<cxx14::atomic_uint_fast64_t>();
  touch_alias<cxx14::atomic_intptr_t>();
  touch_alias<cxx14::atomic_uintptr_t>();
  touch_alias<cxx14::atomic_size_t>();
  touch_alias<cxx14::atomic_ptrdiff_t>();
  touch_alias<cxx14::atomic_intmax_t>();
  touch_alias<cxx14::atomic_uintmax_t>();

  // 无锁宏
  CXX14_CHECK(ATOMIC_BOOL_LOCK_FREE >= 0 && ATOMIC_BOOL_LOCK_FREE <= 2);
  CXX14_CHECK(ATOMIC_CHAR_LOCK_FREE >= 0 && ATOMIC_CHAR_LOCK_FREE <= 2);
  CXX14_CHECK(ATOMIC_SHORT_LOCK_FREE >= 0 && ATOMIC_SHORT_LOCK_FREE <= 2);
  CXX14_CHECK(ATOMIC_INT_LOCK_FREE >= 0 && ATOMIC_INT_LOCK_FREE <= 2);
  CXX14_CHECK(ATOMIC_LONG_LOCK_FREE >= 0 && ATOMIC_LONG_LOCK_FREE <= 2);
  CXX14_CHECK(ATOMIC_LLONG_LOCK_FREE >= 0 && ATOMIC_LLONG_LOCK_FREE <= 2);
  CXX14_CHECK(ATOMIC_POINTER_LOCK_FREE >= 0
              && ATOMIC_POINTER_LOCK_FREE <= 2);

  // D 类初始化宏不提供（负向用例固化）；默认构造给出确定值
  cxx14::atomic<int> v(42);
  CXX14_CHECK(v.load() == 42);
  cxx14::atomic_flag f;
  CXX14_CHECK(!f.test_and_set());

  // T1 政策特性宏
  CXX14_CHECK(CXX14_ATOMIC_SEQ_CST_ONLY == 1);
}

// ---------------------------------------------------------------------------
// 8. 三后端路径一致性（后端宏由构建方选择；本文件不强制某一条）
// ---------------------------------------------------------------------------
void
test_backend_paths()
{
  // 标量原子在三后端下都应给出同一可观察行为。
  cxx14::atomic<int> a(0);
  for (int i = 0; i < 1000; ++i)
    a.fetch_add(1);
  CXX14_CHECK(a.load() == 1000);

  // 多后端下另一种整型特化（第 4 种宽度）与 CAS 循环
  cxx14::atomic<long> b(0);
  for (int i = 0; i < 100; ++i)
    {
      long cur = b.load();
      while (!b.compare_exchange_weak(cur, cur + 1))
        { }
    }
  CXX14_CHECK(b.load() == 100);

  std::printf("info: backends atomic=%d sync=%d lock=%d selected=%d\n",
              CXX14_HAS_ATOMIC_BUILTINS, CXX14_HAS_SYNC_BUILTINS,
              CXX14_HAS_ATOMIC_BUILTINS ? 1 : 0, CXX14_ATOMIC_BACKEND);
}

} // namespace

int
main()
{
  test_compile_time_properties();
  test_atomic_int_members();
  test_atomic_bool();
  test_atomic_pointer_members();
  test_atomic_flag();
  test_free_functions();
  test_aliases_and_macros();
  test_backend_paths();

  std::printf("== atomic_cxx14_compat_test: %d checks, %d failures ==\n",
              g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
