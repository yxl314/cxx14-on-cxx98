// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include "atomic_cxx14_linkage_shared.hpp"

#include <cstddef>

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

namespace atomic_linkage_test
{

int shared_raw = 0;
const int shared_const = 0x5A5A;
int shared_target[4] = {10, 20, 30, 40};
cxx14::atomic<int> shared_counter(0);
cxx14::atomic<int*> shared_pointer(&shared_target[0]);

static_assert(cxx14::is_same<decltype(cxx14::declval<cxx14::atomic<int>&>().load()), int>::value,
              "atomic<int>::load() returns int");
static_assert(cxx14::is_same<decltype(cxx14::declval<const cxx14::atomic<int>&>().load()), int>::value,
              "atomic<int>::load() const returns int");
static_assert(cxx14::is_same<decltype(cxx14::declval<cxx14::atomic<int>&>().store(1)), void>::value,
              "atomic<int>::store(int) returns void");
static_assert(cxx14::is_same<decltype(cxx14::declval<cxx14::atomic<int>&>().exchange(1)), int>::value,
              "atomic<int>::exchange(int) returns old int");
static_assert(cxx14::is_same<decltype(cxx14::declval<cxx14::atomic<int>&>().fetch_add(1)), int>::value,
              "atomic<int>::fetch_add(int) returns old int");
static_assert(cxx14::is_same<decltype(cxx14::declval<cxx14::atomic<int>&>().fetch_sub(1)), int>::value,
              "atomic<int>::fetch_sub(int) returns old int");
static_assert(cxx14::is_same<decltype(cxx14::declval<cxx14::atomic<int>&>().fetch_and(1)), int>::value,
              "atomic<int>::fetch_and(int) returns old int");
static_assert(cxx14::is_same<decltype(cxx14::declval<cxx14::atomic<int>&>().fetch_or(1)), int>::value,
              "atomic<int>::fetch_or(int) returns old int");
static_assert(cxx14::is_same<decltype(cxx14::declval<cxx14::atomic<int>&>().fetch_xor(1)), int>::value,
              "atomic<int>::fetch_xor(int) returns old int");
static_assert(
    cxx14::is_same<decltype(cxx14::declval<cxx14::atomic<int>&>().compare_exchange_strong(
                       cxx14::declval<int&>(), 1)),
                   bool>::value,
    "atomic<int>::compare_exchange_strong takes int& expected and returns bool");
static_assert(cxx14::is_same<decltype(cxx14::declval<cxx14::atomic<bool>&>().load()), bool>::value,
              "atomic<bool>::load() returns bool");
static_assert(cxx14::is_same<decltype(cxx14::declval<cxx14::atomic<bool>&>().exchange(true)), bool>::value,
              "atomic<bool>::exchange(bool) returns old bool");
static_assert(cxx14::is_same<decltype(cxx14::declval<cxx14::atomic<int*>&>().fetch_add(1)), int*>::value,
              "atomic<int*>::fetch_add(ptrdiff_t) returns old int*");
static_assert(cxx14::is_same<decltype(cxx14::declval<cxx14::atomic<int*>&>().fetch_sub(1)), int*>::value,
              "atomic<int*>::fetch_sub(ptrdiff_t) returns old int*");
static_assert(cxx14::is_same<decltype(cxx14::declval<cxx14::atomic_flag&>().test_and_set()), bool>::value,
              "atomic_flag::test_and_set() returns bool");
static_assert(cxx14::is_same<decltype(cxx14::declval<cxx14::atomic_flag&>().clear()), void>::value,
              "atomic_flag::clear() returns void");
static_assert(cxx14::is_same<decltype(cxx14::declval<cxx14::spinlock&>().try_lock()), bool>::value,
              "spinlock::try_lock() returns bool");
static_assert(cxx14::is_same<decltype(cxx14::declval<cxx14::spinlock&>().unlock()), void>::value,
              "spinlock::unlock() returns void");
static_assert(
    cxx14::is_same<decltype(cxx14::atomic_contract::atomic_ref_add(cxx14::declval<int*>(), 1)), void>::value,
    "atomic_contract::atomic_ref_add returns void");
static_assert(
    cxx14::is_same<decltype(cxx14::atomic_contract::atomic_ref_compare_exchange(
                       cxx14::declval<int*>(), cxx14::declval<int&>(), 1)),
                   bool>::value,
    "atomic_contract::atomic_ref_compare_exchange returns bool");
static_assert(cxx14::is_same<decltype(cxx14::declval<futex_default_type&>()._M_load()), unsigned>::value,
              "futex _M_load() returns unsigned");
static_assert(
    cxx14::is_same<decltype(cxx14::declval<futex_default_type&>()._M_store_notify_all(1u)), void>::value,
    "futex _M_store_notify_all(unsigned) returns void");
static_assert(
    cxx14::is_same<decltype(cxx14::declval<futex_default_type&>()._M_load_when_not_equal(1u)), unsigned>::value,
    "futex _M_load_when_not_equal(unsigned) returns unsigned");
static_assert(
    cxx14::is_same<decltype(futex_base_type::_M_futex_notify_all(cxx14::declval<unsigned*>())), void>::value,
    "futex base _M_futex_notify_all(unsigned*) returns void");

const AddressTable&
main_addresses()
{
	static const AddressTable __table = {
	    &cxx14::atomic_is_lock_free<int>,
	    &cxx14::atomic_store<int>,
	    &cxx14::atomic_load<int>,
	    &cxx14::atomic_exchange<int>,
	    &cxx14::atomic_compare_exchange_weak<int>,
	    &cxx14::atomic_compare_exchange_strong<int>,
	    &cxx14::atomic_fetch_add<int>,
	    &cxx14::atomic_fetch_sub<int>,
	    &cxx14::atomic_fetch_and<int>,
	    &cxx14::atomic_fetch_or<int>,
	    &cxx14::atomic_fetch_xor<int>,
	    &cxx14::atomic_store<int>,
	    &cxx14::atomic_load<int>,
	    &cxx14::atomic_exchange<int>,
	    &cxx14::atomic_compare_exchange_weak<int>,
	    &cxx14::atomic_compare_exchange_strong<int>,
	    &cxx14::atomic_fetch_add<int>,
	    &cxx14::atomic_fetch_sub<int>,
	    &cxx14::atomic_fetch_and<int>,
	    &cxx14::atomic_fetch_or<int>,
	    &cxx14::atomic_fetch_xor<int>,
	    &cxx14::atomic_load<int*>,
	    &cxx14::atomic_store<int*>,
	    &cxx14::atomic_load<bool>,
	    &cxx14::atomic_store<bool>,
	    &cxx14::atomic<int>::load,
	    &cxx14::atomic<int>::store,
	    &cxx14::atomic<int>::fetch_add,
	    &cxx14::atomic<bool>::load,
	    &cxx14::atomic<bool>::compare_exchange_strong,
	    &cxx14::atomic<int*>::fetch_add,
	    &cxx14::atomic_flag::test_and_set,
	    &cxx14::atomic_flag::clear,
	    &cxx14::spinlock::try_lock,
	    &cxx14::spinlock::unlock,
	    &cxx14::atomic_contract::atomic_ref_add,
	    &cxx14::atomic_contract::atomic_ref_exchange_add,
	    &cxx14::atomic_contract::atomic_ref_fence_acq_rel,
	    &cxx14::atomic_contract::atomic_ref_load_relaxed,
	    &cxx14::atomic_contract::atomic_ref_compare_exchange,
	    &futex_default_type::_M_load,
	    &futex_default_type::_M_load_when_not_equal,
	    &futex_default_type::_M_load_when_equal,
	    &futex_default_type::_M_store_notify_all,
	    &futex_default_type::_M_notify_one,
	    &futex_default_type::_M_notify_all,
	    &futex_default_type::_M_wait,
	    &futex_base_type::_M_futex_notify_all,
	    &futex_base_type::_M_futex_notify_one,
	    &shared_const,
	    &shared_target[0],
	    &shared_counter,
	    &shared_raw,
	};
	return __table;
}

}

TEST(AtomicLinkageCxx14Test, AddressTableMatchesAcrossTranslationUnits)
{
	const atomic_linkage_test::AddressTable& __m = atomic_linkage_test::main_addresses();
	const atomic_linkage_test::AddressTable& __s = atomic_linkage_test::tu2_addresses();

	EXPECT_TRUE(__m.is_lock_free_int == __s.is_lock_free_int);
	EXPECT_TRUE(__m.store_int == __s.store_int);
	EXPECT_TRUE(__m.load_int == __s.load_int);
	EXPECT_TRUE(__m.exchange_int == __s.exchange_int);
	EXPECT_TRUE(__m.cas_weak_int == __s.cas_weak_int);
	EXPECT_TRUE(__m.cas_strong_int == __s.cas_strong_int);
	EXPECT_TRUE(__m.fetch_add_int == __s.fetch_add_int);
	EXPECT_TRUE(__m.fetch_sub_int == __s.fetch_sub_int);
	EXPECT_TRUE(__m.fetch_and_int == __s.fetch_and_int);
	EXPECT_TRUE(__m.fetch_or_int == __s.fetch_or_int);
	EXPECT_TRUE(__m.fetch_xor_int == __s.fetch_xor_int);
	EXPECT_TRUE(__m.store_int_volatile == __s.store_int_volatile);
	EXPECT_TRUE(__m.load_int_volatile == __s.load_int_volatile);
	EXPECT_TRUE(__m.exchange_int_volatile == __s.exchange_int_volatile);
	EXPECT_TRUE(__m.cas_weak_int_volatile == __s.cas_weak_int_volatile);
	EXPECT_TRUE(__m.cas_strong_int_volatile == __s.cas_strong_int_volatile);
	EXPECT_TRUE(__m.fetch_add_int_volatile == __s.fetch_add_int_volatile);
	EXPECT_TRUE(__m.fetch_sub_int_volatile == __s.fetch_sub_int_volatile);
	EXPECT_TRUE(__m.fetch_and_int_volatile == __s.fetch_and_int_volatile);
	EXPECT_TRUE(__m.fetch_or_int_volatile == __s.fetch_or_int_volatile);
	EXPECT_TRUE(__m.fetch_xor_int_volatile == __s.fetch_xor_int_volatile);
	EXPECT_TRUE(__m.load_ptr_int == __s.load_ptr_int);
	EXPECT_TRUE(__m.store_ptr_int == __s.store_ptr_int);
	EXPECT_TRUE(__m.load_bool == __s.load_bool);
	EXPECT_TRUE(__m.store_bool == __s.store_bool);
	EXPECT_TRUE(__m.int_load == __s.int_load);
	EXPECT_TRUE(__m.int_store == __s.int_store);
	EXPECT_TRUE(__m.int_fetch_add == __s.int_fetch_add);
	EXPECT_TRUE(__m.bool_load == __s.bool_load);
	EXPECT_TRUE(__m.bool_cas_strong == __s.bool_cas_strong);
	EXPECT_TRUE(__m.ptr_fetch_add == __s.ptr_fetch_add);
	EXPECT_TRUE(__m.flag_test_and_set == __s.flag_test_and_set);
	EXPECT_TRUE(__m.flag_clear == __s.flag_clear);
	EXPECT_TRUE(__m.spinlock_try_lock == __s.spinlock_try_lock);
	EXPECT_TRUE(__m.spinlock_unlock == __s.spinlock_unlock);
	EXPECT_TRUE(__m.contract_ref_add == __s.contract_ref_add);
	EXPECT_TRUE(__m.contract_ref_exchange_add == __s.contract_ref_exchange_add);
	EXPECT_TRUE(__m.contract_ref_fence_acq_rel == __s.contract_ref_fence_acq_rel);
	EXPECT_TRUE(__m.contract_ref_load_relaxed == __s.contract_ref_load_relaxed);
	EXPECT_TRUE(__m.contract_ref_compare_exchange == __s.contract_ref_compare_exchange);
	EXPECT_TRUE(__m.futex_load == __s.futex_load);
	EXPECT_TRUE(__m.futex_load_when_not_equal == __s.futex_load_when_not_equal);
	EXPECT_TRUE(__m.futex_load_when_equal == __s.futex_load_when_equal);
	EXPECT_TRUE(__m.futex_store_notify_all == __s.futex_store_notify_all);
	EXPECT_TRUE(__m.futex_notify_one == __s.futex_notify_one);
	EXPECT_TRUE(__m.futex_notify_all == __s.futex_notify_all);
	EXPECT_TRUE(__m.futex_wait == __s.futex_wait);
	EXPECT_TRUE(__m.futex_base_notify_all == __s.futex_base_notify_all);
	EXPECT_TRUE(__m.futex_base_notify_one == __s.futex_base_notify_one);
	EXPECT_TRUE(__m.shared_const == __s.shared_const);
	EXPECT_TRUE(__m.shared_target == __s.shared_target);
	EXPECT_TRUE(__m.shared_counter == __s.shared_counter);
	EXPECT_TRUE(__m.shared_raw == __s.shared_raw);

	EXPECT_TRUE(__m.is_lock_free_int != 0);
	EXPECT_TRUE(__m.store_int != 0);
	EXPECT_TRUE(__m.load_int != 0);
	EXPECT_TRUE(__m.exchange_int != 0);
	EXPECT_TRUE(__m.cas_weak_int != 0);
	EXPECT_TRUE(__m.cas_strong_int != 0);
	EXPECT_TRUE(__m.fetch_add_int != 0);
	EXPECT_TRUE(__m.fetch_sub_int != 0);
	EXPECT_TRUE(__m.fetch_and_int != 0);
	EXPECT_TRUE(__m.fetch_or_int != 0);
	EXPECT_TRUE(__m.fetch_xor_int != 0);
	EXPECT_TRUE(__m.store_int_volatile != 0);
	EXPECT_TRUE(__m.load_int_volatile != 0);
	EXPECT_TRUE(__m.exchange_int_volatile != 0);
	EXPECT_TRUE(__m.cas_weak_int_volatile != 0);
	EXPECT_TRUE(__m.cas_strong_int_volatile != 0);
	EXPECT_TRUE(__m.fetch_add_int_volatile != 0);
	EXPECT_TRUE(__m.fetch_sub_int_volatile != 0);
	EXPECT_TRUE(__m.fetch_and_int_volatile != 0);
	EXPECT_TRUE(__m.fetch_or_int_volatile != 0);
	EXPECT_TRUE(__m.fetch_xor_int_volatile != 0);
	EXPECT_TRUE(__m.load_ptr_int != 0);
	EXPECT_TRUE(__m.store_ptr_int != 0);
	EXPECT_TRUE(__m.load_bool != 0);
	EXPECT_TRUE(__m.store_bool != 0);
	EXPECT_TRUE(__m.int_load != 0);
	EXPECT_TRUE(__m.int_store != 0);
	EXPECT_TRUE(__m.int_fetch_add != 0);
	EXPECT_TRUE(__m.bool_load != 0);
	EXPECT_TRUE(__m.bool_cas_strong != 0);
	EXPECT_TRUE(__m.ptr_fetch_add != 0);
	EXPECT_TRUE(__m.flag_test_and_set != 0);
	EXPECT_TRUE(__m.flag_clear != 0);
	EXPECT_TRUE(__m.spinlock_try_lock != 0);
	EXPECT_TRUE(__m.spinlock_unlock != 0);
	EXPECT_TRUE(__m.contract_ref_add != 0);
	EXPECT_TRUE(__m.contract_ref_exchange_add != 0);
	EXPECT_TRUE(__m.contract_ref_fence_acq_rel != 0);
	EXPECT_TRUE(__m.contract_ref_load_relaxed != 0);
	EXPECT_TRUE(__m.contract_ref_compare_exchange != 0);
	EXPECT_TRUE(__m.futex_load != 0);
	EXPECT_TRUE(__m.futex_load_when_not_equal != 0);
	EXPECT_TRUE(__m.futex_load_when_equal != 0);
	EXPECT_TRUE(__m.futex_store_notify_all != 0);
	EXPECT_TRUE(__m.futex_notify_one != 0);
	EXPECT_TRUE(__m.futex_notify_all != 0);
	EXPECT_TRUE(__m.futex_wait != 0);
	EXPECT_TRUE(__m.futex_base_notify_all != 0);
	EXPECT_TRUE(__m.futex_base_notify_one != 0);
	EXPECT_TRUE(__m.shared_const != 0);
	EXPECT_TRUE(__m.shared_target != 0);
	EXPECT_TRUE(__m.shared_counter != 0);
	EXPECT_TRUE(__m.shared_raw != 0);
}

TEST(AtomicLinkageCxx14Test, PipelineMatchesAcrossTranslationUnits)
{
	EXPECT_EQ(atomic_linkage_test::run_pipeline(), 15617601);
	EXPECT_EQ(atomic_linkage_test::tu2_pipeline(), 15617601);
	EXPECT_EQ(atomic_linkage_test::run_pipeline(), atomic_linkage_test::tu2_pipeline());
}

TEST(AtomicLinkageCxx14Test, SharedObjectAddressesAreIdenticalAcrossTranslationUnits)
{
	const atomic_linkage_test::AddressTable& __s = atomic_linkage_test::tu2_addresses();
	EXPECT_EQ(__s.shared_const, &atomic_linkage_test::shared_const);
	EXPECT_EQ(__s.shared_target, &atomic_linkage_test::shared_target[0]);
	EXPECT_EQ(__s.shared_counter, &atomic_linkage_test::shared_counter);
	EXPECT_EQ(__s.shared_raw, &atomic_linkage_test::shared_raw);
	EXPECT_EQ(atomic_linkage_test::shared_const, 0x5A5A);
}

TEST(AtomicLinkageCxx14Test, CrossTranslationUnitWritesAreObservable)
{
	atomic_linkage_test::shared_counter.store(0);
	atomic_linkage_test::shared_raw = 0;
	atomic_linkage_test::shared_pointer.store(&atomic_linkage_test::shared_target[0]);

	atomic_linkage_test::tu2_bump_shared(5);
	EXPECT_EQ(atomic_linkage_test::shared_counter.load(), 5);
	EXPECT_EQ(atomic_linkage_test::shared_raw, 5);

	atomic_linkage_test::shared_counter.fetch_add(2);
	cxx14::atomic_contract::atomic_ref_add(&atomic_linkage_test::shared_raw, 2);
	EXPECT_EQ(atomic_linkage_test::shared_counter.load(), 7);
	EXPECT_EQ(atomic_linkage_test::shared_raw, 7);

	atomic_linkage_test::tu2_bump_shared(3);
	EXPECT_EQ(atomic_linkage_test::shared_counter.load(), 10);
	EXPECT_EQ(atomic_linkage_test::shared_raw, 10);

	int* __old = atomic_linkage_test::tu2_advance_shared_pointer(2);
	EXPECT_EQ(__old, &atomic_linkage_test::shared_target[0]);
	EXPECT_EQ(atomic_linkage_test::shared_pointer.load(), &atomic_linkage_test::shared_target[2]);

	EXPECT_EQ(cxx14::atomic_fetch_sub(&atomic_linkage_test::shared_pointer, 1),
	          &atomic_linkage_test::shared_target[2]);
	EXPECT_EQ(atomic_linkage_test::shared_pointer.load(), &atomic_linkage_test::shared_target[1]);
}

TEST(AtomicLinkageCxx14Test, FutexOperationsAcrossTranslationUnits)
{
	atomic_linkage_test::futex_default_type __f(3);
	EXPECT_EQ(__f._M_load(), 3u);
	EXPECT_EQ(atomic_linkage_test::tu2_futex_load(__f), 3u);

	__f._M_store_notify_all(7);
	EXPECT_EQ(atomic_linkage_test::tu2_futex_load(__f), 7u);

	atomic_linkage_test::tu2_futex_store(__f, 9);
	EXPECT_EQ(__f._M_load(), 9u);

	__f._M_store_notify_all(9u | 0x80000000u);
	EXPECT_EQ(atomic_linkage_test::tu2_futex_load(__f), 9u);
	EXPECT_EQ(__f._M_load(), 9u);

	__f._M_load_when_equal(9u);
	EXPECT_EQ(__f._M_load_when_not_equal(8u), 9u);
}
