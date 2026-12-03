/* ===========================================================================
 * typeindex 模块 · **跨 TU** 契约测试（task-61，-std=c++98 编译）
 *
 * 第二个 TU 是 oracle/typeindex_cross_tu_stdref.cpp（-std=c++14 标准库实现），
 * 它导出**另一个翻译单元**里同一外部链接类型的 std::type_info*、std 参考
 * 不变量与内部链接类型的 type_info。本 TU 验证：
 *   ① 外部链接类型：跨 TU 类型身份相等（type_index ==）、name 一致、序一致；
 *   ② cxx14::type_index/hash/hash_code：同类型跨 TU **同 hash**（容器键可跨
 *      TU 查找）；
 *   ③ 内部链接类型 / 函数局部类：跨 TU 身份由宿主 ABI 决定（B 类边界），
 *      cxx14 行为必须与宿主 std::type_info 的相等性完全一致（动态对拍）。
 *
 * 黑盒：只 include 模块聚合头、公开容器聚合头与 oracle 共享资产。
 * =========================================================================== */

#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstring>
#include <typeinfo>

#include "typeindex_shared_types.hpp"
#include "typeindex_cross_tu_exports.hpp"

namespace
{

/* 本 TU 的内部链接类型（与 stdref TU 的 hidden_tu2 同名不同身份）。 */
struct hidden_tu1
{
	int value;
};

/* 函数局部类：只在本函数内可见；type_info 有静态存储期。 */
const std::type_info &ti_local_class_info()
{
	struct local_tu1
	{
		int value;
	};
	return typeid(local_tu1);
}

} // namespace

/* ① 外部链接类型：跨 TU 类型身份必须相等（A 类契约，全平台）。 */
TEST(TypeIndexCrossTU, ExternalLinkageIdentityEqualToOtherTU)
{
	const cxx14::type_index alpha_from_other(*ti_ct_alpha_ti());
	const cxx14::type_index alpha_here(typeid(ti_shared::alpha));

	EXPECT_TRUE(alpha_from_other == alpha_here);
	EXPECT_FALSE(alpha_from_other != alpha_here);
	EXPECT_STREQ(alpha_from_other.name(), alpha_here.name());
	EXPECT_STREQ(alpha_from_other.name(), ti_ct_alpha_name());

	/* 相等类型在严格弱序下等价：互不小于。 */
	EXPECT_FALSE(alpha_from_other < alpha_here);
	EXPECT_FALSE(alpha_here < alpha_from_other);
	EXPECT_TRUE(alpha_from_other <= alpha_here);
	EXPECT_TRUE(alpha_from_other >= alpha_here);
	EXPECT_FALSE(alpha_from_other > alpha_here);

	/* 不同外部链接类型仍必须区分（跨 TU 不塌缩成同值）。 */
	EXPECT_TRUE(cxx14::type_index(*ti_ct_beta_ti()) != alpha_here);
	EXPECT_TRUE(cxx14::type_index(*ti_ct_int_ti()) != alpha_here);
	EXPECT_TRUE(cxx14::type_index(*ti_ct_gamma_ti()) != alpha_here);
}

/* ② hash 跨 TU 一致性：同类型必须同 hash（TYPEINDEX-002 契约面）。 */
TEST(TypeIndexCrossTU, HashConsistentAcrossTUs)
{
	const cxx14::type_index alpha_from_other(*ti_ct_alpha_ti());
	const cxx14::type_index alpha_here(typeid(ti_shared::alpha));
	cxx14::hash<cxx14::type_index> hasher;

	EXPECT_EQ(alpha_from_other.hash_code(), alpha_here.hash_code());
	EXPECT_EQ(hasher(alpha_from_other), hasher(alpha_here));
	EXPECT_EQ(hasher(alpha_here), alpha_here.hash_code());

	/* 从另一个 TU 的 type_info 构造的 type_index 也必须能相互比较/排序。 */
	const cxx14::type_index beta_from_other(*ti_ct_beta_ti());
	EXPECT_EQ((alpha_here < beta_from_other),
	          (cxx14::type_index(typeid(ti_shared::alpha)) <
	           cxx14::type_index(typeid(ti_shared::beta))));
	EXPECT_NE(hasher(alpha_from_other), hasher(beta_from_other));
}

/* ② 容器键跨 TU：hash/相等都跨 TU 一致 => 在一个 TU 插入、另一个 TU 查得到。 */
TEST(TypeIndexCrossTU, UnorderedContainerKeySpansTUs)
{
	cxx14::unordered_map<cxx14::type_index, int> map;
	map[cxx14::type_index(*ti_ct_alpha_ti())] = 1;
	map[cxx14::type_index(*ti_ct_beta_ti())] = 2;

	EXPECT_EQ(std::size_t(2), map.size());
	EXPECT_EQ(1, map[cxx14::type_index(typeid(ti_shared::alpha))]);
	EXPECT_EQ(2, map[cxx14::type_index(typeid(ti_shared::beta))]);
	EXPECT_EQ(std::size_t(1),
	          map.count(cxx14::type_index(typeid(ti_shared::alpha))));

	cxx14::unordered_set<cxx14::type_index> keys;
	keys.insert(cxx14::type_index(*ti_ct_alpha_ti()));
	keys.insert(cxx14::type_index(typeid(ti_shared::alpha)));
	EXPECT_EQ(std::size_t(1), keys.size());
	EXPECT_EQ(std::size_t(1),
	          keys.count(cxx14::type_index(typeid(ti_shared::alpha))));

	/* 有序容器跨 TU：operator< 委托宿主 before，跨 TU 键也必须命中。 */
	cxx14::set<cxx14::type_index> ordered;
	ordered.insert(cxx14::type_index(*ti_ct_alpha_ti()));
	EXPECT_EQ(std::size_t(1),
	          ordered.count(cxx14::type_index(typeid(ti_shared::alpha))));
}

/* ③ 内部链接类型：B 类边界——cxx14 与宿主 ABI 判等结果必须一致。 */
TEST(TypeIndexCrossTU, InternalLinkageBoundaryMatchesHostABI)
{
	const std::type_info &other_tu_hidden = *ti_ct_hidden_ti();
	const std::type_info &this_tu_hidden = typeid(hidden_tu1);

	/* 宿主 std::type_info 的跨 TU 判等结果由平台 ABI 决定（可能 true 也可能
	 * false，见 docs/cxx14兼容说明.md §6 B 类边界表）；cxx14::type_index 的
	 * 判等必须与宿主完全一致，不能比宿主更"聪明"或更保守。 */
	const bool host_cross_eq = (other_tu_hidden == this_tu_hidden);
	const bool cxx_cross_eq =
		(cxx14::type_index(other_tu_hidden) == cxx14::type_index(this_tu_hidden));
	EXPECT_EQ(host_cross_eq, cxx_cross_eq);

	/* 单 TU 内内部链接类型：身份/哈希稳定，可作键。 */
	const cxx14::type_index a(typeid(hidden_tu1));
	const cxx14::type_index b(typeid(hidden_tu1));
	EXPECT_TRUE(a == b);
	EXPECT_EQ(a.hash_code(), b.hash_code());
	cxx14::unordered_set<cxx14::type_index> keys;
	keys.insert(a);
	keys.insert(b);
	EXPECT_EQ(std::size_t(1), keys.size());
}

/* ③ 函数局部类：同样由宿主 ABI 决定跨 TU 身份（B 类边界）。 */
TEST(TypeIndexCrossTU, FunctionLocalClassBoundaryMatchesHostABI)
{
	const std::type_info &other_tu_local = *ti_ct_local_class_ti();
	const std::type_info &this_tu_local = ti_local_class_info();

	const bool host_cross_eq = (other_tu_local == this_tu_local);
	const bool cxx_cross_eq =
		(cxx14::type_index(other_tu_local) == cxx14::type_index(this_tu_local));
	EXPECT_EQ(host_cross_eq, cxx_cross_eq);

	const cxx14::type_index a(this_tu_local);
	const cxx14::type_index b(this_tu_local);
	EXPECT_TRUE(a == b);
	EXPECT_EQ(a.hash_code(), b.hash_code());
}

/* std 参考侧自检（证明第二 TU 的 std 不变量与 type_info 数据真实可用）。 */
TEST(TypeIndexCrossTU, StdReferenceTUInvariants)
{
	EXPECT_EQ(1, ti_ct_std_type_index_hash_matches());
	EXPECT_EQ(1, ti_ct_std_name_matches_typeinfo());
	EXPECT_NE(std::size_t(0), ti_ct_std_typeinfo_hash_alpha());
}
