// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.9 atomic 声明与链接审查：2-TU 地址表共享头（仅由 atomic_cxx14_linkage_test* 包含）。
// 目的：把模板实例化/自由函数/成员函数/futex 内部契约的 ODR 结果在第二个 TU 中各取一次地址，
// 主 TU 逐字段比较，验证「2 TU 链接后符号唯一、声明与链接属性一致」。
#ifndef CXX14_TESTS_ATOMIC_CXX14_LINKAGE_SHARED_HPP
#define CXX14_TESTS_ATOMIC_CXX14_LINKAGE_SHARED_HPP

#include <cstddef>

#include <cxx14/atomic/atomic.hpp>

namespace atomic_linkage_test
{

typedef cxx14::atomic_contract::CXX14_ATOMIC_FUTEX_UNSIGNED<> futex_default_type;
typedef cxx14::atomic_contract::CXX14_ATOMIC_FUTEX_UNSIGNED_BASE futex_base_type;

/* 每个字段是一类可观察的链接实体：自由函数模板实例、成员函数指针、futex 成员指针、
 * 内部契约函数指针、共享数据对象地址。第二个 TU 返回同一张表的独立取值。 */
struct AddressTable
{
	/* 整型原子自由函数模板实例（非 volatile 重载）。 */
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

	/* 整型原子自由函数模板实例（volatile 重载，C++14 专属）。 */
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

	/* 指针原子与 bool 原子自由函数模板实例。 */
	int* (*load_ptr_int)(const cxx14::atomic<int*>*);
	void (*store_ptr_int)(cxx14::atomic<int*>*, int*);
	bool (*load_bool)(const cxx14::atomic<bool>*);
	void (*store_bool)(cxx14::atomic<bool>*, bool);

	/* 成员函数指针：整型/指针/bool 原子与 atomic_flag、spinlock。 */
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

	/* atomic_contract 内部契约（inline 非模板自由函数，2 TU 各取地址）。 */
	void (*contract_ref_add)(int*, int);
	int (*contract_ref_exchange_add)(int*, int);
	void (*contract_ref_fence_acq_rel)();
	int (*contract_ref_load_relaxed)(const int*);
	bool (*contract_ref_compare_exchange)(int*, int&, int);

	/* futex 内部契约成员：非静态成员函数指针 + 基类静态函数指针。 */
	unsigned (futex_default_type::*futex_load)();
	unsigned (futex_default_type::*futex_load_when_not_equal)(unsigned);
	void (futex_default_type::*futex_load_when_equal)(unsigned);
	void (futex_default_type::*futex_store_notify_all)(unsigned);
	void (futex_default_type::*futex_notify_one)();
	void (futex_default_type::*futex_notify_all)();
	void (futex_default_type::*futex_wait)(unsigned);
	void (*futex_base_notify_all)(unsigned*);
	void (*futex_base_notify_one)(unsigned*);

	/* 两 TU 共享的命名空间对象/常量地址。 */
	const int* shared_const;
	const int* shared_target;
	const cxx14::atomic<int>* shared_counter;
	int* shared_raw;
};

/* 由 atomic_cxx14_linkage_test_tu2.cpp 定义；不注册 TEST，只提供第二 TU 的取址结果。 */
const AddressTable& tu2_addresses();

/* 第二个 TU 中实例化/调用的确定性流水线（默认实参、成员/自由函数、锁与 futex 路径）。 */
int tu2_pipeline();

/* 两 TU 共享对象上的跨 TU 写/读原语。 */
void tu2_bump_shared(int __n);
int* tu2_advance_shared_pointer(std::ptrdiff_t __d);
void tu2_futex_store(futex_default_type& __f, unsigned __v);
unsigned tu2_futex_load(futex_default_type& __f);

extern cxx14::atomic<int> shared_counter;
extern int shared_target[4];
extern cxx14::atomic<int*> shared_pointer;
extern int shared_raw;
extern const int shared_const;

/* 确定性流水线：两 TU 各自编译同一份 inline 代码后执行，结果必须一致且等于主 TU 期望值。 */
inline int
run_pipeline()
{
	int __sum = 0;

	/* 整型原子：成员与自由函数的全部 RMW/CAS 路径。 */
	cxx14::atomic<int> __ai(10);
	__sum += __ai.fetch_add(5);        /* 10, ai=15 */
	__sum += __ai.fetch_sub(3);        /* 15, ai=12 */
	__sum += __ai.fetch_or(0x0F);      /* 12, ai=15 */
	__sum += __ai.fetch_and(0x0C);     /* 15, ai=12 */
	__sum += __ai.fetch_xor(0x05);     /* 12, ai=9 */
	__sum += __ai.exchange(7);         /* 9, ai=7 */
	int __expected = 7;
	__sum += __ai.compare_exchange_weak(__expected, 20) ? 100 : 0;   /* ai=20 */
	__expected = 20;
	__sum += __ai.compare_exchange_strong(__expected, 30) ? 200 : 0; /* ai=30 */
	__sum += __ai.compare_exchange_strong(__expected, 40) ? 0 : 400; /* 失败: expected->30 */
	__sum += __ai.load();              /* 30 */
	__sum += __ai++;                   /* 30, ai=31 */
	__sum += ++__ai;                   /* 32, ai=32 */
	__sum += __ai--;                   /* 32, ai=31 */
	__sum += --__ai;                   /* 30, ai=30 */
	__sum += (__ai += 2);              /* 32, ai=32 */
	__sum += (__ai -= 1);              /* 31, ai=31 */
	__sum += (__ai &= 0x1F);           /* 31, ai=31 */
	__sum += (__ai |= 0x40);           /* 95, ai=95 */
	__sum += (__ai ^= 0x0F);           /* 80, ai=80 */
	__sum += (__ai = 6);               /* 6, ai=6 */
	__ai.store(5);
	__sum += __ai.load();              /* 5 */

	/* 自由函数（含 expected 指针语义：失败时写回实际值）。 */
	__sum += cxx14::atomic_fetch_add(&__ai, 4);  /* 5, ai=9 */
	__sum += cxx14::atomic_fetch_sub(&__ai, 2);  /* 9, ai=7 */
	__sum += cxx14::atomic_exchange(&__ai, 11);  /* 7, ai=11 */
	int __exp2 = 11;
	__sum += cxx14::atomic_compare_exchange_strong(&__ai, &__exp2, 13) ? 500 : 0;
	int __exp3 = 99;
	__sum += cxx14::atomic_compare_exchange_weak(&__ai, &__exp3, 14) ? 0 : 600;
	__sum += __exp3;                              /* 失败后写回 13 */
	__sum += cxx14::atomic_load(&__ai);           /* 13 */
	cxx14::atomic_store(&__ai, 14);
	/* is_lock_free 的返回值随后端（内建/sync/lock）不同，不进校验和；其地址、
	 * 两 TU 一致性与返回语义由 AddressTable 与独立断言覆盖。 */
	__sum += __ai.load();                         /* 14 */

	/* bool 原子。 */
	cxx14::atomic<bool> __ab(false);
	__sum += __ab.load() ? 0 : 1;
	__sum += __ab.exchange(true) ? 0 : 2;
	bool __be = true;
	__sum += __ab.compare_exchange_weak(__be, false) ? 4 : 0;
	__be = false;
	__sum += __ab.compare_exchange_strong(__be, true) ? 8 : 0;
	__sum += cxx14::atomic_load(&__ab) ? 32 : 0;

	/* 指针原子：成员算术 + 自由函数 + compare_exchange。 */
	int __arr[4] = {10, 20, 30, 40};
	cxx14::atomic<int*> __ap(&__arr[0]);
	int* __old = __ap.fetch_add(2);               /* 旧 &arr[0], ap=&arr[2] */
	__sum += (__old == &__arr[0]) ? 1000 : 0;
	__sum += (*__ap.load() == 30) ? 2000 : 0;
	__sum += (__ap.exchange(&__arr[0]) == &__arr[2]) ? 4000 : 0;
	int* __pexp = &__arr[1];
	__sum += __ap.compare_exchange_strong(__pexp, &__arr[2]) ? 0 : 8000; /* 失败: pexp->&arr[0] */
	__sum += (__pexp == &__arr[0]) ? 16000 : 0;
	__sum += __ap.compare_exchange_weak(__pexp, &__arr[2]) ? 32000 : 0;
	__sum += (*__ap++ == 30) ? 64000 : 0;         /* 旧 &arr[2], ap=&arr[3] */
	__sum += (*__ap == 40) ? 128000 : 0;
	__sum += (*__ap-- == 40) ? 0 : 256000;        /* 旧 &arr[3], ap=&arr[2] */
	__ap -= 1;                                    /* ap=&arr[1] */
	__sum += (*__ap == 20) ? 512000 : 0;
	__ap += 2;                                    /* ap=&arr[3] */
	__sum += (*__ap == 40) ? 1024000 : 0;
	__sum += (cxx14::atomic_fetch_add(&__ap, 1) == &__arr[3]) ? 2048000 : 0;
	__sum += (cxx14::atomic_fetch_sub(&__ap, 2) == &__arr[4]) ? 4096000 : 0;

	/* atomic_flag 默认清零（本库 D 类有意差异），test_and_set/clear 走成员与自由函数。 */
	cxx14::atomic_flag __af;
	__sum += __af.test_and_set() ? 0 : 512000;
	__sum += __af.test_and_set() ? 1024000 : 0;
	__af.clear();
	__sum += cxx14::atomic_flag_test_and_set(&__af) ? 0 : 2048000;
	cxx14::atomic_flag_clear(&__af);
	__sum += __af.test_and_set() ? 0 : 4096000;

	/* spinlock + 锁守卫。 */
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

	/* atomic_contract 内部契约（owner 原语，smart_ptr/future 消费点）。 */
	int __raw = 5;
	cxx14::atomic_contract::atomic_ref_add(&__raw, 3);          /* 8 */
	__sum += cxx14::atomic_contract::atomic_ref_load_relaxed(&__raw); /* 8 */
	__sum += cxx14::atomic_contract::atomic_ref_exchange_add(&__raw, 4); /* 旧 8, raw=12 */
	int __raw_exp = 12;
	__sum += cxx14::atomic_contract::atomic_ref_compare_exchange(&__raw, __raw_exp, 20)
	             ? 80
	             : 0;                                           /* raw=20 */
	cxx14::atomic_contract::atomic_ref_fence_acq_rel();
	__sum += cxx14::atomic_contract::atomic_ref_load_relaxed(&__raw); /* 20 */

	return __sum;
}

} // namespace atomic_linkage_test

#endif // CXX14_TESTS_ATOMIC_CXX14_LINKAGE_SHARED_HPP
