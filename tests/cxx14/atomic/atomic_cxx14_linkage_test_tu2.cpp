// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.9 atomic 声明与链接审查：第二个翻译单元（2-TU）。
// 仅定义链接实体与取址表；不注册 TEST。与主 TU 由 CMake 自动配对链接
// （`atomic_cxx14_linkage_test_tu2.cpp` 匹配主 TU 的 `<stem>_*.cpp` 规则）。
#include "atomic_cxx14_linkage_shared.hpp"

#include <cstddef>

namespace atomic_linkage_test
{

const AddressTable&
tu2_addresses()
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

int
tu2_pipeline()
{
	return run_pipeline();
}

void
tu2_bump_shared(int __n)
{
	shared_counter.fetch_add(__n);
	cxx14::atomic_contract::atomic_ref_add(&shared_raw, __n);
}

int*
tu2_advance_shared_pointer(std::ptrdiff_t __d)
{
	return shared_pointer.fetch_add(__d);
}

void
tu2_futex_store(futex_default_type& __f, unsigned __v)
{
	__f._M_store_notify_all(__v);
}

unsigned
tu2_futex_load(futex_default_type& __f)
{
	return __f._M_load();
}

} // namespace atomic_linkage_test
