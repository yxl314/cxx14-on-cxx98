// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.9 atomic 声明与链接审查：主 TU（2-TU 符号唯一/地址一致 + 声明与线程契约）。
// 与 atomic_cxx14_linkage_test_tu2.cpp 一起链接（CMake 的 <stem>_*.cpp 规则自动配对）。
#include "atomic_cxx14_linkage_shared.hpp"

#include <cstddef>

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

namespace atomic_linkage_test
{

/* 两 TU 共享对象：主 TU 定义，第二 TU 经 extern 访问。 */
int shared_raw = 0;
const int shared_const = 0x5A5A;
int shared_target[4] = {10, 20, 30, 40};
cxx14::atomic<int> shared_counter(0);
cxx14::atomic<int*> shared_pointer(&shared_target[0]);

/* 成员/自由函数的返回类型是公开头声明的一部分：用未求值调用锁定重载解析结果
 * （最低层整型成员经 CXX14_ATOMIC_BASE<int> 继承，返回类型与形参语义同标准）。 */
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
	    /* 整型原子自由函数模板实例（非 volatile）。 */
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
	    /* 整型原子自由函数模板实例（volatile，C++14 专属）。 */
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
	    /* 指针/bool 原子自由函数模板实例。 */
	    &cxx14::atomic_load<int*>,
	    &cxx14::atomic_store<int*>,
	    &cxx14::atomic_load<bool>,
	    &cxx14::atomic_store<bool>,
	    /* 成员函数指针。 */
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
	    /* atomic_contract 内部契约。 */
	    &cxx14::atomic_contract::atomic_ref_add,
	    &cxx14::atomic_contract::atomic_ref_exchange_add,
	    &cxx14::atomic_contract::atomic_ref_fence_acq_rel,
	    &cxx14::atomic_contract::atomic_ref_load_relaxed,
	    &cxx14::atomic_contract::atomic_ref_compare_exchange,
	    /* futex 内部契约成员。 */
	    &futex_default_type::_M_load,
	    &futex_default_type::_M_load_when_not_equal,
	    &futex_default_type::_M_load_when_equal,
	    &futex_default_type::_M_store_notify_all,
	    &futex_default_type::_M_notify_one,
	    &futex_default_type::_M_notify_all,
	    &futex_default_type::_M_wait,
	    &futex_base_type::_M_futex_notify_all,
	    &futex_base_type::_M_futex_notify_one,
	    /* 共享命名空间对象/常量地址。 */
	    &shared_const,
	    &shared_target[0],
	    &shared_counter,
	    &shared_raw,
	};
	return __table;
}

} // namespace atomic_linkage_test

// CONTRACT: atomic:A3, atomic:A4, atomic:A5, atomic:A6, atomic:A7, atomic:A8, atomic:A11,
// CONTRACT: atomic:A13, atomic:A14, atomic:A18, atomic:A19, atomic:A20, atomic:A21, atomic:A22,
// CONTRACT: atomic:A32, atomic:A27, atomic:A28, atomic:A29, atomic:A31
// CONTRACT: atomic:A33
TEST(AtomicLinkageCxx14Test, AddressTableMatchesAcrossTranslationUnits)
{
	const atomic_linkage_test::AddressTable& __m = atomic_linkage_test::main_addresses();
	const atomic_linkage_test::AddressTable& __s = atomic_linkage_test::tu2_addresses();

	/* 自由函数模板实例：整型（非 volatile）。 */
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
	/* 自由函数模板实例：整型（volatile 重载，与上表地址不同是正常重载区分）。 */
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
	/* 自由函数模板实例：指针/bool。 */
	EXPECT_TRUE(__m.load_ptr_int == __s.load_ptr_int);
	EXPECT_TRUE(__m.store_ptr_int == __s.store_ptr_int);
	EXPECT_TRUE(__m.load_bool == __s.load_bool);
	EXPECT_TRUE(__m.store_bool == __s.store_bool);
	/* 成员函数指针。 */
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
	/* atomic_contract 内部契约。 */
	EXPECT_TRUE(__m.contract_ref_add == __s.contract_ref_add);
	EXPECT_TRUE(__m.contract_ref_exchange_add == __s.contract_ref_exchange_add);
	EXPECT_TRUE(__m.contract_ref_fence_acq_rel == __s.contract_ref_fence_acq_rel);
	EXPECT_TRUE(__m.contract_ref_load_relaxed == __s.contract_ref_load_relaxed);
	EXPECT_TRUE(__m.contract_ref_compare_exchange == __s.contract_ref_compare_exchange);
	/* futex 内部契约成员。 */
	EXPECT_TRUE(__m.futex_load == __s.futex_load);
	EXPECT_TRUE(__m.futex_load_when_not_equal == __s.futex_load_when_not_equal);
	EXPECT_TRUE(__m.futex_load_when_equal == __s.futex_load_when_equal);
	EXPECT_TRUE(__m.futex_store_notify_all == __s.futex_store_notify_all);
	EXPECT_TRUE(__m.futex_notify_one == __s.futex_notify_one);
	EXPECT_TRUE(__m.futex_notify_all == __s.futex_notify_all);
	EXPECT_TRUE(__m.futex_wait == __s.futex_wait);
	EXPECT_TRUE(__m.futex_base_notify_all == __s.futex_base_notify_all);
	EXPECT_TRUE(__m.futex_base_notify_one == __s.futex_base_notify_one);
	/* 共享命名空间对象/常量地址。 */
	EXPECT_TRUE(__m.shared_const == __s.shared_const);
	EXPECT_TRUE(__m.shared_target == __s.shared_target);
	EXPECT_TRUE(__m.shared_counter == __s.shared_counter);
	EXPECT_TRUE(__m.shared_raw == __s.shared_raw);

	/* 每个函数地址必须非空（防两 TU 同为空指针的假通过）。 */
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

// CONTRACT: atomic:A3, atomic:A4, atomic:A5, atomic:A6, atomic:A7, atomic:A8, atomic:A11,
// CONTRACT: atomic:A13, atomic:A14, atomic:A16, atomic:A17, atomic:A18, atomic:A19, atomic:A20,
// CONTRACT: atomic:A21, atomic:A22, atomic:A27, atomic:A28, atomic:A29, atomic:A31, atomic:A32
// CONTRACT: atomic:A33
TEST(AtomicLinkageCxx14Test, PipelineMatchesAcrossTranslationUnits)
{
	/* 同一 inline 流水线由两 TU 各自实例化：结果必须一致且等于手算期望值。
	 * 流水线不含后端相关量（is_lock_free 返回值随内建/sync/lock 变化）。 */
	EXPECT_EQ(atomic_linkage_test::run_pipeline(), 15617601);
	EXPECT_EQ(atomic_linkage_test::tu2_pipeline(), 15617601);
	EXPECT_EQ(atomic_linkage_test::run_pipeline(), atomic_linkage_test::tu2_pipeline());
}

// CONTRACT: atomic:A3, atomic:A19, atomic:A29
// CONTRACT: atomic:A33
TEST(AtomicLinkageCxx14Test, SharedObjectAddressesAreIdenticalAcrossTranslationUnits)
{
	const atomic_linkage_test::AddressTable& __s = atomic_linkage_test::tu2_addresses();
	EXPECT_EQ(__s.shared_const, &atomic_linkage_test::shared_const);
	EXPECT_EQ(__s.shared_target, &atomic_linkage_test::shared_target[0]);
	EXPECT_EQ(__s.shared_counter, &atomic_linkage_test::shared_counter);
	EXPECT_EQ(__s.shared_raw, &atomic_linkage_test::shared_raw);
	EXPECT_EQ(atomic_linkage_test::shared_const, 0x5A5A);
}

// CONTRACT: atomic:A3, atomic:A4, atomic:A14, atomic:A29
// CONTRACT: atomic:A33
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

// CONTRACT: atomic:A31
// CONTRACT: atomic:A33
TEST(AtomicLinkageCxx14Test, FutexOperationsAcrossTranslationUnits)
{
	atomic_linkage_test::futex_default_type __f(3);
	EXPECT_EQ(__f._M_load(), 3u);
	EXPECT_EQ(atomic_linkage_test::tu2_futex_load(__f), 3u);

	__f._M_store_notify_all(7);
	EXPECT_EQ(atomic_linkage_test::tu2_futex_load(__f), 7u);

	atomic_linkage_test::tu2_futex_store(__f, 9);
	EXPECT_EQ(__f._M_load(), 9u);

	/* 等待位（默认 0x80000000）由 _M_load 掩掉；notify 路径保持同一实体。 */
	__f._M_store_notify_all(9u | 0x80000000u);
	EXPECT_EQ(atomic_linkage_test::tu2_futex_load(__f), 9u);
	EXPECT_EQ(__f._M_load(), 9u);

	/* 已满足/不等的等待谓词立即返回，不进入阻塞等待。 */
	__f._M_load_when_equal(9u);
	EXPECT_EQ(__f._M_load_when_not_equal(8u), 9u);
}
