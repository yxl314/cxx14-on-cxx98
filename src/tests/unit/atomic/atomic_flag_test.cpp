// ===========================================================================
// atomic_flag_test.cpp —— atomic_flag 契约（[atomics.flag]）
//
// test_and_set / clear 的返回值与状态迁移；默认构造即 clear（本库文档化差异，
// ATOMIC_FLAG_INIT 属 D 类不提供）；自由函数 atomic_flag_test_and_set /
// atomic_flag_clear；同一 flag 的多次 test_and_set 幂等；不同 flag 独立。
// 黑盒：只 include <cxx14/atomic/atomic.hpp>。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>

TEST(AtomicFlag, TestAndSetStateMachine)
{
	cxx14::atomic_flag f; /* 本库默认 clear（文档化差异 B 类） */
	EXPECT_FALSE(f.test_and_set()); /* 第一次：旧值 clear，返回 false */
	EXPECT_TRUE(f.test_and_set());  /* 之后：已 set，返回 true */

	f.clear();
	EXPECT_FALSE(f.test_and_set()); /* clear 后恢复可再次抢占 */
	EXPECT_TRUE(f.test_and_set());
	f.clear();
}

TEST(AtomicFlag, FreeFunctions)
{
	cxx14::atomic_flag f;
	f.clear();
	EXPECT_FALSE(cxx14::atomic_flag_test_and_set(&f));
	EXPECT_TRUE(cxx14::atomic_flag_test_and_set(&f));
	cxx14::atomic_flag_clear(&f);
	EXPECT_FALSE(cxx14::atomic_flag_test_and_set(&f));
	cxx14::atomic_flag_clear(&f);
}

TEST(AtomicFlag, IndependentInstances)
{
	cxx14::atomic_flag f1;
	cxx14::atomic_flag f2;
	f1.clear();
	f2.clear();
	EXPECT_FALSE(f1.test_and_set());
	EXPECT_FALSE(f2.test_and_set());
	EXPECT_TRUE(f1.test_and_set());
	EXPECT_TRUE(f2.test_and_set());
}

TEST(AtomicFlag, MutexProtocolSingleThread)
{
	/* 以 test_and_set/clear 实现最小互斥协议：未持有时可获取、持有中不可获取。 */
	cxx14::atomic_flag lock;
	lock.clear();
	int counter = 0;

	EXPECT_FALSE(lock.test_and_set());
	++counter; /* 临界区（单线程） */
	lock.clear();

	EXPECT_FALSE(lock.test_and_set());
	++counter;
	lock.clear();

	EXPECT_EQ(2, counter);
}
