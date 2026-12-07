/* ===========================================================================
 * A-009：packaged_task / async 支持成员数据指针（PMD）
 *
 * INVOKE(PMD, obj) 返回 _Res&；result_of<PMD(Obj*)> 现为 _Res&（A-009 修复）。
 * =========================================================================== */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

namespace
{

struct PmdTarget
{
	int data;

	PmdTarget() : data(0) {}
};

} // namespace

TEST(ConcurrencyPmd, PackagedTaskStoresPmd)
{
	PmdTarget obj;
	obj.data = 42;

	cxx14::packaged_task<int(PmdTarget *)> task(&PmdTarget::data);
	cxx14::future<int> f = task.get_future();
	task(&obj);
	EXPECT_EQ(42, f.get());
}

TEST(ConcurrencyPmd, AsyncWithPmdReturnsReference)
{
	PmdTarget obj;
	obj.data = 7;

	cxx14::future<int &> f =
		cxx14::async(cxx14::launch::async, &PmdTarget::data, &obj);
	int &r = f.get();
	EXPECT_EQ(&obj.data, &r);
	r = 9;
	EXPECT_EQ(9, obj.data);
}
