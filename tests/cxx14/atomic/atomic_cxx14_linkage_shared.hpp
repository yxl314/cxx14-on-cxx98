// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_ATOMIC_CXX14_LINKAGE_SHARED_HPP
#define CXX14_TESTS_ATOMIC_CXX14_LINKAGE_SHARED_HPP

#include <cstddef>

#include <cxx14/atomic/atomic.hpp>

namespace atomic_linkage_test
{

typedef cxx14::atomic_contract::CXX14_ATOMIC_FUTEX_UNSIGNED<> futex_default_type;
typedef cxx14::atomic_contract::CXX14_ATOMIC_FUTEX_UNSIGNED_BASE futex_base_type;

struct AddressTable
{
	bool (*is_lock_free_int)(const cxx14::atomic<int>*);
	void (*store_int)(cxx14::atomic<int>*, int);
	int (*load_int)(const cxx14::atomic<int>*);
	int (*exchange_int)(cxx14::atomic<int>*, int);
	bool (*cas_weak_int)(cxx14::atomic<int>*, int*, int);
	bool (*cas_strong_int)(cxx14::atomic<int>*, int*, int);
	int (*fetch_add_int)(cxx14::CXX14_ATOMIC_BASE<int>*, int);
	int (*fetch_sub_int)(cxx14::CXX14_ATOMIC_BASE<int>*, int);
	int (*fetch_and_int)(cxx14::CXX14_ATOMIC_BASE<int>*, int);
	int (*fetch_or_int)(cxx14::CXX14_ATOMIC_BASE<int>*, int);
	int (*fetch_xor_int)(cxx14::CXX14_ATOMIC_BASE<int>*, int);

	void (*store_int_volatile)(volatile cxx14::atomic<int>*, int);
	int (*load_int_volatile)(const volatile cxx14::atomic<int>*);
	int (*exchange_int_volatile)(volatile cxx14::atomic<int>*, int);
	bool (*cas_weak_int_volatile)(volatile cxx14::atomic<int>*, int*, int);
	bool (*cas_strong_int_volatile)(volatile cxx14::atomic<int>*, int*, int);
	int (*fetch_add_int_volatile)(volatile cxx14::CXX14_ATOMIC_BASE<int>*, int);
	int (*fetch_sub_int_volatile)(volatile cxx14::CXX14_ATOMIC_BASE<int>*, int);
	int (*fetch_and_int_volatile)(volatile cxx14::CXX14_ATOMIC_BASE<int>*, int);
	int (*fetch_or_int_volatile)(volatile cxx14::CXX14_ATOMIC_BASE<int>*, int);
	int (*fetch_xor_int_volatile)(volatile cxx14::CXX14_ATOMIC_BASE<int>*, int);

	int* (*load_ptr_int)(const cxx14::atomic<int*>*);
	void (*store_ptr_int)(cxx14::atomic<int*>*, int*);
	bool (*load_bool)(const cxx14::atomic<bool>*);
	void (*store_bool)(cxx14::atomic<bool>*, bool);

	int (cxx14::CXX14_ATOMIC_BASE<int>::*int_load)() const;
	void (cxx14::CXX14_ATOMIC_BASE<int>::*int_store)(int);
	int (cxx14::CXX14_ATOMIC_BASE<int>::*int_fetch_add)(int);
	bool (cxx14::atomic<bool>::*bool_load)() const;
	bool (cxx14::atomic<bool>::*bool_cas_strong)(bool&, bool);
	int* (cxx14::atomic<int*>::*ptr_fetch_add)(std::ptrdiff_t);
	bool (cxx14::atomic_flag::*flag_test_and_set)();
	void (cxx14::atomic_flag::*flag_clear)();
	bool (cxx14::spinlock::*spinlock_try_lock)();
	void (cxx14::spinlock::*spinlock_unlock)();

	void (*contract_ref_add)(int*, int);
	int (*contract_ref_exchange_add)(int*, int);
	void (*contract_ref_fence_acq_rel)();
	int (*contract_ref_load_relaxed)(const int*);
	bool (*contract_ref_compare_exchange)(int*, int&, int);

	unsigned (futex_default_type::*futex_load)();
	unsigned (futex_default_type::*futex_load_when_not_equal)(unsigned);
	void (futex_default_type::*futex_load_when_equal)(unsigned);
	void (futex_default_type::*futex_store_notify_all)(unsigned);
	void (futex_default_type::*futex_notify_one)();
	void (futex_default_type::*futex_notify_all)();
	void (futex_default_type::*futex_wait)(unsigned);
	void (*futex_base_notify_all)(unsigned*);
	void (*futex_base_notify_one)(unsigned*);

	const int* shared_const;
	const int* shared_target;
	const cxx14::atomic<int>* shared_counter;
	int* shared_raw;
};

const AddressTable& tu2_addresses();

int tu2_pipeline();

void tu2_bump_shared(int __n);
int* tu2_advance_shared_pointer(std::ptrdiff_t __d);
void tu2_futex_store(futex_default_type& __f, unsigned __v);
unsigned tu2_futex_load(futex_default_type& __f);

extern cxx14::atomic<int> shared_counter;
extern int shared_target[4];
extern cxx14::atomic<int*> shared_pointer;
extern int shared_raw;
extern const int shared_const;

inline int
run_pipeline()
{
	int __sum = 0;

	cxx14::atomic<int> __ai(10);
	__sum += __ai.fetch_add(5);
	__sum += __ai.fetch_sub(3);
	__sum += __ai.fetch_or(0x0F);
	__sum += __ai.fetch_and(0x0C);
	__sum += __ai.fetch_xor(0x05);
	__sum += __ai.exchange(7);
	int __expected = 7;
	__sum += __ai.compare_exchange_weak(__expected, 20) ? 100 : 0;
	__expected = 20;
	__sum += __ai.compare_exchange_strong(__expected, 30) ? 200 : 0;
	__sum += __ai.compare_exchange_strong(__expected, 40) ? 0 : 400;
	__sum += __ai.load();
	__sum += __ai++;
	__sum += ++__ai;
	__sum += __ai--;
	__sum += --__ai;
	__sum += (__ai += 2);
	__sum += (__ai -= 1);
	__sum += (__ai &= 0x1F);
	__sum += (__ai |= 0x40);
	__sum += (__ai ^= 0x0F);
	__sum += (__ai = 6);
	__ai.store(5);
	__sum += __ai.load();

	__sum += cxx14::atomic_fetch_add(&__ai, 4);
	__sum += cxx14::atomic_fetch_sub(&__ai, 2);
	__sum += cxx14::atomic_exchange(&__ai, 11);
	int __exp2 = 11;
	__sum += cxx14::atomic_compare_exchange_strong(&__ai, &__exp2, 13) ? 500 : 0;
	int __exp3 = 99;
	__sum += cxx14::atomic_compare_exchange_weak(&__ai, &__exp3, 14) ? 0 : 600;
	__sum += __exp3;
	__sum += cxx14::atomic_load(&__ai);
	cxx14::atomic_store(&__ai, 14);
	__sum += __ai.load();

	cxx14::atomic<bool> __ab(false);
	__sum += __ab.load() ? 0 : 1;
	__sum += __ab.exchange(true) ? 0 : 2;
	bool __be = true;
	__sum += __ab.compare_exchange_weak(__be, false) ? 4 : 0;
	__be = false;
	__sum += __ab.compare_exchange_strong(__be, true) ? 8 : 0;
	__sum += cxx14::atomic_load(&__ab) ? 32 : 0;

	int __arr[4] = {10, 20, 30, 40};
	cxx14::atomic<int*> __ap(&__arr[0]);
	int* __old = __ap.fetch_add(2);
	__sum += (__old == &__arr[0]) ? 1000 : 0;
	__sum += (*__ap.load() == 30) ? 2000 : 0;
	__sum += (__ap.exchange(&__arr[0]) == &__arr[2]) ? 4000 : 0;
	int* __pexp = &__arr[1];
	__sum += __ap.compare_exchange_strong(__pexp, &__arr[2]) ? 0 : 8000;
	__sum += (__pexp == &__arr[0]) ? 16000 : 0;
	__sum += __ap.compare_exchange_weak(__pexp, &__arr[2]) ? 32000 : 0;
	__sum += (*__ap++ == 30) ? 64000 : 0;
	__sum += (*__ap == 40) ? 128000 : 0;
	__sum += (*__ap-- == 40) ? 0 : 256000;
	__ap -= 1;
	__sum += (*__ap == 20) ? 512000 : 0;
	__ap += 2;
	__sum += (*__ap == 40) ? 1024000 : 0;
	__sum += (cxx14::atomic_fetch_add(&__ap, 1) == &__arr[3]) ? 2048000 : 0;
	__sum += (cxx14::atomic_fetch_sub(&__ap, 2) == &__arr[4]) ? 4096000 : 0;

	cxx14::atomic_flag __af;
	__sum += __af.test_and_set() ? 0 : 512000;
	__sum += __af.test_and_set() ? 1024000 : 0;
	__af.clear();
	__sum += cxx14::atomic_flag_test_and_set(&__af) ? 0 : 2048000;
	cxx14::atomic_flag_clear(&__af);
	__sum += __af.test_and_set() ? 0 : 4096000;

	cxx14::spinlock __sl;
	__sl.lock();
	__sum += __sl.try_lock() ? 0 : 10;
	__sl.unlock();
	{
		cxx14::CXX14_ATOMIC_LOCK_GUARD<cxx14::spinlock> __guard(__sl);
		__sum += __sl.try_lock() ? 0 : 20;
	}
	__sum += __sl.try_lock() ? 40 : 0;
	__sl.unlock();

	int __raw = 5;
	cxx14::atomic_contract::atomic_ref_add(&__raw, 3);
	__sum += cxx14::atomic_contract::atomic_ref_load_relaxed(&__raw);
	__sum += cxx14::atomic_contract::atomic_ref_exchange_add(&__raw, 4);
	int __raw_exp = 12;
	__sum += cxx14::atomic_contract::atomic_ref_compare_exchange(&__raw, __raw_exp, 20)
	             ? 80
	             : 0;
	cxx14::atomic_contract::atomic_ref_fence_acq_rel();
	__sum += cxx14::atomic_contract::atomic_ref_load_relaxed(&__raw);

	return __sum;
}

}

#endif
