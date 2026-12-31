// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>

namespace
{

struct boom
{
};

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

struct Plain
{
	int value;

	Plain() : value(0) { }
	explicit Plain(int v) : value(v) { }
};

struct CopyThrow
{
	int value;

	CopyThrow() : value(0) { }
	explicit CopyThrow(int v) : value(v) { }
	CopyThrow(const CopyThrow&) { throw boom(); }
	CopyThrow& operator=(const CopyThrow&)
	{
		throw boom();
	}
};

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

struct TagThrow
{
	int value;

	TagThrow() : value(0) { }
	explicit TagThrow(int v) : value(v) { }
	TagThrow(const cxx14::tag<TagThrow>&) { throw boom(); }
	TagThrow& operator=(const cxx14::tag<TagThrow>&)
	{
		throw boom();
	}
};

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
	}
};

struct ThrowOnCopy
{
	int value;

	ThrowOnCopy() : value(0) { }
	explicit ThrowOnCopy(int v) : value(v) { }
	ThrowOnCopy(const ThrowOnCopy&) { throw boom(); }
	ThrowOnCopy& operator=(const ThrowOnCopy&)
	{
		throw boom();
	}
};

int free_function(int v) { return v + 1; }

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

int run_unconditional_family() throw()
{
	int i = 5;
	int moved_int = cxx14::move(i);
	int* p = &i;
	int* moved_ptr = cxx14::move(p);
	int arr[2] = {1, 2};
	int (&arr_ref)[2] = cxx14::move(arr);
	const int carr[2] = {3, 4};
	const int (&carr_ref)[2] = cxx14::move(carr);
	volatile int varr[2] = {5, 6};
	volatile int (&varr_ref)[2] = cxx14::move(varr);
	const volatile int cvarr[2] = {7, 8};
	const volatile int (&cvarr_ref)[2] = cxx14::move(cvarr);
	const int ci = 9;
	const int& ci_ref = cxx14::move(ci);
	volatile int vi = 10;
	volatile int& vi_ref = cxx14::move(vi);
	int (&fn_ref)(int) = cxx14::move(free_function);

	Plain plain(1);
	cxx14::tag<Plain> plain_tag = cxx14::move(plain);
	const Plain cplain(2);
	const Plain& cplain_ref = cxx14::move(cplain);

	Tagged t1(1);
	Tagged t2(cxx14::move(t1));
	cxx14::tag<Tagged> t2_tag = cxx14::move(t2);
	cxx14::tag<Tagged> t2_tag_idem = cxx14::move(t2_tag);
	cxx14::rvalue<Tagged> carrier(t2_tag_idem);
	cxx14::tag<Tagged> from_carrier = cxx14::move(carrier);
	Tagged t3(from_carrier);

	const Tagged ct(4);
	const Tagged& ct_ref = cxx14::move(ct);
	volatile Tagged vt(5);
	volatile Tagged& vt_ref = cxx14::move(vt);
	const volatile Tagged cvt(6);
	const volatile Tagged& cvt_ref = cxx14::move(cvt);

	Tagged f1(7);
	cxx14::tag<Tagged> f1_tag = cxx14::move(f1);
	cxx14::tag<Tagged> fwd_tag = cxx14::forward(f1_tag);
	Tagged fwd_tag_dst(fwd_tag);
	cxx14::rvalue<Tagged> f_carrier(f1_tag);
	cxx14::tag<Tagged> fwd_rv = cxx14::forward(f_carrier);
	Tagged fwd_rv_dst(fwd_rv);
	const Tagged f_const(8);
	const Tagged& fwd_const = cxx14::forward(f_const);
	cxx14::tag<Tagged> fwd_explicit_tag =
		cxx14::forward<Tagged>(f1_tag);
	Tagged fwd_explicit_dst(fwd_explicit_tag);

	Tagged g1(9);
	cxx14::tag<Tagged> g1_tag = cxx14::move(g1);
	cxx14::tag<Tagged> fwd2_tag = cxx14::fwd(g1_tag);
	Tagged fwd2_tag_dst(fwd2_tag);
	cxx14::rvalue<Tagged> g_carrier(g1_tag);
	cxx14::tag<Tagged> fwd2_rv = cxx14::fwd(g_carrier);
	Tagged fwd2_rv_dst(fwd2_rv);
	const Tagged g_const(10);
	const Tagged& fwd2_const = cxx14::fwd(g_const);

	Tagged m1(11);
	cxx14::tag<Tagged> mi_tag = cxx14::move_if_noexcept(m1);
	Tagged mi_dst(mi_tag);
	CopyOnly co(12);
	const CopyOnly& co_ref = cxx14::move_if_noexcept(co);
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

}

TEST(MoveExceptionPropagation, UnconditionalEntriesDoNotThrow)
{
	EXPECT_EQ(1, run_unconditional_family());

	Tagged object(101);
	cxx14::tag<Tagged> marked = cxx14::move(object);
	EXPECT_EQ(101, object.value);
	Tagged consumed(marked);
	EXPECT_EQ(101, consumed.value);
	EXPECT_EQ(-1, object.value);
}

TEST(MoveExceptionPropagation, SwapPropagatesExceptions)
{
	CopyThrow c1(1), c2(2);
	EXPECT_THROW(cxx14::swap(c1, c2), boom);

	CopyThrow carr1[2], carr2[2];
	EXPECT_THROW(cxx14::swap(carr1, carr2), boom);

	AssignThrow a1(1), a2(2);
	EXPECT_THROW(cxx14::swap(a1, a2), boom);

	TagThrow t1(1), t2(2);
	EXPECT_THROW(cxx14::swap(t1, t2), boom);

	TagAssignThrow ta1(1), ta2(2);
	EXPECT_THROW(cxx14::swap(ta1, ta2), boom);

	CopyOnly x(3), y(4);
	cxx14::swap(x, y);
	EXPECT_EQ(4, x.value);
	EXPECT_EQ(3, y.value);
	cxx14::swap(x, x);
	EXPECT_EQ(4, x.value);
}

TEST(MoveExceptionPropagation, ExchangePropagatesExceptions)
{
	CopyThrow c1(1), c2(2);
	EXPECT_THROW(cxx14::exchange(c1, c2), boom);

	AssignThrow a1(1), a2(2);
	EXPECT_THROW(cxx14::exchange(a1, a2), boom);

	TagThrow t1(1), t2(2);
	EXPECT_THROW(cxx14::exchange(t1, cxx14::tag<TagThrow>(t2)), boom);

	TagAssignThrow ta1(1), ta2(2);
	EXPECT_THROW(cxx14::exchange(ta1, cxx14::tag<TagAssignThrow>(ta2)), boom);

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

int run_tag_carrier_family() throw()
{
	Tagged tagged(21);
	cxx14::tag<Tagged> direct(tagged);
	Tagged copied(direct);
	cxx14::tag<Tagged> from_moved(cxx14::move(tagged));
	Tagged from_moved_dst(from_moved);

	TagBase base;
	TagDerived derived;
	cxx14::tag<TagBase> from_base(base);
	cxx14::tag<TagBase> converted((cxx14::tag<TagDerived>(derived)));
	cxx14::tag<TagBase> from_derived(derived);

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
	Tagged consumed(marked);
	EXPECT_EQ(31, consumed.value);
	EXPECT_EQ(-1, object.value);
}

TEST(MoveExceptionPropagation, MoveIfNoexceptDefersCopyToConsumer)
{
	ThrowOnCopy object(7);
	const ThrowOnCopy& fallback = cxx14::move_if_noexcept(object);
	EXPECT_EQ(&object, &fallback);
	EXPECT_THROW(ThrowOnCopy copy(fallback), boom);
}
