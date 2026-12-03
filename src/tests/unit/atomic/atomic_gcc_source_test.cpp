// 回归测试：atomic 按 GCC 6.4 <atomic> + bits/atomic_base.h 的 C++14 分支重做后，
// 结构/接口与 GCC 源一致（task-40）。
//
// 覆盖：
//  1) `atomic<T>` 继承/包含 `CXX14_ATOMIC_BASE<T>`（GCC 结构：整型特化继承，
//     bool 与指针特化用成员 `_M_base`/`_M_b`）；
//  2) `CXX14_ATOMIC_BASE` 的直接使用：load/store/exchange/CAS/fetch_*/复合赋值/++/--
//     （T1 单序政策：无 order 形参、无 volatile 重载）；
//  3) fetch_* 自由函数按 `CXX14_ATOMIC_BASE<_ITp>*` 分派（GCC 6.4 签名）；
//  4) `atomic<T*>` 的指针算术与 `_M_b` 组合结构；
//  5) `atomic_flag` 的 `CXX14_ATOMIC_FLAG_BASE` 基类与 `_M_i` POD 布局；
//  6) `ATOMIC_*_LOCK_FREE`（取值与后端一致）；
//  7) 别名与 `sizeof` 不膨胀。
//
// 按 docs/cxx14差分-04-并发套件.md §6 / 模拟-04 §3：泛型 atomic<T>（C 类）、
// kill_dependency（C 类）、atomic_init/ATOMIC_VAR_INIT/ATOMIC_FLAG_INIT（D 类）
// 均不提供，本文件不再覆盖；「不存在」由负向用例固化。
//
// T1 单序政策（task-54 / docs/cxx14差分-04-并发套件.md）：本库保留 GCC 源
// 类名/成员名/结构，但删除 memory_order、order 形参、*_explicit 与公开栅栏；
// 不可观察的结构检查照旧，涉及 order/volatile 的检查改写或删除（见各节注释）。
#include <gtest/gtest.h>
#include <cxx14/atomic/atomic.hpp>

#include <cstddef>
#include <cstdio>

namespace
{

// ---------------------------------------------------------------------------
// 1) CXX14_ATOMIC_BASE 是整型 atomic 的基类，且可被直接使用
// ---------------------------------------------------------------------------
TEST(AtomicGccSource, atomic_base_structure)
{
  cxx14::atomic<int> a(1);
  // GCC 6.4：struct atomic<int> : CXX14_ATOMIC_BASE<int>
  cxx14::CXX14_ATOMIC_BASE<int> *base = &a;
  EXPECT_TRUE(base->load() == 1);
  base->store(2);
  EXPECT_TRUE(a.load() == 2);

  // 直接构造 CXX14_ATOMIC_BASE（GCC 原文是公开的基类设施）
  cxx14::CXX14_ATOMIC_BASE<int> raw(5);
  EXPECT_TRUE(raw.load() == 5);
  EXPECT_TRUE(raw.fetch_add(3) == 5);
  EXPECT_TRUE(raw.load() == 8);
  EXPECT_TRUE(raw.fetch_sub(1) == 8);
  EXPECT_TRUE(raw.fetch_and(0xF) == 7);
  EXPECT_TRUE(raw.fetch_or(0x10) == 7);
  EXPECT_TRUE(raw.fetch_xor(0x3) == 23);

  // 前置返回新值 / 后置返回旧值（GCC CXX14_ATOMIC_BASE 语义）
  EXPECT_TRUE(raw.load() == 20); // 5→+3→8→-1→7→&0xF→7→|0x10→23→^0x3→20
  EXPECT_TRUE(++raw == 21);
  EXPECT_TRUE(raw-- == 21);
  EXPECT_TRUE(raw.load() == 20);
  EXPECT_TRUE((raw += 2) == 22);
  EXPECT_TRUE((raw -= 1) == 21);
  EXPECT_TRUE((raw &= 0xFF) == 21);
  EXPECT_TRUE((raw |= 0x100) == 277);
  EXPECT_TRUE((raw ^= 0x0F) == 282);

  // exchange / CAS（CXX14_ATOMIC_BASE 的成员）
  EXPECT_TRUE(raw.exchange(7) == 282);
  int expected = 7;
  EXPECT_TRUE(raw.compare_exchange_strong(expected, 8));
  EXPECT_TRUE(raw.load() == 8);
  expected = 100;
  EXPECT_TRUE(!raw.compare_exchange_strong(expected, 9));
  EXPECT_TRUE(expected == 8); // 失败时写回当前值

  // 布局：不因基类/锁池而膨胀
  EXPECT_TRUE(sizeof(cxx14::atomic<int>) == sizeof(int));
  EXPECT_TRUE(sizeof(cxx14::atomic<long>) == sizeof(long));

  // value_type/difference_type（C++14 整套接口的兼容成员）
  EXPECT_TRUE((sizeof(cxx14::atomic<int>::value_type) == sizeof(int)));
  EXPECT_TRUE((sizeof(cxx14::atomic<int>::difference_type) == sizeof(int)));
  EXPECT_TRUE((sizeof(cxx14::atomic<int *>::value_type) == sizeof(int *)));
  EXPECT_TRUE((sizeof(cxx14::atomic<int *>::difference_type) == sizeof(std::ptrdiff_t)));
}

// ---------------------------------------------------------------------------
// 2) fetch_* 自由函数按 CXX14_ATOMIC_BASE<_ITp>* 分派（GCC 6.4 签名）
// ---------------------------------------------------------------------------
TEST(AtomicGccSource, free_functions_on_base)
{
  cxx14::CXX14_ATOMIC_BASE<int> b(10);
  EXPECT_TRUE(cxx14::atomic_fetch_add(&b, 5) == 10);
  EXPECT_TRUE(b.load() == 15);
  EXPECT_TRUE(cxx14::atomic_fetch_sub(&b, 5) == 15);
  EXPECT_TRUE(cxx14::atomic_fetch_and(&b, 0xF) == 10);
  EXPECT_TRUE(cxx14::atomic_fetch_or(&b, 0x10) == 10);
  EXPECT_TRUE(cxx14::atomic_fetch_xor(&b, 0x3) == 26);

  // 直接传 atomic<T>* 亦可（派生→基类隐式转换，接口无损失）
  cxx14::atomic<int> a(1);
  EXPECT_TRUE(cxx14::atomic_fetch_add(&a, 1) == 1);
  EXPECT_TRUE(a.load() == 2);
  EXPECT_TRUE(cxx14::atomic_load(&a) == 2);
  cxx14::atomic_store(&a, 5);
  EXPECT_TRUE(cxx14::atomic_load(&a) == 5);
  int expected = 5;
  EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&a, &expected, 6));
  EXPECT_TRUE(cxx14::atomic_load(&a) == 6);
}

// ---------------------------------------------------------------------------
// 3) atomic<T*>：组合 CXX14_ATOMIC_BASE<T*>（GCC 结构）+ 指针算术
// ---------------------------------------------------------------------------
TEST(AtomicGccSource, pointer_specialization)
{
  int arr[4];
  arr[0] = 10;
  arr[1] = 11;
  arr[2] = 12;
  arr[3] = 13;

  cxx14::atomic<int *> p(&arr[0]);
  EXPECT_TRUE(p.load() == &arr[0]);
  EXPECT_TRUE(p.fetch_add(1) == &arr[0]);
  EXPECT_TRUE(p.load() == &arr[1]);
  EXPECT_TRUE(++p == &arr[2]);
  EXPECT_TRUE(p-- == &arr[2]);
  EXPECT_TRUE(p.load() == &arr[1]);
  EXPECT_TRUE((p += 2) == &arr[3]);
  EXPECT_TRUE((p -= 1) == &arr[2]);
  EXPECT_TRUE(p.fetch_sub(1) == &arr[2]);
  EXPECT_TRUE(p.load() == &arr[1]);

  int *expected = &arr[1];
  EXPECT_TRUE(p.compare_exchange_strong(expected, &arr[3]));
  EXPECT_TRUE(p.load() == &arr[3]);

  // const 元素类型的指针算术
  cxx14::atomic<const int *> cp(&arr[0]);
  EXPECT_TRUE(cp.fetch_add(1) == &arr[0]);
  EXPECT_TRUE(cp.load() == &arr[1]);

  // 自由函数（GCC 6.4 指针偏特化签名）
  EXPECT_TRUE(cxx14::atomic_fetch_add(&p, 1) == &arr[3]);
  EXPECT_TRUE(p.load() == &arr[4]); // 只比较地址，不解引用（数组尾后指针合法）
}

// ---------------------------------------------------------------------------
// 4) atomic_flag：CXX14_ATOMIC_FLAG_BASE 基类 + _M_i POD 成员
// ---------------------------------------------------------------------------
TEST(AtomicGccSource, atomic_flag_structure)
{
  cxx14::atomic_flag f;
  // GCC 6.4：struct atomic_flag : public CXX14_ATOMIC_FLAG_BASE { _M_i; }
  cxx14::CXX14_ATOMIC_FLAG_BASE *fb = &f;
  EXPECT_TRUE(fb->_M_i == 0 || fb->_M_i != 0); // 成员存在且可读（POD 布局）
  EXPECT_TRUE(sizeof(cxx14::atomic_flag) == sizeof(cxx14::CXX14_ATOMIC_FLAG_DATA_TYPE));
  EXPECT_TRUE(sizeof(cxx14::atomic_flag) <= sizeof(unsigned long));

  // D 类：ATOMIC_FLAG_INIT 与配套的 atomic_flag(bool) 均不提供；
  // 默认构造即 clear（本库文档化语义偏差），故直接可用。
  cxx14::atomic_flag init;
  EXPECT_TRUE(!init.test_and_set());
  EXPECT_TRUE(init.test_and_set());
  init.clear();
  EXPECT_TRUE(!init.test_and_set());
  init.clear();
}

// ---------------------------------------------------------------------------
// 5) ATOMIC_*_LOCK_FREE / 特性宏（D 类初始化族与 C 类 kill_dependency 不提供）
// ---------------------------------------------------------------------------
TEST(AtomicGccSource, macros)
{
  // GCC 6.4 bits/atomic_lockfree_defines.h 的宏：0/1/2（与后端一致；
  // 强制 LOCK 后端时一律 0，见 atomic.hpp「0b/B 边界」）
  EXPECT_TRUE(ATOMIC_BOOL_LOCK_FREE >= 0 && ATOMIC_BOOL_LOCK_FREE <= 2);
  EXPECT_TRUE(ATOMIC_CHAR_LOCK_FREE >= 0 && ATOMIC_CHAR_LOCK_FREE <= 2);
  EXPECT_TRUE(ATOMIC_INT_LOCK_FREE >= 0 && ATOMIC_INT_LOCK_FREE <= 2);
  EXPECT_TRUE(ATOMIC_LONG_LOCK_FREE >= 0 && ATOMIC_LONG_LOCK_FREE <= 2);
  EXPECT_TRUE(ATOMIC_LLONG_LOCK_FREE >= 0 && ATOMIC_LLONG_LOCK_FREE <= 2);
  EXPECT_TRUE(ATOMIC_POINTER_LOCK_FREE >= 0 && ATOMIC_POINTER_LOCK_FREE <= 2);

  // C 类 kill_dependency、D 类 atomic_init/ATOMIC_VAR_INIT/ATOMIC_FLAG_INIT
  // 均不提供（负向用例固化）；默认构造给出确定值：
  cxx14::atomic<int> v(42);
  EXPECT_TRUE(v.load() == 42);
  cxx14::atomic_flag f;
  EXPECT_TRUE(!f.test_and_set());

  // 单序政策特性宏：明示「只有单一 seq_cst、无 order 参数」
  EXPECT_TRUE(CXX14_ATOMIC_SEQ_CST_ONLY == 1);
}

// ---------------------------------------------------------------------------
// 6) 别名齐全（GCC 6.4 的 37 个别名剔除 C 类 char16_t/char32_t 后的全集）
// ---------------------------------------------------------------------------
template <typename A>
void
touch_alias()
{
  A a(static_cast<typename A::value_type>(0));
  (void)a.load();
}

TEST(AtomicGccSource, aliases)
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
}

} // namespace

