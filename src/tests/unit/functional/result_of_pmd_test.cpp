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
