// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// move · 异常传播契约单元测试（1.1.5 异常规范审计，C++98 档）
//
// 口径：C++14 的 std::move / std::forward / std::move_if_noexcept 均为**无条件**
// noexcept（[forward]；GCC 6.4 bits/move.h :76/:87/:101/:121）。C++98 侧以 throw()
// 对齐：这三个家族的函数体不得抛出（若抛出将直接 terminate，调用方无法捕获）；
// C++98 不可捕获的 throw() 边界正是本用例用“throw() 包络函数 + 运行期真抛探针”
// 双向验证的对象：
//   * 正向：run_unconditional_family() 以 throw() 声明，覆盖全部 18 处新增
//     throw() 声明（move 11 载、move_if_noexcept、forward 3 载、fwd 3 载）；
//     run_tag_carrier_family() 以 throw() 包络 3 处 tag 载体构造（X-1 同源）；
//     正常调用若触发 terminate 即用例失败；
//   * 反向：swap（条件 noexcept 省略，B 边界）与 exchange（C++14/GCC 6.4 无规范）
//     的函数体可抛——拷贝回退/拷贝赋值/tag 构造/tag 赋值抛出的异常必须原样穿过
//     公开入口、可被 EXPECT_THROW 捕获，不得被吞掉或 terminate；
//   * move_if_noexcept 的拷贝回退只返回 const T&，不在此处拷贝；拷贝抛出发生在
//     消费端（move_if_noexcept 自身的 throw() 边界之外），断言该延迟语义。
// 详细审计结论见 docs/验证/1.1.5/move.md。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>

namespace
{

struct boom
{
};

// 有 tag 构造/赋值的完整可移动类型（非 throw 型，供无条件入口正向包络使用）。
struct Tagged
{
	int value;

	Tagged() : value(0) { }
	explicit Tagged(int v) : value(v) { }
	Tagged(const Tagged& other) : value(other.value) { }
	Tagged(const cxx14::tag<Tagged>& other) : value(other.get().value)
	{
		other.get().value = -1;
	}
	Tagged& operator=(const Tagged& other)
	{
		value = other.value;
		return *this;
	}
	Tagged& operator=(const cxx14::tag<Tagged>& other)
	{
		value = other.get().value;
		other.get().value = -1;
		return *this;
	}
};

// 无 tag 入口的纯可拷贝类型（move_traits 默认 nothrow_move=0 -> 拷贝回退分支）。
struct CopyOnly
{
	int value;

	CopyOnly() : value(0) { }
	explicit CopyOnly(int v) : value(v) { }
	CopyOnly(const CopyOnly& other) : value(other.value) { }
	CopyOnly& operator=(const CopyOnly& other)
	{
		value = other.value;
		return *this;
	}
};

// 无 tag 入口、无特殊成员（走 move ② 的“非平凡资源左值 -> tag”，仅取 tag 不消费）。
struct Plain
{
	int value;

	Plain() : value(0) { }
	explicit Plain(int v) : value(v) { }
};

// 拷贝构造即抛（无 tag 入口）：swap 走拷贝三交换、exchange 拷贝入口的“旧值拷贝”。
struct CopyThrow
{
	int value;

	CopyThrow() : value(0) { }
	explicit CopyThrow(int v) : value(v) { }
	CopyThrow(const CopyThrow&) { throw boom(); }
	CopyThrow& operator=(const CopyThrow&)
	{
		throw boom();
		return *this;
	}
};

// 拷贝赋值即抛、拷贝构造正常：swap 三交换的赋值步 / exchange 拷贝入口的赋值步。
struct AssignThrow
{
	int value;

	AssignThrow() : value(0) { }
	explicit AssignThrow(int v) : value(v) { }
	AssignThrow(const AssignThrow& other) : value(other.value) { }
	AssignThrow& operator=(const AssignThrow& other)
	{
		value = other.value;
		throw boom();
	}
};

// tag 构造即抛（tag 赋值也抛）：swap 的 tag 三交换 / exchange tag 入口的旧值搬运。
struct TagThrow
{
	int value;

	TagThrow() : value(0) { }
	explicit TagThrow(int v) : value(v) { }
	TagThrow(const cxx14::tag<TagThrow>&) { throw boom(); }
	TagThrow& operator=(const cxx14::tag<TagThrow>&)
	{
		throw boom();
		return *this;
	}
};

// tag 构造正常、tag 赋值即抛：swap 三交换的 tag 赋值步 / exchange tag 入口的新值赋值步。
struct TagAssignThrow
{
	int value;

	TagAssignThrow() : value(0) { }
	explicit TagAssignThrow(int v) : value(v) { }
	TagAssignThrow(const TagAssignThrow& other) : value(other.value) { }
	TagAssignThrow(const cxx14::tag<TagAssignThrow>& other)
		: value(other.get().value)
	{
		other.get().value = -1;
	}
	TagAssignThrow& operator=(const TagAssignThrow& other)
	{
		value = other.value;
		return *this;
	}
	TagAssignThrow& operator=(const cxx14::tag<TagAssignThrow>&)
	{
		throw boom();
		return *this;
	}
};

// 拷贝构造即抛、无 tag 入口：move_if_noexcept 应返回 const T&（不拷贝）；
// 真正的拷贝抛出发生在消费端。
struct ThrowOnCopy
{
	int value;

	ThrowOnCopy() : value(0) { }
	explicit ThrowOnCopy(int v) : value(v) { }
	ThrowOnCopy(const ThrowOnCopy&) { throw boom(); }
	ThrowOnCopy& operator=(const ThrowOnCopy&)
	{
		throw boom();
		return *this;
	}
};

int free_function(int v) { return v + 1; }

// tag 转换构造（派生 → 基类）所需的极简类型（X-1 包络）。
struct TagBase
{
	int value;
	TagBase() : value(0) { }
	explicit TagBase(int v) : value(v) { }
};

struct TagDerived : TagBase
{
	TagDerived() : TagBase() { }
};

// 正向包络：以 throw() 声明，内部调用全部无条件 noexcept 入口。
// 任何被调函数若抛异常，将在此 throw() 边界触发 terminate，用例即失败。
int run_unconditional_family() throw()
{
	int i = 5;
	int moved_int = cxx14::move(i);                // ① 标量
	int* p = &i;
	int* moved_ptr = cxx14::move(p);               // ① 指针
	int arr[2] = {1, 2};
	int (&arr_ref)[2] = cxx14::move(arr);          // ⑤ int 数组
	const int carr[2] = {3, 4};
	const int (&carr_ref)[2] = cxx14::move(carr);  // ⑤ const 数组
	volatile int varr[2] = {5, 6};
	volatile int (&varr_ref)[2] = cxx14::move(varr);  // ⑤ volatile 数组
	const volatile int cvarr[2] = {7, 8};
	const volatile int (&cvarr_ref)[2] = cxx14::move(cvarr);  // ⑤ cv 数组
	const int ci = 9;
	const int& ci_ref = cxx14::move(ci);           // ⑥ const
	volatile int vi = 10;
	volatile int& vi_ref = cxx14::move(vi);        // ⑦ volatile
	int (&fn_ref)(int) = cxx14::move(free_function);  // ⑧ 函数

	Plain plain(1);
	cxx14::tag<Plain> plain_tag = cxx14::move(plain);  // ② 仅打标
	const Plain cplain(2);
	const Plain& cplain_ref = cxx14::move(cplain);     // ⑥ 类 const

	Tagged t1(1);
	Tagged t2(cxx14::move(t1));                     // ② + 消费
	cxx14::tag<Tagged> t2_tag = cxx14::move(t2);
	cxx14::tag<Tagged> t2_tag_idem = cxx14::move(t2_tag);  // ③ 幂等
	cxx14::rvalue<Tagged> carrier(t2_tag_idem);     // 载体构造（窃取）
	cxx14::tag<Tagged> from_carrier = cxx14::move(carrier);  // ④ 载体 -> tag
	Tagged t3(from_carrier);                        // 消费

	const Tagged ct(4);
	const Tagged& ct_ref = cxx14::move(ct);         // ⑥ 类 const
	volatile Tagged vt(5);
	volatile Tagged& vt_ref = cxx14::move(vt);      // ⑦ 类 volatile
	const volatile Tagged cvt(6);
	const volatile Tagged& cvt_ref = cxx14::move(cvt);  // ⑥ 类 cv

	Tagged f1(7);
	cxx14::tag<Tagged> f1_tag = cxx14::move(f1);
	cxx14::tag<Tagged> fwd_tag = cxx14::forward(f1_tag);  // forward(tag)
	Tagged fwd_tag_dst(fwd_tag);
	cxx14::rvalue<Tagged> f_carrier(f1_tag);
	cxx14::tag<Tagged> fwd_rv = cxx14::forward(f_carrier);  // forward(rvalue)
	Tagged fwd_rv_dst(fwd_rv);
	const Tagged f_const(8);
	const Tagged& fwd_const = cxx14::forward(f_const);  // forward(const&)
	cxx14::tag<Tagged> fwd_explicit_tag =
		cxx14::forward<Tagged>(f1_tag);            // 显式模板实参 tag
	Tagged fwd_explicit_dst(fwd_explicit_tag);

	Tagged g1(9);
	cxx14::tag<Tagged> g1_tag = cxx14::move(g1);
	cxx14::tag<Tagged> fwd2_tag = cxx14::fwd(g1_tag);  // fwd(tag)
	Tagged fwd2_tag_dst(fwd2_tag);
	cxx14::rvalue<Tagged> g_carrier(g1_tag);
	cxx14::tag<Tagged> fwd2_rv = cxx14::fwd(g_carrier);  // fwd(rvalue)
	Tagged fwd2_rv_dst(fwd2_rv);
	const Tagged g_const(10);
	const Tagged& fwd2_const = cxx14::fwd(g_const);  // fwd(const&)

	Tagged m1(11);
	cxx14::tag<Tagged> mi_tag = cxx14::move_if_noexcept(m1);  // nothrow_move=1 支
	Tagged mi_dst(mi_tag);
	CopyOnly co(12);
	const CopyOnly& co_ref = cxx14::move_if_noexcept(co);  // nothrow_move=0 支
	CopyOnly co_dst(co_ref);

	(void)moved_int;
	(void)moved_ptr;
	(void)arr_ref;
	(void)carr_ref;
	(void)varr_ref;
	(void)cvarr_ref;
	(void)ci_ref;
	(void)&vi_ref;
	(void)fn_ref;
	(void)plain_tag;
	(void)cplain_ref;
	(void)t3;
	(void)ct_ref;
	(void)&vt_ref;
	(void)&cvt_ref;
	(void)fwd_tag_dst;
	(void)fwd_rv_dst;
	(void)fwd_const;
	(void)fwd_explicit_dst;
	(void)fwd2_tag_dst;
	(void)fwd2_rv_dst;
	(void)fwd2_const;
	(void)mi_dst;
	(void)co_dst;
	return 1;
}

}  // namespace

// 正向：全部无条件 noexcept 入口在 throw() 包络内正常返回（不 terminate）。
TEST(MoveExceptionPropagation, UnconditionalEntriesDoNotThrow)
{
	EXPECT_EQ(1, run_unconditional_family());

	// move 本身只打标/返回引用：不搬空源对象；真正搬运在消费点。
	Tagged object(101);
	cxx14::tag<Tagged> marked = cxx14::move(object);
	EXPECT_EQ(101, object.value);
	Tagged consumed(marked);
	EXPECT_EQ(101, consumed.value);
	EXPECT_EQ(-1, object.value);
}

// swap（条件 noexcept 省略，B）：拷贝回退/赋值/tag 构造/tag 赋值抛出的异常可捕获。
TEST(MoveExceptionPropagation, SwapPropagatesExceptions)
{
	CopyThrow c1(1), c2(2);
	EXPECT_THROW(cxx14::swap(c1, c2), boom);  // 拷贝三交换：拷贝构造抛出

	CopyThrow carr1[2], carr2[2];
	EXPECT_THROW(cxx14::swap(carr1, carr2), boom);  // 数组逐元素拷贝抛出

	AssignThrow a1(1), a2(2);
	EXPECT_THROW(cxx14::swap(a1, a2), boom);  // 拷贝三交换：拷贝赋值抛出

	TagThrow t1(1), t2(2);
	EXPECT_THROW(cxx14::swap(t1, t2), boom);  // tag 三交换：tag 构造抛出

	TagAssignThrow ta1(1), ta2(2);
	EXPECT_THROW(cxx14::swap(ta1, ta2), boom);  // tag 三交换：tag 赋值抛出

	// 无抛路径：值交换与自交换保护（不依赖 moved-from 自赋值）。
	CopyOnly x(3), y(4);
	cxx14::swap(x, y);
	EXPECT_EQ(4, x.value);
	EXPECT_EQ(3, y.value);
	cxx14::swap(x, x);
	EXPECT_EQ(4, x.value);
}

// exchange（C++14/GCC 6.4 无规范）：两条入口的可抛路径均原样传播。
TEST(MoveExceptionPropagation, ExchangePropagatesExceptions)
{
	CopyThrow c1(1), c2(2);
	EXPECT_THROW(cxx14::exchange(c1, c2), boom);  // 拷贝入口：旧值拷贝构造抛出

	AssignThrow a1(1), a2(2);
	EXPECT_THROW(cxx14::exchange(a1, a2), boom);  // 拷贝入口：新值拷贝赋值抛出

	TagThrow t1(1), t2(2);
	EXPECT_THROW(cxx14::exchange(t1, cxx14::tag<TagThrow>(t2)), boom);
	// tag 入口：旧值搬进载体的 tag 构造抛出

	TagAssignThrow ta1(1), ta2(2);
	EXPECT_THROW(cxx14::exchange(ta1, cxx14::tag<TagAssignThrow>(ta2)), boom);
	// tag 入口：新值 tag 移动赋值抛出

	// 无抛路径：旧值交付 + 新值赋值；自交换只搬旧值、不再赋值。
	CopyOnly x(5), y(6);
	CopyOnly old = cxx14::exchange(x, y);
	EXPECT_EQ(5, old.value);
	EXPECT_EQ(6, x.value);

	Tagged object(9);
	cxx14::rvalue<Tagged> old_tag =
		cxx14::exchange(object, cxx14::move(object));
	EXPECT_EQ(9, old_tag.get().value);
	EXPECT_EQ(-1, object.value);
}

// 正向包络（tag 载体构造，X-1 同源）：值构造 tag(T&)、转换构造 tag<Base>(tag<Derived>)、
// 经 move 的 tag 构造（move ② + tag(T&)）均在 throw() 边界内调用；
// 任何一处意外抛出将 terminate，用例失败。
int run_tag_carrier_family() throw()
{
	Tagged tagged(21);
	cxx14::tag<Tagged> direct(tagged);                  // tag(T&)
	Tagged copied(direct);                              // 消费：值 21，源置 -1
	cxx14::tag<Tagged> from_moved(cxx14::move(tagged)); // move ② + tag(T&)
	Tagged from_moved_dst(from_moved);                  // 对已搬空对象仅取址

	TagBase base;
	TagDerived derived;
	cxx14::tag<TagBase> from_base(base);                // tag(T&)：基类左值
	cxx14::tag<TagBase> converted((cxx14::tag<TagDerived>(derived))); // 转换构造
	cxx14::tag<TagBase> from_derived(derived);          // Derived& 绑 Base&

	(void)from_moved_dst;
	(void)from_base;
	(void)converted;
	(void)from_derived;
	return copied.value;
}

TEST(MoveExceptionPropagation, TagCarrierConstructorsDoNotThrow)
{
	EXPECT_EQ(21, run_tag_carrier_family());

	Tagged object(31);
	cxx14::tag<Tagged> marked = cxx14::move(object);
	Tagged consumed(marked);  // 消费点搬空源对象
	EXPECT_EQ(31, consumed.value);
	EXPECT_EQ(-1, object.value);
}

// move_if_noexcept：拷贝回退分支只返回 const T&，自身 throw() 边界内不拷贝；
// 拷贝异常发生在消费端（边界之外），可正常捕获。
TEST(MoveExceptionPropagation, MoveIfNoexceptDefersCopyToConsumer)
{
	ThrowOnCopy object(7);
	const ThrowOnCopy& fallback = cxx14::move_if_noexcept(object);
	EXPECT_EQ(&object, &fallback);
	EXPECT_THROW(ThrowOnCopy copy(fallback), boom);
}
