/* ===========================================================================
 * typeindex 模块 · **真实 -fno-rtti 跨 TU 回归**（task-43；编译期带 -fno-rtti）
 *
 * 覆盖狩猎 P3-1/P3-2：B3 的 -fno-rtti 语义不是"仅头包含能编"，而是
 *   * -fno-rtti TU 内不写 typeid，仅消费 RTTI TU 导出的 type_info*；
 *   * 构造/相等/序/hash/name/容器键全部正常；
 *   * 同一外部链接类型由**两个不同 RTTI TU**产出，跨 TU 身份一致；
 *   * cxx14::type_index 判等与宿主 std::type_info::operator== 动态对拍一致。
 *
 * 编译约束由下面的 #error 固化：本 TU 必须在 RTTI 关闭（GCC/Clang -fno-rtti、
 * MSVC /GR-）下编译，否则构建失败（防止 CMake 尾标丢失被静默跳过）。
 * =========================================================================== */
#if defined(__GXX_RTTI) || defined(__cpp_rtti) || defined(_CPPRTTI)
# error "typeindex_fno_rtti_test 必须使用 -fno-rtti（MSVC /GR-）编译"
#endif

#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstring>
#include <typeinfo>

extern "C" {
const std::type_info *ti_nortti_ti_alpha_a();
const std::type_info *ti_nortti_ti_beta_a();
const std::type_info *ti_nortti_ti_box3_a();
const std::type_info *ti_nortti_ti_alpha_b();
const std::type_info *ti_nortti_ti_beta_b();
const std::type_info *ti_nortti_ti_box3_b();
int ti_nortti_host_eq(const std::type_info *__a, const std::type_info *__b);
}

namespace
{

const std::type_info *alpha_a() { return ti_nortti_ti_alpha_a(); }
const std::type_info *alpha_b() { return ti_nortti_ti_alpha_b(); }
const std::type_info *beta_a() { return ti_nortti_ti_beta_a(); }
const std::type_info *box3_a() { return ti_nortti_ti_box3_a(); }

} // namespace

/* 构造 / 相等 / hash / name：-fno-rtti TU 内 type_index 的值语义完整。 */
TEST(TypeIndexNoRtti, ConstructCompareHashAndNameWithoutRtti)
{
	const cxx14::type_index alpha(*alpha_a());
	const cxx14::type_index alpha_again(*alpha_a());
	const cxx14::type_index beta(*beta_a());

	EXPECT_TRUE(alpha == alpha_again);
	EXPECT_FALSE(alpha != alpha_again);
	EXPECT_TRUE(alpha != beta);
	EXPECT_EQ(alpha.hash_code(), alpha_again.hash_code());
	EXPECT_NE(alpha.hash_code(), beta.hash_code());
	EXPECT_TRUE(alpha.name() != 0);
	EXPECT_GT(std::strlen(alpha.name()), 0u);
	EXPECT_STREQ(alpha.name(), alpha_again.name());
	EXPECT_FALSE(alpha < alpha_again);
	EXPECT_FALSE(alpha_again < alpha);
	EXPECT_TRUE(alpha <= alpha_again);
	EXPECT_TRUE(alpha >= alpha_again);
	EXPECT_EQ(cxx14::hash<cxx14::type_index>()(alpha), alpha.hash_code());
}

/* 跨 TU 身份：同一外部链接类型由两个 RTTI TU 产出，消费 TU 判等/hash 一致。 */
TEST(TypeIndexNoRtti, CrossTuIdentityFromTwoRttiTus)
{
	const cxx14::type_index a1(*alpha_a());
	const cxx14::type_index a2(*alpha_b());
	const cxx14::type_index b1(*beta_a());
	const cxx14::type_index b2(*ti_nortti_ti_beta_b());
	const cxx14::type_index x1(*box3_a());
	const cxx14::type_index x2(*ti_nortti_ti_box3_b());

	EXPECT_TRUE(a1 == a2);
	EXPECT_EQ(a1.hash_code(), a2.hash_code());
	EXPECT_STREQ(a1.name(), a2.name());
	EXPECT_TRUE(b1 == b2);
	EXPECT_EQ(b1.hash_code(), b2.hash_code());
	EXPECT_TRUE(x1 == x2);
	EXPECT_EQ(x1.hash_code(), x2.hash_code());
	EXPECT_TRUE(a1 != b1);
	EXPECT_TRUE(a1 != x1);
	EXPECT_TRUE(b1 != x1);

	/* -fno-rtti 侧判等必须与宿主 type_info::operator== 动态对拍一致。 */
	EXPECT_EQ((a1 == a2) ? 1 : 0, ti_nortti_host_eq(alpha_a(), alpha_b()));
	EXPECT_EQ((a1 == b1) ? 1 : 0, ti_nortti_host_eq(alpha_a(), beta_a()));
	EXPECT_EQ((x1 == x2) ? 1 : 0, ti_nortti_host_eq(box3_a(), ti_nortti_ti_box3_b()));
}

/* 容器键：-fno-rtti 消费者可用 type_index 作有序/无序容器键并跨 TU 查找。 */
TEST(TypeIndexNoRtti, UsableAsContainerKeyWithoutRtti)
{
	cxx14::unordered_map<cxx14::type_index, int> unordered;
	unordered[cxx14::type_index(*alpha_a())] = 1;
	unordered[cxx14::type_index(*beta_a())] = 2;
	EXPECT_EQ(std::size_t(2), unordered.size());
	EXPECT_EQ(1, unordered[cxx14::type_index(*alpha_b())]);
	EXPECT_EQ(2, unordered[cxx14::type_index(*ti_nortti_ti_beta_b())]);

	cxx14::set<cxx14::type_index> ordered;
	ordered.insert(cxx14::type_index(*alpha_a()));
	ordered.insert(cxx14::type_index(*alpha_b()));
	ordered.insert(cxx14::type_index(*beta_a()));
	EXPECT_EQ(std::size_t(2), ordered.size());
	EXPECT_EQ(std::size_t(1), ordered.count(cxx14::type_index(*alpha_b())));
}
