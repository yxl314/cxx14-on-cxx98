// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// atomic · C++14 标准模式测试（1.1.7 virtual / override / final 接口属性审查）
//
// 审计结论（证据见 docs/验证/1.1.7/atomic.md）：
//   * `include/cxx14/atomic/atomic.hpp` 中 `virtual` / `override` / `final` 关键字
//     仅出现在注释（`:78` 提及 `__is_final`），代码站点 0 处；0 个虚函数 / 虚析构 /
//     纯虚函数；13 条继承边（`atomic_flag : public CXX14_ATOMIC_FLAG_BASE` 与 12 个
//     整型特化 `atomic<T> : CXX14_ATOMIC_BASE<T>`）全部 public 非虚继承。
//   * T0 宏 `CXX14_DETAIL_OVERRIDE / FINAL / IS_FINAL` 在 atomic 头 0 引用：本模块
//     无待标 final 的内部类、无 override 站点；`CXX14_DETAIL_IS_FINAL` 仅在 C++98/
//     C++11 兼容层用于平台任务，本模块不消费。
//   * 属性行为面：atomic 家族与 CXX14_ATOMIC_BASE / CXX14_ATOMIC_FLAG_BASE /
//     spinlock / CXX14_ATOMIC_LOCK_GUARD 均非多态、非抽象、无虚析构、非 final
//     （用户可派生，与 GCC 6.4 一致）；含 atomic 成员的用户类可正常使用
//     `override` / `final`。
//   * 负向证据：`dynamic_cast` 源类型必须多态 → 从 atomic<int> / atomic_flag /
//     CXX14_ATOMIC_BASE<int> / spinlock 做 `dynamic_cast<void *>` 必须编译失败
//     （`tests/negative/atomic/neg_atomic_*_not_polymorphic.cpp`，`NEG-STD: c++14`）；
//     final 用户类不可派生（`neg_atomic_final_holder_derivation.cpp`）。
//
// 对拍口径：多态 / 抽象 / 虚析构与 std::atomic 逐值对拍；非 final 与可派生做本库
// 实现选择断言（标准未强制 std::atomic 是否 final；GCC 6.4 的 atomic 亦非 final）；
// 不锁宿主实现定义布局字节数。
//
// 编译标准：-std=c++14（tests/cxx14/README.md）；不写 #if 分支，不引用内部名。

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

// ---- 非 final 证据：若 1.1.7 误给公开原子类型/公开基类标 final，下列派生定义会
// 直接编译失败（锁定用户可派生，与 GCC 6.4 一致）----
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

// ---- override / final 语言语义与 atomic 成员组合（属性族正向证据）----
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

// ---- 编译期：多态 / 虚析构 / 抽象与 std::atomic 对拍 ----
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

// ---- 编译期：公开基类 / 锁设施同样无多态面 ----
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

// ---- 编译期：非 final、可派生（本库实现选择，与 GCC 6.4 一致）----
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

// ---- 编译期：公开继承关系（13 条继承边均为 public 非虚继承；无虚基类）----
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
// 辅助证据：standard-layout 排除虚基类与虚函数表（主证据为源码 0 处 virtual /
// 13 条继承边无 virtual 关键字）。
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

// ---- 编译期：override / final 组合语义 ----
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
  // 编译期断言已在命名空间作用域完成；运行期复核关键属性与公开基类可见性。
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

  // 锁设施位于公开头内：用户声明的 ~spinlock() / ~CXX14_ATOMIC_LOCK_GUARD() 非虚。
  EXPECT_FALSE(std::is_polymorphic<cx::spinlock>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cx::spinlock>::value);
  EXPECT_FALSE(std::is_abstract<cx::spinlock>::value);
  EXPECT_FALSE(std::is_final<cx::spinlock>::value);
  EXPECT_FALSE(std::is_polymorphic<cxx_lock_guard>::value);
  EXPECT_FALSE(std::has_virtual_destructor<cxx_lock_guard>::value);
  EXPECT_FALSE(std::is_abstract<cxx_lock_guard>::value);
  EXPECT_FALSE(std::is_final<cxx_lock_guard>::value);

  // 非 final 且可派生：派生类对象可用作基类指针目标。
  derived_atomic_int d;
  cx::atomic<int> *base = &d;
  EXPECT_EQ(7, base->load());
  EXPECT_FALSE(std::is_final<derived_atomic_int>::value);
}

TEST(AtomicCxx14VirtualFinal, PublicInheritanceAndUserDerivationWork)
{
  // 整型特化：public 继承 CXX14_ATOMIC_BASE<T>，派生对象可上转基类指针并原子操作。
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

  // 指针特化：组合 __base_type 成员（非继承），派生后指针算术仍以元素为单位。
  int slots[3] = {0, 0, 0};
  derived_atomic_ptr dp;
  EXPECT_TRUE(dp.load() == 0);
  dp.store(&slots[0]);
  cx::atomic<int *> *pbase = &dp;
  EXPECT_EQ(&slots[0], pbase->load());
  pbase->fetch_add(2);
  EXPECT_EQ(&slots[2], dp.load());
  EXPECT_EQ(&slots[1], dp.load() - 1);

  // atomic_flag：公开继承 CXX14_ATOMIC_FLAG_BASE，派生后 test_and_set/clear 正常。
  derived_atomic_flag df;
  EXPECT_FALSE(df.test_and_set());
  EXPECT_TRUE(df.test_and_set());
  df.clear();
  EXPECT_FALSE(df.test_and_set());
  cx::atomic_flag *fbase = &df;
  EXPECT_TRUE(fbase->test_and_set());
  fbase->clear();

  // 公开兼容基类直接派生（原 GCC 6.4 __atomic_base 的公开面近似）。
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

  // spinlock 与作用域锁：公开继承/构造/析构可用，非虚析构不影响精确类型对象。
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
  // override：经基类指针虚派发；含 atomic 成员的多态类虚析构正常（delete 基类指针）。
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

  // final：final 用户类可含 atomic 成员并正常原子操作；final 判定与多态性互不干扰。
  final_atomic_holder fh;
  fh.value.store(6);
  EXPECT_EQ(6, fh.get());
  fh.value.fetch_add(4);
  EXPECT_EQ(10, fh.get());
  EXPECT_TRUE(std::is_final<final_atomic_holder>::value);
  EXPECT_FALSE(std::is_polymorphic<final_atomic_holder>::value);
  EXPECT_FALSE(std::has_virtual_destructor<final_atomic_holder>::value);

  // 非 final 多态包装类可继续派生（core 属性关键字语义未被 atomic 成员破坏）。
  EXPECT_TRUE(std::is_polymorphic<poly_atomic_holder>::value);
  EXPECT_TRUE(std::has_virtual_destructor<poly_atomic_holder>::value);
  EXPECT_TRUE((std::is_base_of<poly_base, poly_atomic_holder>::value));
}

} // namespace
