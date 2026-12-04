/* ===========================================================================
 * function 构造模板 Lvalue-Callable 约束：未绑定对象的成员函数指针（PMF）
 * 回归（A-FUNCTIONAL-W2-001 修复）
 *
 * 缺陷：`is_constructible<function<int()>, int (C::*)()>` 误报 true（std C++14
 * 为 false）；实际构造在 mem_fn/invoke 深处硬错，而不是在约束层干净拒绝。
 * 根因：旧探针用 `mem_fn(declval<_U&>())(args...)` 作未求值上下文判断，但
 * _Mem_fn::operator() 在 C++98 下无 SFINAE 约束 → 对任意 PMF 恒良构。
 * 修复：探针改为真实 INVOKE 形态 `invoke(成员指针, 形参类型...)` + 对象类别门控。
 *
 * 黑盒：只 include 伞头 <cxx14/cxx14.hpp>。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

namespace
{

struct C
{
	int m;

	C() : m(5) {}

	int f0() { return 1; }
	int f1(int x) { return x; }
	int cf() const { return 2; }
	int vf() volatile { return 3; }
};

struct Fun1
{
	typedef int result_type;
	int operator()(int x) const { return x + 1; }
};

struct NotCallable
{
};

} // namespace

/* 未绑定对象的 PMF：两种容器形态都必须 false（修复前误报 true）。 */
TEST(FunctionPmfSfinae, UnboundPmfRejected)
{
	EXPECT_FALSE(
		(cxx14::is_constructible<cxx14::function<int()>, int (C::*)()>::value));
	EXPECT_FALSE(
		(cxx14::is_constructible<cxx14::function<int(int)>, int (C::*)(int)>::value));
	EXPECT_FALSE((cxx14::is_constructible<cxx14::function<int()>,
										 int (C::*)() const>::value));
	EXPECT_FALSE((cxx14::is_constructible<cxx14::function<int()>,
										 int (C::*)() volatile>::value));
	/* 对象实参个数/类型不匹配（PMF 需要对象 + 自己的形参）。 */
	EXPECT_FALSE((cxx14::is_constructible<cxx14::function<int(int)>,
										 int (C::*)()>::value));
	EXPECT_FALSE((cxx14::is_constructible<cxx14::function<int(C&)>,
										 int (C::*)(int)>::value));
	/* 对象存在但成员函数元数与 function 形参不匹配（对象 + 形参个数不吻合）。 */
	EXPECT_FALSE((cxx14::is_constructible<cxx14::function<int(C&, int)>,
										 int (C::*)()>::value));
	EXPECT_FALSE((cxx14::is_constructible<cxx14::function<int(C&, int)>,
										 int C::*>::value));
}

/* 正确侧：对象作为 function 的第一个形参（引用/指针）必须保持 true。 */
TEST(FunctionPmfSfinae, BoundPmfAccepted)
{
	EXPECT_TRUE((cxx14::is_constructible<cxx14::function<int(C&)>,
										int (C::*)()>::value));
	EXPECT_TRUE((cxx14::is_constructible<cxx14::function<int(C&, int)>,
										int (C::*)(int)>::value));
	EXPECT_TRUE((cxx14::is_constructible<cxx14::function<int(C*, int)>,
										int (C::*)(int)>::value));
	EXPECT_TRUE((cxx14::is_constructible<cxx14::function<int(const C&)>,
										int (C::*)() const>::value));
	EXPECT_TRUE((cxx14::is_constructible<cxx14::function<int(C&)>,
										int (C::*)() volatile>::value));
	/* 成员数据指针同样按对象形态判定。 */
	EXPECT_TRUE((cxx14::is_constructible<cxx14::function<int(C&)>,
										int C::*>::value));
	EXPECT_TRUE((cxx14::is_constructible<cxx14::function<int(C*)>,
										int C::*>::value));
}

/* 非对象类别（int）→ false（修复前 pmd 形态会在返回类型里硬错）。 */
TEST(FunctionPmfSfinae, NonObjectCategoryRejected)
{
	EXPECT_FALSE(
		(cxx14::is_constructible<cxx14::function<int(int)>, int C::*>::value));
	EXPECT_TRUE((cxx14::is_constructible<cxx14::function<int(C&)>,
										int C::*>::value));
}

/* reference_wrapper<PMF>：未绑定对象 → false；带对象 → true。 */
TEST(FunctionPmfSfinae, ReferenceWrapperPmf)
{
	typedef cxx14::reference_wrapper<int (C::*)()> PmfRef;
	EXPECT_FALSE(
		(cxx14::is_constructible<cxx14::function<int()>, PmfRef>::value));
	EXPECT_TRUE(
		(cxx14::is_constructible<cxx14::function<int(C&)>, PmfRef>::value));

	/* 实际构造 + 调用（wrapper 包 PMF 语义）。 */
	int (C::*pmf)() = &C::f0;
	PmfRef wrap = cxx14::ref(pmf);
	cxx14::function<int(C&)> fn(wrap);
	C c;
	EXPECT_EQ(1, fn(c));
}

/* 非成员/函数对象/不可调用体：既有行为保持。 */
TEST(FunctionPmfSfinae, OtherCallablesUnchanged)
{
	EXPECT_TRUE((cxx14::is_constructible<cxx14::function<int(int)>,
										int (*)(int)>::value));
	EXPECT_TRUE(
		(cxx14::is_constructible<cxx14::function<int(int)>, Fun1>::value));
	EXPECT_FALSE((cxx14::is_constructible<cxx14::function<int(int)>,
										 NotCallable>::value));
	EXPECT_FALSE(
		(cxx14::is_constructible<cxx14::function<int(int)>, int>::value));
}

/* 带对象实参的实际构造 + 调用（引用/指针/成员数据/const 成员）。 */
TEST(FunctionPmfSfinae, BoundPmfRuntime)
{
	C c;
	cxx14::function<int(C&)> f0(&C::f0);
	EXPECT_EQ(1, f0(c));

	cxx14::function<int(C*, int)> f1(&C::f1);
	EXPECT_EQ(7, f1(&c, 7));

	cxx14::function<int&(C&)> data(&C::m);
	EXPECT_EQ(5, data(c));
	data(c) = 9; /* 返回 int&：可写回对象 */
	EXPECT_EQ(9, c.m);

	cxx14::function<int(const C&)> cf(&C::cf);
	const C &cc = c;
	EXPECT_EQ(2, cf(cc));
}
