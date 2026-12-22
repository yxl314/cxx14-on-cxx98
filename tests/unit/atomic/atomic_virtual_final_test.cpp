// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// atomic · C++98 档接口属性测试（1.1.7 virtual / override / final 审查配套）
//
// C++98 单一口径下没有 `override`/`final` 关键字；本文件锁定这些属性所保护/依赖的
// 结构语义（C++14 关键字语义与负向证据由 C++14 档覆盖）：
//   * 公开 atomic 家族（atomic<int>/atomic<bool>/atomic_llong/atomic<T*>/atomic_flag）、
//     公开兼容基类 CXX14_ATOMIC_BASE<int>/<int*>、CXX14_ATOMIC_FLAG_BASE、以及公开
//     头内的 spinlock / CXX14_ATOMIC_LOCK_GUARD 均非多态、非抽象、无虚析构（源码
//     0 处 virtual；用户声明析构 ~spinlock()/~CXX14_ATOMIC_LOCK_GUARD() 非虚）；
//   * 13 条继承边（atomic_flag 公开继承 CXX14_ATOMIC_FLAG_BASE；12 个整型特化公开
//     继承 CXX14_ATOMIC_BASE<T>）在 C++98 下可上转基类指针；用户派生在 C++98 可行
//     （无 final 关键字；误标 final 的回归由 C++14 测试与负向锁定）；
//   * 含 atomic 成员的多态包装类在 C++98 下虚析构与覆盖派发正常（属性面不与原子
//     设施冲突）。
//
// 参考：C++14 档 `tests/cxx14/atomic/atomic_cxx14_virtual_final_test.cpp`、
// `tests/negative/atomic/neg_atomic_*_not_polymorphic.cpp`、
// `neg_atomic_final_holder_derivation.cpp` 与 `docs/验证/1.1.7/atomic.md`。
//
// 只包含公开聚合头；不引用内部名（CXX14_DETAIL_* / cxx14::detail::）。

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

namespace
{

typedef cxx14::atomic<int> cxx_int;
typedef cxx14::atomic<bool> cxx_bool;
typedef cxx14::atomic_llong cxx_llong;
typedef cxx14::atomic<int *> cxx_ptr;
typedef cxx14::atomic_flag cxx_flag;
typedef cxx14::CXX14_ATOMIC_BASE<int> cxx_base_int;
typedef cxx14::CXX14_ATOMIC_BASE<int *> cxx_base_ptr;
typedef cxx14::CXX14_ATOMIC_FLAG_BASE cxx_flag_base;
typedef cxx14::CXX14_ATOMIC_LOCK_GUARD<cxx14::spinlock> cxx_lock_guard;

// ---- 公开继承与用户派生（C++98 无 final 关键字，派生定义即非 final 证据）----
struct derived_atomic_int : cxx_int
{
  derived_atomic_int() : cxx_int(7) {}
};

struct derived_atomic_bool : cxx_bool
{
  derived_atomic_bool() : cxx_bool(true) {}
};

struct derived_atomic_llong : cxx_llong
{
  derived_atomic_llong() : cxx_llong(5) {}
};

struct derived_atomic_ptr : cxx_ptr
{
  derived_atomic_ptr() : cxx_ptr(0) {}
};

struct derived_atomic_flag : cxx_flag
{
  derived_atomic_flag() : cxx_flag() {}
};

struct derived_base_int : cxx_base_int
{
  derived_base_int() : cxx_base_int(3) {}
};

struct derived_base_ptr : cxx_base_ptr
{
  derived_base_ptr() : cxx_base_ptr(0) {}
};

struct derived_spinlock : cxx14::spinlock
{
  derived_spinlock() : cxx14::spinlock() {}
};

// ---- 多态包装类（C++98 虚析构 + 虚函数覆写；成员含 atomic）----
struct poly_base
{
  virtual ~poly_base() {}
  virtual int kind() const { return 0; }
};

struct poly_holder : poly_base
{
  cxx14::atomic<int> counter;

  poly_holder() : counter(0) {}

  virtual int kind() const { return 2; }

  void bump() { counter.fetch_add(1); }
};

// ---- 结构语义：原子家族与公开基类均无多态 / 虚析构 / 抽象面 ----
TEST(AtomicVirtualFinal, AtomicFamilyHasNoPolymorphicSurfaceInCxx98)
{
  EXPECT_TRUE((bool)(cxx14::is_class<cxx_int>::value));
  EXPECT_TRUE((bool)(cxx14::is_class<cxx_bool>::value));
  EXPECT_TRUE((bool)(cxx14::is_class<cxx_llong>::value));
  EXPECT_TRUE((bool)(cxx14::is_class<cxx_ptr>::value));
  EXPECT_TRUE((bool)(cxx14::is_class<cxx_flag>::value));
  EXPECT_TRUE((bool)(cxx14::is_class<cxx_base_int>::value));
  EXPECT_TRUE((bool)(cxx14::is_class<cxx_base_ptr>::value));
  EXPECT_TRUE((bool)(cxx14::is_class<cxx_flag_base>::value));
  EXPECT_TRUE((bool)(cxx14::is_class<cxx14::spinlock>::value));
  EXPECT_TRUE((bool)(cxx14::is_class<cxx_lock_guard>::value));

  EXPECT_FALSE((bool)(cxx14::is_polymorphic<cxx_int>::value));
  EXPECT_FALSE((bool)(cxx14::is_polymorphic<cxx_bool>::value));
  EXPECT_FALSE((bool)(cxx14::is_polymorphic<cxx_llong>::value));
  EXPECT_FALSE((bool)(cxx14::is_polymorphic<cxx_ptr>::value));
  EXPECT_FALSE((bool)(cxx14::is_polymorphic<cxx_flag>::value));
  EXPECT_FALSE((bool)(cxx14::is_polymorphic<cxx_base_int>::value));
  EXPECT_FALSE((bool)(cxx14::is_polymorphic<cxx_base_ptr>::value));
  EXPECT_FALSE((bool)(cxx14::is_polymorphic<cxx_flag_base>::value));
  EXPECT_FALSE((bool)(cxx14::is_polymorphic<cxx14::spinlock>::value));
  EXPECT_FALSE((bool)(cxx14::is_polymorphic<cxx_lock_guard>::value));

  EXPECT_FALSE((bool)(cxx14::has_virtual_destructor<cxx_int>::value));
  EXPECT_FALSE((bool)(cxx14::has_virtual_destructor<cxx_bool>::value));
  EXPECT_FALSE((bool)(cxx14::has_virtual_destructor<cxx_llong>::value));
  EXPECT_FALSE((bool)(cxx14::has_virtual_destructor<cxx_ptr>::value));
  EXPECT_FALSE((bool)(cxx14::has_virtual_destructor<cxx_flag>::value));
  EXPECT_FALSE((bool)(cxx14::has_virtual_destructor<cxx_base_int>::value));
  EXPECT_FALSE((bool)(cxx14::has_virtual_destructor<cxx_base_ptr>::value));
  EXPECT_FALSE((bool)(cxx14::has_virtual_destructor<cxx_flag_base>::value));
  EXPECT_FALSE((bool)(cxx14::has_virtual_destructor<cxx14::spinlock>::value));
  EXPECT_FALSE((bool)(cxx14::has_virtual_destructor<cxx_lock_guard>::value));

  EXPECT_FALSE((bool)(cxx14::is_abstract<cxx_int>::value));
  EXPECT_FALSE((bool)(cxx14::is_abstract<cxx_bool>::value));
  EXPECT_FALSE((bool)(cxx14::is_abstract<cxx_llong>::value));
  EXPECT_FALSE((bool)(cxx14::is_abstract<cxx_ptr>::value));
  EXPECT_FALSE((bool)(cxx14::is_abstract<cxx_flag>::value));
  EXPECT_FALSE((bool)(cxx14::is_abstract<cxx_base_int>::value));
  EXPECT_FALSE((bool)(cxx14::is_abstract<cxx_base_ptr>::value));
  EXPECT_FALSE((bool)(cxx14::is_abstract<cxx_flag_base>::value));
  EXPECT_FALSE((bool)(cxx14::is_abstract<cxx14::spinlock>::value));
  EXPECT_FALSE((bool)(cxx14::is_abstract<cxx_lock_guard>::value));

  EXPECT_TRUE((bool)(cxx14::is_polymorphic<poly_base>::value));
  EXPECT_TRUE((bool)(cxx14::has_virtual_destructor<poly_base>::value));
  EXPECT_TRUE((bool)(cxx14::is_polymorphic<poly_holder>::value));
}

// ---- 公开继承边与用户派生在 C++98 下可用 ----
TEST(AtomicVirtualFinal, PublicInheritanceAndDerivationWorkInCxx98)
{
  EXPECT_TRUE((bool)(cxx14::is_base_of<cxx_base_int, cxx_int>::value));
  EXPECT_TRUE((bool)(cxx14::is_base_of<cxx_flag_base, cxx_flag>::value));
  EXPECT_TRUE((bool)(cxx14::is_base_of<cxx_int, derived_atomic_int>::value));
  EXPECT_TRUE((bool)(cxx14::is_base_of<cxx_flag, derived_atomic_flag>::value));
  EXPECT_TRUE((bool)(cxx14::is_base_of<cxx_base_int, derived_base_int>::value));
  EXPECT_TRUE((bool)(cxx14::is_base_of<cxx14::spinlock, derived_spinlock>::value));

  derived_atomic_int di;
  EXPECT_EQ(7, di.load());
  di.store(11);
  cxx_int *ibase = &di;
  ibase->fetch_add(1);
  EXPECT_EQ(12, di.load());
  EXPECT_EQ(12, static_cast<int>(di));
  cxx_base_int *bbase = &di;
  bbase->store(20);
  EXPECT_EQ(20, di.load());

  derived_atomic_bool db;
  EXPECT_TRUE(db.load());
  db.store(false);
  EXPECT_FALSE(db.load());

  derived_atomic_llong dl;
  EXPECT_EQ(5, dl.load());
  dl.fetch_add(3);
  cxx_llong *lbase = &dl;
  EXPECT_EQ(8, lbase->load());

  int slots[3] = {0, 0, 0};
  derived_atomic_ptr dp;
  EXPECT_TRUE(dp.load() == 0);
  dp.store(&slots[0]);
  cxx_ptr *pbase = &dp;
  EXPECT_EQ(&slots[0], pbase->load());
  pbase->fetch_add(2);
  EXPECT_EQ(&slots[2], dp.load());

  derived_atomic_flag df;
  EXPECT_FALSE(df.test_and_set());
  EXPECT_TRUE(df.test_and_set());
  df.clear();
  cxx_flag *fbase = &df;
  EXPECT_FALSE(fbase->test_and_set());
  fbase->clear();

  derived_base_int dbi;
  EXPECT_EQ(3, dbi.load());
  cxx_base_int *bb = &dbi;
  bb->store(4);
  EXPECT_EQ(4, dbi.load());

  int anchor = 9;
  derived_base_ptr dbp;
  EXPECT_TRUE(dbp.load() == 0);
  dbp.store(&anchor);
  EXPECT_EQ(&anchor, dbp.load());

  derived_spinlock ds;
  ds.lock();
  ds.unlock();
  cxx14::spinlock *sbase = &ds;
  EXPECT_TRUE(sbase->try_lock());
  sbase->unlock();
  {
    cxx_lock_guard guard(ds);
    EXPECT_FALSE(ds.try_lock());
  }
  EXPECT_TRUE(ds.try_lock());
  ds.unlock();
}

// ---- 多态包装类（含 atomic 成员）在 C++98 下虚析构/覆写派发正常 ----
TEST(AtomicVirtualFinal, PolymorphicWrapperWithAtomicMemberDispatchesInCxx98)
{
  poly_holder holder;
  poly_base *base = &holder;
  EXPECT_EQ(0, poly_base().kind());
  EXPECT_EQ(2, base->kind());
  holder.bump();
  holder.bump();
  EXPECT_EQ(2, holder.counter.load());
  EXPECT_EQ(2, base->kind());

  // 虚析构：经基类指针 delete 派生对象，派生类析构与 atomic 成员析构正常执行。
  poly_base *heap_base = new poly_holder();
  poly_holder *heap_derived = static_cast<poly_holder *>(heap_base);
  heap_derived->bump();
  EXPECT_EQ(1, heap_derived->counter.load());
  EXPECT_EQ(2, heap_base->kind());
  delete heap_base;
}

} // namespace
