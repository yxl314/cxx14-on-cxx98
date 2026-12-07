/* ===========================================================================
 * A-009/A-010：成员数据指针（PMD）的 result_of / reference_wrapper 可调用性
 *
 * C++14 [func.require]/1 INVOKE 语义：INVOKE(PMD, obj) 结果为 _Res&。
 * 修复前：_Weak_result_type_impl 缺 `_Res _Class::*` 特化 → result_of 无 type
 * 且 reference_wrapper<PMD> 的 operator() 返回 void 而函数体 return int& 硬错。
 * =========================================================================== */
#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

namespace
{

struct PmdHost
{
	int data;

	PmdHost() : data(0) {}
};

struct PmdDerived : PmdHost
{
};

} // namespace

TEST(FunctionalResultOfPmd, MemberDataPointerWeakResultType)
{
	namespace fc = cxx14::detail::functional;
	typedef int PmdHost::*pmd;
	typedef fc::result_of<pmd(PmdHost *)> ptr_result;
	typedef fc::result_of<pmd(PmdHost &)> ref_result;
	typedef fc::result_of<cxx14::reference_wrapper<pmd>(PmdHost *)> wrap_result;

	EXPECT_TRUE((cxx14::is_same<ptr_result::type, int &>::value));
	EXPECT_TRUE((cxx14::is_same<ref_result::type, int &>::value));
	EXPECT_TRUE((cxx14::is_same<wrap_result::type, int &>::value));
	EXPECT_TRUE((fc::_Weak_has<pmd>::value));
}

TEST(FunctionalResultOfPmd, ReferenceWrapperInvokesPmd)
{
	PmdHost host;
	int PmdHost::*pmd = &PmdHost::data;
	cxx14::reference_wrapper<int PmdHost::*> wrap = cxx14::ref(pmd);

	int &r = wrap(host); /* 引用语义：直接写回对象 */
	r = 42;
	EXPECT_EQ(42, host.data);
	EXPECT_EQ(&host.data, &wrap(host));
}

/* A-010 返工（v7.6.1）：operator() 返回类型必须随**对象实参 cv** 变化
 * （C++14 [func.require]/1；独立复验抓出的 const 4 形态缺口）。 */
TEST(FunctionalResultOfPmd, ConstObjectReferenceWrapper)
{
	PmdHost host;
	const PmdHost &chost = host;
	PmdHost *p = &host;
	const PmdHost *cp = &host;
	int PmdHost::*pmd = &PmdHost::data;

	/* 非 const 对象 → int&（可写回） */
	int &r1 = cxx14::ref(pmd)(host);
	int &r2 = cxx14::ref(pmd)(p);
	(void)r2;
	r1 = 11;
	EXPECT_EQ(11, host.data);

	/* const 对象/指向 const 的指针 → const int&（只读绑定；写回需 const_cast） */
	const int &c1 = cxx14::ref(pmd)(chost);
	const int &c2 = cxx14::ref(pmd)(cp);
	const int &c3 = cxx14::cref(pmd)(chost);
	const int &c4 = cxx14::cref(pmd)(cp);
	EXPECT_EQ(11, c1);
	EXPECT_EQ(11, c2);
	EXPECT_EQ(11, c3);
	EXPECT_EQ(11, c4);

	/* 派生对象保持对象 cv（非 const → int&） */
	PmdDerived d;
	int &r3 = cxx14::ref(pmd)(d);
	r3 = 13;
	EXPECT_EQ(13, d.data);

	/* 指向 const 成员的 PMD → 恒 const 引用 */
	const int PmdHost::*cpmd = &PmdHost::data;
	const int &c5 = cxx14::ref(cpmd)(host);
	EXPECT_EQ(11, c5);
}
