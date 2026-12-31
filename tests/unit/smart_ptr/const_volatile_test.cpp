// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include "unit/smart_ptr/support_smart_ptr_types.hpp"

#include <exception>
#include <string>

namespace
{

using smart_ptr_test_support::del_stats;
using smart_ptr_test_support::esft_owner;
using smart_ptr_test_support::int_deleter;
using smart_ptr_test_support::int_deleter_fn;
using smart_ptr_test_support::tracked;

struct const_ref_ctor
{
	int value;

	explicit const_ref_ctor(const int& v) : value(v) { }
};

void delete_int(int* p) { delete p; }

}

TEST(ConstVolatile, UniquePtrConstObjectObservers)
{
	const cxx14::unique_ptr<int> up(new int(7));
	const int* raw = up.get();
	ASSERT_TRUE(raw != 0);
	EXPECT_EQ(7, *raw);

	EXPECT_EQ(7, *up);
	int* arrow = up.operator->();
	ASSERT_TRUE(arrow != 0);
	EXPECT_EQ(7, *arrow);
	*up = 8;
	EXPECT_EQ(8, *up.get());

	EXPECT_TRUE(up ? true : false);
	EXPECT_FALSE(!up);

	const cxx14::unique_ptr<int> empty;
	EXPECT_TRUE(up != 0);
	EXPECT_FALSE(up == 0);
	EXPECT_TRUE(empty == 0);
	EXPECT_FALSE(empty != 0);

	const cxx14::unique_ptr<int> other(new int(9));
	EXPECT_FALSE(up == other);
	EXPECT_TRUE(up != other);
	EXPECT_EQ(static_cast<int*>(0), empty.get());

	const cxx14::default_delete<int>& const_deleter = up.get_deleter();
	(void)const_deleter;
}

TEST(ConstVolatile, UniquePtrConstArrayObservers)
{
	const cxx14::unique_ptr<int[]> arr(new int[3]());
	const int* raw = arr.get();
	ASSERT_TRUE(raw != 0);
	EXPECT_EQ(0, raw[0]);

	int& first = arr[0];
	first = 11;
	int& second = arr[1];
	second = 12;
	EXPECT_EQ(11, arr[0]);
	EXPECT_EQ(12, arr.get()[1]);

	EXPECT_TRUE(arr ? true : false);
	EXPECT_FALSE(!arr);
	EXPECT_TRUE(arr != 0);
	EXPECT_FALSE(arr == 0);

	const cxx14::unique_ptr<int[]> empty;
	EXPECT_TRUE(empty == 0);
	EXPECT_EQ(static_cast<int*>(0), empty.get());

	const cxx14::default_delete<int[]>& const_deleter = arr.get_deleter();
	(void)const_deleter;
}

TEST(ConstVolatile, UniquePtrConstVolatileElementTypes)
{
	cxx14::unique_ptr<const int> cip(new int(21));
	const int* cptr = cip.get();
	ASSERT_TRUE(cptr != 0);
	EXPECT_EQ(21, *cptr);
	const int& cref = *cip;
	EXPECT_EQ(21, cref);
	const int* carrow = cip.operator->();
	EXPECT_EQ(21, *carrow);

	const cxx14::unique_ptr<const int> ccip(new int(22));
	EXPECT_EQ(22, *ccip.get());

	cxx14::unique_ptr<volatile int> vip(new int(23));
	volatile int* vptr = vip.get();
	ASSERT_TRUE(vptr != 0);
	EXPECT_EQ(23, *vptr);
	volatile int& vref = *vip;
	EXPECT_EQ(23, vref);
	volatile int* varrow = vip.operator->();
	EXPECT_EQ(23, *varrow);

	cxx14::unique_ptr<const volatile int> cvip(new int(24));
	const volatile int* cvptr = cvip.get();
	ASSERT_TRUE(cvptr != 0);
	EXPECT_EQ(24, *cvptr);

	cxx14::unique_ptr<const int[]> cia(new int[2]());
	const int* cap = cia.get();
	ASSERT_TRUE(cap != 0);
	const int& ce = cia[0];
	EXPECT_EQ(0, ce);

	cxx14::unique_ptr<volatile int[]> via(new int[2]());
	volatile int* vap = via.get();
	ASSERT_TRUE(vap != 0);
	volatile int& ve = via[1];
	ve = 25;
	EXPECT_EQ(25, via.get()[1]);
}

TEST(ConstVolatile, UniquePtrGetDeleterConstOverloadPair)
{
	del_stats stats;
	cxx14::unique_ptr<int, int_deleter> p(new int(1), int_deleter(&stats));
	int_deleter& mutable_deleter = p.get_deleter();
	EXPECT_EQ(&stats, mutable_deleter.stats);

	const cxx14::unique_ptr<int, int_deleter>& cp = p;
	const int_deleter& const_deleter = cp.get_deleter();
	EXPECT_EQ(&stats, const_deleter.stats);
	EXPECT_EQ(static_cast<const int_deleter*>(&mutable_deleter), &const_deleter);

	cxx14::unique_ptr<int, int_deleter_fn> fp(new int(2), &delete_int);
	const cxx14::unique_ptr<int, int_deleter_fn>& cfp = fp;
	const int_deleter_fn& fn_ref = cfp.get_deleter();
	EXPECT_EQ(static_cast<int_deleter_fn>(&delete_int), fn_ref);
	int* released = fp.release();
	ASSERT_TRUE(released != 0);
	fn_ref(released);

	int_deleter_fn deleter_obj = &delete_int;
	cxx14::unique_ptr<int, int_deleter_fn&> rp(new int(3), deleter_obj);
	int_deleter_fn& ref = rp.get_deleter();
	EXPECT_EQ(deleter_obj, ref);
	const cxx14::unique_ptr<int, int_deleter_fn&>& crp = rp;
	int_deleter_fn& const_ref = crp.get_deleter();
	EXPECT_EQ(deleter_obj, const_ref);
	rp.reset();

	const int_deleter const_callable(&stats);
	const_callable(new int(4));
	EXPECT_EQ(1, stats.calls);
	EXPECT_EQ(1, stats.nonnull_calls);
}

TEST(ConstVolatile, SharedPtrConstObjectObservers)
{
	const cxx14::shared_ptr<int> sp(new int(31));
	const int* raw = sp.get();
	ASSERT_TRUE(raw != 0);
	EXPECT_EQ(31, *raw);
	EXPECT_EQ(31, *sp);
	int* arrow = sp.operator->();
	ASSERT_TRUE(arrow != 0);
	EXPECT_EQ(31, *arrow);
	*sp = 33;
	EXPECT_EQ(33, *sp);
	EXPECT_EQ(1L, sp.use_count());
	EXPECT_TRUE(sp ? true : false);
	EXPECT_FALSE(!sp);
	EXPECT_FALSE(sp.owner_before(sp));
	EXPECT_TRUE(sp != 0);
	EXPECT_FALSE(sp == 0);

	const cxx14::shared_ptr<int> sp2(sp);
	EXPECT_EQ(sp.get(), sp2.get());
	EXPECT_EQ(2L, sp.use_count());
	EXPECT_TRUE(sp == sp2);
	EXPECT_FALSE(sp != sp2);
	EXPECT_TRUE(sp < sp2 || sp2 < sp || sp == sp2);
	EXPECT_FALSE(sp.owner_before(sp2));
	EXPECT_FALSE(sp2.owner_before(sp));

	cxx14::shared_ptr<int> assigned;
	assigned = sp2;
	EXPECT_EQ(sp2.get(), assigned.get());
	EXPECT_EQ(3L, sp.use_count());

	cxx14::hash<cxx14::shared_ptr<int> > hash_fn;
	EXPECT_EQ(cxx14::hash<int*>()(sp.get()), hash_fn(sp));
	cxx14::less<cxx14::shared_ptr<int> > less_fn;
	EXPECT_FALSE(less_fn(sp, sp2));
	cxx14::owner_less<cxx14::shared_ptr<int> > owner_less_fn;
	EXPECT_FALSE(owner_less_fn(sp, sp2));
	EXPECT_FALSE(owner_less_fn(sp, sp));

	const int* alias_ptr = sp.get();
	cxx14::shared_ptr<const int> const_alias(sp, alias_ptr);
	EXPECT_EQ(sp.get(), const_alias.get());
	cxx14::shared_ptr<const int> const_cast_ptr =
		cxx14::const_pointer_cast<const int>(sp);
	EXPECT_EQ(sp.get(), const_cast_ptr.get());
	cxx14::shared_ptr<const void> void_ptr =
		cxx14::static_pointer_cast<const void>(sp);
	EXPECT_TRUE(void_ptr.get() == sp.get());

	del_stats stats;
	const cxx14::shared_ptr<int> with_deleter(new int(32), int_deleter(&stats));
	const int_deleter* deleter_ptr =
		cxx14::get_deleter<int_deleter>(with_deleter);
	ASSERT_TRUE(deleter_ptr != 0);
	EXPECT_EQ(&stats, deleter_ptr->stats);

	const cxx14::weak_ptr<int> wp(sp);
	EXPECT_FALSE(sp.owner_before(wp));
	EXPECT_FALSE(wp.owner_before(sp));
}

TEST(ConstVolatile, SharedPtrConstElementTypes)
{
	cxx14::shared_ptr<const int> csp(new int(41));
	const int* cptr = csp.get();
	ASSERT_TRUE(cptr != 0);
	EXPECT_EQ(41, *cptr);
	const int& cref = *csp;
	EXPECT_EQ(41, cref);
	const int* carrow = csp.operator->();
	EXPECT_EQ(41, *carrow);

	const cxx14::shared_ptr<const int> ccsp(csp);
	EXPECT_EQ(csp.get(), ccsp.get());
	EXPECT_EQ(2L, csp.use_count());

	cxx14::shared_ptr<void> vsp(new int(42));
	const cxx14::shared_ptr<void> cvsp(vsp);
	void* vptr = cvsp.get();
	ASSERT_TRUE(vptr != 0);
	EXPECT_EQ(2L, cvsp.use_count());
	EXPECT_TRUE(cvsp ? true : false);
	EXPECT_FALSE(cvsp.owner_before(cvsp));

	cxx14::shared_ptr<const void> const_void(cvsp);
	const void* cvptr = const_void.get();
	EXPECT_TRUE(cvptr == cvsp.get());
}

TEST(ConstVolatile, WeakPtrConstObjectObservers)
{
	cxx14::shared_ptr<int> owner(new int(51));
	const cxx14::weak_ptr<int> wp(owner);
	EXPECT_FALSE(wp.expired());
	EXPECT_EQ(1L, wp.use_count());
	EXPECT_FALSE(wp.owner_before(wp));

	cxx14::shared_ptr<int> locked = wp.lock();
	EXPECT_EQ(owner.get(), locked.get());
	EXPECT_EQ(2L, owner.use_count());
	EXPECT_FALSE(wp.owner_before(owner));
	EXPECT_FALSE(owner.owner_before(wp));

	cxx14::weak_ptr<int> wp_copy(wp);
	EXPECT_EQ(owner.get(), wp_copy.lock().get());
	EXPECT_FALSE(wp_copy.owner_before(wp));
	cxx14::weak_ptr<int> wp_assigned;
	wp_assigned = wp;
	EXPECT_EQ(owner.get(), wp_assigned.lock().get());
	const cxx14::shared_ptr<int>& const_owner = owner;
	wp_assigned = const_owner;
	EXPECT_EQ(owner.get(), wp_assigned.lock().get());

	cxx14::weak_ptr<int> wp_from_const_shared(const_owner);
	EXPECT_EQ(owner.get(), wp_from_const_shared.lock().get());

	locked.reset();
	owner.reset();
	EXPECT_TRUE(wp.expired());
	EXPECT_EQ(0L, wp.use_count());
	EXPECT_EQ(static_cast<int*>(0), wp.lock().get());
}

TEST(ConstVolatile, EnableSharedFromThisConstOverloads)
{
	cxx14::shared_ptr<esft_owner> owner(new esft_owner(61));
	EXPECT_EQ(1L, owner.use_count());

	const esft_owner& const_object = *owner;
	cxx14::shared_ptr<const esft_owner> from_const =
		const_object.shared_from_this();
	EXPECT_EQ(owner.get(), from_const.get());
	EXPECT_EQ(2L, owner.use_count());
	EXPECT_EQ(61, from_const->value);

	cxx14::shared_ptr<esft_owner> from_nonconst = owner->shared_from_this();
	EXPECT_EQ(owner.get(), from_nonconst.get());
	EXPECT_EQ(3L, owner.use_count());

	const cxx14::shared_ptr<esft_owner>& const_owner = owner;
	cxx14::shared_ptr<const esft_owner> from_const_owner =
		const_owner->shared_from_this();
	EXPECT_EQ(owner.get(), from_const_owner.get());
	EXPECT_EQ(4L, owner.use_count());

	cxx14::shared_ptr<esft_owner> made = cxx14::make_shared<esft_owner>(62);
	const esft_owner& const_made = *made;
	cxx14::shared_ptr<const esft_owner> made_from_const =
		const_made.shared_from_this();
	EXPECT_EQ(made.get(), made_from_const.get());
	EXPECT_EQ(62, made_from_const->value);
	EXPECT_FALSE(made.owner_before(made_from_const));
}

TEST(ConstVolatile, MutableWeakThisBindingIsStable)
{
	cxx14::shared_ptr<esft_owner> owner = cxx14::make_shared<esft_owner>(71);
	EXPECT_EQ(1L, owner.use_count());

	const esft_owner& const_object = *owner;
	cxx14::shared_ptr<const esft_owner> first = const_object.shared_from_this();
	cxx14::shared_ptr<const esft_owner> second = const_object.shared_from_this();
	EXPECT_EQ(owner.get(), first.get());
	EXPECT_EQ(first.get(), second.get());
	EXPECT_EQ(3L, owner.use_count());
	EXPECT_FALSE(first.owner_before(second));
	EXPECT_FALSE(second.owner_before(first));

	first.reset();
	second.reset();
	EXPECT_EQ(1L, owner.use_count());
	EXPECT_EQ(71, owner->value);
}

TEST(ConstVolatile, SharedPtrConstAtomicFreeFunctions)
{
	const cxx14::shared_ptr<int> source(new int(81));
	EXPECT_EQ(1L, source.use_count());
	EXPECT_FALSE(cxx14::atomic_is_lock_free(&source));

	cxx14::shared_ptr<int> loaded = cxx14::atomic_load(&source);
	EXPECT_EQ(source.get(), loaded.get());
	EXPECT_EQ(2L, source.use_count());

	cxx14::shared_ptr<int> target(new int(82));
	cxx14::atomic_store(&target, loaded);
	EXPECT_EQ(source.get(), target.get());
	EXPECT_EQ(3L, source.use_count());

	cxx14::shared_ptr<int> previous = cxx14::atomic_exchange(&target, loaded);
	EXPECT_EQ(source.get(), target.get());
	EXPECT_EQ(source.get(), previous.get());

	cxx14::shared_ptr<int> expected(source);
	cxx14::shared_ptr<int> desired(new int(83));
	EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(
		&target, &expected, desired));
	EXPECT_EQ(desired.get(), target.get());
}

TEST(ConstVolatile, ConstDefaultDeleteAndBadWeakPtr)
{
	const cxx14::default_delete<int> single_deleter;
	int* single = new int(91);
	single_deleter(single);

	const cxx14::default_delete<int[]> array_deleter;
	int* array = new int[2]();
	array_deleter(array);

	cxx14::default_delete<int> copied(single_deleter);
	(void)copied;
	const cxx14::default_delete<int[]> copied_array(array_deleter);
	(void)copied_array;

	const cxx14::bad_weak_ptr error = cxx14::bad_weak_ptr();
	const char* text = error.what();
	ASSERT_TRUE(text != 0);
	EXPECT_TRUE(text[0] != '\0');

	bool caught = false;
	try
	{
		throw error;
	}
	catch (const std::exception& ex)
	{
		caught = true;
		EXPECT_TRUE(ex.what() != 0);
	}
	EXPECT_TRUE(caught);
}

TEST(ConstVolatile, FactoriesAcceptConstArguments)
{
	cxx14::shared_ptr<const int> const_value =
		cxx14::make_shared<const int>(101);
	ASSERT_TRUE(const_value.get() != 0);
	EXPECT_EQ(101, *const_value);

	const cxx14::allocator<int> const_allocator;
	cxx14::shared_ptr<tracked> allocated =
		cxx14::allocate_shared<tracked>(const_allocator, 102);
	EXPECT_EQ(102, allocated->value);

	const int const_argument = 103;
	cxx14::shared_ptr<const_ref_ctor> from_const_lvalue =
		cxx14::make_shared<const_ref_ctor>(const_argument);
	EXPECT_EQ(103, from_const_lvalue->value);

	int referenced = 104;
	cxx14::shared_ptr<const_ref_ctor> from_cref =
		cxx14::make_shared<const_ref_ctor>(cxx14::cref(referenced));
	EXPECT_EQ(104, from_cref->value);

	cxx14::unique_ptr<const int> unique_const(
		cxx14::make_unique<const int>(105));
	ASSERT_TRUE(unique_const.get() != 0);
	EXPECT_EQ(105, *unique_const);
}
