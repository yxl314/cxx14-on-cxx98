// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include "atomic_cxx14_linkage_shared.hpp"

#include <cstddef>

namespace atomic_linkage_test
{

const AddressTable&
tu2_addresses()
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

}
