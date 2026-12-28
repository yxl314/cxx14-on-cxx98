// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/atomic/atomic.hpp>

#include <atomic>
#include <cstddef>
#include <type_traits>

#include <gtest/gtest.h>

namespace
{

namespace cx = cxx14;

typedef cx::atomic<int> cxx_int;
typedef cx::atomic<bool> cxx_bool;
typedef cx::atomic<long long> cxx_llong;
typedef cx::atomic<int *> cxx_ptr;
typedef cx::atomic_flag cxx_flag;
typedef cx::CXX14_ATOMIC_BASE<int> cxx_base_int;
typedef cx::CXX14_ATOMIC_BASE<int *> cxx_base_ptr;
typedef cx::CXX14_ATOMIC_FLAG_BASE cxx_flag_base;
typedef cx::CXX14_ATOMIC_LOCK_GUARD<cx::spinlock> cxx_lock_guard;

typedef std::atomic<int> std_int;
typedef std::atomic<bool> std_bool;
typedef std::atomic<long long> std_llong;
typedef std::atomic<int *> std_ptr;
typedef std::atomic_flag std_flag;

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
  derived_atomic_llong() : cxx_llong(5LL) {}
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

struct derived_spinlock : cx::spinlock
{
  derived_spinlock() : cx::spinlock() {}
};

struct poly_base
{
  virtual ~poly_base() {}
  virtual int kind() const { return 0; }
};

struct poly_derived : poly_base
{
  int kind() const override { return 1; }
};

struct poly_atomic_holder : poly_base
{
  cx::atomic<int> counter;

  poly_atomic_holder() : counter(0) {}

  int kind() const override { return 2; }

  void bump() { counter.fetch_add(1); }
};

struct final_atomic_holder final
{
  cx::atomic<int> value;

  final_atomic_holder() : value(0) {}

  int get() const { return value.load(); }
};

static_assert(std::is_polymorphic<cxx_int>::value ==
                  std::is_polymorphic<std_int>::value,
              "atomic<int> 的 is_polymorphic 须与 std 对拍一致");
static_assert(std::is_polymorphic<cxx_bool>::value ==
                  std::is_polymorphic<std_bool>::value,
              "atomic<bool> 的 is_polymorphic 须与 std 对拍一致");
static_assert(std::is_polymorphic<cxx_llong>::value ==
                  std::is_polymorphic<std_llong>::value,
              "atomic<long long> 的 is_polymorphic 须与 std 对拍一致");
static_assert(std::is_polymorphic<cxx_ptr>::value ==
                  std::is_polymorphic<std_ptr>::value,
              "atomic<int*> 的 is_polymorphic 须与 std 对拍一致");
static_assert(std::is_polymorphic<cxx_flag>::value ==
                  std::is_polymorphic<std_flag>::value,
              "atomic_flag 的 is_polymorphic 须与 std 对拍一致");

static_assert(!std::is_polymorphic<cxx_int>::value,
              "atomic<int> 不得为多态类型");
static_assert(!std::is_polymorphic<cxx_bool>::value,
              "atomic<bool> 不得为多态类型");
static_assert(!std::is_polymorphic<cxx_llong>::value,
              "atomic<long long> 不得为多态类型");
static_assert(!std::is_polymorphic<cxx_ptr>::value,
              "atomic<int*> 不得为多态类型");
static_assert(!std::is_polymorphic<cxx_flag>::value,
              "atomic_flag 不得为多态类型");

static_assert(std::has_virtual_destructor<cxx_int>::value ==
                  std::has_virtual_destructor<std_int>::value,
              "atomic<int> 的 has_virtual_destructor 须与 std 对拍一致");
static_assert(std::has_virtual_destructor<cxx_bool>::value ==
                  std::has_virtual_destructor<std_bool>::value,
              "atomic<bool> 的 has_virtual_destructor 须与 std 对拍一致");
static_assert(std::has_virtual_destructor<cxx_llong>::value ==
                  std::has_virtual_destructor<std_llong>::value,
              "atomic<long long> 的 has_virtual_destructor 须与 std 对拍一致");
static_assert(std::has_virtual_destructor<cxx_ptr>::value ==
                  std::has_virtual_destructor<std_ptr>::value,
              "atomic<int*> 的 has_virtual_destructor 须与 std 对拍一致");
static_assert(std::has_virtual_destructor<cxx_flag>::value ==
                  std::has_virtual_destructor<std_flag>::value,
              "atomic_flag 的 has_virtual_destructor 须与 std 对拍一致");

static_assert(!std::has_virtual_destructor<cxx_int>::value,
              "atomic<int> 不得有虚析构");
static_assert(!std::has_virtual_destructor<cxx_bool>::value,
              "atomic<bool> 不得有虚析构");
static_assert(!std::has_virtual_destructor<cxx_llong>::value,
              "atomic<long long> 不得有虚析构");
static_assert(!std::has_virtual_destructor<cxx_ptr>::value,
              "atomic<int*> 不得有虚析构");
static_assert(!std::has_virtual_destructor<cxx_flag>::value,
              "atomic_flag 不得有虚析构");

static_assert(std::is_abstract<cxx_int>::value ==
                  std::is_abstract<std_int>::value,
              "atomic<int> 的 is_abstract 须与 std 对拍一致");
static_assert(std::is_abstract<cxx_bool>::value ==
                  std::is_abstract<std_bool>::value,
              "atomic<bool> 的 is_abstract 须与 std 对拍一致");
static_assert(std::is_abstract<cxx_llong>::value ==
                  std::is_abstract<std_llong>::value,
              "atomic<long long> 的 is_abstract 须与 std 对拍一致");
static_assert(std::is_abstract<cxx_ptr>::value ==
                  std::is_abstract<std_ptr>::value,
              "atomic<int*> 的 is_abstract 须与 std 对拍一致");
static_assert(std::is_abstract<cxx_flag>::value ==
                  std::is_abstract<std_flag>::value,
              "atomic_flag 的 is_abstract 须与 std 对拍一致");

static_assert(!std::is_abstract<cxx_int>::value, "atomic<int> 不得为抽象类");
static_assert(!std::is_abstract<cxx_bool>::value, "atomic<bool> 不得为抽象类");
static_assert(!std::is_abstract<cxx_llong>::value,
              "atomic<long long> 不得为抽象类");
static_assert(!std::is_abstract<cxx_ptr>::value, "atomic<int*> 不得为抽象类");
static_assert(!std::is_abstract<cxx_flag>::value, "atomic_flag 不得为抽象类");

static_assert(!std::is_polymorphic<cxx_base_int>::value,
              "CXX14_ATOMIC_BASE<int> 不得为多态类型");
static_assert(!std::is_polymorphic<cxx_base_ptr>::value,
              "CXX14_ATOMIC_BASE<int*> 不得为多态类型");
static_assert(!std::is_polymorphic<cxx_flag_base>::value,
              "CXX14_ATOMIC_FLAG_BASE 不得为多态类型");
static_assert(!std::is_polymorphic<cx::spinlock>::value,
              "spinlock 不得为多态类型");
static_assert(!std::is_polymorphic<cxx_lock_guard>::value,
              "CXX14_ATOMIC_LOCK_GUARD 不得为多态类型");
static_assert(!std::has_virtual_destructor<cxx_base_int>::value,
              "CXX14_ATOMIC_BASE<int> 不得有虚析构");
static_assert(!std::has_virtual_destructor<cxx_base_ptr>::value,
              "CXX14_ATOMIC_BASE<int*> 不得有虚析构");
static_assert(!std::has_virtual_destructor<cxx_flag_base>::value,
              "CXX14_ATOMIC_FLAG_BASE 不得有虚析构");
static_assert(!std::has_virtual_destructor<cx::spinlock>::value,
              "spinlock 不得有虚析构（用户声明 ~spinlock() 非虚）");
static_assert(!std::has_virtual_destructor<cxx_lock_guard>::value,
              "CXX14_ATOMIC_LOCK_GUARD 不得有虚析构");
static_assert(!std::is_abstract<cxx_base_int>::value,
              "CXX14_ATOMIC_BASE<int> 不得为抽象类");
static_assert(!std::is_abstract<cxx_base_ptr>::value,
              "CXX14_ATOMIC_BASE<int*> 不得为抽象类");
static_assert(!std::is_abstract<cxx_flag_base>::value,
              "CXX14_ATOMIC_FLAG_BASE 不得为抽象类");
static_assert(!std::is_abstract<cx::spinlock>::value,
              "spinlock 不得为抽象类");
static_assert(!std::is_abstract<cxx_lock_guard>::value,
              "CXX14_ATOMIC_LOCK_GUARD 不得为抽象类");

static_assert(std::is_class<cxx_int>::value, "atomic<int> 须为类类型");
static_assert(std::is_class<cxx_flag>::value, "atomic_flag 须为类类型");
static_assert(std::is_class<cxx_base_int>::value,
              "CXX14_ATOMIC_BASE<int> 须为类类型");
static_assert(std::is_class<cxx_flag_base>::value,
              "CXX14_ATOMIC_FLAG_BASE 须为类类型");
static_assert(std::is_class<cx::spinlock>::value, "spinlock 须为类类型");

static_assert(!std::is_final<cxx_int>::value, "atomic<int> 不得标 final");
static_assert(!std::is_final<cxx_bool>::value, "atomic<bool> 不得标 final");
static_assert(!std::is_final<cxx_llong>::value,
              "atomic<long long> 不得标 final");
static_assert(!std::is_final<cxx_ptr>::value, "atomic<int*> 不得标 final");
static_assert(!std::is_final<cxx_flag>::value, "atomic_flag 不得标 final");
static_assert(!std::is_final<cxx_base_int>::value,
              "CXX14_ATOMIC_BASE<int> 不得标 final");
static_assert(!std::is_final<cxx_base_ptr>::value,
              "CXX14_ATOMIC_BASE<int*> 不得标 final");
static_assert(!std::is_final<cxx_flag_base>::value,
              "CXX14_ATOMIC_FLAG_BASE 不得标 final");
static_assert(!std::is_final<cx::spinlock>::value, "spinlock 不得标 final");
static_assert(!std::is_final<cxx_lock_guard>::value,
              "CXX14_ATOMIC_LOCK_GUARD 不得标 final");
static_assert(!std::is_final<derived_atomic_int>::value,
              "atomic<int> 的派生测试类不得标 final");
static_assert(!std::is_final<derived_atomic_flag>::value,
              "atomic_flag 的派生测试类不得标 final");
static_assert(!std::is_final<derived_base_int>::value,
              "CXX14_ATOMIC_BASE<int> 的派生测试类不得标 final");

static_assert(std::is_base_of<cxx_base_int, cxx_int>::value,
              "atomic<int> 须公开继承 CXX14_ATOMIC_BASE<int>");
static_assert(!std::is_base_of<cxx_base_ptr, cxx_ptr>::value,
              "atomic<T*> 为组合关系（无 CXX14_ATOMIC_BASE<T*> 基类）");
static_assert(std::is_class<cxx_base_ptr>::value,
              "CXX14_ATOMIC_BASE<T*> 须为独立公开可派生类");
static_assert(std::is_base_of<cxx_flag_base, cxx_flag>::value,
              "atomic_flag 须公开继承 CXX14_ATOMIC_FLAG_BASE");
static_assert(std::is_convertible<cxx_int *, cxx_base_int *>::value,
              "atomic<int>* 到 CXX14_ATOMIC_BASE<int>* 须可隐式转换（public 继承）");
static_assert(std::is_convertible<cxx_flag *, cxx_flag_base *>::value,
              "atomic_flag* 到 CXX14_ATOMIC_FLAG_BASE* 须可隐式转换（public 继承）");
static_assert(!std::is_convertible<cxx_base_int *, cxx_int *>::value,
              "CXX14_ATOMIC_BASE<int>* 不得隐式下转到 atomic<int>*");
static_assert(std::is_base_of<cxx_int, derived_atomic_int>::value,
              "derived_atomic_int 须以 atomic<int> 为基类");
static_assert(std::is_base_of<cxx_flag, derived_atomic_flag>::value,
              "derived_atomic_flag 须以 atomic_flag 为基类");
static_assert(std::is_base_of<cxx_base_int, derived_base_int>::value,
              "derived_base_int 须以 CXX14_ATOMIC_BASE<int> 为基类");
static_assert(std::is_base_of<cx::spinlock, derived_spinlock>::value,
              "derived_spinlock 须以 spinlock 为基类");
static_assert(std::is_standard_layout<cxx_int>::value,
              "atomic<int> 须为 standard-layout（无虚基类）");
static_assert(std::is_standard_layout<cxx_bool>::value,
              "atomic<bool> 须为 standard-layout（无虚基类）");
static_assert(std::is_standard_layout<cxx_llong>::value,
              "atomic<long long> 须为 standard-layout（无虚基类）");
static_assert(std::is_standard_layout<cxx_ptr>::value,
              "atomic<int*> 须为 standard-layout（无虚基类）");
static_assert(std::is_standard_layout<cxx_flag>::value,
              "atomic_flag 须为 standard-layout（无虚基类）");
static_assert(std::is_standard_layout<cxx_base_int>::value,
              "CXX14_ATOMIC_BASE<int> 须为 standard-layout（无虚基类）");
static_assert(std::is_standard_layout<cxx_base_ptr>::value,
              "CXX14_ATOMIC_BASE<int*> 须为 standard-layout（无虚基类）");
static_assert(std::is_standard_layout<cxx_flag_base>::value,
              "CXX14_ATOMIC_FLAG_BASE 须为 standard-layout（无虚基类）");

static_assert(std::is_polymorphic<poly_base>::value, "poly_base 为多态类");
static_assert(std::has_virtual_destructor<poly_base>::value,
              "poly_base 具备虚析构");
static_assert(std::is_polymorphic<poly_derived>::value,
              "poly_derived 经基类继承多态面");
static_assert(std::is_polymorphic<poly_atomic_holder>::value,
              "含 atomic 成员的多态包装类仍为多态类型");
static_assert(std::is_base_of<poly_base, poly_atomic_holder>::value,
              "poly_atomic_holder 须公开继承 poly_base");
static_assert(!std::is_final<poly_derived>::value,
              "未标 final 的多态派生类不得被误判为 final");
static_assert(std::is_final<final_atomic_holder>::value,
              "final 用户类（含 atomic 成员）须被识别为 final");
static_assert(!std::is_polymorphic<final_atomic_holder>::value,
              "final_atomic_holder 无虚函数，不得为多态类型");

TEST(AtomicCxx14VirtualFinal, AtomicFamilyIsNonPolymorphicNonFinal)
{
  EXPECT_FALSE(std::is_polymorphic<cxx_int>::value);
  EXPECT_FALSE(std::is_polymorphic<cxx_bool>::value);
  EXPECT_FALSE(std::is_polymorphic<cxx_llong>::value);
  EXPECT_FALSE(std::is_polymorphic<cxx_ptr>::value);
  EXPECT_FALSE(std::is_polymorphic<cxx_flag>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cxx_int>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cxx_bool>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cxx_llong>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cxx_ptr>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cxx_flag>::value);
  EXPECT_FALSE(std::is_abstract<cxx_int>::value);
  EXPECT_FALSE(std::is_abstract<cxx_flag>::value);
  EXPECT_FALSE(std::is_final<cxx_int>::value);
  EXPECT_FALSE(std::is_final<cxx_bool>::value);
  EXPECT_FALSE(std::is_final<cxx_llong>::value);
  EXPECT_FALSE(std::is_final<cxx_ptr>::value);
  EXPECT_FALSE(std::is_final<cxx_flag>::value);

  EXPECT_FALSE(std::is_polymorphic<cxx_base_int>::value);
  EXPECT_FALSE(std::is_polymorphic<cxx_base_ptr>::value);
  EXPECT_FALSE(std::is_polymorphic<cxx_flag_base>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cxx_base_int>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cxx_base_ptr>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cxx_flag_base>::value);
  EXPECT_FALSE(std::is_abstract<cxx_base_int>::value);
  EXPECT_FALSE(std::is_abstract<cxx_base_ptr>::value);
  EXPECT_FALSE(std::is_abstract<cxx_flag_base>::value);
  EXPECT_FALSE(std::is_final<cxx_base_int>::value);
  EXPECT_FALSE(std::is_final<cxx_base_ptr>::value);
  EXPECT_FALSE(std::is_final<cxx_flag_base>::value);

  EXPECT_FALSE(std::is_polymorphic<cx::spinlock>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cx::spinlock>::value);
  EXPECT_FALSE(std::is_abstract<cx::spinlock>::value);
  EXPECT_FALSE(std::is_final<cx::spinlock>::value);
  EXPECT_FALSE(std::is_polymorphic<cxx_lock_guard>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cxx_lock_guard>::value);
  EXPECT_FALSE(std::is_abstract<cxx_lock_guard>::value);
  EXPECT_FALSE(std::is_final<cxx_lock_guard>::value);

  derived_atomic_int d;
  cx::atomic<int> *base = &d;
  EXPECT_EQ(7, base->load());
  EXPECT_FALSE(std::is_final<derived_atomic_int>::value);
}

TEST(AtomicCxx14VirtualFinal, PublicInheritanceAndUserDerivationWork)
{
  derived_atomic_int di;
  EXPECT_EQ(7, di.load());
  di.store(11);
  cx::atomic<int> *ibase = &di;
  ibase->fetch_add(1);
  EXPECT_EQ(12, di.load());
  EXPECT_EQ(12, static_cast<int>(di));
  cx::CXX14_ATOMIC_BASE<int> *bbase = &di;
  bbase->store(20);
  EXPECT_EQ(20, di.load());

  derived_atomic_bool db;
  EXPECT_TRUE(db.load());
  db.store(false);
  EXPECT_FALSE(db.load());

  derived_atomic_llong dl;
  EXPECT_EQ(5LL, dl.load());
  dl.fetch_add(3);
  cx::atomic<long long> *lbase = &dl;
  EXPECT_EQ(8LL, lbase->load());
  lbase->fetch_sub(2);
  EXPECT_EQ(6LL, dl.load());

  int slots[3] = {0, 0, 0};
  derived_atomic_ptr dp;
  EXPECT_TRUE(dp.load() == 0);
  dp.store(&slots[0]);
  cx::atomic<int *> *pbase = &dp;
  EXPECT_EQ(&slots[0], pbase->load());
  pbase->fetch_add(2);
  EXPECT_EQ(&slots[2], dp.load());
  EXPECT_EQ(&slots[1], dp.load() - 1);

  derived_atomic_flag df;
  EXPECT_FALSE(df.test_and_set());
  EXPECT_TRUE(df.test_and_set());
  df.clear();
  EXPECT_FALSE(df.test_and_set());
  cx::atomic_flag *fbase = &df;
  EXPECT_TRUE(fbase->test_and_set());
  fbase->clear();

  derived_base_int dbi;
  EXPECT_EQ(3, dbi.load());
  cx::CXX14_ATOMIC_BASE<int> *bb = &dbi;
  bb->store(4);
  EXPECT_EQ(4, dbi.load());
  EXPECT_EQ(4, static_cast<int>(dbi));

  int anchor = 9;
  derived_base_ptr dbp;
  EXPECT_TRUE(dbp.load() == 0);
  dbp.store(&anchor);
  EXPECT_EQ(&anchor, dbp.load());

  derived_spinlock ds;
  ds.lock();
  ds.unlock();
  cx::spinlock *sbase = &ds;
  EXPECT_TRUE(sbase->try_lock());
  sbase->unlock();
  {
    cx::CXX14_ATOMIC_LOCK_GUARD<cx::spinlock> guard(ds);
    EXPECT_FALSE(ds.try_lock());
  }
  EXPECT_TRUE(ds.try_lock());
  ds.unlock();
}

TEST(AtomicCxx14VirtualFinal, OverrideAndFinalComposeWithAtomicMembers)
{
  poly_derived pd;
  poly_base *pb = &pd;
  EXPECT_EQ(1, pb->kind());
  EXPECT_FALSE(std::is_final<poly_derived>::value);

  poly_atomic_holder *holder = new poly_atomic_holder();
  poly_base *holder_base = holder;
  holder->bump();
  holder->bump();
  EXPECT_EQ(2, holder_base->kind());
  EXPECT_EQ(2, holder->counter.load());
  delete holder_base;

  final_atomic_holder fh;
  fh.value.store(6);
  EXPECT_EQ(6, fh.get());
  fh.value.fetch_add(4);
  EXPECT_EQ(10, fh.get());
  EXPECT_TRUE(std::is_final<final_atomic_holder>::value);
  EXPECT_FALSE(std::is_polymorphic<final_atomic_holder>::value);
  EXPECT_FALSE(std::has_virtual_destructor<final_atomic_holder>::value);

  EXPECT_TRUE(std::is_polymorphic<poly_atomic_holder>::value);
  EXPECT_TRUE(std::has_virtual_destructor<poly_atomic_holder>::value);
  EXPECT_TRUE((std::is_base_of<poly_base, poly_atomic_holder>::value));
}

}
