/* ===========================================================================
 * typeindex 模块 · **混合标准链接回归**（task-43 / BUG-TYPEINDEX-002）
 *
 * 主 TU 以 C++98 编译，第二 TU（typeindex_mixed_std_std_tu.cpp）以 C++14
 * 编译后链接进同一测试可执行：同一外部链接类型、同一 cxx14::type_index
 * inline 实现（name() FNV-1a）必须在两个标准下得到相同 hash/相等/序/name，
 * 且容器键跨 TU 可查找——这正是 TYPEINDEX-002（两套 inline 定义 → 两套
 * hash）的回归面；旧"黑盒无法构造混合标准 TU"口径由本用例打破。
 * =========================================================================== */
#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstring>
#include <typeinfo>

#include "typeindex_mixed_std_types.hpp"

extern "C" {
const std::type_info *ti_mixed_std_ti_alpha();
const std::type_info *ti_mixed_std_ti_beta();
std::size_t ti_mixed_std_hash_alpha();
std::size_t ti_mixed_std_hash_box4();
std::size_t ti_mixed_std_hash_longname();
const char *ti_mixed_std_name_alpha();
long ti_mixed_std_std_version();
}

/* 证明两侧确为不同标准（GCC/Clang 上主 TU 是 C++98；MSVC 无 C++98 模式，
 * 只断言第二 TU 为 C++14 且链接真实发生）。 */
TEST(TypeIndexMixedStandard, BothStandardsLinkedInOneProgram)
{
	EXPECT_GE(ti_mixed_std_std_version(), 201103L);
#if !defined(_MSC_VER)
	EXPECT_EQ(199711L, static_cast<long>(__cplusplus));
#endif
}

TEST(TypeIndexMixedStandard, IdentityHashAndNameConsistentAcrossStandards)
{
	const cxx14::type_index local_alpha(typeid(ti_mixed_std_hunt::alpha));
	const cxx14::type_index other_alpha(*ti_mixed_std_ti_alpha());
	const cxx14::type_index local_beta(typeid(ti_mixed_std_hunt::beta));
	const cxx14::type_index other_beta(*ti_mixed_std_ti_beta());

	EXPECT_TRUE(local_alpha == other_alpha);
	EXPECT_EQ(local_alpha.hash_code(), other_alpha.hash_code());
	EXPECT_EQ(local_alpha.hash_code(), ti_mixed_std_hash_alpha());
	EXPECT_STREQ(local_alpha.name(), other_alpha.name());
	EXPECT_STREQ(local_alpha.name(), ti_mixed_std_name_alpha());
	EXPECT_TRUE(local_alpha != local_beta);
	EXPECT_TRUE(local_beta == other_beta);

	/* 长 name（模板嵌套）跨标准同 hash：覆盖 hash 循环长输入路径。 */
	const cxx14::type_index local_box4(typeid(ti_mixed_std_hunt::box4));
	const cxx14::type_index local_long(typeid(
		ti_mixed_std_hunt::very_long_type_name_for_hash_coverage_abcdefghijklmnopqrstuvwxyz_0123456789));
	EXPECT_EQ(local_box4.hash_code(), ti_mixed_std_hash_box4());
	EXPECT_EQ(local_long.hash_code(), ti_mixed_std_hash_longname());
}

TEST(TypeIndexMixedStandard, ContainerKeysSpanMixedStandardTus)
{
	cxx14::unordered_map<cxx14::type_index, int> unordered;
	unordered[cxx14::type_index(typeid(ti_mixed_std_hunt::alpha))] = 1;
	unordered[cxx14::type_index(*ti_mixed_std_ti_beta())] = 2;
	EXPECT_EQ(std::size_t(2), unordered.size());
	EXPECT_EQ(1, unordered[cxx14::type_index(*ti_mixed_std_ti_alpha())]);

	cxx14::set<cxx14::type_index> ordered;
	ordered.insert(cxx14::type_index(*ti_mixed_std_ti_alpha()));
	ordered.insert(cxx14::type_index(typeid(ti_mixed_std_hunt::alpha)));
	EXPECT_EQ(std::size_t(1), ordered.size());
	EXPECT_EQ(std::size_t(1),
	          ordered.count(cxx14::type_index(typeid(ti_mixed_std_hunt::alpha))));
}
