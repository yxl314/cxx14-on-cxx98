/* ===========================================================================
 * 版本标识契约（cxx14 伞头模块 task-63）
 *
 * 契约（README「库形态」+ include/cxx14/version.hpp 头注释）：
 *   * 库本体 header-only；版本标识由唯一 TU src/libs.cpp 提供，下游可调用
 *     cxx14::smart_ptr_module_version() 确认链接到的实现版本；
 *   * 伞头包含 <cxx14/version.hpp>，因此只 include 伞头即可调用该函数；
 *   * version.hpp 定义 CXX14_VERSION_* 编译期宏，且运行期串由
 *     CXX14_VERSION_STRING 拼接（单一事实源，断言与宏联动、不硬编码版本号）。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <cstring>

TEST(UmbrellaVersion, VersionFunctionReachableViaUmbrella)
{
	const char *v = cxx14::smart_ptr_module_version();
	ASSERT_TRUE(v != 0);
	EXPECT_STREQ("cxx14::smart_ptr " CXX14_VERSION_STRING
	             " (pure C++98, ported from GCC 6.4 libstdc++)",
	             v);
}

TEST(UmbrellaVersion, VersionStringIdentifiesPureCxx98Port)
{
	const char *v = cxx14::smart_ptr_module_version();
	ASSERT_TRUE(v != 0);
	EXPECT_TRUE(std::strstr(v, CXX14_VERSION_STRING) != 0);
	EXPECT_TRUE(std::strstr(v, "C++98") != 0);
}
