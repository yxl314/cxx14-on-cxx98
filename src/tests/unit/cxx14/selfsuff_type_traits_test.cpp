/* ===========================================================================
 * 单头自足契约（cxx14 伞头模块 task-63）—— type_traits
 *
 * 黑盒：本 TU **只** include 模块聚合头 <cxx14/type_traits/type_traits.hpp>（不含伞头、
 * 不含其它模块头），证明 README「17 个模块聚合头每个单头自足、任意顺序」契约。
 * 重复 include 同一头验证 include guard；-std=c++98 编译。
 * =========================================================================== */

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/type_traits/type_traits.hpp>  /* 重复包含：include guard 必须安全 */

#include <gtest/gtest.h>

#include <cstddef>

TEST(UmbrellaSelfSuffTypeTraits, StandaloneHeaderUsable)
{
	EXPECT_TRUE((cxx14::is_same<int, int>::value));
	EXPECT_FALSE((cxx14::is_same<int, long>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_const<const int>::type, int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::decay<int[3]>::type, int *>::value));
	EXPECT_TRUE((cxx14::is_pointer<int *>::value));
	EXPECT_FALSE((cxx14::is_pointer<int>::value));
	EXPECT_EQ(1, (int)cxx14::is_signed<int>::value);
}

/* 反向证据：单头 TU 只依赖该模块公开面；未 include 伞头也能完整使用本模块。 */
