/* ===========================================================================
 * 单头自足契约（cxx14 伞头模块 task-63）—— atomic
 *
 * 黑盒：本 TU **只** include 模块聚合头 <cxx14/atomic/atomic.hpp>（不含伞头、
 * 不含其它模块头），证明 README「17 个模块聚合头每个单头自足、任意顺序」契约。
 * 重复 include 同一头验证 include guard；-std=c++98 编译。
 * =========================================================================== */

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/atomic/atomic.hpp>  /* 重复包含：include guard 必须安全 */

#include <gtest/gtest.h>

#include <cstddef>

TEST(UmbrellaSelfSuffAtomic, StandaloneHeaderUsable)
{
	cxx14::atomic<int> a(1);
	a.fetch_add(2);
	EXPECT_EQ(3, a.load());
	int expected = 3;
	EXPECT_TRUE(a.compare_exchange_strong(expected, 4));
	EXPECT_EQ(4, a.load());
	cxx14::atomic<bool> f(false);
	f.store(true);
	EXPECT_TRUE(f.load());
}

TEST(UmbrellaSelfSuffAtomic, AtomicFlagUsable)
{
	/* ATOMIC_FLAG_INIT 按 D 类删除；默认构造给出确定状态（atomic 模块契约） */
	cxx14::atomic_flag flag;
	EXPECT_FALSE(flag.test_and_set());
	EXPECT_TRUE(flag.test_and_set());
	flag.clear();
	EXPECT_FALSE(flag.test_and_set());
}

/* 反向证据：单头 TU 只依赖该模块公开面；未 include 伞头也能完整使用本模块。 */
