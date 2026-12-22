// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr · C++98 单元测试（1.1.7 接口属性轮）：virtual / override / final。
//
// C++98 单一口径下没有 `override`/`final` 语法，无法直接观察属性关键字；本文件
// 覆盖的是这些属性所保护/依赖的**行为语义**：
//   - 多态基类经 shared_ptr / unique_ptr / allocate_shared / make_shared 的虚派发与
//     经基类指针删除（虚析构，含转换移动与转换构造）；
//   - bad_weak_ptr 的虚析构（派生类经基类指针 delete 调用派生析构）与 `what()`
//     经基类指针/成员函数指针的虚派发（override 行为；不绑定文案、不比较虚成员指针）；
//   - 过期 weak_ptr 构造 shared_ptr（S5）与未绑定 owner 的 shared_from_this()（S16）
//     抛 bad_weak_ptr，可按 bad_weak_ptr 与 std::exception 捕获（S20）。
//
// 属性关键字本身（override 错签名拒绝、final 类/控制块不可派生、is_final、
// final 分配器 P0 修复）由 C++14 对拍测试
// `tests/cxx14/smart_ptr/smart_ptr_cxx14_virtual_override_final_test.cpp` 与
// `tests/negative/smart_ptr/neg_*.cpp` 覆盖；参考 `docs/验证/1.1.7/smart_ptr.md`。

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstddef>
#include <exception>

#include <gtest/gtest.h>

namespace
{

int g_base_alive = 0;
int g_derived_alive = 0;
int g_derived_dtors = 0;

void ResetPolyCounters()
{
  g_base_alive = 0;
  g_derived_alive = 0;
  g_derived_dtors = 0;
}

// 本地文本比较（非 std oracle；仅用于断言 what() 虚派发结果）。
bool SameText(char const* lhs, char const* rhs)
{
  if (lhs == 0 || rhs == 0)
    return false;
  while (*lhs != '\0' && *lhs == *rhs)
    {
      ++lhs;
      ++rhs;
    }
  return *lhs == *rhs;
}

struct PolyBase
{
  int id;
  explicit PolyBase(int v = 0) : id(v) { ++g_base_alive; }
  virtual ~PolyBase() { --g_base_alive; }
  virtual int kind() const { return 1; }
  int base_value() const { return id; }
};

struct PolyDerived : public PolyBase
{
  int extra;
  explicit PolyDerived(int v, int e = 0) : PolyBase(v), extra(e) { ++g_derived_alive; }
  ~PolyDerived()
  {
    --g_derived_alive;
    ++g_derived_dtors;
  }
  int kind() const { return 2; }
  int derived_value() const { return extra; }
};

// 可继续派生的第三层（确认非 final 类可正常继承）。
struct MoreDerived : public PolyDerived
{
  explicit MoreDerived(int v) : PolyDerived(v, 1) { }
  int kind() const { return 3; }
};

struct TrackedBadWeak : public cxx14::bad_weak_ptr
{
  static int alive;
  static int dtor_calls;
  TrackedBadWeak() { ++alive; }
  ~TrackedBadWeak() throw()
  {
    --alive;
    ++dtor_calls;
  }
  char const* what() const throw() { return "tracked_bad_weak"; }
};

int TrackedBadWeak::alive = 0;
int TrackedBadWeak::dtor_calls = 0;

struct EsftOwner : public cxx14::enable_shared_from_this<EsftOwner>
{
  int value;
  explicit EsftOwner(int v) : value(v) { }
};

// CONTRACT: smart_ptr:S2
// CONTRACT: smart_ptr:S8
// CONTRACT: smart_ptr:S14
// 多态基类经 shared_ptr 的虚派发与经基类指针删除（虚析构）；raw new /
// allocate_shared / make_shared 三条 owner 建立路径，含派生类转换成基类指针。
TEST(SmartPtrVirtualDispatch, SharedPtrPolymorphicDeleteAndDispatch)
{
  ResetPolyCounters();
  {
    cxx14::shared_ptr<PolyBase> p(new PolyDerived(5, 50));
    ASSERT_TRUE(p.get() != 0);
    EXPECT_EQ(2, p->kind());          // 虚派发到 PolyDerived::kind
    EXPECT_EQ(5, p->base_value());
    EXPECT_EQ(5, p->id);
    EXPECT_EQ(1, g_base_alive);
    EXPECT_EQ(1, g_derived_alive);
    EXPECT_EQ(0, g_derived_dtors);
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);

  // allocate_shared<Derived> → shared_ptr<Base>（转换构造共享同一控制块）。
  ResetPolyCounters();
  {
    cxx14::shared_ptr<PolyDerived> d =
        cxx14::allocate_shared<PolyDerived>(cxx14::allocator<PolyDerived>(), 7, 70);
    cxx14::shared_ptr<PolyBase> p(d);
    ASSERT_TRUE(p.get() != 0);
    EXPECT_EQ(2, p->kind());
    EXPECT_EQ(7, p->base_value());
    EXPECT_EQ(2L, p.use_count());
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);

  // make_shared<Derived> → shared_ptr<Base>。
  ResetPolyCounters();
  {
    cxx14::shared_ptr<PolyDerived> d = cxx14::make_shared<PolyDerived>(13, 130);
    cxx14::shared_ptr<PolyBase> p(d);
    EXPECT_EQ(2, p->kind());
    EXPECT_EQ(13, p->base_value());
    EXPECT_EQ(2L, p.use_count());
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);

  // 虚派发对第三层派生同样成立（非 final 多态类可派生）。
  ResetPolyCounters();
  {
    cxx14::shared_ptr<PolyBase> p(new MoreDerived(2));
    EXPECT_EQ(3, p->kind());
    EXPECT_EQ(2, p->base_value());
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);
}

// CONTRACT: smart_ptr:U2
// CONTRACT: smart_ptr:U5
// CONTRACT: smart_ptr:U6
// 多态基类经 unique_ptr 的虚派发与经基类指针删除（虚析构）；含派生→基类转换移动。
TEST(SmartPtrVirtualDispatch, UniquePtrPolymorphicDeleteAndConvertingMove)
{
  ResetPolyCounters();
  {
    cxx14::unique_ptr<PolyBase> p(new PolyDerived(9, 90));
    ASSERT_TRUE(p.get() != 0);
    EXPECT_EQ(2, p->kind());
    EXPECT_EQ(9, p->base_value());
    EXPECT_EQ(1, g_base_alive);
    EXPECT_EQ(1, g_derived_alive);
    EXPECT_EQ(0, g_derived_dtors);
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);

  // 转换移动：unique_ptr<Derived> → unique_ptr<Base>，源置空，删除经虚析构。
  ResetPolyCounters();
  {
    cxx14::unique_ptr<PolyDerived> d(new PolyDerived(11, 110));
    cxx14::unique_ptr<PolyBase> p(cxx14::move(d));
    EXPECT_TRUE(d.get() == 0);
    ASSERT_TRUE(p.get() != 0);
    EXPECT_EQ(2, p->kind());
    EXPECT_EQ(11, p->base_value());
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(1, g_derived_dtors);

  // reset 经基类指针删除；release 转移所有权后由调用方基类指针 delete。
  ResetPolyCounters();
  {
    cxx14::unique_ptr<PolyBase> p(new PolyDerived(15, 150));
    cxx14::unique_ptr<PolyBase> q(new PolyDerived(16, 160));
    p.reset();
    EXPECT_EQ(1, g_base_alive);      // q 仍持有第二个对象
    EXPECT_EQ(1, g_derived_alive);
    EXPECT_EQ(1, g_derived_dtors);
    PolyBase* raw = q.release();
    ASSERT_TRUE(raw != 0);
    EXPECT_EQ(2, raw->kind());
    delete raw;
  }
  EXPECT_EQ(0, g_base_alive);
  EXPECT_EQ(0, g_derived_alive);
  EXPECT_EQ(2, g_derived_dtors);
}

// CONTRACT: smart_ptr:S20
// bad_weak_ptr 的虚析构：派生类对象经基类指针 delete 必须调用派生析构；what() 经
// 基类指针/引用派发到派生覆盖；可作为 std::exception 捕获（不绑定文案）。
TEST(SmartPtrVirtualDispatch, BadWeakPtrVirtualDestructorThroughBasePointer)
{
  TrackedBadWeak::alive = 0;
  TrackedBadWeak::dtor_calls = 0;

  cxx14::bad_weak_ptr* base = new TrackedBadWeak();
  EXPECT_EQ(1, TrackedBadWeak::alive);
  EXPECT_EQ(0, TrackedBadWeak::dtor_calls);
  delete base;                     // 虚析构必须调用 ~TrackedBadWeak
  EXPECT_EQ(0, TrackedBadWeak::alive);
  EXPECT_EQ(1, TrackedBadWeak::dtor_calls);

  // 经基类引用虚派发。
  TrackedBadWeak derived;
  cxx14::bad_weak_ptr& as_base = derived;
  char const* overlapped = as_base.what();
  ASSERT_TRUE(overlapped != 0);
  EXPECT_NE('\0', *overlapped);
  EXPECT_TRUE(SameText(overlapped, "tracked_bad_weak"));

  // 经 std::exception 基类引用虚派发（层级保持）。
  const std::exception& as_std_exception = derived;
  char const* via_std = as_std_exception.what();
  ASSERT_TRUE(via_std != 0);
  EXPECT_NE('\0', *via_std);

  // 可作为 std::exception 捕获，且捕获后的 what() 仍为派生覆盖。
  bool caught = false;
  try
    {
      throw derived;
    }
  catch (const std::exception& exception)
    {
      caught = true;
      char const* caught_what = exception.what();
      ASSERT_TRUE(caught_what != 0);
      EXPECT_TRUE(SameText(caught_what, "tracked_bad_weak"));
    }
  EXPECT_TRUE(caught);

  // 对象切片：按值按基类拷贝后 what() 仍可调用（基类虚表，不崩溃、非空）。
  cxx14::bad_weak_ptr sliced(derived);
  char const* sliced_what = sliced.what();
  ASSERT_TRUE(sliced_what != 0);
  EXPECT_NE('\0', *sliced_what);
}

// CONTRACT: smart_ptr:S20
// `what()` 经成员函数指针虚派发：基类成员指针绑定到派生对象时派发到派生覆盖；
// 不比较虚成员函数指针（标准未规定其相等性），只比较调用结果。
TEST(SmartPtrVirtualDispatch, BadWeakPtrWhatDispatchesThroughMemberPointer)
{
  typedef char const* (cxx14::bad_weak_ptr::*WhatPtr)() const;
  WhatPtr base_ptr = &cxx14::bad_weak_ptr::what;

  cxx14::bad_weak_ptr base;
  TrackedBadWeak derived;

  char const* base_what = (base.*base_ptr)();
  ASSERT_TRUE(base_what != 0);
  EXPECT_NE('\0', *base_what);
  EXPECT_FALSE(SameText(base_what, "tracked_bad_weak"));

  // 基类成员指针经派生对象调用：虚派发 → 派生覆盖。
  char const* derived_via_base = (derived.*base_ptr)();
  ASSERT_TRUE(derived_via_base != 0);
  EXPECT_TRUE(SameText(derived_via_base, "tracked_bad_weak"));

  // 派生成员指针经派生对象直接调用（不转成基类成员指针类型：C++98 异常规范是
  // 成员函数指针类型的一部分，转换规则随编译器而异，避免依赖）。
  char const* derived_direct = (derived.*&TrackedBadWeak::what)();
  ASSERT_TRUE(derived_direct != 0);
  EXPECT_TRUE(SameText(derived_direct, "tracked_bad_weak"));

  // 经基类引用调用成员指针：同样虚派发。
  cxx14::bad_weak_ptr& ref = derived;
  char const* via_ref = (ref.*base_ptr)();
  ASSERT_TRUE(via_ref != 0);
  EXPECT_TRUE(SameText(via_ref, "tracked_bad_weak"));
}

// CONTRACT: smart_ptr:S5
// CONTRACT: smart_ptr:S16
// CONTRACT: smart_ptr:S19
// CONTRACT: smart_ptr:S20
// 过期 weak_ptr 构造 shared_ptr 抛 bad_weak_ptr（S5）；未绑定 owner 的
// shared_from_this 抛 bad_weak_ptr（S16）；均可按 bad_weak_ptr 与 std::exception 捕获。
TEST(SmartPtrVirtualDispatch, ExpiredWeakAndUnownedFromThisThrowBadWeakPtr)
{
  cxx14::shared_ptr<PolyBase> owner(new PolyDerived(3, 30));
  cxx14::weak_ptr<PolyBase> weak(owner);
  owner.reset();
  EXPECT_TRUE(weak.expired());

  bool caught_bad_weak = false;
  try
    {
      cxx14::shared_ptr<PolyBase> expired(weak);
      (void)expired;
    }
  catch (const cxx14::bad_weak_ptr& exception)
    {
      caught_bad_weak = true;
      ASSERT_TRUE(exception.what() != 0);
      EXPECT_NE('\0', *exception.what());
    }
  EXPECT_TRUE(caught_bad_weak);

  bool caught_as_std = false;
  try
    {
      cxx14::shared_ptr<PolyBase> expired(weak);
      (void)expired;
    }
  catch (const std::exception& exception)
    {
      caught_as_std = true;
      ASSERT_TRUE(exception.what() != 0);
    }
  EXPECT_TRUE(caught_as_std);

  // 未绑定 owner 的 shared_from_this 抛 bad_weak_ptr（而非空 shared_ptr）。
  EsftOwner unowned(8);
  bool caught_from_this = false;
  try
    {
      cxx14::shared_ptr<EsftOwner> self = unowned.shared_from_this();
      (void)self;
    }
  catch (const cxx14::bad_weak_ptr&)
    {
      caught_from_this = true;
    }
  EXPECT_TRUE(caught_from_this);

  // 已绑定 owner：shared_from_this 成功且共享同一控制块。
  cxx14::shared_ptr<EsftOwner> owned(new EsftOwner(9));
  cxx14::shared_ptr<EsftOwner> self = owned->shared_from_this();
  EXPECT_EQ(owned.get(), self.get());
  EXPECT_EQ(2L, owned.use_count());
  EXPECT_EQ(9, self->value);
}

} // namespace
