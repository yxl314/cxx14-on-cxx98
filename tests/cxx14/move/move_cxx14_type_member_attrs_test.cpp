// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// move · C++14 标准模式测试（1.1.10 类型/成员/模板属性审计）：公开类别的
// 空类/布局/可拷贝/可构造/多态/最终性 trait、tag<void> 惰性占位属性，以及
// exchange 泛型入口（C++14 [utility.exchange]）的模板形参与转发行为。
//
// 1.1.10 审计结论（证据见 docs/验证/1.1.10/move.md）：
//   * P0：`exchange` 缺 C++14 标准形态 `template<class T, class U = T>
//     T exchange(T&, U&&)`。旧版只有 `exchange(T&, const T&)` 与 tag 入口：
//     异型可赋值实参（如 `AssignFromInt& = int`）、显式 `<T, U>`、同型
//     右值新值、`int*` 配 `nullptr` 等标准合法调用无法编译；且 `exchange(p, 0)`
//     的语义边界与 `std::exchange` 不同。修复后 C++11+ 档统一由泛型入口承担
//     （tag/rvalue 新值仍由载体入口承担），旧 `exchange(T&, const T&)` 仅在
//     C++98 档保留。
//   * P2：`tag<void>` 占位原本只私有默认构造，隐式拷贝构造/拷贝赋值公开，
//     导致 `is_copy_constructible`/`is_copy_assignable`/`is_move_constructible`
//     为真，与「不可构造占位」口径不符；已补私有只声明拷贝构造/拷贝赋值。
//   * 类型属性事实（C++14 12.8/9、20.2.2、20.2.6）：tag 只存指针、空类语义、
//     rvalue 派生 tag 且持有对齐存储、move_traits 为空类；以 static_assert
//     锁定，并与宿主 std 的 `is_nothrow_destructible`/`is_trivially_copyable`
//     直接可观察面一致（不引用内部名）。
//
// 对拍口径：交换/转换的运行期旧值、新值与计数器；`std::is_*` 仅作 C++14
// 标准模式 oracle（tests/cxx14/ 允许）。分类行来源：docs/test-contract/move.md
// §1 行 4/8/9/22/23/36、§1.4 B1–B4。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）；头部
// 只经公开聚合头 <cxx14/move/move.hpp>。

#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace move_attrs_test {

// 仅有异型赋值 `operator=(int)` 的目标：泛型 exchange 必须转发 U&&（而非
// 要求 T 可拷贝/同型赋值）；同型隐式拷贝赋值仍可用。
struct assign_from_int
{
	int value;
	assign_from_int() : value(0) { }
	assign_from_int& operator=(int next) { value = next; return *this; }
};

// 异型赋值经基类切片：`exchange(base, derived&)` 的 U 推为派生左值引用。
struct attributed_base
{
	int value;
	attributed_base(int v = 0) : value(v) { }
	attributed_base(const attributed_base& other) : value(other.value) { }
	attributed_base& operator=(const attributed_base& other)
	{ value = other.value; return *this; }
};

struct attributed_derived : attributed_base
{
	int extra;
	attributed_derived(int v = 0) : attributed_base(v), extra(v + 1) { }
};

// 默认新值（`{}`）+ 拷贝赋值的最小元素类型。
struct elem
{
	int value;
	elem() : value(0) { }
	elem(int v) : value(v) { }
	elem(const elem& other) : value(other.value) { }
	elem& operator=(const elem& other) { value = other.value; return *this; }
};

// 纯拷贝可赋值（无 int 赋值、无 tag 入口）的类型：用于泛型入口的拒绝面。
struct copy_only_target
{
	int value;
	copy_only_target() : value(0) { }
	copy_only_target(const copy_only_target& other) : value(other.value) { }
	copy_only_target& operator=(const copy_only_target& other)
	{ value = other.value; return *this; }
};

// 带 tag 移动构造/tag 移动赋值的计数类型：同型赋值走拷贝赋值（泛型转发
// `obj = static_cast<U&&>(new_value)`），自交换只取旧值不赋值。
struct tracked
{
	static int live;
	static int tag_ctor_count;
	static int copy_assign_count;
	static int tag_assign_count;

	int value;

	tracked(int v = 0) : value(v) { ++live; }
	tracked(const tracked& other) : value(other.value) { ++live; }
	tracked(const cxx14::tag<tracked>& marker);
	tracked& operator=(const tracked& other);
	tracked& operator=(const cxx14::tag<tracked>& marker);
	~tracked() { --live; }

	static void reset()
	{
		live = 0;
		tag_ctor_count = 0;
		copy_assign_count = 0;
		tag_assign_count = 0;
	}
	static void reset_counts()
	{
		tag_ctor_count = 0;
		copy_assign_count = 0;
		tag_assign_count = 0;
	}
};

int tracked::live = 0;
int tracked::tag_ctor_count = 0;
int tracked::copy_assign_count = 0;
int tracked::tag_assign_count = 0;

tracked::tracked(const cxx14::tag<tracked>& marker)
	: value(marker.get().value)
{
	marker.get().value = 0;
	++tag_ctor_count;
	++live;
}

tracked& tracked::operator=(const tracked& other)
{
	value = other.value;
	++copy_assign_count;
	return *this;
}

tracked& tracked::operator=(const cxx14::tag<tracked>& marker)
{
	value = marker.get().value;
	marker.get().value = 0;
	++tag_assign_count;
	return *this;
}

// ---------------------------------------------------------------------------
// 编译期类型/成员属性（公开类型 + 标准 trait；不引用内部名）
// ---------------------------------------------------------------------------

// tag<T>：只有指针成员；不可默认构造、可平凡拷贝、非多态/非 final/非抽象。
static_assert(std::is_class<cxx14::tag<int> >::value, "tag<T> 是公开类模板");
static_assert(!std::is_default_constructible<cxx14::tag<int> >::value,
              "tag<T> 只能由显式标记/转换产生，无默认构造");
static_assert(std::is_copy_constructible<cxx14::tag<int> >::value,
              "tag<T> 可平凡复制（借用凭证按值传递）");
static_assert(std::is_trivially_copyable<cxx14::tag<int> >::value,
              "tag<T> 为平凡可拷贝（仅含 _M_ptr）");
static_assert(std::is_standard_layout<cxx14::tag<int> >::value,
              "tag<T> 为标准布局");
static_assert(!std::is_polymorphic<cxx14::tag<int> >::value,
              "tag<T> 无虚函数");
static_assert(!std::has_virtual_destructor<cxx14::tag<int> >::value,
              "tag<T> 无虚析构");
static_assert(!std::is_final<cxx14::tag<int> >::value, "tag<T> 非 final");
static_assert(std::is_destructible<cxx14::tag<int> >::value,
              "tag<T> 可析构");
static_assert(sizeof(cxx14::tag<int>) == sizeof(int*),
              "tag<T> 仅存一个对象指针");
static_assert(alignof(cxx14::tag<int>) == alignof(int*),
              "tag<T> 对齐等于指针对齐");

// tag<void>：空类、大小 1、不可构造/不可拷贝/不可赋值；仍可判型。
static_assert(std::is_empty<cxx14::tag<void> >::value, "tag<void> 为空类占位");
static_assert(sizeof(cxx14::tag<void>) == 1, "空类占位大小 1");
static_assert(!std::is_default_constructible<cxx14::tag<void> >::value,
              "tag<void> 不可默认构造");
static_assert(!std::is_copy_constructible<cxx14::tag<void> >::value,
              "tag<void> 不可拷贝构造（1.1.10 补齐私有拷贝构造）");
static_assert(!std::is_copy_assignable<cxx14::tag<void> >::value,
              "tag<void> 不可拷贝赋值（1.1.10 补齐私有拷贝赋值）");
static_assert(!std::is_move_constructible<cxx14::tag<void> >::value,
              "tag<void> 不可移动构造");
static_assert(std::is_destructible<cxx14::tag<void> >::value,
              "tag<void> 可析构");
static_assert(cxx14::is_tag<cxx14::tag<void> >::value,
              "tag<void> 仍被 is_tag 识别为标签形态");
static_assert(!cxx14::is_rvalue<cxx14::tag<void> >::value,
              "tag<void> 不是 rvalue 载体");
static_assert(!cxx14::is_tag<int>::value, "int 不是 tag 形态");
static_assert(cxx14::is_tag<cxx14::tag<int> >::value, "tag<int> 是 tag 形态");
static_assert(cxx14::is_tag<const cxx14::tag<int> >::value,
              "顶层 const 的 tag 仍是 tag 形态");
static_assert(cxx14::is_tag<cxx14::rvalue<int> >::value,
              "rvalue 派生自 tag，is_tag 为真");
static_assert(cxx14::is_rvalue<cxx14::rvalue<int> >::value,
              "rvalue<int> 被 is_rvalue 识别");
static_assert(cxx14::is_rvalue<const cxx14::rvalue<int> >::value,
              "顶层 const 的 rvalue 仍是 rvalue 形态");
static_assert(!cxx14::is_rvalue<cxx14::tag<int> >::value,
              "tag 本身不是 rvalue");

// rvalue<T>：公开继承 tag<T>、非空、非多态/非 final、不可默认构造、可拷贝
// （复制即转移契约）、存储不小于 T。
static_assert(std::is_base_of<cxx14::tag<int>, cxx14::rvalue<int> >::value,
              "rvalue<T> 公开继承 tag<T>");
static_assert(!std::is_empty<cxx14::rvalue<int> >::value,
              "rvalue<T> 持有对齐存储，非空");
static_assert(!std::is_default_constructible<cxx14::rvalue<int> >::value,
              "rvalue<T> 无默认构造");
static_assert(std::is_copy_constructible<cxx14::rvalue<int> >::value,
              "rvalue<T> 可拷贝（复制即转移）");
static_assert(!std::is_polymorphic<cxx14::rvalue<int> >::value,
              "rvalue<T> 无虚函数");
static_assert(!std::has_virtual_destructor<cxx14::rvalue<int> >::value,
              "rvalue<T> 无虚析构");
static_assert(!std::is_final<cxx14::rvalue<int> >::value,
              "rvalue<T> 非 final");
static_assert(sizeof(cxx14::rvalue<int>) >= sizeof(int),
              "rvalue<T> 内部足够容纳 T");
static_assert(alignof(cxx14::rvalue<int>) >= alignof(int),
              "rvalue<T> 内对齐不小于 T 对齐");
static_assert(!std::is_trivially_copyable<cxx14::rvalue<int> >::value,
              "rvalue<T> 复制即转移，非平凡可拷贝");

// move_traits<T>：空类、平凡可拷贝、标准布局、可默认构造、派生自 base。
static_assert(std::is_empty<cxx14::move_traits<tracked> >::value,
              "move_traits<T> 为空类");
static_assert(std::is_trivially_copyable<cxx14::move_traits<tracked> >::value,
              "move_traits<T> 平凡可拷贝");
static_assert(std::is_standard_layout<cxx14::move_traits<tracked> >::value,
              "move_traits<T> 标准布局");
static_assert(std::is_default_constructible<cxx14::move_traits<tracked> >::value,
              "move_traits<T> 可默认构造");
static_assert(std::is_base_of<cxx14::move_traits_base<tracked>,
                              cxx14::move_traits<tracked> >::value,
              "move_traits<T> 默认派生自 move_traits_base<T>");
static_assert(cxx14::move_traits<tracked>::nothrow_move == 1,
              "有 tag 构造时默认 nothrow_move=1");
static_assert(cxx14::move_traits<copy_only_target>::nothrow_move == 0,
              "无 tag 构造时默认 nothrow_move=0");
static_assert(!std::is_assignable<copy_only_target&, int>::value,
              "纯拷贝目标不可由 int 赋值（泛型 forward 的负向判据）");
static_assert(std::is_assignable<assign_from_int&, int>::value,
              "assign_from_int 可由 int 赋值");

// exchange 泛型入口的返回类型与 U 转发（C++14 [utility.exchange]）：
// 返回 T（非引用）；第二模板参数 U 默认 T；显式 <T, U> 可达。
static_assert(std::is_same<
	decltype(cxx14::exchange(std::declval<assign_from_int&>(), 7)),
	assign_from_int>::value,
	"exchange 异型 int 赋值返回 T（AssignFromInt）");
static_assert(std::is_same<
	decltype(cxx14::exchange(std::declval<int&>(), 5L)), int>::value,
	"exchange(T&, long) 按 U 推导并返回 T=int");
static_assert(std::is_same<
	decltype(cxx14::exchange<int, long>(
		std::declval<int&>(), std::declval<long>())), int>::value,
	"exchange<T, U> 显式模板实参可用");
static_assert(std::is_same<
	decltype(cxx14::exchange<int, int&>(
		std::declval<int&>(), std::declval<int&>())), int>::value,
	"exchange<T, U&> 显式模板实参可用");
static_assert(std::is_same<
	decltype(cxx14::exchange(std::declval<attributed_base&>(),
		std::declval<attributed_derived&>())), attributed_base>::value,
	"exchange(Base&, Derived&) 返回 Base（切片赋值）");
static_assert(std::is_same<
	decltype(cxx14::exchange(std::declval<int*&>(), nullptr)), int*>::value,
	"exchange(int*&, nullptr) 返回 int*");
static_assert(std::is_same<
	decltype(cxx14::exchange(std::declval<elem&>(), elem(3))), elem>::value,
	"exchange(Elem&, Elem&&) 返回 Elem");
static_assert(std::is_same<
	decltype(cxx14::exchange(std::declval<tracked&>(),
		std::declval<cxx14::tag<tracked> >())), cxx14::rvalue<tracked> >::value,
	"tag 新值仍走载体入口，返回 rvalue<T>");

} // namespace move_attrs_test

namespace {

using move_attrs_test::assign_from_int;
using move_attrs_test::attributed_base;
using move_attrs_test::attributed_derived;
using move_attrs_test::copy_only_target;
using move_attrs_test::elem;
using move_attrs_test::tracked;

// CONTRACT: move:36 —— C++14 泛型 exchange 入口（第二模板参数 U 默认 T、U&& 转发）
// CONTRACT: move:B4 —— 1.1.10 P0 边界：泛型入口的默认 U/转发/标签排除与自交换保护
TEST(MoveTypeMemberAttrs, GenericExchangeForwardsHeterogeneousValue)
{
	// 异型赋值：目标只声明 operator=(int)；泛型入口把 int 转发给赋值运算符。
	assign_from_int target;
	target.value = 9;
	assign_from_int old = cxx14::exchange(target, 7);
	EXPECT_EQ(9, old.value);
	EXPECT_EQ(7, target.value);

	// U 推导（long）与返回类型 int。
	int number = 3;
	int old_number = cxx14::exchange(number, 5L);
	EXPECT_EQ(3, old_number);
	EXPECT_EQ(5, number);
	static_assert(std::is_same<decltype(old_number), int>::value,
	              "exchange 返回 T 的纯右值");

	// 显式 <T, U> 与 <T, U&>。
	int explicit_target = 4;
	int explicit_old = cxx14::exchange<int, long>(explicit_target, 9L);
	EXPECT_EQ(4, explicit_old);
	EXPECT_EQ(9, explicit_target);
	int source = 8;
	int alias_old = cxx14::exchange<int, int&>(explicit_target, source);
	EXPECT_EQ(9, alias_old);
	EXPECT_EQ(8, explicit_target);
	EXPECT_EQ(8, source);

	// 派生左值经基类赋值（切片）：U 推为 Derived&，T 为 Base。
	attributed_derived derived(11);
	attributed_base base(2);
	attributed_base old_base = cxx14::exchange(base, derived);
	EXPECT_EQ(2, old_base.value);
	EXPECT_EQ(11, base.value);
	EXPECT_EQ(11, derived.value);

	// 指针 + nullptr（C++14 标准空指针常量）；不把 0 当空指针（负向 #22）。
	int cells[2] = { 1, 2 };
	int* pointer = cells;
	int* old_pointer = cxx14::exchange(pointer, nullptr);
	EXPECT_TRUE(old_pointer == cells);
	EXPECT_TRUE(pointer == 0);
	int* other = cells + 1;
	int* old_other = cxx14::exchange(pointer, other);
	EXPECT_TRUE(old_other == 0);
	EXPECT_TRUE(pointer == cells + 1);

	// 默认实参 U = T：`{}` 默认构造新值（等价 std::exchange(obj, {})）。
	elem item(4);
	elem old_item = cxx14::exchange(item, {});
	EXPECT_EQ(4, old_item.value);
	EXPECT_EQ(0, item.value);
	elem old_rvalue = cxx14::exchange(item, elem(6));
	EXPECT_EQ(0, old_rvalue.value);
	EXPECT_EQ(6, item.value);
}

// CONTRACT: move:36 —— 同型赋值经拷贝赋值转发；自交换保护只取旧值不赋值
// CONTRACT: move:B4 —— 泛型入口不改变既定 tag/自交换/拷贝计数口径
TEST(MoveTypeMemberAttrs, GenericExchangeSameTypeCopyAndSelfGuard)
{
	tracked::reset();
	{
		tracked first(3);
		tracked second(4);
		tracked old = cxx14::exchange(first, second);
		EXPECT_EQ(3, old.value);
		EXPECT_EQ(4, first.value);
		EXPECT_EQ(4, second.value);
		EXPECT_EQ(1, tracked::tag_ctor_count);
		EXPECT_EQ(1, tracked::copy_assign_count);
		EXPECT_EQ(0, tracked::tag_assign_count);
		EXPECT_EQ(3, tracked::live);
	}
	EXPECT_EQ(0, tracked::live);

	// 同型右值新值（自交换）：地址相同 -> 跳过赋值；旧值已从源搬入 T。
	tracked::reset();
	{
		tracked value(5);
		tracked old = cxx14::exchange(value, static_cast<tracked&&>(value));
		EXPECT_EQ(5, old.value);
		EXPECT_EQ(0, value.value);
		EXPECT_EQ(1, tracked::tag_ctor_count);
		EXPECT_EQ(0, tracked::copy_assign_count);
		EXPECT_EQ(0, tracked::tag_assign_count);
	}
	EXPECT_EQ(0, tracked::live);

	// const T& 新值：U = const T&，泛型入口照常赋值（拷贝赋值计数 1）。
	tracked::reset();
	{
		tracked first(1);
		tracked second(2);
		const tracked& const_new = second;
		tracked old = cxx14::exchange(first, const_new);
		EXPECT_EQ(1, old.value);
		EXPECT_EQ(2, first.value);
		EXPECT_EQ(1, tracked::tag_ctor_count);
		EXPECT_EQ(1, tracked::copy_assign_count);
	}
	EXPECT_EQ(0, tracked::live);
}

// CONTRACT: move:23 —— tag 新值仍由载体入口承担（泛型入口排除 tag/rvalue 实参）
// CONTRACT: move:B3 —— exchange 交付形态/noexcept 既有 B 边界（自交换只取旧值）
TEST(MoveTypeMemberAttrs, TagEntryStillOwnsTagArguments)
{
	tracked::reset();
	{
		tracked source(6);
		cxx14::rvalue<tracked> old = cxx14::exchange(source, cxx14::move(source));
		EXPECT_EQ(6, old.get().value);
		EXPECT_EQ(0, source.value);
		EXPECT_EQ(1, tracked::tag_ctor_count);
		EXPECT_EQ(0, tracked::copy_assign_count);
		EXPECT_EQ(0, tracked::tag_assign_count);
	}
	EXPECT_EQ(0, tracked::live);
}

// CONTRACT: move:4 —— rvalue<T> 持有式载体：显式左值构造拷贝回退 + 对齐存储
// CONTRACT: move:8 —— move_traits 默认定制点与 move_traits_base 派生
// CONTRACT: move:9 —— is_tag/is_rvalue 判定（编译期部分见文件上方 static_assert）
TEST(MoveTypeMemberAttrs, CarrierAndTraitRuntimeSurface)
{
	// rvalue<T> 对无 tag 构造的平凡类型走拷贝回退：存储独立、源保持原值。
	int raw = 7;
	cxx14::rvalue<int> carrier(raw);
	EXPECT_EQ(7, carrier.get());
	EXPECT_TRUE(&carrier.get() != &raw);
	EXPECT_EQ(7, raw);
	// rvalue<T> 复制即转移：复制构造把源载体内容接管并置空源。
	cxx14::rvalue<int> moved(carrier);
	EXPECT_EQ(7, moved.get());
	EXPECT_TRUE(carrier.empty());

	// move_traits 默认协议与 nothrow_move 值（编译期断言已锁定类型面）。
	EXPECT_EQ(1, static_cast<int>(cxx14::move_traits<tracked>::nothrow_move));
	EXPECT_EQ(0,
		static_cast<int>(cxx14::move_traits<copy_only_target>::nothrow_move));

	// is_tag / is_rvalue 运行期与编译期同源。
	EXPECT_TRUE(cxx14::is_tag<cxx14::tag<int> >::value != 0);
	EXPECT_TRUE(cxx14::is_tag<cxx14::rvalue<int> >::value != 0);
	EXPECT_TRUE(cxx14::is_rvalue<cxx14::rvalue<int> >::value != 0);
	EXPECT_TRUE(cxx14::is_rvalue<cxx14::tag<int> >::value == 0);
	EXPECT_TRUE(cxx14::is_tag<cxx14::tag<void> >::value != 0);
}

// CONTRACT: move:9 —— is_tag 对惰性占位 tag<void> 仍识别；占位不可构造/拷贝
TEST(MoveTypeMemberAttrs, TagVoidPlaceholderTraitFacts)
{
	// tag<void> 不可实例化（编译期已由 static_assert 证明）；其占位类型仍可
	// 作模板实参并保持空类/大小 1/可判型（不触发任何硬错）。
	cxx14::tag<void>* unused_pointer = 0;
	EXPECT_TRUE(unused_pointer == 0);
	EXPECT_EQ(1u, static_cast<unsigned>(sizeof(cxx14::tag<void>)));
	EXPECT_TRUE(cxx14::is_tag<cxx14::tag<void> >::value != 0);
	EXPECT_TRUE(std::is_empty<cxx14::tag<void> >::value);
}

} // namespace
