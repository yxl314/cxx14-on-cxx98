/* ===========================================================================
 * utility 契约测试：pair（[pairs] 20.3 / [pair.spec] / [pair.astuple]）。
 *
 * 黑盒：只 include 模块聚合头 <cxx14/utility/utility.hpp>（pair 的公开入口；
 * 公开库头中 pair 由容器支撑层定义、本聚合头把它提升为公开 <utility> 面）。
 * 双标准差分：oracle/pair_stdref.cpp 用 C++14 std::pair 求同一张用例表，
 * 本 TU 用 C++98 编译、运行期逐项比对（防 C++14 语义掩盖 C++98 缺陷）。
 * 历史逃逸点回归：pair<T&,U&> 构造/赋值/swap、pair<const K,V>、SFINAE traits。
 * =========================================================================== */

#include <cxx14/utility/utility.hpp>

#include <gtest/gtest.h>

#include <cstring>
#include <utility> /* 宿主 C++98 的 std::pair：std::pair 互操作构造契约用 */

#include "pair_cases.hpp"

namespace
{

struct NoDef
{
	NoDef(int) {}
};

struct Empty
{
};

struct NonCopy
{
	NonCopy() {}

  private:
	NonCopy(const NonCopy &);
	NonCopy &operator=(const NonCopy &);
};

struct Expl
{
	explicit Expl(int v) : value(v) {}
	int value;
};

/* ---- oracle 求值函数：与 oracle/pair_stdref.cpp 同名同义（cxx14 侧）------- */

int case_default_first()
{
	cxx14::pair<int, int> p;
	return p.first;
}

int case_two_arg_second()
{
	return cxx14::pair<int, int>(11, 22).second;
}

int case_copy_first()
{
	cxx14::pair<int, int> src(7, 8);
	cxx14::pair<int, int> dst(src);
	return dst.first;
}

int case_convert_first()
{
	cxx14::pair<int, short> src(5, 6);
	cxx14::pair<long, double> dst(src);
	return (int)dst.first;
}

int case_convert_second()
{
	cxx14::pair<int, short> src(5, 6);
	cxx14::pair<long, double> dst(src);
	return (int)dst.second;
}

int case_const_first()
{
	cxx14::pair<const int, int> p(3, 4);
	return p.first;
}

int case_const_copy_second()
{
	cxx14::pair<const int, int> src(3, 9);
	cxx14::pair<const int, int> dst(src);
	return dst.second;
}

int case_ref_read()
{
	int x = 42;
	cxx14::pair<int &, int &> p(x, x);
	return p.first;
}

int case_assign_first()
{
	cxx14::pair<int, int> dst(1, 2);
	dst = cxx14::pair<int, int>(13, 14);
	return dst.first;
}

int case_assign_second()
{
	cxx14::pair<int, int> dst(1, 2);
	dst = cxx14::pair<int, int>(13, 14);
	return dst.second;
}

int case_conv_assign_second()
{
	cxx14::pair<int, int> dst(1, 2);
	dst = cxx14::pair<short, short>(15, 16);
	return dst.second;
}

int case_swap_first()
{
	cxx14::pair<int, int> a(1, 2);
	cxx14::pair<int, int> b(3, 4);
	a.swap(b);
	return a.first;
}

int case_free_swap_second()
{
	cxx14::pair<int, int> a(1, 2);
	cxx14::pair<int, int> b(3, 4);
	cxx14::swap(a, b);
	return a.second;
}

int case_ref_swap_first()
{
	int x = 1, y = 2, z = 10, w = 20;
	cxx14::pair<int &, int &> a(x, y);
	cxx14::pair<int &, int &> b(z, w);
	a.swap(b);
	return x;
}

int case_ref_swap_second()
{
	int x = 1, y = 2, z = 10, w = 20;
	cxx14::pair<int &, int &> a(x, y);
	cxx14::pair<int &, int &> b(z, w);
	a.swap(b);
	return y;
}

int case_ref_assign_first()
{
	int x = 1, y = 2, z = 10, w = 20;
	cxx14::pair<int &, int &> a(x, y);
	cxx14::pair<int &, int &> b(z, w);
	a = b;
	return x;
}

int case_get0()
{
	cxx14::pair<int, int> p(11, 22);
	return cxx14::get<0>(p);
}

int case_get1()
{
	cxx14::pair<int, int> p(11, 22);
	cxx14::pair<int, int> const &cp = p;
	return cxx14::get<1>(cp);
}

int case_std_interop_first()
{
	std::pair<int, int> src(3, 4);
	cxx14::pair<long, long> dst(src);
	return (int)dst.first;
}

int case_std_interop_second()
{
	std::pair<int, int> src(3, 4);
	cxx14::pair<long, long> dst(src);
	return (int)dst.second;
}

/* 狩猎 FIND-UTILITY-001 原型：explicit tag 移动构造 + 仅拷贝赋值
   （std 对等价真实移动构造 + 拷贝赋值的类型可 swap；本库修复前不可用）。 */
struct ExplicitTagCopyAssign
{
	int value;
	bool moved_from;

	explicit ExplicitTagCopyAssign(int v) : value(v), moved_from(false) {}
	ExplicitTagCopyAssign(const ExplicitTagCopyAssign &o)
	    : value(o.value), moved_from(false)
	{
	}
	ExplicitTagCopyAssign &operator=(const ExplicitTagCopyAssign &o)
	{
		value = o.value;
		moved_from = false;
		return *this;
	}
	explicit ExplicitTagCopyAssign(const cxx14::tag<ExplicitTagCopyAssign> &t)
	    : value(t.get().value), moved_from(false)
	{
		t.get().moved_from = true;
	}
};

} // namespace

/* cxx14 侧同一张用例名表（名字/顺序与 oracle/pair_stdref.cpp 一致）。 */
#define UT_PAIR_CASE(name, expr) { #name, (int)(expr) },
static const UT_PAIR_CASE ut_pair_cases[] = {
	UT_PAIR_CASE(pair_default_first, (case_default_first()))
	UT_PAIR_CASE(pair_two_arg_second, (case_two_arg_second()))
	UT_PAIR_CASE(pair_copy_first, (case_copy_first()))
	UT_PAIR_CASE(pair_convert_first, (case_convert_first()))
	UT_PAIR_CASE(pair_convert_second, (case_convert_second()))
	UT_PAIR_CASE(pair_const_first, (case_const_first()))
	UT_PAIR_CASE(pair_const_copy_second, (case_const_copy_second()))
	UT_PAIR_CASE(pair_ref_read, (case_ref_read()))
	UT_PAIR_CASE(pair_assign_first, (case_assign_first()))
	UT_PAIR_CASE(pair_assign_second, (case_assign_second()))
	UT_PAIR_CASE(pair_conv_assign_second, (case_conv_assign_second()))
	UT_PAIR_CASE(pair_swap_first, (case_swap_first()))
	UT_PAIR_CASE(pair_free_swap_second, (case_free_swap_second()))
	UT_PAIR_CASE(pair_ref_swap_first, (case_ref_swap_first()))
	UT_PAIR_CASE(pair_ref_swap_second, (case_ref_swap_second()))
	UT_PAIR_CASE(pair_ref_assign_first, (case_ref_assign_first()))
	UT_PAIR_CASE(pair_eq_same, (cxx14::pair<int, int>(1, 2) == cxx14::pair<int, int>(1, 2)))
	UT_PAIR_CASE(pair_eq_diff, (cxx14::pair<int, int>(1, 2) == cxx14::pair<int, int>(1, 3)))
	UT_PAIR_CASE(pair_ne, (cxx14::pair<int, int>(1, 2) != cxx14::pair<int, int>(1, 3)))
	UT_PAIR_CASE(pair_lt_first, (cxx14::pair<int, int>(1, 9) < cxx14::pair<int, int>(2, 0)))
	UT_PAIR_CASE(pair_lt_tie_second, (cxx14::pair<int, int>(1, 2) < cxx14::pair<int, int>(1, 3)))
	UT_PAIR_CASE(pair_lt_false, (cxx14::pair<int, int>(1, 2) < cxx14::pair<int, int>(1, 2)))
	UT_PAIR_CASE(pair_gt, (cxx14::pair<int, int>(2, 0) > cxx14::pair<int, int>(1, 9)))
	UT_PAIR_CASE(pair_le, (cxx14::pair<int, int>(1, 2) <= cxx14::pair<int, int>(1, 2)))
	UT_PAIR_CASE(pair_ge_false, (cxx14::pair<int, int>(1, 2) >= cxx14::pair<int, int>(1, 3)))
	UT_PAIR_CASE(pair_get0, (case_get0()))
	UT_PAIR_CASE(pair_get1, (case_get1()))
	UT_PAIR_CASE(pair_tuple_size, (cxx14::tuple_size<cxx14::pair<int, char> >::value))
	UT_PAIR_CASE(pair_element_type_second, (sizeof(cxx14::tuple_element<1, cxx14::pair<int, char> >::type)))
	UT_PAIR_CASE(pair_noncopy_copy, (cxx14::is_copy_constructible<cxx14::pair<NonCopy, int> >::value))
	UT_PAIR_CASE(pair_const_assign, (cxx14::is_assignable<cxx14::pair<const int, int> &, const cxx14::pair<int, int> &>::value))
	UT_PAIR_CASE(pair_conv_expl, (cxx14::is_convertible<cxx14::pair<int, int>, cxx14::pair<Expl, int> >::value))
	UT_PAIR_CASE(pair_conv_impl, (cxx14::is_convertible<cxx14::pair<int, int>, cxx14::pair<long, long> >::value))
	UT_PAIR_CASE(pair_std_interop_first, (case_std_interop_first()))
	UT_PAIR_CASE(pair_std_interop_second, (case_std_interop_second()))
};
#undef UT_PAIR_CASE

/* ------------------------------------------------------------------------- */
/* 1. 双标准 oracle 差分：与 std::pair 逐项一致                              */
/* ------------------------------------------------------------------------- */
TEST(UtilityPair, OracleMatchesStd)
{
	const UT_PAIR_CASE *std_cases = ut_pair_std_cases();
	const int std_count = ut_pair_std_count();
	const int local_count =
	    (int)(sizeof(ut_pair_cases) / sizeof(ut_pair_cases[0]));
	ASSERT_EQ(std_count, local_count) << "两侧用例数不一致";
	for (int i = 0; i < std_count; ++i)
	{
		EXPECT_STREQ(ut_pair_cases[i].name, std_cases[i].name) << "case #" << i;
#if !defined(CXX14_TT_CONSTRUCTIBLE)
		/* 近似档（无 __is_constructible/__is_assignable 内建的旧编译器：GCC 4.4/5.4 等）：
		 * 下面两行两侧都只有登记在口径内的近似/旧参考侧行为 ——
		 *   * pair_const_assign：
		 *     std 侧 libstdc++ ≤5.x 的 pair::operator= 未按 C++14 [pair.assign]
		 *     的 _PCC 约束实现 → 旧参考侧假阳性 1（若参考侧由现代编译器构建则为 0）；
		 *     cxx14 侧 is_assignable 走模板近似，精度随编译器而变（B 类边界）。
		 *   * pair_noncopy_copy（task-140 centos6 实测）：
		 *     GCC 4.4 无 __is_constructible 且无同型源表达式 SFINAE →
		 *     is_copy_constructible<pair<NonCopy,int>> 近似**假阳性** 1
		 *     （g++5.4 为 0；契约 type_traits §2.2 登记的近似边界）。
		 * 这两行在近似档不参与严格等值（参考侧/两侧近似放宽），现代档仍严格等值。 */
		if (std::strcmp(ut_pair_cases[i].name, "pair_const_assign") == 0
		    || std::strcmp(ut_pair_cases[i].name, "pair_noncopy_copy") == 0)
		{
			EXPECT_TRUE(ut_pair_cases[i].value == 0 || ut_pair_cases[i].value == 1);
			continue;
		}
#endif
		EXPECT_EQ(std_cases[i].value, ut_pair_cases[i].value)
		    << "case " << ut_pair_cases[i].name;
	}
}

/* ------------------------------------------------------------------------- */
/* 2. 类型契约：first_type/second_type/first/second、tuple 接口             */
/* ------------------------------------------------------------------------- */
TEST(UtilityPair, TypesAndTupleInterface)
{
	typedef cxx14::pair<int, long> P;
	EXPECT_TRUE((cxx14::is_same<P::first_type, int>::value));
	EXPECT_TRUE((cxx14::is_same<P::second_type, long>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::pair<int, char>::first_type, int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::pair<int, char>::second_type, char>::value));

	P p(1, 2L);
	EXPECT_EQ(1, p.first);
	EXPECT_EQ(2L, p.second);

	/* [pair.astuple] tuple_size / tuple_element / get */
	EXPECT_EQ(2, (int)(cxx14::tuple_size<cxx14::pair<int, long> >::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, cxx14::pair<int, long> >::type,
	                            int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, cxx14::pair<int, long> >::type,
	                            long>::value));
	EXPECT_EQ(1, cxx14::get<0>(p));
	EXPECT_EQ(2L, cxx14::get<1>(p));

	/* 引用元素：get 返回元素自身类型（引用折叠，BUG-UTILITY-001 回归） */
	int x = 3;
	cxx14::pair<int &, int> rp(x, 9);
	int &r0 = cxx14::get<0>(rp);
	EXPECT_TRUE(&r0 == &x);
	r0 = 5;
	EXPECT_EQ(5, x);
	cxx14::get<0>(rp) = 6;
	EXPECT_EQ(6, x);

	/* 引用元素读写穿透 */
	int a = 1;
	long b = 2;
	cxx14::pair<int &, long &> rr(a, b);
	rr.first = 10;
	rr.second = 20;
	EXPECT_EQ(10, a);
	EXPECT_EQ(20L, b);
}

/* ------------------------------------------------------------------------- */
/* 3. 构造族：默认/二参/拷贝/转换（implicit + explicit）/const 成员           */
/* ------------------------------------------------------------------------- */
TEST(UtilityPair, Constructors)
{
	cxx14::pair<int, int> d;
	EXPECT_EQ(0, d.first);
	EXPECT_EQ(0, d.second);

	cxx14::pair<int, long> two(1, 2L);
	EXPECT_EQ(1, two.first);
	EXPECT_EQ(2L, two.second);

	cxx14::pair<int, long> copy(two);
	EXPECT_EQ(1, copy.first);
	EXPECT_EQ(2L, copy.second);

	/* 隐式转换构造：元素可隐式转换 */
	cxx14::pair<int, short> small(5, 6);
	cxx14::pair<long, double> big(small);
	EXPECT_EQ(5L, big.first);
	EXPECT_EQ(6.0, big.second);

	/* explicit 分支：元素构造非 implicit（Expl explicit ctor） */
	cxx14::pair<Expl, int> expl(cxx14::pair<int, int>(7, 8));
	EXPECT_EQ(7, expl.first.value);
	EXPECT_EQ(8, expl.second);

	/* const 元素（map 的 value_type 形态）：可构造/可拷贝，成员只读 */
	cxx14::pair<const int, int> cp(3, 4);
	EXPECT_EQ(3, cp.first);
	EXPECT_EQ(4, cp.second);
	cxx14::pair<const int, int> cp2(cp);
	EXPECT_EQ(3, cp2.first);
	cxx14::pair<const int, double> converted(cxx14::pair<int, int>(9, 10));
	EXPECT_EQ(9, converted.first);
	EXPECT_EQ(10.0, converted.second);
}

/* ------------------------------------------------------------------------- */
/* 4. 赋值：拷贝/转换/返回引用；引用元素赋值（BUG-UTILITY-002 回归）          */
/* ------------------------------------------------------------------------- */
TEST(UtilityPair, Assignment)
{
	cxx14::pair<int, int> a(1, 2);
	cxx14::pair<int, int> b(3, 4);
	cxx14::pair<int, int> &ret = (b = a);
	EXPECT_TRUE(&ret == &b);
	EXPECT_EQ(1, b.first);
	EXPECT_EQ(2, b.second);

	cxx14::pair<int, int> c(0, 0);
	c = cxx14::pair<short, short>(15, 16);
	EXPECT_EQ(15, c.first);
	EXPECT_EQ(16, c.second);

	/* 引用成员赋值 = 写穿所指对象（std 语义）；C++11 起隐式拷贝赋值因引用
	   成员被删除，本库显式声明，BUG-UTILITY-002 回归。 */
	int x = 1, y = 2, z = 10, w = 20;
	cxx14::pair<int &, int &> ra(x, y);
	cxx14::pair<int &, int &> rb(z, w);
	ra = rb;
	EXPECT_EQ(10, x);
	EXPECT_EQ(20, y);
	/* 源对象不受影响 */
	EXPECT_EQ(10, z);
	EXPECT_EQ(20, w);
}

/* ------------------------------------------------------------------------- */
/* 5. swap：成员/非成员、引用元素 swap 语义（BUG-UTILITY-003 回归）           */
/* ------------------------------------------------------------------------- */
TEST(UtilityPair, Swap)
{
	cxx14::pair<int, int> a(1, 2);
	cxx14::pair<int, int> b(3, 4);
	a.swap(b);
	EXPECT_EQ(3, a.first);
	EXPECT_EQ(4, a.second);
	EXPECT_EQ(1, b.first);
	EXPECT_EQ(2, b.second);

	/* 非成员 swap(pair&, pair&)（<utility> 公开面） */
	cxx14::swap(a, b);
	EXPECT_EQ(1, a.first);
	EXPECT_EQ(2, a.second);
	EXPECT_EQ(3, b.first);
	EXPECT_EQ(4, b.second);

	/* 自交换安全 */
	int before_first = a.first;
	a.swap(a);
	EXPECT_EQ(before_first, a.first);
	EXPECT_EQ(2, a.second);

	/* 引用元素：swap 交换所指对象的值，不是交换引用绑定 */
	int x = 1, y = 2, z = 10, w = 20;
	cxx14::pair<int &, int &> ra(x, y);
	cxx14::pair<int &, int &> rb(z, w);
	ra.swap(rb);
	EXPECT_EQ(10, x);
	EXPECT_EQ(20, y);
	EXPECT_EQ(1, z);
	EXPECT_EQ(2, w);
	EXPECT_TRUE(&ra.first == &x); /* 绑定不变 */
}

/* ------------------------------------------------------------------------- */
/* 6. 比较六件套：等值/大小/并列（第二元素）分支                             */
/* ------------------------------------------------------------------------- */
/* FIND-UTILITY-001 交叉回归（依赖 move 模块 has_tag_assign 三档分派）：
   “explicit tag 移动构造 + 仅拷贝赋值”元素 pair 的成员/自由 swap 可用，
   与 std 对等价真实移动类型（移动构造 + 拷贝赋值）的可用性一致。 */
TEST(UtilityPair, SwapExplicitTagCopyAssign)
{
	cxx14::pair<ExplicitTagCopyAssign, int> a(
	    ExplicitTagCopyAssign(1), 10);
	cxx14::pair<ExplicitTagCopyAssign, int> b(
	    ExplicitTagCopyAssign(2), 20);

	a.swap(b);
	EXPECT_EQ(2, a.first.value);
	EXPECT_EQ(20, a.second);
	EXPECT_EQ(1, b.first.value);
	EXPECT_EQ(10, b.second);

	cxx14::swap(a, b);
	EXPECT_EQ(1, a.first.value);
	EXPECT_EQ(10, a.second);
	EXPECT_EQ(2, b.first.value);
	EXPECT_EQ(20, b.second);
}

TEST(UtilityPair, Comparisons)
{
	typedef cxx14::pair<int, int> P;
	const P a(1, 2), b(1, 3), c(2, 0), d(1, 2);

	EXPECT_TRUE(a == d);
	EXPECT_FALSE(a == b);
	EXPECT_TRUE(a != b);
	EXPECT_FALSE(a != d);

	EXPECT_TRUE(a < b);  /* 第一元素相等，比较第二元素 */
	EXPECT_TRUE(a < c);  /* 第一元素更小 */
	EXPECT_FALSE(c < a);
	EXPECT_FALSE(a < d);

	EXPECT_TRUE(c > a);
	EXPECT_FALSE(a > c);
	EXPECT_TRUE(a <= d);
	EXPECT_TRUE(a <= b);
	EXPECT_FALSE(c <= a);
	EXPECT_TRUE(c >= a);
	EXPECT_FALSE(a >= b);
	EXPECT_TRUE(a >= d);

	/* const 元素的 pair 也可比较 */
	EXPECT_TRUE((cxx14::pair<const int, int>(1, 2) ==
	             cxx14::pair<const int, int>(1, 2)));
}

/* ------------------------------------------------------------------------- */
/* 7. SFINAE traits（BUG-UTILITY-007 回归）与登记的已知差异                   */
/* ------------------------------------------------------------------------- */
TEST(UtilityPair, TraitsConstraints)
{
	typedef cxx14::pair<int, int> PII;
	typedef cxx14::pair<NonCopy, int> PNC;
	typedef cxx14::pair<const int, int> PCI;
	typedef cxx14::pair<Expl, int> PEX;

	/* 可拷贝/可赋值：正常 pair 为真 */
	EXPECT_TRUE((cxx14::is_copy_constructible<PII>::value));
	/* is_default_constructible 的精度分档（A-R5-TT-010 修复后实测更新）：
	 *   - 精确档（__is_constructible 内建，CXX14_TT_CONSTRUCTIBLE：GCC10+/Clang/MSVC）；
	 *   - GCC 5+ 表达式 SFINAE 近似档（CXX14_TT_CONSTRUCT_EXPR_SFINAE）；
	 *   - GCC 4.8/4.9 的「new X 默认初始化」探针档
	 *     （CXX14_TT_DEFAULT_CONSTRUCT_PROBE，A-R5-TT-010 新增）；
	 *   以上三档实测 pair<int,int> 均判 1（与 std C++14 一致）。
	 *   - 旧近似档（g++4.4.7 / clang3.4 / clang3.8，无任何探针）：仍是文档化
	 *     假阴性 0（type_traits.hpp 近似原语注释 / 契约 type_traits §2.2 B 类边界；
	 *     task-140/task-161 centos6 实测）。 */
#if defined(CXX14_TT_CONSTRUCTIBLE) \
	|| defined(CXX14_TT_CONSTRUCT_EXPR_SFINAE) \
	|| defined(CXX14_TT_DEFAULT_CONSTRUCT_PROBE)
	EXPECT_TRUE((cxx14::is_default_constructible<PII>::value));
#else
	EXPECT_FALSE((cxx14::is_default_constructible<PII>::value));
#endif
	/* static_cast<bool>：is_assignable 部分特化继承的探针值是匿名 enum（b56fa35），
	 * g++4.4.7+gtest1.8 不能隐式转 AssertionResult（task-161）。 */
	EXPECT_TRUE(static_cast<bool>(
	    (cxx14::is_assignable<PII &, const PII &>::value)));
	EXPECT_TRUE(static_cast<bool>((
	    cxx14::is_assignable<PII &, const cxx14::pair<long, long> &>::value)));

	/* 元素不可拷贝 / const 元素不可赋值（std C++14 _PCC 约束语义）。
	   近似档精度随编译器而变（契约 type_traits §2.2 B 类边界）：
	     - 有 __is_constructible 内建（精确档）或 GCC 5+ 的表达式 SFINAE 近似档
	       → false（g++5.4 / GCC10+ / Clang 实测）；
	     - 无内建也无表达式 SFINAE 的旧近似档（g++4.4.7、g++4.8.5、clang3.4/3.8）
	       → 假阳性 true（矩阵实测；原分档只写了 GCC<5，clang3.4/3.8 与 g++4.8
	       同样落入该档，本轮按能力宏统一）。 */
#if defined(CXX14_TT_CONSTRUCTIBLE) || defined(CXX14_TT_CONSTRUCT_EXPR_SFINAE)
	EXPECT_FALSE((cxx14::is_copy_constructible<PNC>::value));
	EXPECT_FALSE((cxx14::is_assignable<PCI &, const PII &>::value));
	EXPECT_FALSE((cxx14::is_assignable<PCI &, const PCI &>::value));
#else
	/* 旧近似档登记假阳性（type_traits §2.2；centos6/centos7/ubuntu16 矩阵实测） */
	EXPECT_TRUE((cxx14::is_copy_constructible<PNC>::value));
	EXPECT_TRUE(static_cast<bool>(
	    (cxx14::is_assignable<PCI &, const PII &>::value)));
	EXPECT_TRUE(static_cast<bool>(
	    (cxx14::is_assignable<PCI &, const PCI &>::value)));
#endif

	/* 显式转换元素：转换构造不可隐式（explicit 分支） */
	EXPECT_FALSE((cxx14::is_convertible<PII, PEX>::value));
	EXPECT_TRUE((cxx14::is_convertible<PII, cxx14::pair<long, long> >::value));

	/* 已知差异（B 类，C++98 语言边界，见契约文件 §2）：
	   pair<NoDef,int> 默认构造可性 std=0（_PCC 约束）而本库=1
	   （C++98 无法表达函数模板默认实参约束）。std 侧期望由 oracle 参考侧
	   导出 → 两侧期望都写死，差异消失/扩散都会失败。
	   精确档（有 __is_constructible 内建）适用上述差异；近似档（GCC 4.4/5.4，
	   task-137 ubuntu16 实测）两侧都退化：cxx14 近似假阴性=0，std 参考侧值随
	   参考侧编译器/libstdc++ 版本（libstdc++5.4 未应用 LWG2510 时=1，现代=0）。 */
#if defined(CXX14_TT_CONSTRUCTIBLE)
	EXPECT_EQ(0, ut_pair_std_no_def_default_ctor());
	EXPECT_EQ(1, (int)(cxx14::is_default_constructible<cxx14::pair<NoDef, int> >::value));
#else
	{
		const int std_no_def_ctor = ut_pair_std_no_def_default_ctor();
		EXPECT_TRUE(std_no_def_ctor == 0 || std_no_def_ctor == 1);
#if defined(CXX14_TT_CONSTRUCT_EXPR_SFINAE) \
	|| defined(CXX14_TT_DEFAULT_CONSTRUCT_PROBE)
		/* GCC 4.8+ 近似档（本轮 A-R5-TT-010 探针生效）：pair<NoDef,int> 判 1，
		   与契约登记的「cxx14 侧 = 1、std 侧 0/1（随参考侧 libstdc++ LWG2510
		   前后）」一致（g++4.8.5 / g++5.4 矩阵实测）。 */
		EXPECT_EQ(1, (int)(cxx14::is_default_constructible<cxx14::pair<NoDef, int> >::value))
		    << "GCC 4.8+ 近似档：cxx14 侧为契约登记差异值 1";
#else
		/* 旧近似档（g++4.4.7 / clang3.4 / clang3.8）：登记假阴性 0（与修复前一致）。 */
		EXPECT_EQ(0, (int)(cxx14::is_default_constructible<cxx14::pair<NoDef, int> >::value))
		    << "旧近似档 cxx14 侧为登记假阴性（type_traits §2.2）";
#endif
	}
#endif
}

/* ------------------------------------------------------------------------- */
/* 8. 边界：pair<const K,V>、元素为 pair 的嵌套、零大小元素                  */
/* ------------------------------------------------------------------------- */
TEST(UtilityPair, Boundaries)
{
	/* map::value_type 形态的移动/拷贝 */
	typedef cxx14::pair<const int, int> ValueType;
	ValueType v(1, 2);
	ValueType v2(v);
	EXPECT_EQ(1, v2.first);
	EXPECT_EQ(2, v2.second);

	/* 嵌套 pair */
	cxx14::pair<cxx14::pair<int, int>, int> nested(cxx14::pair<int, int>(1, 2), 3);
	EXPECT_EQ(1, nested.first.first);
	EXPECT_EQ(2, nested.first.second);
	EXPECT_EQ(3, nested.second);
	EXPECT_EQ(3, cxx14::get<1>(nested));
	EXPECT_EQ(1, cxx14::get<0>(nested).first);

	/* 空类元素（sizeof 为 1，值语义仍正确） */
	cxx14::pair<Empty, int> ep;
	EXPECT_EQ(0, ep.second);
}
