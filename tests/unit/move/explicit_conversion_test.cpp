// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// move 单元测试：explicit / safe-bool / 隐式转换 / move-only（1.1.4 第一轮）。
//
// 审计面（docs/验证/1.1.4/move.md）：
//   * explicit：`tag(T&)` 显式（普通左值不隐式变 tag，契约 #28）；`rvalue(T*)`/
//     `rvalue(T&)` 显式；`rvalue(const tag<T>&)` 非 explicit（copy-init 存包装）；
//     负向（copy-init 拒绝）由桌面探针锁定。
//   * P0 修复（1.1.4）：C++14 的 `T&&` 在调用点执行「派生→基类 / cv 限定」隐式
//     转换（`Base b(std::move(derived))`、`Base&& r = std::move(derived)`）：
//     tag<T> 作为 T&& 载体补**转换构造**（`tag<Derived>` → `tag<Base>` /
//     `tag<const Base>` / `tag<Base&>` …），仅当指针可隐式转换时可用；反向
//     （去 cv/向下/不相关/私有或二义基类）保持编译期拒绝。move(derived) 经
//     基类 tag 构造、fwd/move_if_noexcept(derived) 经基类 tag 构造、载体切片
//     `tag<Base> t = carrier`、`Base b(make_rvalue(new Derived))` 等随之可用。
//   * 隐式转换/消费边界：可拷贝 `T y = move(x)`/按值形参可用；move-only 的
//     copy-init/按值形参不可用（C++98 copy-init 在用户定义转换后仍要求可访问
//     拷贝构造）；`const T& r = move(x)` 可编译但经 tag 构造临时量（源被搬空，
//     与 std 绑定原对象不同，登记 B）；`move(derived)` 绑定 `const Base&` 仍需
//     第二重用户定义转换（不可用，登记 B）。
//   * safe-bool / traits：`is_tag`/`is_rvalue` 继承 integral_constant，布尔/整型
//     隐式转换与 std::integral_constant 同形（无额外泄漏）；`tag`/`rvalue` 自身
//     无 bool 转换；`move_traits<T>::nothrow_move` 为整型申报位。
//   * move-only：`unique_ptr` 式资源经 tag/rvalue 搬运不复制；`rvalue<MO>` 复制即
//     转移（1.1.3 B-1）；`make_rvalue_copy` 对 move-only 编译期拒绝。
//
// 只使用公开接口：<cxx14/move/move.hpp> 与 "unit/move/support_move_types.hpp"；
// 无平台/编译器/标准分支。负向由 /home/wpx/桌面/tmp/cxx14-114-probes-move/
// run_move_explicit_probes.py（59 项）与 run_derived_probes.py（20 项）锁定。
#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>

#include "unit/move/support_move_types.hpp"

namespace
{

using move_test_support::copy_only;
using move_test_support::movable;

struct base_obj
{
  int value;

  explicit base_obj(int v) : value(v) { }
  base_obj(const cxx14::tag<base_obj> &other)
    : value(other.get().value)
  {
    other.get().value = 0;
  }
  base_obj &operator=(const cxx14::tag<base_obj> &other)
  {
    value = other.get().value;
    other.get().value = 0;
    return *this;
  }
  base_obj(const base_obj &other) : value(other.value) { }
  base_obj &operator=(const base_obj &other)
  {
    value = other.value;
    return *this;
  }
};

struct derived_obj : base_obj
{
  int extra;

  derived_obj() : base_obj(7), extra(8) { }
};

// 自带 tag 构造的派生类（nothrow_move 默认由 has_tag_ctor 判真）。
struct derived_tagged : base_obj
{
  int extra;

  derived_tagged() : base_obj(9), extra(10) { }
  derived_tagged(const cxx14::tag<derived_tagged> &other)
    : base_obj(other.get().value), extra(other.get().extra)
  {
    other.get().value = 0;
    other.get().extra = 0;
  }
};

struct custom_tagged
{
  int value;

  explicit custom_tagged(int v) : value(v) { }
  custom_tagged(const cxx14::tag<custom_tagged> &other)
    : value(other.get().value)
  {
    other.get().value = 0;
  }
};

// 仅可 tag 移动的资源（拷贝私有未定义）：验证搬运不复制。
struct move_only
{
  int value;

  static int &live()
  {
    static int count = 0;
    return count;
  }
  static int &tag_ctors()
  {
    static int count = 0;
    return count;
  }
  static void reset()
  {
    live() = 0;
    tag_ctors() = 0;
  }

  explicit move_only(int v) : value(v) { ++live(); }
  move_only(const cxx14::tag<move_only> &other)
    : value(other.get().value)
  {
    other.get().value = 0;
    ++live();
    ++tag_ctors();
  }
  move_only &operator=(const cxx14::tag<move_only> &other)
  {
    value = other.get().value;
    other.get().value = 0;
    return *this;
  }
  ~move_only() { --live(); }

private:
  move_only(const move_only &);
  move_only &operator=(const move_only &);
};

} // namespace

namespace cxx14
{

template<>
struct move_traits<custom_tagged> : move_traits_base<custom_tagged>
{
  enum { nothrow_move = 0 };
};

} // namespace cxx14

// CONTRACT: move:28 —— tag 值构造 explicit（普通左值不隐式变 tag）；显式直接
// 构造/拷贝/赋值/写穿；显式 move 语义（契约 #1/#2）。
TEST(MoveExplicit, TagExplicitValueConstructionAndCopy)
{
  int value = 1;
  cxx14::tag<int> tag_value(value);
  EXPECT_TRUE(&tag_value.get() == &value);
  tag_value.get() = 2;
  EXPECT_EQ(2, value);

  cxx14::tag<int> copied(tag_value);
  copied.get() = 3;
  EXPECT_EQ(3, value);

  cxx14::tag<int> other(value);
  other.get() = 4;
  tag_value = other; /* 拷贝赋值：借用重绑定 */
  tag_value.get() = 5;
  EXPECT_EQ(5, value);

  movable resource(6);
  cxx14::tag<movable> resource_tag(resource); /* explicit 直接构造 */
  EXPECT_TRUE(&resource_tag.get() == &resource);
  resource_tag.get().value = 7;
  EXPECT_EQ(7, resource.value);
}

// CONTRACT: move:1 —— P0（1.1.4）：tag 转换构造覆盖「派生→基类 / cv 限定」隐式
// 转换（C++14 T&& 的标准转换）：tag<Base> ← tag<Derived> / tag<const Base> /
// tag<Base&> / tag<const Base&>，以及 tag<const T> ← tag<T>、tag<T&> ↔ tag<T>。
TEST(MoveExplicit, TagDerivedToBaseAndCvConversions)
{
  derived_obj derived;

  cxx14::tag<base_obj> base_copy_init = cxx14::move(derived);
  EXPECT_TRUE(&base_copy_init.get() == static_cast<base_obj *>(&derived));
  EXPECT_EQ(7, base_copy_init.get().value);
  base_copy_init.get().value = 70;
  EXPECT_EQ(70, derived.value);

  cxx14::tag<base_obj> base_direct_init(cxx14::move(derived));
  EXPECT_TRUE(&base_direct_init.get() == static_cast<base_obj *>(&derived));

  cxx14::tag<const base_obj> const_base = cxx14::move(derived);
  EXPECT_TRUE(&const_base.get() == static_cast<const base_obj *>(&derived));
  EXPECT_EQ(70, const_base.get().value);

  cxx14::tag<base_obj &> base_reference = cxx14::move(derived);
  EXPECT_TRUE(&base_reference.get() == static_cast<base_obj *>(&derived));

  cxx14::tag<const base_obj &> const_base_reference = cxx14::move(derived);
  EXPECT_TRUE(&const_base_reference.get()
              == static_cast<const base_obj *>(&derived));

  movable resource(8);
  cxx14::tag<const movable> const_movable = cxx14::move(resource);
  EXPECT_TRUE(&const_movable.get() == &resource);
  EXPECT_EQ(8, const_movable.get().value);

  /* 引用归一标签与值标签同址（tag<T&> 与 tag<T> 等价可用，契约 #3）。 */
  int scalar = 9;
  cxx14::tag<int> scalar_tag = cxx14::tag<int &>(scalar);
  EXPECT_TRUE(&scalar_tag.get() == &scalar);
  cxx14::tag<int &> scalar_reference_tag = cxx14::tag<int>(scalar);
  EXPECT_TRUE(&scalar_reference_tag.get() == &scalar);
  scalar_reference_tag.get() = 10;
  EXPECT_EQ(10, scalar);

  /* cv 限定：T → const T / volatile T 可隐式，写穿语义按 cv 返回。 */
  cxx14::tag<const int> const_scalar = scalar_tag;
  EXPECT_TRUE(&const_scalar.get() == &scalar);
  cxx14::tag<volatile int> volatile_scalar = scalar_tag;
  EXPECT_TRUE(&volatile_scalar.get() == &scalar);
}

// CONTRACT: move:1 —— P0 消费点：派生→基类移动构造 `Base b(cxx14::move(d))`、
// move_if_noexcept(derived_tagged)、fwd(move(derived))、载体切片与
// `Base b(make_rvalue(new Derived))`，均经基类 tag 构造窃取基类子对象。
TEST(MoveExplicit, DerivedMoveConsumptionThroughBaseTagConstructor)
{
  derived_obj derived;
  base_obj base(cxx14::move(derived));
  EXPECT_EQ(7, base.value);
  EXPECT_EQ(0, derived.value); /* 基类子对象被搬空 */

  derived_tagged tagged;
  base_obj from_tagged(cxx14::move(tagged));
  EXPECT_EQ(9, from_tagged.value);
  EXPECT_EQ(0, tagged.value);
  EXPECT_EQ(10, tagged.extra); /* 仅基类子对象被搬走 */

  derived_tagged tagged2;
  base_obj from_noexcept(cxx14::move_if_noexcept(tagged2));
  EXPECT_EQ(9, from_noexcept.value);
  EXPECT_EQ(0, tagged2.value);

  derived_obj derived2;
  base_obj from_fwd(cxx14::fwd(cxx14::move(derived2)));
  EXPECT_EQ(7, from_fwd.value);
  EXPECT_EQ(0, derived2.value);

  base_obj from_carrier(cxx14::make_rvalue(new derived_obj));
  EXPECT_EQ(7, from_carrier.value);

  /* 载体切片借用：tag<Base> 自 rvalue<Derived> 转换，载体存活期间有效。 */
  derived_obj derived3;
  cxx14::rvalue<derived_obj> carrier(cxx14::move(derived3));
  cxx14::tag<base_obj> base_borrow = carrier;
  EXPECT_TRUE(&base_borrow.get()
              == static_cast<base_obj *>(&carrier.get()));
  EXPECT_EQ(7, base_borrow.get().value);
  base_borrow.get().value = 11;
  EXPECT_EQ(11, carrier.get().value);

  /* 载体移交基类 tag 构造：从 carrier 内部对象窃取基类子对象。 */
  base_obj from_carrier_move(cxx14::move(carrier));
  EXPECT_EQ(11, from_carrier_move.value);
  EXPECT_EQ(0, carrier.get().value);
}

// CONTRACT: move:4 —— rvalue 载体构造/拷贝显式性与 non-explicit tag 构造：
// `rvalue<S> r(s)` 显式窃取；`rvalue<S> r = move(s)` 非 explicit；
// `rvalue<S> r = make_rvalue(&s)` / `make_rvalue_copy(s)` 工厂载体 copy-init。
TEST(MoveExplicit, RvalueCarrierExplicitAndImplicitConstruction)
{
  movable source(1);
  cxx14::rvalue<movable> explicit_value(source); /* explicit rvalue(T&) */
  EXPECT_EQ(0, source.value);
  EXPECT_FALSE(explicit_value.empty());
  EXPECT_EQ(1, explicit_value.get().value);

  movable source2(2);
  cxx14::rvalue<movable> tag_copy_init = cxx14::move(source2);
  EXPECT_EQ(0, source2.value);
  EXPECT_EQ(2, tag_copy_init.get().value);

  cxx14::rvalue<movable> from_pointer_factory =
      cxx14::make_rvalue(new movable(3)); /* 接管堆对象（make_rvalue 拥有并释放堆壳） */
  EXPECT_EQ(3, from_pointer_factory.get().value);

  movable source4(4);
  cxx14::rvalue<movable> from_copy_factory = cxx14::make_rvalue_copy(source4);
  EXPECT_EQ(4, from_copy_factory.get().value);

  /* 拷贝即转移：载体复制后源载体为空载、目标接管同一对象。 */
  cxx14::rvalue<movable> transferred(tag_copy_init);
  EXPECT_TRUE(tag_copy_init.empty());
  EXPECT_FALSE(transferred.empty());
  EXPECT_EQ(2, transferred.get().value);

  /* 切片借用：tag<T> 自载体切片（基类拷贝），载体存活期间有效。 */
  cxx14::tag<movable> sliced = transferred;
  EXPECT_TRUE(&sliced.get() == &transferred.get());
  sliced.get().value = 20;
  EXPECT_EQ(20, transferred.get().value);
}

// CONTRACT: move:10 —— move 结果消费与已知 B 边界：可拷贝 copy-init/直接初始化
// 搬空源；`const T& r = cxx14::move(x)` 可编译但经 tag 构造临时量（源被搬空；
// std 绑定原对象，登记 B）；move-only 的 copy-init 不可用（探针锁定）。
TEST(MoveExplicit, MoveResultConsumptionAndConstRefBoundary)
{
  movable source(3);
  movable copy_init = cxx14::move(source); /* 可拷贝：tag 构造 + 拷贝 */
  EXPECT_EQ(3, copy_init.value);
  EXPECT_EQ(0, source.value);

  movable source2(4);
  movable direct_init(cxx14::move(source2));
  EXPECT_EQ(4, direct_init.value);
  EXPECT_EQ(0, source2.value);

  /* B 边界：const T& 绑定 move 结果——cxx14 经 T(const tag&) 构造临时量并搬空源；
     std 绑定到原对象（源不变）。生命周期按 const 引用绑定临时量延长。 */
  movable source3(5);
  const movable &const_ref = cxx14::move(source3);
  EXPECT_EQ(5, const_ref.value);
  EXPECT_EQ(0, source3.value);

  movable source4(6);
  const movable &noexcept_ref = cxx14::move_if_noexcept(source4);
  EXPECT_EQ(6, noexcept_ref.value);
  EXPECT_EQ(0, source4.value);

  movable source5(7);
  movable noexcept_copy = cxx14::move_if_noexcept(source5);
  EXPECT_EQ(7, noexcept_copy.value);
  EXPECT_EQ(0, source5.value);
}

// CONTRACT: move:4 —— move-only 资源经 tag/rvalue 搬运不复制：直接消费、
// `rvalue<MO> r = move(mo)`、载体复制即转移、`MO y(move(r))`、
// `MO y(make_rvalue(new MO))`、载体移交；live/构造计数闭合。
TEST(MoveExplicit, MoveOnlyResourceThroughTagAndCarrier)
{
  move_only::reset();
  {
    move_only source(11);
    EXPECT_EQ(1, move_only::live());
    move_only target(cxx14::move(source));
    EXPECT_EQ(11, target.value);
    EXPECT_EQ(0, source.value);
    EXPECT_EQ(1, move_only::tag_ctors());
  }
  EXPECT_EQ(0, move_only::live());

  move_only::reset();
  {
    move_only source(12);
    cxx14::rvalue<move_only> carrier = cxx14::move(source);
    EXPECT_EQ(0, source.value);
    move_only target(cxx14::move(carrier)); /* 经 move(载体) 消费 */
    EXPECT_EQ(12, target.value);
    EXPECT_FALSE(carrier.empty()); /* 消费后载体持 moved-from 空壳（契约 #4） */
  }
  EXPECT_EQ(0, move_only::live());
  EXPECT_EQ(2, move_only::tag_ctors());

  move_only::reset();
  {
    move_only target(cxx14::make_rvalue(new move_only(13)));
    EXPECT_EQ(13, target.value);
    EXPECT_EQ(1, move_only::live());
  }
  EXPECT_EQ(0, move_only::live());
}

// CONTRACT: move:8 —— traits 的隐式布尔/整型转换与 std::integral_constant 同形：
// `is_tag`/`is_rvalue` 的 value 与对象转换（bool/int）可用且无额外泄漏；
// `move_traits<T>::nothrow_move` 为整型申报位。
TEST(MoveExplicit, TraitsIntegralConstantAndMoveTraitsConversions)
{
  EXPECT_TRUE(cxx14::is_tag<cxx14::tag<int> >::value);
  EXPECT_TRUE(cxx14::is_tag<cxx14::rvalue<int> >::value);
  EXPECT_TRUE(cxx14::is_tag<const cxx14::tag<int> >::value);
  EXPECT_TRUE(cxx14::is_tag<cxx14::tag<void> >::value);
  EXPECT_FALSE((cxx14::is_tag<cxx14::tag<int> &>::value));
  EXPECT_FALSE((cxx14::is_tag<int>::value));

  EXPECT_TRUE(cxx14::is_rvalue<cxx14::rvalue<int> >::value);
  EXPECT_TRUE(cxx14::is_rvalue<const cxx14::rvalue<int> >::value);
  EXPECT_FALSE((cxx14::is_rvalue<cxx14::tag<int> >::value));
  EXPECT_FALSE((cxx14::is_rvalue<int>::value));

  /* integral_constant 转换：对象 → bool / int（与 std::is_same::value 同类）。 */
  const bool from_object = cxx14::is_tag<cxx14::tag<int> >();
  EXPECT_TRUE(from_object);
  const bool false_object = cxx14::is_rvalue<cxx14::tag<int> >();
  EXPECT_FALSE(false_object);
  const int as_int = cxx14::is_tag<cxx14::tag<int> >();
  EXPECT_EQ(1, as_int);

  EXPECT_EQ(1, static_cast<int>(cxx14::move_traits<movable>::nothrow_move));
  EXPECT_EQ(0, static_cast<int>(cxx14::move_traits<int>::nothrow_move));
  const bool nothrow_flag = cxx14::move_traits<movable>::nothrow_move != 0;
  EXPECT_TRUE(nothrow_flag);
}

// CONTRACT: move:18 —— move_if_noexcept 两分支转换：nothrow 分支返回 tag（可被
// tag 构造直接消费；`const T&` 绑定经临时量，B）；拷贝回退分支返回 const T&
// （绑定原对象、不搬空）；自定义 nothrow_move=0 强制回退。
TEST(MoveExplicit, MoveIfNoexceptBranchesAndCopyFallback)
{
  movable source(1);
  movable moved(cxx14::move_if_noexcept(source));
  EXPECT_EQ(1, moved.value);
  EXPECT_EQ(0, source.value);

  copy_only copy_source;
  copy_source.value = 2;
  const copy_only &fallback_ref = cxx14::move_if_noexcept(copy_source);
  EXPECT_TRUE(&fallback_ref == &copy_source);
  copy_only copied = cxx14::move_if_noexcept(copy_source);
  EXPECT_EQ(2, copied.value);
  EXPECT_EQ(2, copy_source.value); /* 拷贝回退：源不变 */

  custom_tagged custom(3);
  const custom_tagged &custom_ref = cxx14::move_if_noexcept(custom);
  EXPECT_TRUE(&custom_ref == &custom); /* nothrow_move=0 强制拷贝回退 */
  EXPECT_EQ(3, custom.value);
}

// CONTRACT: move:19 —— fwd/forward 单跳转发的隐式转换面：裸左值保持 const P&
// （绑定原对象）；tag/rvalue 保持 tag（消费点直接引用/搬空）；tag 的 copy-init
// 消费（可拷贝）可用；move-only 直接初始化可用；`forward<T>(tag)` 显式受限入口。
TEST(MoveExplicit, FwdForwardSingleHopConversions)
{
  movable plain(1);
  const movable &plain_ref = cxx14::fwd(plain);
  EXPECT_TRUE(&plain_ref == &plain);
  const movable &forward_ref = cxx14::forward(plain);
  EXPECT_TRUE(&forward_ref == &plain);

  movable tagged(2);
  movable consumed(cxx14::fwd(cxx14::move(tagged)));
  EXPECT_EQ(2, consumed.value);
  EXPECT_EQ(0, tagged.value);

  movable forwarded(3);
  movable consumed2(cxx14::forward(cxx14::move(forwarded)));
  EXPECT_EQ(3, consumed2.value);
  EXPECT_EQ(0, forwarded.value);

  movable copy_init(4);
  movable via_copy_init = cxx14::fwd(cxx14::move(copy_init));
  EXPECT_EQ(4, via_copy_init.value);
  EXPECT_EQ(0, copy_init.value);

  /* 显式 tag 入口（契约 #19 受限 forward<T> 形态之一）。 */
  movable explicit_tag(5);
  movable consumed3(cxx14::forward<movable>(cxx14::move(explicit_tag)));
  EXPECT_EQ(5, consumed3.value);

  /* 非引用显式实参 + 左值：std::forward<T>(lvalue) 亦接受；此处返回 const P&，
     绑定原对象（与 std 返回 T&& 绑定原对象同址）。 */
  movable lvalue_explicit(6);
  const movable &explicit_ref = cxx14::forward<movable>(lvalue_explicit);
  EXPECT_TRUE(&explicit_ref == &lvalue_explicit);

  move_only resource(7);
  move_only moved_resource(cxx14::fwd(cxx14::move(resource)));
  EXPECT_EQ(7, moved_resource.value);
  EXPECT_EQ(0, resource.value);

  move_only carrier_resource(cxx14::fwd(cxx14::make_rvalue(new move_only(8))));
  EXPECT_EQ(8, carrier_resource.value);
}

// CONTRACT: move:22 —— exchange 两入口隐式转换/赋值：拷贝入口（旧值搬出、新值
// 拷贝赋值、源不变）；tag 入口（旧值进载体、新值经 tag 移动赋值、源搬空）；
// move-only 经载体交付；自交换只搬旧值；标量入口。
TEST(MoveExplicit, ExchangeImplicitConversions)
{
  movable left(1);
  movable right(2);
  movable old_copy = cxx14::exchange(left, right);
  EXPECT_EQ(1, old_copy.value);
  EXPECT_EQ(2, left.value);
  EXPECT_EQ(2, right.value); /* 拷贝入口：新值源不变 */

  movable left2(3);
  movable right2(4);
  cxx14::rvalue<movable> old_move = cxx14::exchange(left2, cxx14::move(right2));
  EXPECT_EQ(3, old_move.get().value);
  EXPECT_EQ(4, left2.value);
  EXPECT_EQ(0, right2.value); /* tag 入口：新值源被搬空 */

  move_only::reset();
  {
    move_only left3(5);
    move_only right3(6);
    cxx14::rvalue<move_only> old_carrier =
        cxx14::exchange(left3, cxx14::move(right3));
    EXPECT_EQ(5, old_carrier.get().value);
    EXPECT_EQ(6, left3.value);
    EXPECT_EQ(0, right3.value);
  }
  EXPECT_EQ(0, move_only::live());

  movable self(8);
  cxx14::rvalue<movable> old_self = cxx14::exchange(self, cxx14::move(self));
  EXPECT_EQ(8, old_self.get().value);
  EXPECT_EQ(0, self.value); /* 自交换：仅搬出旧值，不再自赋值（契约 #23） */

  int scalar = 1;
  int old_scalar = cxx14::exchange(scalar, 42);
  EXPECT_EQ(1, old_scalar);
  EXPECT_EQ(42, scalar);

  movable first(9);
  movable second(10);
  cxx14::swap(first, second);
  EXPECT_EQ(10, first.value);
  EXPECT_EQ(9, second.value);
}
