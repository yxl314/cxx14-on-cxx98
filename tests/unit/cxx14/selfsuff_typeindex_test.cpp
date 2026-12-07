/* ===========================================================================
 * 单头自足契约（cxx14 伞头模块 task-63）—— typeindex
 *
 * 黑盒：本 TU **只** include 模块聚合头 <cxx14/typeindex/typeindex.hpp>（不含伞头、
 * 不含其它模块头），证明 README「17 个模块聚合头每个单头自足、任意顺序」契约。
 * 重复 include 同一头验证 include guard；-std=c++98 编译。
 * =========================================================================== */

#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/typeindex/typeindex.hpp>  /* 重复包含：include guard 必须安全 */

#include <gtest/gtest.h>

#include <cstddef>

#include <typeinfo>

TEST(UmbrellaSelfSuffTypeIndex, StandaloneHeaderUsable)
{
	cxx14::type_index a(typeid(int));
	cxx14::type_index b(typeid(int));
	cxx14::type_index c(typeid(long));
	EXPECT_TRUE(a == b);
	EXPECT_FALSE(a == c);
	EXPECT_FALSE(a != b);
	EXPECT_TRUE(a.name() != 0);
	EXPECT_TRUE(cxx14::hash<cxx14::type_index>()(a) == cxx14::hash<cxx14::type_index>()(b));
}

/* 反向证据：单头 TU 只依赖该模块公开面；未 include 伞头也能完整使用本模块。 */
