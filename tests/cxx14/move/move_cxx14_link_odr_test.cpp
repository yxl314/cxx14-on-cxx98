// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 move 模块 1.1.9 声明与链接（2-TU ODR）C++14 测试：主翻译单元。
//
// 与 move_cxx14_link_odr_test_tu2.cpp 由 tests/CMakeLists.txt 的
// `<stem>_test_*.cpp` 自动链接成同一可执行文件（不改 CMake）。只包含公开
// 聚合头 <cxx14/move/move.hpp>、共享声明头、gtest 与标准头；不引用 detail/、
// 不写平台/编译器/标准宏。
//
// 审计面：
//  * 1.1.9 P0：tag 转换构造的默认实参不得吸收越权二参——C++14 下
//    `tag<Base>(tag<Derived>(d), 0)`、`(..., {})`、`(..., nullptr)` 必须与
//    C++14 对应式 `Base&& r(std::move(d), 0/...)` 一样被拒绝；合法单参
//    （直接初始化/复制初始化/const/引用标签/载体切片）保持可行（B 边界）。
//  * inline 函数与模板实例化跨 TU 为同一实体；函数局部静态计数器唯一。
//  * rvalue 载体窃取、swap、exchange（含 tag 新值入口）跨 TU 行为一致。
//  * noexcept 面：tag 载体构造/转换构造保持 `noexcept`（X-1 同源），
//    swap 无规范（既有 B 边界，不把它误升为 A）。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>

#include "unit/move/move_linkage_shared.hpp"

#include <cstddef>
#include <type_traits>
#include <utility>

namespace
{

using move_linkage_test::count_fn;
using move_linkage_test::exchange_fn;
using move_linkage_test::exchange_tag_fn;
using move_linkage_test::fwd_fn;
using move_linkage_test::link_base;
using move_linkage_test::link_derived;
using move_linkage_test::link_other;
using move_linkage_test::make_rvalue_copy_fn;
using move_linkage_test::make_rvalue_fn;
using move_linkage_test::move_fn;
using move_linkage_test::move_if_noexcept_fn;
using move_linkage_test::movable;
using move_linkage_test::swap_fn;
using move_linkage_test::tag_get_fn;
using move_linkage_test::tu2_carrier_steal;
using move_linkage_test::tu2_count_addr;
using move_linkage_test::tu2_count_ref;
using move_linkage_test::tu2_exchange_addr;
using move_linkage_test::tu2_exchange_movable;
using move_linkage_test::tu2_exchange_tag_addr;
using move_linkage_test::tu2_exchange_tag_movable;
using move_linkage_test::tu2_forward_addr;
using move_linkage_test::tu2_live_count;
using move_linkage_test::tu2_make_rvalue_addr;
using move_linkage_test::tu2_make_rvalue_copy_addr;
using move_linkage_test::tu2_move_addr;
using move_linkage_test::tu2_move_if_noexcept_addr;
using move_linkage_test::tu2_swap_addr;
using move_linkage_test::tu2_swap_movable;
using move_linkage_test::tu2_tag_convert;
using move_linkage_test::tu2_tag_convert_copy_init;
using move_linkage_test::tu2_tag_get_addr;
using move_linkage_test::tu2_trait_copyonly_nothrow;
using move_linkage_test::tu2_trait_movable_nothrow;
using move_test_support::all_constructions_destroyed;
using move_test_support::copy_only;
using move_test_support::tag_ctor_copy_assign;

// CONTRACT: move:B1 —— tag 转换构造边界（P0 修复约束面；C++14 无第二形参）。
// 1.1.9 B1（声明与链接边界）：tag 转换构造的约束面。
// C++14 对应式：`Base&& r(std::move(d))` 可绑定（派生→基类），而
// `Base&& r(std::move(d), 0)` / `(..., nullptr)` 被标准拒绝；本库以 tag 为载体，
// 约束不满足时 SFINAE 掉、越权二参不可借默认实参通过。
static_assert(std::is_constructible<cxx14::tag<link_base>,
                                    cxx14::tag<link_derived>>::value,
              "tag<Base> 必须可由 tag<Derived> 单参构造");
static_assert(std::is_convertible<cxx14::tag<link_derived>,
                                  cxx14::tag<link_base>>::value,
              "tag<Base> 转换构造为非 explicit（复制初始化合法）");
static_assert(std::is_constructible<cxx14::tag<const link_base>,
                                    cxx14::tag<link_derived>>::value,
              "tag<const Base> 必须可由 tag<Derived> 构造");
static_assert(std::is_constructible<cxx14::tag<link_base&>,
                                    cxx14::tag<link_derived>>::value,
              "tag<Base&> 必须可由 tag<Derived> 构造");
static_assert(std::is_constructible<cxx14::tag<const link_base&>,
                                    cxx14::tag<link_derived>>::value,
              "tag<const Base&> 必须可由 tag<Derived> 构造");
static_assert(!std::is_constructible<cxx14::tag<link_base>,
                                     cxx14::tag<link_other>>::value,
              "无继承关系的 tag<Other> 不得转换为 tag<Base>");
static_assert(!std::is_convertible<cxx14::tag<link_other>,
                                   cxx14::tag<link_base>>::value,
              "无继承关系的 tag<Other> 不得隐式转为 tag<Base>");

// P0 正锁：越权第二实参（0 / nullptr）不得被默认实参吸收。
static_assert(!std::is_constructible<cxx14::tag<link_base>,
                                     cxx14::tag<link_derived>, int>::value,
              "1.1.9 P0：tag<Base>(tag<Derived>(d), 0) 必须被拒绝");
static_assert(!std::is_constructible<cxx14::tag<link_base>,
                                     cxx14::tag<link_derived>,
                                     std::nullptr_t>::value,
              "1.1.9 P0：tag<Base>(tag<Derived>(d), nullptr) 必须被拒绝");
static_assert(!std::is_constructible<cxx14::tag<const link_base>,
                                     cxx14::tag<link_derived>, int>::value,
              "1.1.9 P0：const 目标同样不得吸收越权第二实参");

// C++14 标准参照（GCC 6.4 / 宿主 std 可观察语义）：右值引用的单参绑定成立，
// 带第二实参的初始化被标准拒绝。
static_assert(std::is_constructible<link_base&&, link_derived&&>::value,
              "C++14 参照：Base&& 可由 Derived&& 绑定");
static_assert(std::is_convertible<link_derived&&, link_base&&>::value,
              "C++14 参照：Derived&& 可隐式转为 Base&&");
static_assert(!std::is_constructible<link_base&&, link_derived&&, int>::value,
              "C++14 参照：Base&& r(std::move(d), 0) 必须被拒绝");
static_assert(!std::is_constructible<link_base&&, link_derived&&,
                                     std::nullptr_t>::value,
              "C++14 参照：Base&& r(std::move(d), nullptr) 必须被拒绝");

// 既有 tag<void> 占位边界（私有构造，不可构造）。
static_assert(!std::is_constructible<cxx14::tag<void>>::value,
              "tag<void> 占位不可默认构造");
static_assert(!std::is_constructible<cxx14::tag<void>, int>::value,
              "tag<void> 占位不可由实参构造");

// CONTRACT: move:B3 —— noexcept 面（X-1 同源；swap/exchange 保留既有 B 边界）。
// noexcept 面（X-1 同源，1.1.5 已登记；1.1.9 复核未被转换构造修复回退）。
static_assert(noexcept(cxx14::move(::std::declval<movable&>())),
              "move(movable&) 必须无抛");
static_assert(noexcept(cxx14::move_if_noexcept(::std::declval<movable&>())),
              "move_if_noexcept(movable&) 必须无抛");
static_assert(noexcept(cxx14::forward<movable>(
                ::std::declval<const cxx14::tag<movable>&>())),
              "forward<movable>(tag) 必须无抛");
static_assert(noexcept(cxx14::tag<movable>(::std::declval<movable&>())),
              "tag 值构造必须无抛");
static_assert(noexcept(cxx14::tag<link_base>(
                cxx14::tag<link_derived>(::std::declval<link_derived&>()))),
              "tag 转换构造（含默认实参）必须保持无抛");
static_assert(!noexcept(cxx14::swap(::std::declval<movable&>(),
                                    ::std::declval<movable&>())),
              "既有 B 边界：swap 无 noexcept 规范，不得误升为 A");
static_assert(cxx14::move_traits<movable>::nothrow_move == 1,
              "movable 有 tag 构造 -> 默认 nothrow_move=1");
static_assert(cxx14::move_traits<copy_only>::nothrow_move == 0,
              "copy_only 无 tag 构造 -> 默认 nothrow_move=0");
static_assert(cxx14::move_traits<tag_ctor_copy_assign>::nothrow_move == 1,
              "tag_ctor_copy_assign 有 tag 构造 -> nothrow_move=1");

// CONTRACT: move:B2 —— 声明/链接载体：跨 TU 地址、模板实例化、函数局部静态
// 与用户类型同一实体；无静态数据成员/匿名命名空间/外部 C 声明。
TEST(MoveCxx14LinkOdr, InlineFunctionsAndTemplateAddressesMatchAcrossTUs)
{
  count_fn cnt = &movable::count;
  EXPECT_TRUE(tu2_count_addr() == cnt);

  tag_get_fn get = &cxx14::tag<movable>::get;
  EXPECT_TRUE(tu2_tag_get_addr() == get);

  move_fn mv = &cxx14::move<movable>;
  EXPECT_TRUE(tu2_move_addr() == mv);

  move_if_noexcept_fn mne = &cxx14::move_if_noexcept<movable>;
  EXPECT_TRUE(tu2_move_if_noexcept_addr() == mne);

  fwd_fn fwd = &cxx14::forward<movable>;
  EXPECT_TRUE(tu2_forward_addr() == fwd);

  make_rvalue_fn mr = &cxx14::make_rvalue<movable>;
  EXPECT_TRUE(tu2_make_rvalue_addr() == mr);

  make_rvalue_copy_fn mrc = &cxx14::make_rvalue_copy<movable>;
  EXPECT_TRUE(tu2_make_rvalue_copy_addr() == mrc);

  swap_fn sw = &cxx14::swap<movable>;
  EXPECT_TRUE(tu2_swap_addr() == sw);

  exchange_fn ex = &cxx14::exchange<movable>;
  exchange_tag_fn ext = &cxx14::exchange<movable>;
  EXPECT_TRUE(tu2_exchange_addr() == ex);
  EXPECT_TRUE(tu2_exchange_tag_addr() == ext);
}

TEST(MoveCxx14LinkOdr, TagConversionRuntimeAndStdParity)
{
  link_derived d(37, 5);

  cxx14::tag<link_base> direct = tu2_tag_convert(d);
  EXPECT_TRUE(&direct.get() == static_cast<link_base*>(&d));
  EXPECT_EQ(37, direct.get().value);
  EXPECT_EQ(5, d.extra);

  cxx14::tag<link_base> copy_init = tu2_tag_convert_copy_init(d);
  EXPECT_TRUE(&copy_init.get() == static_cast<link_base*>(&d));
  EXPECT_EQ(37, copy_init.get().value);

  /* C++14 参照：std::move 的派生→基类右值绑定，对应 tag<Base> 的转换语义。 */
  link_derived ref_d(40, 6);
  link_base&& std_ref = ::std::move(ref_d);
  EXPECT_TRUE(&std_ref == static_cast<link_base*>(&ref_d));
  EXPECT_EQ(40, std_ref.value);
}

TEST(MoveCxx14LinkOdr, ValidConversionPathsAndCarrierSlicing)
{
  link_derived d(8, 2);

  cxx14::tag<const link_base> const_base = cxx14::move(d);
  EXPECT_TRUE(&const_base.get() == static_cast<const link_base*>(&d));
  EXPECT_EQ(8, const_base.get().value);

  cxx14::tag<link_base&> base_ref = cxx14::move(d);
  EXPECT_TRUE(&base_ref.get() == static_cast<link_base*>(&d));

  cxx14::tag<const link_base&> const_base_ref = cxx14::move(d);
  EXPECT_TRUE(&const_base_ref.get() == static_cast<const link_base*>(&d));

  movable resource(12);
  cxx14::tag<const movable> const_movable = cxx14::move(resource);
  EXPECT_TRUE(&const_movable.get() == &resource);
  EXPECT_EQ(12, const_movable.get().value);

  /* 载体切片借用：tag<Base> 自 rvalue<Derived> 转换，载体存活期间有效。 */
  link_derived d2(21, 3);
  cxx14::rvalue<link_derived> carrier(cxx14::move(d2));
  cxx14::tag<link_base> borrow = carrier;
  EXPECT_TRUE(&borrow.get() == static_cast<link_base*>(&carrier.get()));
  EXPECT_EQ(21, borrow.get().value);
  borrow.get().value = 22;
  EXPECT_EQ(22, carrier.get().value);
}

TEST(MoveCxx14LinkOdr, NothrowTraitAndNoexceptStateAcrossTUs)
{
  EXPECT_TRUE(tu2_trait_movable_nothrow());
  EXPECT_FALSE(tu2_trait_copyonly_nothrow());

  movable m(3);
  cxx14::tag<movable> tagged = cxx14::move_if_noexcept(m);
  EXPECT_TRUE(&tagged.get() == &m);

  copy_only c(4);
  const copy_only& fallback = cxx14::move_if_noexcept(c);
  EXPECT_TRUE(&fallback == &c);
  EXPECT_EQ(4, fallback.value);
}

TEST(MoveCxx14LinkOdr, CarrierSwapExchangeAndSingletonAcrossTUs)
{
  movable::reset();
  EXPECT_EQ(&movable::count(), &tu2_count_ref());
  EXPECT_EQ(0, movable::count().live);
  EXPECT_EQ(0, tu2_live_count());

  {
    movable src(11);
    cxx14::rvalue<movable> carrier = tu2_carrier_steal(src);

    EXPECT_FALSE(carrier.empty());
    EXPECT_TRUE(&carrier.get() != &src);
    EXPECT_EQ(11, carrier.get().value);
    EXPECT_EQ(0, src.value);
    EXPECT_EQ(2, movable::count().live); /* src + 载体内部对象 */
    EXPECT_EQ(2, tu2_live_count());
  }
  EXPECT_EQ(0, movable::count().live);
  EXPECT_TRUE(all_constructions_destroyed(movable::count()));

  movable::reset();
  {
    movable a(1);
    movable b(2);

    tu2_swap_movable(a, b);
    EXPECT_EQ(2, a.value);
    EXPECT_EQ(1, b.value);

    movable old = tu2_exchange_movable(a, b);
    EXPECT_EQ(2, old.value);
    EXPECT_EQ(1, a.value);
    EXPECT_EQ(1, b.value);

    movable c(5);
    movable d(6);
    cxx14::rvalue<movable> carried =
      tu2_exchange_tag_movable(c, cxx14::tag<movable>(d));
    EXPECT_EQ(5, carried.get().value);
    EXPECT_EQ(6, c.value);
    EXPECT_EQ(0, d.value);
  }
  EXPECT_EQ(0, movable::count().live);
  EXPECT_TRUE(all_constructions_destroyed(movable::count()));
}

} // namespace
