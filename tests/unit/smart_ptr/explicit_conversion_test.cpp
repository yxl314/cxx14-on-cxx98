// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr 单元测试：explicit / safe-bool / 隐式转换 / move-only（1.1.4 第一轮）。
//
// 审计面（docs/验证/1.1.4/smart_ptr.md）：
//   * explicit 构造：`unique_ptr(pointer)` / `unique_ptr<T[]> 裸指针` /
//     `shared_ptr(Y*)` / `shared_ptr(weak_ptr)` 显式，裸指针 copy-init 拒绝
//     （探针锁定）；`unique_ptr`/`shared_ptr` 的 `(p, d)` / `(p, d, a)` /
//     `(nullptr_t, d)` / 转换构造非 explicit。
//   * P0 修复（1.1.4）：C++14 把右值智能指针传给 const& 形参的跨类型构造/
//     赋值——`weak_ptr w = std::move(sp)`、`w = std::move(sp)`、
//     `weak_ptr w(std::move(sp))`、`shared_ptr s(std::move(wp))`——cxx14 的
//     `move` 产生 tag 载体，不能绑定 const shared_ptr/weak_ptr&。本轮补 3 个
//     tag 形参入口（`weak_ptr(const tag<shared_ptr<Y>>&)`、
//     `weak_ptr::operator=(const tag<shared_ptr<Y>>&)`、
//     `explicit shared_ptr(const tag<weak_ptr<Y>>&)`），语义与 GCC 6.4 逐项
//     一致：**不消费**源 sp/wp（源保持所有权/弱引用）、不增 shared 计数、
//     保持 shared_ptr←weak_ptr 的 explicit、异型转换/过期抛 bad_weak_ptr 不变。
//   * safe-bool：`if`/`!`/`&&`/`?:`/`static_cast<bool>`/直接初始化 `bool b(up)`
//     可用；`int i = up`、`up + 1`、`up == true`、`delete up` 编译期拒绝；
//     **B 边界（B3）**：`bool b = up` / `take_bool(up)` 经 safe-bool 隐式转 bool
//     可用（C++98 无 explicit operator bool；探针与单测共同锁定）。
//   * move-only：`unique_ptr` 拷贝私有（探针/负向锁定），tag 移动/转换移动/
//     工厂载体直接初始化；`shared_ptr`/`weak_ptr` 可拷贝并可经 tag 跨类型转换。
//   * copy-init 边界（1.1.2 B-5/B-6）：`unique_ptr<T> q = cxx14::move(p)` /
//     从 `make_unique` 载体 copy-init 不可用（C++98 copy-init 在用户定义转换后
//     仍要求目标拷贝构造可访问）⇒ 直接初始化/赋值；`= 0` 空指针（C2 边界）。
//
// 只使用公开接口：<cxx14/smart_ptr/smart_ptr.hpp>；无平台/编译器/标准分支。
// 负向（裸指针隐式、错误转换、safe-bool 禁转、拷贝封印）由桌面探针
// /home/wpx/桌面/tmp/cxx14-114-probes-smart/run_explicit_probes.py 等锁定。
#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

namespace
{

struct base_obj
{
  int base_value;
  base_obj() : base_value(1) { }
  virtual ~base_obj() { }
};

struct derived_obj : base_obj
{
  int derived_value;
  derived_obj() : derived_value(2) { }
};

void take_bool(bool value)
{
  (void)value;
}

} // namespace

// explicit：裸指针构造必须显式；`0` 走空指针路径；容器/智能指针默认空态。
TEST(SmartPtrExplicit, ExplicitRawPointerAndNullConstruction)
{
  cxx14::unique_ptr<int> unique_int(new int(1));
  ASSERT_TRUE(unique_int.get() != 0);
  EXPECT_EQ(1, *unique_int);

  cxx14::unique_ptr<int> unique_null(0);
  EXPECT_EQ(static_cast<int *>(0), unique_null.get());

  cxx14::unique_ptr<int[]> unique_array(new int[2]());
  unique_array[0] = 4;
  EXPECT_EQ(4, unique_array[0]);
  cxx14::unique_ptr<int[]> unique_array_null(0);
  EXPECT_EQ(static_cast<int *>(0), unique_array_null.get());

  cxx14::shared_ptr<int> shared_int(new int(2));
  ASSERT_TRUE(shared_int.get() != 0);
  EXPECT_EQ(2, *shared_int);

  cxx14::shared_ptr<int> shared_null(0);
  EXPECT_EQ(static_cast<int *>(0), shared_null.get());
  EXPECT_EQ(0L, shared_null.use_count());
  /* shared_ptr(nullptr_t) 非 explicit（C++14 同形）：`= 0` 走空指针构造。 */
  cxx14::shared_ptr<int> shared_copy_init_null = 0;
  EXPECT_EQ(static_cast<int *>(0), shared_copy_init_null.get());
  EXPECT_EQ(0L, shared_copy_init_null.use_count());
}

// explicit 转换构造：unique_ptr 转换移动（异型/const/void）直接初始化可用；
// 裸指针 copy-init、向下转换、不兼容删除器由探针锁定拒绝。
TEST(SmartPtrExplicit, UniquePtrConvertingMoveAndConst)
{
  cxx14::unique_ptr<derived_obj> derived(new derived_obj);
  cxx14::unique_ptr<base_obj> base(cxx14::move(derived));
  EXPECT_EQ(static_cast<derived_obj *>(0), derived.get());
  ASSERT_TRUE(base.get() != 0);
  EXPECT_EQ(1, base->base_value);

  cxx14::unique_ptr<int> unique_int(new int(5));
  cxx14::unique_ptr<const int> unique_const(cxx14::move(unique_int));
  EXPECT_EQ(static_cast<int *>(0), unique_int.get());
  ASSERT_TRUE(unique_const.get() != 0);
  EXPECT_EQ(5, *unique_const);

  cxx14::unique_ptr<base_obj> moved(cxx14::move(base));
  EXPECT_EQ(static_cast<base_obj *>(0), base.get());
  ASSERT_TRUE(moved.get() != 0);
  cxx14::unique_ptr<base_obj> assigned;
  assigned = cxx14::move(moved);
  EXPECT_EQ(static_cast<base_obj *>(0), moved.get());
  ASSERT_TRUE(assigned.get() != 0);
}

// 隐式转换：shared_ptr 异型/const/void 隐式转换；weak_ptr 加 const 隐式；
// 去 const / void→int / 不相关类型由探针锁定拒绝。
TEST(SmartPtrExplicit, SharedPtrImplicitConstAndVoidConversions)
{
  cxx14::shared_ptr<derived_obj> derived(new derived_obj);
  cxx14::shared_ptr<base_obj> base = derived;
  EXPECT_EQ(2L, derived.use_count());
  ASSERT_TRUE(base.get() != 0);
  EXPECT_EQ(1, base->base_value);

  cxx14::shared_ptr<int> raw(new int(6));
  cxx14::shared_ptr<const int> const_shared = raw;
  EXPECT_EQ(raw.get(), const_shared.get());
  cxx14::shared_ptr<void> void_shared = raw;
  EXPECT_EQ(raw.get(), void_shared.get());
  EXPECT_EQ(3L, void_shared.use_count());

  cxx14::weak_ptr<const int> const_weak = raw;
  EXPECT_EQ(raw.get(), const_weak.lock().get());

  cxx14::shared_ptr<base_obj> moved = cxx14::move(base);
  EXPECT_EQ(static_cast<base_obj *>(0), base.get());
  ASSERT_TRUE(moved.get() != 0);
}

// P0 修复（1.1.4）：weak_ptr 从 `move(shared_ptr)` 构造/赋值（C++14
// `weak_ptr w = std::move(sp)` 由 const shared_ptr& 绑定，不消费 sp）。
TEST(SmartPtrExplicit, WeakPtrFromSharedRvalueDoesNotConsumeSource)
{
  cxx14::shared_ptr<int> source(new int(10));
  cxx14::weak_ptr<int> from_copy_init = cxx14::move(source);
  EXPECT_EQ(1L, source.use_count()); /* 不消费 sp */
  EXPECT_FALSE(from_copy_init.expired());
  {
    cxx14::shared_ptr<int> locked = from_copy_init.lock();
    ASSERT_TRUE(locked.get() != 0);
    EXPECT_EQ(10, *locked);
    EXPECT_EQ(2L, source.use_count());
  }
  EXPECT_EQ(1L, source.use_count());

  cxx14::shared_ptr<int> direct_source(new int(11));
  cxx14::weak_ptr<int> from_direct_init(cxx14::move(direct_source));
  EXPECT_EQ(1L, direct_source.use_count());
  EXPECT_EQ(11, *from_direct_init.lock());

  cxx14::weak_ptr<int> from_assignment;
  from_assignment = cxx14::move(direct_source);
  EXPECT_EQ(1L, direct_source.use_count());
  EXPECT_EQ(direct_source.get(), from_assignment.lock().get());

  /* 异型转换：weak_ptr<Base> 自 move(shared_ptr<Derived>)，源保持所有权。 */
  cxx14::shared_ptr<derived_obj> derived(new derived_obj);
  cxx14::weak_ptr<base_obj> weak_base = cxx14::move(derived);
  EXPECT_EQ(1L, derived.use_count());
  ASSERT_TRUE(weak_base.lock().get() != 0);
  EXPECT_EQ(1, weak_base.lock()->base_value);
  cxx14::weak_ptr<base_obj> weak_base_assigned;
  weak_base_assigned = cxx14::move(derived);
  EXPECT_EQ(1L, derived.use_count());
  EXPECT_EQ(static_cast<base_obj *>(derived.get()), weak_base_assigned.lock().get());

  /* 过期源：弱引用维持控制块，expired 可观察；sp 仍保持所有权直到 reset。 */
  cxx14::shared_ptr<int> gone(new int(12));
  cxx14::weak_ptr<int> weak_gone = cxx14::move(gone);
  EXPECT_EQ(1L, gone.use_count());
  gone.reset();
  EXPECT_TRUE(weak_gone.expired());
  EXPECT_EQ(0L, weak_gone.use_count());
}

// P0 修复（1.1.4）：shared_ptr 从 `move(weak_ptr)` 直接构造（C++14
// `shared_ptr s(std::move(wp))` 由 explicit const weak_ptr& 绑定，wp 不变）；
// 保持 explicit（copy-init `= move(wp)` 仍拒绝，探针锁定）与 bad_weak_ptr 语义。
TEST(SmartPtrExplicit, SharedPtrFromWeakRvalueKeepsWeakUnchanged)
{
  cxx14::shared_ptr<int> owner(new int(20));
  cxx14::weak_ptr<int> weak(owner);
  cxx14::shared_ptr<int> locked(cxx14::move(weak));
  ASSERT_TRUE(locked.get() != 0);
  EXPECT_EQ(20, *locked);
  EXPECT_EQ(2L, owner.use_count());
  EXPECT_EQ(owner.get(), weak.lock().get()); /* wp 未被移动/清空 */
  EXPECT_EQ(2L, owner.use_count());

  /* 异型 weak<Derived> 右值 → shared_ptr<Base>：地址/计数正确，wp 不变。 */
  cxx14::shared_ptr<derived_obj> derived(new derived_obj);
  cxx14::weak_ptr<derived_obj> weak_derived(derived);
  cxx14::shared_ptr<base_obj> base(cxx14::move(weak_derived));
  ASSERT_TRUE(base.get() != 0);
  EXPECT_EQ(1, base->base_value);
  EXPECT_EQ(2L, derived.use_count());
  EXPECT_EQ(derived.get(), weak_derived.lock().get());

  /* const 目标：weak_ptr<int> 右值 → shared_ptr<const int>。 */
  cxx14::shared_ptr<int> mutable_owner(new int(21));
  cxx14::weak_ptr<int> mutable_weak(mutable_owner);
  cxx14::shared_ptr<const int> const_locked(cxx14::move(mutable_weak));
  ASSERT_TRUE(const_locked.get() != 0);
  EXPECT_EQ(21, *const_locked);

  /* 过期 weak 右值：抛 bad_weak_ptr，且源 weak 保持过期。 */
  cxx14::shared_ptr<int> gone(new int(22));
  cxx14::weak_ptr<int> weak_gone(gone);
  gone.reset();
  bool threw = false;
  try
    {
      cxx14::shared_ptr<int> bad(cxx14::move(weak_gone));
      (void)bad;
    }
  catch (const cxx14::bad_weak_ptr &)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
  EXPECT_TRUE(weak_gone.expired());
}

// safe-bool：上下文（if/!/&&/?:）、static_cast<bool>、直接初始化 `bool b(up)`
// 可用；已知 B 边界（B3）：copy-init `bool b = up` 与 bool 形参实参经 safe-bool
// 隐式转换可用（C++98 无 explicit operator bool；C++14 拒绝，探针锁定）。
TEST(SmartPtrExplicit, SafeBoolContextsAndDocumentedCopyInitBoundary)
{
  cxx14::unique_ptr<int> unique_present(new int(1));
  cxx14::unique_ptr<int> unique_empty;
  cxx14::shared_ptr<int> shared_present(new int(2));
  cxx14::shared_ptr<int> shared_empty;

  EXPECT_TRUE(static_cast<bool>(unique_present));
  EXPECT_FALSE(static_cast<bool>(unique_empty));
  EXPECT_TRUE(static_cast<bool>(shared_present));
  EXPECT_FALSE(static_cast<bool>(shared_empty));

  bool direct_unique(unique_present);
  bool direct_shared(shared_present);
  EXPECT_TRUE(direct_unique);
  EXPECT_TRUE(direct_shared);

  const bool logical_context = unique_present && !unique_empty;
  EXPECT_TRUE(logical_context); /* 上下文转换：if/&& 语义等价 */
  EXPECT_EQ(1, unique_present ? 1 : 0);
  EXPECT_EQ(0, unique_empty ? 1 : 0);
  EXPECT_TRUE(!!shared_present);
  EXPECT_FALSE(!!shared_empty);

  /* B3 已知边界：safe-bool 可隐式转 bool（C++14 explicit operator bool 拒绝）。 */
  bool copy_init_unique = unique_present;
  bool copy_init_shared = shared_present;
  EXPECT_TRUE(copy_init_unique);
  EXPECT_TRUE(copy_init_shared);
  take_bool(unique_present); /* bool 形参实参：B3 边界（探针记录） */
}

// move-only：unique_ptr 仅可经 tag/转换移动；直接初始化 + 赋值 + 工厂载体。
// copy-init 从 tag/载体不可用（1.1.2 B-5/B-6 已登记，探针锁定）。
TEST(SmartPtrExplicit, UniquePtrMoveOnlyFormsAndCopyInitBoundary)
{
  cxx14::unique_ptr<int> source(new int(40));
  cxx14::unique_ptr<int> moved(cxx14::move(source));
  EXPECT_EQ(static_cast<int *>(0), source.get());
  ASSERT_TRUE(moved.get() != 0);
  EXPECT_EQ(40, *moved);

  cxx14::unique_ptr<int> from_factory(cxx14::make_unique<int>(41));
  ASSERT_TRUE(from_factory.get() != 0);
  EXPECT_EQ(41, *from_factory);

  cxx14::unique_ptr<int> assigned;
  assigned = cxx14::make_unique<int>(42);
  ASSERT_TRUE(assigned.get() != 0);
  EXPECT_EQ(42, *assigned);

  cxx14::unique_ptr<derived_obj> derived(new derived_obj);
  cxx14::unique_ptr<base_obj> base(cxx14::move(derived));
  EXPECT_EQ(static_cast<derived_obj *>(0), derived.get());
  ASSERT_TRUE(base.get() != 0);
  EXPECT_EQ(1, base->base_value);
}

// 隐式转换：unique_ptr/shared_ptr 从 unique_ptr 右值/工厂载体构造/赋值；
// weak_ptr 从工厂 shared_ptr 构造；shared_ptr 从 weak_ptr 直接构造（explicit）。
TEST(SmartPtrExplicit, SmartPtrConversionInterop)
{
  cxx14::shared_ptr<base_obj> from_factory = cxx14::make_unique<derived_obj>();
  ASSERT_TRUE(from_factory.get() != 0);
  EXPECT_EQ(1L, from_factory.use_count());
  EXPECT_EQ(1, from_factory->base_value);

  cxx14::unique_ptr<derived_obj> unique(new derived_obj);
  cxx14::shared_ptr<base_obj> from_unique = cxx14::move(unique);
  EXPECT_EQ(static_cast<derived_obj *>(0), unique.get());
  ASSERT_TRUE(from_unique.get() != 0);

  cxx14::shared_ptr<int> assigned;
  assigned = cxx14::make_unique<int>(50);
  ASSERT_TRUE(assigned.get() != 0);
  EXPECT_EQ(50, *assigned);

  /* 注：C++14 `weak_ptr w = make_shared<T>()` 中临时 shared_ptr 在完整表达式末尾
     析构，w 立即过期（std 同形）；要观察 weak 需保留 owner。 */
  cxx14::shared_ptr<int> shared_factory_owner = cxx14::make_shared<int>(51);
  cxx14::weak_ptr<int> from_shared_factory(shared_factory_owner);
  EXPECT_EQ(51, *from_shared_factory.lock());
  EXPECT_EQ(1L, shared_factory_owner.use_count());

  cxx14::shared_ptr<base_obj> weak_owner = cxx14::make_shared<derived_obj>();
  cxx14::weak_ptr<base_obj> weak_from_factory(weak_owner);
  cxx14::shared_ptr<base_obj> weak_locked = weak_from_factory.lock();
  EXPECT_EQ(weak_owner.get(), weak_locked.get());
  EXPECT_EQ(2L, weak_owner.use_count());

  /* weak→shared 直接构造为 explicit（copy-init `= wp` 由探针锁定拒绝）。 */
  cxx14::shared_ptr<int> owner(new int(52));
  cxx14::weak_ptr<int> weak(owner);
  cxx14::shared_ptr<int> direct(weak);
  ASSERT_TRUE(direct.get() != 0);
  EXPECT_EQ(52, *direct);
  EXPECT_EQ(2L, owner.use_count());
}

// 隐式转换：default_delete 跨类型隐式转换（copy-init 可用）+ 调用；
// 非删除器转换拒绝由探针锁定。
TEST(SmartPtrExplicit, DefaultDeleteImplicitConversionAndCall)
{
  cxx14::default_delete<base_obj> base_deleter =
      cxx14::default_delete<derived_obj>();
  base_obj *base_pointer = new derived_obj;
  base_deleter(base_pointer);

  cxx14::default_delete<int> int_deleter;
  int *int_pointer = new int(3);
  int_deleter(int_pointer);

  cxx14::default_delete<int> int_deleter_copy(int_deleter);
  int_deleter_copy = int_deleter;

  cxx14::unique_ptr<base_obj> owned(new derived_obj);
  ASSERT_TRUE(owned.get() != 0);
  EXPECT_EQ(1, owned->base_value);
}

// 显式转换函数族（pointer_cast）：static/dynamic/const 均可用于共享所有权；
// 不相关类型 static_pointer_cast 拒绝由探针锁定。
TEST(SmartPtrExplicit, PointerCastFamilyExplicit)
{
  cxx14::shared_ptr<derived_obj> derived(new derived_obj);
  cxx14::shared_ptr<base_obj> base = cxx14::static_pointer_cast<base_obj>(derived);
  EXPECT_EQ(2L, derived.use_count());
  ASSERT_TRUE(base.get() != 0);

  cxx14::shared_ptr<base_obj> owner(new derived_obj);
  cxx14::shared_ptr<derived_obj> back =
      cxx14::dynamic_pointer_cast<derived_obj>(owner);
  ASSERT_TRUE(back.get() != 0);
  EXPECT_EQ(2L, owner.use_count());

  cxx14::shared_ptr<const int> const_shared(new int(30));
  cxx14::shared_ptr<int> mutable_shared =
      cxx14::const_pointer_cast<int>(const_shared);
  ASSERT_TRUE(mutable_shared.get() != 0);
  EXPECT_EQ(30, *mutable_shared);
  EXPECT_EQ(2L, const_shared.use_count());
}
