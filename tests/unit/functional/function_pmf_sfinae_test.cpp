/* function 构造的 Lvalue-Callable 约束：未绑定对象的成员函数指针（PMF）应为 false
 * （B 类编译期边界）。MSVC 与 GCC<5（如 4.4.7）无法可靠地对“成员指针未求值调用
 * 表达式”做 SFINAE，function.hpp 回退保守探针（is_constructible 宽松近似），
 * 此时严格拒绝矩阵不做断言，只验证可编译与正确侧行为。 */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <string>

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

/* 未绑定对象的 PMF：两种容器形态都必须 false；老编译器保守近似，此处不做断言。 */
#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
TEST(FunctionPmfSfinae, UnboundPmfRejected)
{
	EXPECT_FALSE(static_cast<bool>(
		(cxx14::is_constructible<cxx14::function<int()>, int (C::*)()>::value)));
	EXPECT_FALSE(static_cast<bool>(
		(cxx14::is_constructible<cxx14::function<int(int)>, int (C::*)(int)>::value)));
	EXPECT_FALSE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int()>,
										 int (C::*)() const>::value)));
	EXPECT_FALSE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int()>,
										 int (C::*)() volatile>::value)));
	/* 对象实参个数/类型不匹配（PMF 需要对象 + 自己的形参）。 */
	EXPECT_FALSE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(int)>,
										 int (C::*)()>::value)));
	EXPECT_FALSE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(C&)>,
										 int (C::*)(int)>::value)));
	/* 对象存在但成员函数元数与 function 形参不匹配（对象 + 形参个数不吻合）。 */
	EXPECT_FALSE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(C&, int)>,
										 int (C::*)()>::value)));
	EXPECT_FALSE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(C&, int)>,
										 int C::*>::value)));
}
#endif // !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE

/* 正确侧：对象作为 function 的第一个形参（引用/指针）必须保持 true。 */
TEST(FunctionPmfSfinae, BoundPmfAccepted)
{
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(C&)>,
										int (C::*)()>::value)));
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(C&, int)>,
										int (C::*)(int)>::value)));
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(C*, int)>,
										int (C::*)(int)>::value)));
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(const C&)>,
										int (C::*)() const>::value)));
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(C&)>,
										int (C::*)() volatile>::value)));
	/* 成员数据指针同样按对象形态判定。 */
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(C&)>,
										int C::*>::value)));
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(C*)>,
										int C::*>::value)));
}

/* 非对象类别（int）→ false。 */
TEST(FunctionPmfSfinae, NonObjectCategoryRejected)
{
	EXPECT_FALSE(static_cast<bool>(
		(cxx14::is_constructible<cxx14::function<int(int)>, int C::*>::value)));
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(C&)>,
										int C::*>::value)));
}

/* reference_wrapper<PMF>：未绑定对象 → false；带对象 → true。 */
TEST(FunctionPmfSfinae, ReferenceWrapperPmf)
{
	typedef cxx14::reference_wrapper<int (C::*)()> PmfRef;
	EXPECT_FALSE(static_cast<bool>(
		(cxx14::is_constructible<cxx14::function<int()>, PmfRef>::value)));
	EXPECT_TRUE(static_cast<bool>(
		(cxx14::is_constructible<cxx14::function<int(C&)>, PmfRef>::value)));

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
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(int)>,
										int (*)(int)>::value)));
	EXPECT_TRUE(static_cast<bool>(
		(cxx14::is_constructible<cxx14::function<int(int)>, Fun1>::value)));
	EXPECT_FALSE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(int)>,
										 NotCallable>::value)));
	EXPECT_FALSE(static_cast<bool>(
		(cxx14::is_constructible<cxx14::function<int(int)>, int>::value)));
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

namespace
{

struct CV
{
	int m;

	CV() : m(0) {}

	int f() { return 1; }
	int cf() const { return 2; }
	int vf() volatile { return 3; }
	int cvf() const volatile { return 4; }
};

} // namespace

/* 4 类残例：必须与 std C++14 一致地 false（老编译器保守近似，跳过）。 */
#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
TEST(FunctionPmfSfinae, ResidualApproximationsRejected)
{
	/* 实参类型不可转换（std::string -> int）。 */
	EXPECT_FALSE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(C&, std::string)>,
										 int (C::*)(int)>::value)));
	/* const 对象 + 非 const 成员函数。 */
	EXPECT_FALSE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(const C&)>,
										 int (C::*)()>::value)));
	/* const 指针指向物 + 非 const 成员函数。 */
	EXPECT_FALSE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(const C*, int)>,
										 int (C::*)(int)>::value)));
	/* 指针对象 + 不可转换实参。 */
	EXPECT_FALSE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(C*, std::string)>,
										 int (C::*)(int)>::value)));
	/* 无对象 / 非对象类别（同族兜底）。 */
	EXPECT_FALSE(static_cast<bool>(
		(cxx14::is_constructible<cxx14::function<int(std::string)>, int (C::*)(int)>::value)));
	EXPECT_FALSE(static_cast<bool>(
		(cxx14::is_constructible<cxx14::function<int(int)>, int C::*>::value)));
	EXPECT_FALSE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(C*, int)>,
										 int C::*>::value)));
}
#endif // !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE

/* 残例同族的正确侧：必须保持 true。 */
TEST(FunctionPmfSfinae, ResidualCorrectSidesAccepted)
{
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(C&, int)>,
										int (C::*)(int)>::value)));
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(C*, int)>,
										int (C::*)(int)>::value)));
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(C&)>,
										int C::*>::value)));
	/* 可转换实参（std::string 形参 ← 同类型实参）。 */
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(C&, std::string)>,
										int (C::*)(std::string)>::value)));
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(C&)>,
										int (C::*)(std::string)>::value ==
				 false))); /* 缺 string 实参 → 拒绝 */
}

/* cv 兼容矩阵 × 对象形态（对象 / 指针 / refwrap）。
 * 老编译器（MSVC / GCC<5）门控保守探针不校验 cv（宽松近似），跳过。 */
#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
TEST(FunctionPmfSfinae, CvCompatibilityMatrix)
{
	/* 非 const 成员函数：const 对象/指向 const 的指针/refwrap<const> → false。 */
	EXPECT_FALSE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(const CV&)>,
										 int (CV::*)()>::value)));
	EXPECT_FALSE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(const CV*)>,
										 int (CV::*)()>::value)));
	EXPECT_FALSE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(const CV&)>,
										 int (CV::*)() volatile>::value)));
	/* const 成员函数：非 const 对象 / 指针 / refwrap 均可。 */
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(CV&)>,
										int (CV::*)() const>::value)));
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(const CV&)>,
										int (CV::*)() const>::value)));
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(CV*)>,
										int (CV::*)() const>::value)));
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(const CV*)>,
										int (CV::*)() const>::value)));
	/* volatile：volatile 对象 + volatile 成员 ✓；非 volatile 对象 + volatile 成员 ✓；
	 * volatile 对象 + 非 volatile 成员 ✗。 */
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(volatile CV&)>,
										int (CV::*)() volatile>::value)));
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(CV&)>,
										int (CV::*)() volatile>::value)));
	EXPECT_FALSE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(volatile CV&)>,
										 int (CV::*)()>::value)));
	/* const volatile 成员函数：四种对象形态均可调用。 */
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(CV&)>,
										int (CV::*)() const volatile>::value)));
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(const CV&)>,
										int (CV::*)() const volatile>::value)));
	EXPECT_TRUE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(volatile CV&)>,
										int (CV::*)() const volatile>::value)));
	/* reference_wrapper 对象形态（form 3）。 */
	typedef cxx14::reference_wrapper<int (CV::*)()> RwPmf;
	typedef cxx14::reference_wrapper<int (CV::*)() const> RwPmfC;
	EXPECT_TRUE(static_cast<bool>(
		(cxx14::is_constructible<cxx14::function<int(CV&)>, RwPmf>::value)));
	EXPECT_TRUE(static_cast<bool>(
		(cxx14::is_constructible<cxx14::function<int(const CV&)>, RwPmfC>::value)));
	EXPECT_FALSE(static_cast<bool>(
		(cxx14::is_constructible<cxx14::function<int(const CV&)>, RwPmf>::value)));
	EXPECT_FALSE(static_cast<bool>(
		(cxx14::is_constructible<cxx14::function<int(const CV*, int)>, RwPmfC>::value)));
}

#endif // !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE

/* 残例实际构造：干净拒绝（is_constructible=false；诊断在约束层）。
 * 老编译器保守近似，跳过。 */
#if !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
TEST(FunctionPmfSfinae, ResidualCleanRejection)
{
	EXPECT_FALSE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(const C&)>,
										 int (C::*)()>::value)));
	EXPECT_FALSE(static_cast<bool>((cxx14::is_constructible<cxx14::function<int(C&, std::string)>,
										 int (C::*)(int)>::value)));
}
#endif // !CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
