// ===========================================================================
// atomic_compat_facilities_test.cpp —— 公开头内的「非标准内部/兼容设施」行为
//
// 这些设施在 <atomic> 公开头内、且被本库其它模块（smart_ptr 控制块）与
// MSVC 冒烟测试依赖，属"旧公开面/兼容设施"（头注释明确为非 C++14 标准面）：
//   * cxx14::spinlock（lock/try_lock/unlock）与 CXX14_ATOMIC_LOCK_GUARD；
//   * cxx14::atomic_contract::{atomic_ref_add, atomic_ref_exchange_add,
//     atomic_ref_fence_acq_rel, atomic_ref_load_relaxed,
//     atomic_ref_compare_exchange}（smart_ptr 引用计数原语）。
// 只验证行为与并发安全原语语义，不涉及 detail include。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>

TEST(AtomicCompat, SpinlockLockTryLockUnlock)
{
	cxx14::spinlock s;
	EXPECT_TRUE(s.try_lock()); /* 首次获取成功 */
	s.unlock();
	s.lock();
	s.unlock();
	EXPECT_TRUE(s.try_lock());
	s.unlock();
}

TEST(AtomicCompat, LockGuardLocksAndUnlocks)
{
	cxx14::spinlock s;
	{
		cxx14::CXX14_ATOMIC_LOCK_GUARD<cxx14::spinlock> guard(s);
		EXPECT_FALSE(s.try_lock()); /* 已持有时 try_lock 必须失败（互斥语义） */
	}
	EXPECT_TRUE(s.try_lock()); /* guard 析构后已释放 */
	s.unlock();
}

TEST(AtomicCompat, SpinlockMutualExclusionProtocol)
{
	/* 单线程演示 spinlock 保护的临界区协议（并发证据见 TSan 构建报告）。 */
	cxx14::spinlock s;
	int counter = 0;
	for (int i = 0; i < 3; ++i)
	{
		s.lock();
		++counter;
		s.unlock();
	}
	EXPECT_EQ(3, counter);
}

TEST(AtomicCompat, AtomicRefAddAndLoadRelaxed)
{
	int count = 1;
	cxx14::atomic_contract::atomic_ref_add(&count, 1);
	EXPECT_EQ(2, count);
	EXPECT_EQ(2, cxx14::atomic_contract::atomic_ref_load_relaxed(&count));
	EXPECT_EQ(2, cxx14::atomic_contract::atomic_ref_exchange_add(&count, 3));
	EXPECT_EQ(5, count);
}

TEST(AtomicCompat, AtomicRefFenceAndCompareExchange)
{
	int count = 0;
	cxx14::atomic_contract::atomic_ref_fence_acq_rel();
	int expected = 0;
	EXPECT_TRUE(cxx14::atomic_contract::atomic_ref_compare_exchange(&count, expected, 7));
	EXPECT_EQ(0, expected);
	EXPECT_EQ(7, cxx14::atomic_contract::atomic_ref_load_relaxed(&count));

	expected = 0;
	EXPECT_FALSE(cxx14::atomic_contract::atomic_ref_compare_exchange(&count, expected, 9));
	EXPECT_EQ(7, expected);
	EXPECT_EQ(7, cxx14::atomic_contract::atomic_ref_load_relaxed(&count));
}
