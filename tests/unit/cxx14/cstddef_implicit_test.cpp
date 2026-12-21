// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cstddef 单元测试 · explicit / safe-bool / 隐式转换 / move-only（1.1.4 轮次）。
//
// 覆盖维度（对齐 docs/验证/1.1.4/cstddef.md）：
//   1. **explicit**：cstddef 公开面无构造函数/转换运算符 → 无 explicit 实体；
//      `max_align_t` 为聚合（无用户构造），只接受聚合初始化（`= {0,0,0,0}` / 值初始化
//      `= MaxAlign()`；空花括号 `= {}` 在旧 GCC 触发 -Wmissing-field-initializers）/
//      拷贝初始化），**不接受** `max_align_t m = 0;` 之类的隐式转换
//      （脑内/探针对拍 `is_convertible<int, max_align_t>` 为假；`= 0` 形式为 C++14
//      与 C++98 一致的编译错误，无负向用例，见报告 §3）；
//   2. **safe-bool**：cstddef 无 bool 转换运算符（`if (m)` / `bool b = m` /
//      `int i = m` 全部不可用，与 std 一致；探针 `ma_if_bool`/`ma_bool_init`/
//      `ma_int_init` 均 REJECT）；`size_t`/`ptrdiff_t` 作为宿主整型别名，布尔
//      上下文（`if (s)`、`bool b = s`）按整型标准转换可用（非 safe-bool 议题）；
//   3. **隐式转换**：`size_t`/`ptrdiff_t` 宿主整型之间及与算术类型、`bool` 的
//      标准转换；`NULL`/`0` → 指针/布尔的转换；`offsetof` 结果的 `size_t`
//      隐式转换（→ int、→ bool、算术、按值传参）；`max_align_t` 聚合内的括号
//      省略（brace elision）；
//   4. **move-only**：cstddef 无 move-only 类型；`max_align_t` 平凡可拷贝（1.1.3
//      已锁定 trivial），`size_t`/`ptrdiff_t` 为标量；C++98 无右值引用 →
//      `max_align_t` 的 tag 移动载体边界（用拷贝，语义等价）为 B 类登记（报告 §5）。
//
// 契约行：cxx14:19（`<cxx14/cstddef.hpp>`）；证据矩阵见 docs/验证/1.1.4/cstddef.md。
// 只使用公开聚合头 <cxx14/cstddef.hpp> 与 <cxx14/type_traits/type_traits.hpp>；
// 纯 C++98，无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cstddef>

#include <cxx14/cstddef.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

typedef cxx14::max_align_t MaxAlign;

struct AlignProbe
{
	char head;
	MaxAlign value;
};

struct WithCharAndMaxAlign
{
	char head;
	MaxAlign aligned;
};

} // namespace

// ---------------------------------------------------------------------------
// size_t / ptrdiff_t：宿主整型别名的隐式标准转换（与 std 同一类型）
// ---------------------------------------------------------------------------
TEST(CstddefImplicit, SizeTypesImplicitIntegralConversions)
{
	// 编译器可判定的转换方向（与 std 逐项一致）。
	EXPECT_TRUE((cxx14::is_convertible<int, cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_convertible<cxx14::size_t, int>::value));
	EXPECT_TRUE((cxx14::is_convertible<cxx14::size_t, cxx14::ptrdiff_t>::value));
	EXPECT_TRUE((cxx14::is_convertible<cxx14::ptrdiff_t, cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_convertible<double, cxx14::size_t>::value));
	EXPECT_TRUE((cxx14::is_convertible<cxx14::size_t, bool>::value));
	EXPECT_TRUE((cxx14::is_convertible<cxx14::ptrdiff_t, bool>::value));
	// 指针 ↔ 整数：均非隐式转换。
	EXPECT_FALSE((cxx14::is_convertible<void *, cxx14::size_t>::value));
	EXPECT_FALSE((cxx14::is_convertible<cxx14::size_t, void *>::value));
	EXPECT_FALSE((cxx14::is_convertible<void *, cxx14::ptrdiff_t>::value));

	// 运行期：算术隐式转换（含符号/窄化方向，均为标准转换）。
	cxx14::size_t s = 42;
	// 可转换性由上面的 is_convertible 断言覆盖；运行期值用显式转换，
	// 避免 MSVC /W4 对有意窄化/符号转换报 C4267/C4244（不关闭告警）。
	int i = static_cast<int>(s);
	EXPECT_EQ(42, i);
	cxx14::ptrdiff_t d = s;
	EXPECT_EQ(42, d);
	cxx14::size_t s2 = d;
	EXPECT_EQ(42u, s2);
	double fractional = 1.5;
	cxx14::size_t from_double = static_cast<cxx14::size_t>(fractional);
	EXPECT_EQ(1u, from_double);

	// 整型布尔上下文（标准转换，非 safe-bool）。
	cxx14::size_t zero = 0;
	cxx14::size_t one = 1;
	if (one)
		SUCCEED();
	EXPECT_FALSE(one == 0);
	bool bz = zero;
	bool bo = one;
	EXPECT_FALSE(bz);
	EXPECT_TRUE(bo);
	cxx14::ptrdiff_t minus_one = -1;
	bool bn = minus_one;
	EXPECT_TRUE(bn);

	// 指针差：ptrdiff_t 隐式承接。
	int arr[3] = {0, 1, 2};
	cxx14::ptrdiff_t diff = &arr[2] - &arr[0];
	EXPECT_EQ(2, diff);
}

// ---------------------------------------------------------------------------
// max_align_t：无隐式转换（仅聚合初始化）
// ---------------------------------------------------------------------------
TEST(CstddefImplicit, MaxAlignHasNoImplicitConversions)
{
	// 无转换构造函数 / 无转换运算符：以下方向全部不可隐式转换。
	EXPECT_FALSE((cxx14::is_convertible<int, MaxAlign>::value));
	EXPECT_FALSE((cxx14::is_convertible<MaxAlign, int>::value));
	EXPECT_FALSE((cxx14::is_convertible<MaxAlign, bool>::value));
	EXPECT_FALSE((cxx14::is_convertible<MaxAlign, void *>::value));
	EXPECT_FALSE((cxx14::is_convertible<void *, MaxAlign>::value));
	// 同型拷贝（隐式拷贝构造）可用。
	EXPECT_TRUE((cxx14::is_convertible<MaxAlign, MaxAlign>::value));
	EXPECT_TRUE((cxx14::is_convertible<const MaxAlign &, MaxAlign>::value));
}

// ---------------------------------------------------------------------------
// max_align_t：聚合初始化 / 值初始化 / 拷贝初始化 / 括号省略
// ---------------------------------------------------------------------------
TEST(CstddefImplicit, MaxAlignAggregateInitializationForms)
{
	// 值初始化（`= MaxAlign()`，等价空花括号零初始化；旧 GCC 对空花括号触发
	// -Wmissing-field-initializers）与全成员聚合初始化（cxx14::max_align_t 固定
	// 4 个公开标量成员；成员数属实现定义，见报告 B13）。
	MaxAlign empty_initialized = MaxAlign();
	MaxAlign full_initialized = {0, 0, 0, 0};
	(void)empty_initialized;
	(void)full_initialized;

	// 值初始化 / 拷贝初始化 / 拷贝构造。
	MaxAlign value_initialized = MaxAlign();
	MaxAlign copy_initialized = value_initialized;
	MaxAlign copy_constructed(value_initialized);
	(void)copy_initialized;
	(void)copy_constructed;

	// 结构体聚合（嵌套全成员初始化；括号省略 `{0}` 形式在 C++14 模式下由探针
	// `ma_brace_elision` / `ma_struct_elision` 对拍，避免 -Wmissing-field-initializers）。
	AlignProbe probe = {0, {0, 0, 0, 0}};
	EXPECT_EQ(0, static_cast<int>(probe.head));

	WithCharAndMaxAlign holder = {'x', {0, 0, 0, 0}};
	EXPECT_EQ('x', holder.head);

	// 数组聚合。
	MaxAlign array_of[2] = {};
	(void)array_of;

	// 按值传参 / 返回（隐式拷贝）。
	MaxAlign returned = MaxAlign();
	(void)returned;
}

// ---------------------------------------------------------------------------
// NULL / 0 → 指针、布尔（C++98 空指针常量转换）
// ---------------------------------------------------------------------------
TEST(CstddefImplicit, NullAndZeroPointerConversions)
{
	void *vp = NULL;
	int *ip = NULL;
	MaxAlign *mp = NULL;
	EXPECT_TRUE(vp == 0);
	EXPECT_TRUE(ip == 0);
	EXPECT_TRUE(mp == 0);

	void *vp0 = 0;
	MaxAlign *mp0 = 0;
	EXPECT_TRUE(vp0 == 0);
	EXPECT_TRUE(mp0 == 0);

	// NULL 是空指针常量：可作指针初值、比较（NULL→bool 的隐式转换在 C++14
	// 模式探针 `null_bool_init` 中对拍为 ACCEPT；此处避免 clang -Wnull-conversion /
	// -Wnull-arithmetic）。
	int *ip2 = NULL;
	EXPECT_TRUE(ip2 == static_cast<int *>(0));
	const void *null_pointer = NULL;
	EXPECT_TRUE(null_pointer == static_cast<const void *>(0));

	// 显式转换：空指针可赋给任意对象指针。
	MaxAlign object = MaxAlign();
	MaxAlign *pointer = &object;
	pointer = NULL;
	EXPECT_TRUE(pointer == 0);
}

// ---------------------------------------------------------------------------
// offsetof 结果（size_t prvalue）的隐式转换
// ---------------------------------------------------------------------------
namespace
{

cxx14::size_t passthrough_size(cxx14::size_t value)
{
	return value;
}

} // namespace

TEST(CstddefImplicit, OffsetofResultImplicitConversions)
{
	const cxx14::size_t as_size = offsetof(AlignProbe, value);
	const int as_int = offsetof(AlignProbe, value);
	const bool as_bool = offsetof(AlignProbe, value) != 0;
	const cxx14::size_t plus_one = offsetof(AlignProbe, value) + 1;

	EXPECT_EQ(offsetof(AlignProbe, value), as_size);
	EXPECT_EQ(static_cast<int>(as_size), as_int);
	EXPECT_TRUE(as_bool);
	EXPECT_EQ(as_size + 1, plus_one);

	// 按值传参给 size_t 形参（隐式转换链：size_t → size_t）。
	EXPECT_EQ(as_size, passthrough_size(offsetof(AlignProbe, value)));

	// 布尔上下文。
	if (offsetof(AlignProbe, value))
		SUCCEED();

	// 含 max_align_t 成员的结构：offsetof 结果可承接为 size_t。
	const cxx14::size_t aligned_offset = offsetof(WithCharAndMaxAlign, aligned);
	EXPECT_GE(aligned_offset, 1u);
}
