/* ===========================================================================
 * typeindex 模块 · 公开接口黑盒契约测试（task-61，-std=c++98 编译）
 *
 * 标准依据：C++14 [type.index]（type_index 类成员）、[type.index.hash]
 * （hash<type_index> Returns: index.hash_code()）、[type.info]
 * （type_info 的 ==/before/name/hash_code 宿主语义）。
 *
 * 覆盖：构造/拷贝/赋值、==/!=/</<=/>/>=、hash_code、name、hash<type_index>、
 * 有序/无序容器键可用性、容器 swap（TYPEINDEX-001 ADL 回归）、异常类型匹配、
 * 内部链接类型与函数局部类的单 TU 行为、与宿主 std::type_info 的委托一致性。
 *
 * 黑盒：只 include 模块聚合头 + 公开容器聚合头（容器键契约需要）。
 * 已知 B 类边界（见 docs/test-contract/typeindex.md）：内部链接类型跨 TU 身份
 * 由宿主 ABI 决定（跨 TU 对拍见 typeindex_cross_tu_test.cpp）；hash_code 数值
 * 跨实现不承诺（本文件只测关系不变量）。
 * =========================================================================== */

#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstring>
#include <typeinfo>
#include <vector>

#include "typeindex_shared_types.hpp"

namespace
{

/* 覆盖外部链接/派生/联合/枚举/抽象类/标量等多形态类型的固定序列。 */
const std::type_info *const ti_test_types[] = {
	&typeid(ti_shared::alpha),
	&typeid(ti_shared::beta),
	&typeid(ti_shared::gamma),
	&typeid(ti_shared::empty),
	&typeid(ti_shared::number_union),
	&typeid(ti_shared::color),
	&typeid(ti_shared::abstract_base),
	&typeid(int)
};

const int ti_test_type_count =
	(int)(sizeof(ti_test_types) / sizeof(ti_test_types[0]));

/* 内部链接类型：同一 TU 内身份稳定；跨 TU 行为由宿主 ABI 决定（B 类边界）。 */
struct ti_hidden_type
{
	int value;
};

} // namespace

/* ------------------------------------------------------------------------- */
/* 1. 构造 / 拷贝 / 赋值                                                     */
/* ------------------------------------------------------------------------- */

TEST(TypeIndex, ConstructFromTypeInfoAndValueSemantics)
{
	const cxx14::type_index a(typeid(ti_shared::alpha));
	const cxx14::type_index b(a);           /* 拷贝构造 */
	EXPECT_TRUE(a == b);
	EXPECT_FALSE(a != b);
	EXPECT_STREQ(a.name(), b.name());
	EXPECT_EQ(a.hash_code(), b.hash_code());

	cxx14::type_index c(typeid(ti_shared::beta));
	c = a;                                   /* 拷贝赋值 */
	EXPECT_TRUE(c == a);
	EXPECT_FALSE(c == cxx14::type_index(typeid(ti_shared::beta)));

	/* const 对象可用（成员函数均为 const） */
	const cxx14::type_index d(typeid(int));
	EXPECT_STREQ(d.name(), typeid(int).name());
}

/* ------------------------------------------------------------------------- */
/* 2. 相等性：==/!= 与宿主 std::type_info 的相等性一致                      */
/* ------------------------------------------------------------------------- */

TEST(TypeIndex, EqualityMatchesHostTypeInfo)
{
	for (int i = 0; i < ti_test_type_count; ++i)
	{
		for (int j = 0; j < ti_test_type_count; ++j)
		{
			const bool host_eq = (*ti_test_types[i] == *ti_test_types[j]);
			const bool cxx_eq =
				(cxx14::type_index(*ti_test_types[i]) ==
				 cxx14::type_index(*ti_test_types[j]));
			EXPECT_EQ(host_eq, cxx_eq)
				<< "types #" << i << " vs #" << j;
			EXPECT_EQ(!host_eq, (cxx14::type_index(*ti_test_types[i]) !=
			                     cxx14::type_index(*ti_test_types[j])));
		}
	}
}

/* ------------------------------------------------------------------------- */
/* 3. 严格弱序：</<=/>/>= 的序公理（[type.index] 委托 type_info::before）    */
/* ------------------------------------------------------------------------- */

TEST(TypeIndex, StrictWeakOrderingAxioms)
{
	/* type_index 无默认构造（标准要求），用 vector 容器保存序列。 */
	std::vector<cxx14::type_index> idx;
	for (int i = 0; i < ti_test_type_count; ++i)
		idx.push_back(cxx14::type_index(*ti_test_types[i]));

	for (int i = 0; i < ti_test_type_count; ++i)
	{
		/* 自反性 */
		EXPECT_FALSE(idx[i] < idx[i]);
		EXPECT_TRUE(idx[i] <= idx[i]);
		EXPECT_FALSE(idx[i] > idx[i]);
		EXPECT_TRUE(idx[i] >= idx[i]);
		EXPECT_TRUE(idx[i] == idx[i]);
		EXPECT_FALSE(idx[i] != idx[i]);
	}

	for (int i = 0; i < ti_test_type_count; ++i)
	{
		for (int j = 0; j < ti_test_type_count; ++j)
		{
			/* 三歧性：<, ==, > 恰有一个为真 */
			const int tri =
				(int)(idx[i] < idx[j]) + (int)(idx[i] == idx[j]) +
				(int)(idx[i] > idx[j]);
			EXPECT_EQ(1, tri) << "types #" << i << " vs #" << j;

			/* 关系互补（与 before 语义一致的标准等价关系） */
			EXPECT_EQ((int)(idx[i] < idx[j]), (int)(idx[j] > idx[i]));
			EXPECT_EQ((int)(idx[i] <= idx[j]), (int)(!(idx[j] < idx[i])));
			EXPECT_EQ((int)(idx[i] >= idx[j]), (int)(!(idx[i] < idx[j])));
			EXPECT_EQ((int)(idx[i] != idx[j]), (int)(!(idx[i] == idx[j])));
		}
	}

	/* 传递性 */
	for (int i = 0; i < ti_test_type_count; ++i)
	{
		for (int j = 0; j < ti_test_type_count; ++j)
		{
			for (int k = 0; k < ti_test_type_count; ++k)
			{
				if ((idx[i] < idx[j]) && (idx[j] < idx[k]))
					{
						EXPECT_TRUE(idx[i] < idx[k]);
					}
			}
		}
	}
}

TEST(TypeIndex, OrderingDelegatesToHostBefore)
{
	for (int i = 0; i < ti_test_type_count; ++i)
	{
		for (int j = 0; j < ti_test_type_count; ++j)
		{
			const bool host_before =
				ti_test_types[i]->before(*ti_test_types[j]);
			const bool cxx_lt =
				(cxx14::type_index(*ti_test_types[i]) <
				 cxx14::type_index(*ti_test_types[j]));
			EXPECT_EQ(host_before, cxx_lt) << "types #" << i << " vs #" << j;
		}
	}
}

/* ------------------------------------------------------------------------- */
/* 4. hash_code / hash<type_index>                                          */
/* ------------------------------------------------------------------------- */

TEST(TypeIndex, HashFunctorReturnsHashCode)
{
	/* [type.index.hash]：hash<type_index>::operator()(index) 返回
	   index.hash_code()。 */
	cxx14::hash<cxx14::type_index> hasher;
	for (int i = 0; i < ti_test_type_count; ++i)
	{
		const cxx14::type_index ti(*ti_test_types[i]);
		EXPECT_EQ(ti.hash_code(), hasher(ti)) << "types #" << i;
	}
}

TEST(TypeIndex, HashCodeStableForSameType)
{
	for (int i = 0; i < ti_test_type_count; ++i)
	{
		const cxx14::type_index a(*ti_test_types[i]);
		const cxx14::type_index b(*ti_test_types[i]);
		EXPECT_EQ(a.hash_code(), b.hash_code()) << "types #" << i;
		/* 相等 => 同 hash（标准对 hash 的唯一硬性要求） */
		ASSERT_TRUE(a == b);
		EXPECT_EQ(a.hash_code(), b.hash_code());
	}
}

TEST(TypeIndex, HashFunctorCopyAndResultTypes)
{
	cxx14::hash<cxx14::type_index> h1;
	cxx14::hash<cxx14::type_index> h2(h1);
	cxx14::hash<cxx14::type_index>::result_type r = h1(cxx14::type_index(typeid(int)));
	cxx14::hash<cxx14::type_index>::argument_type a = cxx14::type_index(typeid(int));
	EXPECT_EQ(r, h2(a));
	EXPECT_EQ(cxx14::type_index(typeid(int)).hash_code(), r);
}

/* 分布质量（非标准硬性要求，见契约 §1 说明）：互不相同的外部链接类型在
 * 本库 name() 字节哈希下必须得到不同 hash（否则容器退化）。 */
TEST(TypeIndex, HashDistributesForDistinctTypes)
{
	cxx14::hash<cxx14::type_index> hasher;
	std::size_t values[8];
	for (int i = 0; i < ti_test_type_count; ++i)
		values[i] = hasher(cxx14::type_index(*ti_test_types[i]));

	int duplicate_pairs = 0;
	for (int i = 0; i < ti_test_type_count; ++i)
		for (int j = i + 1; j < ti_test_type_count; ++j)
			if (values[i] == values[j])
				++duplicate_pairs;
	EXPECT_EQ(0, duplicate_pairs) << "distinct types collided in hash()";
}

/* ------------------------------------------------------------------------- */
/* 5. name()                                                                */
/* ------------------------------------------------------------------------- */

TEST(TypeIndex, NameIsNonEmptyStableAndMatchesHostTypeId)
{
	for (int i = 0; i < ti_test_type_count; ++i)
	{
		const cxx14::type_index ti(*ti_test_types[i]);
		EXPECT_NE(static_cast<std::size_t>(0), std::strlen(ti.name()))
			<< "types #" << i;
		EXPECT_STREQ(ti_test_types[i]->name(), ti.name()) << "types #" << i;

		/* 同类型重复构造：name 稳定 */
		EXPECT_STREQ(ti.name(), cxx14::type_index(*ti_test_types[i]).name())
			<< "types #" << i;
	}

	/* 不同外部链接类型的 name 不同（实现定义字符串，不比较具体内容）。 */
	for (int i = 0; i < ti_test_type_count; ++i)
		for (int j = i + 1; j < ti_test_type_count; ++j)
			EXPECT_NE(0, std::strcmp(ti_test_types[i]->name(),
			                         ti_test_types[j]->name()))
				<< "types #" << i << " vs #" << j;
}

/* 与宿主 type_info 的委托一致性：cxx14::type_index 只封装 std::type_info&。 */
TEST(TypeIndex, WrapsHostTypeInfoFaithfully)
{
	for (int i = 0; i < ti_test_type_count; ++i)
	{
		const cxx14::type_index ti(*ti_test_types[i]);
		EXPECT_STREQ(ti_test_types[i]->name(), ti.name());
	}
	/* == / < 已在上面的矩阵测试中与宿主逐一对照；这里补 name 指针内容一致。 */
	EXPECT_STREQ(typeid(ti_shared::gamma).name(),
	             cxx14::type_index(typeid(ti_shared::gamma)).name());
}

/* ------------------------------------------------------------------------- */
/* 6. 有序容器键（set/map/multiset）                                        */
/* ------------------------------------------------------------------------- */

TEST(TypeIndex, UsableAsOrderedContainerKey)
{
	cxx14::set<cxx14::type_index> keys;
	EXPECT_TRUE(keys.insert(cxx14::type_index(typeid(ti_shared::alpha))).second);
	EXPECT_FALSE(keys.insert(cxx14::type_index(typeid(ti_shared::alpha))).second);
	EXPECT_TRUE(keys.insert(cxx14::type_index(typeid(ti_shared::beta))).second);
	EXPECT_EQ(static_cast<std::size_t>(2), keys.size());
	EXPECT_EQ(static_cast<std::size_t>(1),
	          keys.count(cxx14::type_index(typeid(ti_shared::alpha))));
	EXPECT_EQ(static_cast<std::size_t>(0),
	          keys.count(cxx14::type_index(typeid(ti_shared::gamma))));

	cxx14::map<cxx14::type_index, int> slots;
	slots[cxx14::type_index(typeid(ti_shared::alpha))] = 7;
	slots[cxx14::type_index(typeid(ti_shared::beta))] = 9;
	EXPECT_EQ(7, slots[cxx14::type_index(typeid(ti_shared::alpha))]);
	EXPECT_EQ(9, slots[cxx14::type_index(typeid(ti_shared::beta))]);
	EXPECT_EQ(static_cast<std::size_t>(1),
	          slots.erase(cxx14::type_index(typeid(ti_shared::alpha))));
	EXPECT_EQ(static_cast<std::size_t>(1), slots.size());

	cxx14::multiset<cxx14::type_index> dup;
	dup.insert(cxx14::type_index(typeid(int)));
	dup.insert(cxx14::type_index(typeid(int)));
	EXPECT_EQ(static_cast<std::size_t>(2), dup.size());
}

/* ------------------------------------------------------------------------- */
/* 7. 无序容器键（unordered_*）                                            */
/* ------------------------------------------------------------------------- */

TEST(TypeIndex, UsableAsUnorderedContainerKey)
{
	cxx14::unordered_set<cxx14::type_index> keys;
	EXPECT_TRUE(keys.insert(cxx14::type_index(typeid(ti_shared::alpha))).second);
	EXPECT_FALSE(keys.insert(cxx14::type_index(typeid(ti_shared::alpha))).second);
	keys.insert(cxx14::type_index(typeid(ti_shared::beta)));
	EXPECT_EQ(static_cast<std::size_t>(2), keys.size());
	EXPECT_EQ(static_cast<std::size_t>(1),
	          keys.count(cxx14::type_index(typeid(ti_shared::alpha))));
	EXPECT_EQ(static_cast<std::size_t>(0),
	          keys.count(cxx14::type_index(typeid(int))));

	cxx14::unordered_map<cxx14::type_index, int> slots;
	slots[cxx14::type_index(typeid(ti_shared::gamma))] = 3;
	slots[cxx14::type_index(typeid(int))] = 4;
	EXPECT_EQ(3, slots[cxx14::type_index(typeid(ti_shared::gamma))]);
	EXPECT_EQ(4, slots[cxx14::type_index(typeid(int))]);
	EXPECT_EQ(static_cast<std::size_t>(1),
	          slots.erase(cxx14::type_index(typeid(int))));
	EXPECT_EQ(static_cast<std::size_t>(1), slots.size());
}

/* ------------------------------------------------------------------------- */
/* 8. 容器 swap / TYPEINDEX-001 回归（ADL 二义）                            */
/* ------------------------------------------------------------------------- */

TEST(TypeIndex, UnorderedContainerSwapWithTypeIndexKeys)
{
	/* 历史缺陷 BUG-TYPEINDEX-001：unordered_*<type_index> 的 swap 内部对
	 * hashtable 用未限定 swap，触发 ADL 二义 -> 编译失败。修后三种形态都应
	 * 可用且语义正确。 */
	cxx14::unordered_map<cxx14::type_index, int> a;
	cxx14::unordered_map<cxx14::type_index, int> b;
	a[cxx14::type_index(typeid(ti_shared::alpha))] = 1;
	b[cxx14::type_index(typeid(ti_shared::beta))] = 2;

	using std::swap;
	swap(a, b);                                  /* ADL + using std::swap */
	EXPECT_EQ(1, b[cxx14::type_index(typeid(ti_shared::alpha))]);
	EXPECT_EQ(2, a[cxx14::type_index(typeid(ti_shared::beta))]);
	EXPECT_EQ(static_cast<std::size_t>(1), a.count(cxx14::type_index(typeid(ti_shared::beta))));
	EXPECT_EQ(static_cast<std::size_t>(0), a.count(cxx14::type_index(typeid(ti_shared::alpha))));

	a.swap(b);                                   /* 成员 swap */
	EXPECT_EQ(1, a[cxx14::type_index(typeid(ti_shared::alpha))]);
	EXPECT_EQ(2, b[cxx14::type_index(typeid(ti_shared::beta))]);

	std::swap(a, b);                             /* std::swap（拷贝语义） */
	EXPECT_EQ(2, a[cxx14::type_index(typeid(ti_shared::beta))]);
	EXPECT_EQ(1, b[cxx14::type_index(typeid(ti_shared::alpha))]);

	/* 有序容器同场景 */
	cxx14::set<cxx14::type_index> sa;
	cxx14::set<cxx14::type_index> sb;
	sa.insert(cxx14::type_index(typeid(ti_shared::alpha)));
	sb.insert(cxx14::type_index(typeid(ti_shared::beta)));
	sa.swap(sb);
	EXPECT_EQ(static_cast<std::size_t>(1), sa.count(cxx14::type_index(typeid(ti_shared::beta))));
	EXPECT_EQ(static_cast<std::size_t>(0), sa.count(cxx14::type_index(typeid(ti_shared::alpha))));
}

/* ------------------------------------------------------------------------- */
/* 9. 异常类型匹配：typeid(捕获到的异常对象) 给出动态类型                    */
/* ------------------------------------------------------------------------- */

TEST(TypeIndex, ExceptionDynamicTypeMatching)
{
	bool caught = false;
	try
	{
		throw ti_shared::exception_derived();
	}
	catch (const ti_shared::exception_base &e)
	{
		caught = true;
		const cxx14::type_index dynamic_type(typeid(e));
		EXPECT_TRUE(dynamic_type ==
		            cxx14::type_index(typeid(ti_shared::exception_derived)));
		EXPECT_TRUE(dynamic_type !=
		            cxx14::type_index(typeid(ti_shared::exception_base)));
		EXPECT_TRUE(dynamic_type ==
		            cxx14::type_index(typeid(ti_shared::exception_derived)));
	}
	EXPECT_TRUE(caught);

	/* 通过 std::exception 基类捕获（宿主异常体系互操作） */
	bool caught_std = false;
	try
	{
		throw ti_shared::exception_derived();
	}
	catch (const std::exception &e)
	{
		caught_std = true;
		EXPECT_TRUE(cxx14::type_index(typeid(e)) ==
		            cxx14::type_index(typeid(ti_shared::exception_derived)));
	}
	EXPECT_TRUE(caught_std);
}

/* ------------------------------------------------------------------------- */
/* 10. 内部链接类型 / 函数局部类：单 TU 内可用                             */
/* ------------------------------------------------------------------------- */

TEST(TypeIndex, InternalLinkageTypeUsableWithinTU)
{
	const cxx14::type_index a(typeid(ti_hidden_type));
	const cxx14::type_index b(typeid(ti_hidden_type));
	EXPECT_TRUE(a == b);
	EXPECT_EQ(a.hash_code(), b.hash_code());
	EXPECT_NE(static_cast<std::size_t>(0), std::strlen(a.name()));
	EXPECT_TRUE(a != cxx14::type_index(typeid(ti_shared::alpha)));

	cxx14::unordered_set<cxx14::type_index> keys;
	keys.insert(a);
	keys.insert(b);
	EXPECT_EQ(static_cast<std::size_t>(1), keys.size());
}

TEST(TypeIndex, FunctionLocalClassUsableWithinTU)
{
	struct ti_local_type
	{
		int value;
	};

	const cxx14::type_index a(typeid(ti_local_type));
	const cxx14::type_index b(typeid(ti_local_type));
	EXPECT_TRUE(a == b);
	EXPECT_EQ(a.hash_code(), b.hash_code());
	EXPECT_NE(static_cast<std::size_t>(0), std::strlen(a.name()));
	EXPECT_TRUE(a != cxx14::type_index(typeid(ti_shared::alpha)));
}

/* ------------------------------------------------------------------------- */
/* 11. 非 copyable 类型的 typeid 可用（typeid 不要求可拷贝）                */
/* ------------------------------------------------------------------------- */

TEST(TypeIndex, NoncopyableAndAbstractTypesUsable)
{
	const cxx14::type_index a(typeid(ti_shared::noncopyable));
	const cxx14::type_index b(typeid(ti_shared::noncopyable));
	EXPECT_TRUE(a == b);
	EXPECT_EQ(a.hash_code(), b.hash_code());

	const cxx14::type_index ab(typeid(ti_shared::abstract_base));
	const cxx14::type_index co(typeid(ti_shared::concrete));
	EXPECT_TRUE(ab != co);
	EXPECT_NE(static_cast<std::size_t>(0), std::strlen(ab.name()));
	EXPECT_NE(static_cast<std::size_t>(0), std::strlen(co.name()));
}
