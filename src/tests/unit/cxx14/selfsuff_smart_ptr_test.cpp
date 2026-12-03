/* ===========================================================================
 * 单头自足契约（cxx14 伞头模块 task-63）—— smart_ptr
 *
 * 黑盒：本 TU **只** include 模块聚合头 <cxx14/smart_ptr/smart_ptr.hpp>（不含伞头、
 * 不含其它模块头），证明 README「17 个模块聚合头每个单头自足、任意顺序」契约。
 * 重复 include 同一头验证 include guard；-std=c++98 编译。
 * =========================================================================== */

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>  /* 重复包含：include guard 必须安全 */

#include <gtest/gtest.h>

#include <cstddef>

TEST(UmbrellaSelfSuffSmartPtr, StandaloneHeaderUsable)
{
	cxx14::unique_ptr<int> up(new int(1));
	ASSERT_TRUE(up.get() != 0);
	EXPECT_EQ(1, *up);
	cxx14::shared_ptr<int> sp(new int(2));
	cxx14::shared_ptr<int> sp2 = sp;
	EXPECT_EQ(2, (int)sp.use_count());
	EXPECT_EQ(2, *sp2);
}

TEST(UmbrellaSelfSuffSmartPtr, FactoryAndWeakPtrUsable)
{
	cxx14::shared_ptr<int> ms = cxx14::make_shared<int>(3);
	EXPECT_EQ(3, *ms);
	cxx14::weak_ptr<int> wp = ms;
	EXPECT_FALSE(wp.expired());
	cxx14::shared_ptr<int> locked = wp.lock();
	EXPECT_EQ(3, *locked);
}

/* 反向证据：单头 TU 只依赖该模块公开面；未 include 伞头也能完整使用本模块。 */
