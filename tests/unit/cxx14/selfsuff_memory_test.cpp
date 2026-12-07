/* ===========================================================================
 * 单头自足契约（cxx14 伞头模块 task-63）—— memory
 *
 * 黑盒：本 TU **只** include 模块聚合头 <cxx14/memory/memory.hpp>（不含伞头、
 * 不含其它模块头），证明 README「17 个模块聚合头每个单头自足、任意顺序」契约。
 * 重复 include 同一头验证 include guard；-std=c++98 编译。
 * =========================================================================== */

#include <cxx14/memory/memory.hpp>
#include <cxx14/memory/memory.hpp>  /* 重复包含：include guard 必须安全 */

#include <gtest/gtest.h>

#include <cstddef>

TEST(UmbrellaSelfSuffMemory, StandaloneHeaderUsable)
{
	int x = 7;
	EXPECT_EQ(&x, cxx14::addressof(x));
	cxx14::allocator<int> al;
	int *p = al.allocate(1);
	al.construct(p, 5);
	EXPECT_EQ(5, *p);
	al.destroy(p);
	al.deallocate(p, 1);
}

TEST(UmbrellaSelfSuffMemory, PointerTraitsAndAllocTraitsUsable)
{
	typedef cxx14::pointer_traits<int *> ptr_traits;
	EXPECT_EQ((std::size_t)sizeof(int), (std::size_t)sizeof(ptr_traits::element_type));
	int value = 3;
	int *p = &value;
	EXPECT_EQ(p, ptr_traits::pointer_to(value));
	EXPECT_EQ((int)sizeof(int),
	          (int)sizeof(cxx14::allocator_traits<cxx14::allocator<int> >::value_type));
}

/* 反向证据：单头 TU 只依赖该模块公开面；未 include 伞头也能完整使用本模块。 */
