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
 *
 * 编译器门控（task-214）：MSVC 与真老 GCC（<5，如 4.4.7）无法可靠地对“成员指针
 * 未求值调用表达式”做 SFINAE，function.hpp 回退 v6 等价保守探针（is_constructible
 * 为宽松近似，B 类编译期边界）。此时严格拒绝矩阵在本 TU 中不做断言（只验证
 * 可编译 + 正确侧/既有行为），现代编译器（GCC>=5 / clang）走精确探针做全部断言。
 * =========================================================================== */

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

/* 未绑定对象的 PMF：两种容器形态都必须 false（修复前误报 true）。
 * 老编译器（MSVC / GCC<5）为 v6 等价宽松近似，此处不做断言。 */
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

/* 非对象类别（int）→ false（修复前 pmd 形态会在返回类型里硬错）。 */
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

/* ---------------------------------------------------------------------------
 * A-FUNCTIONAL-W2-002 残缺陷回归（functional-hunter 独立复核的 4 类误报）
 *
 * 根因：旧探针取 `cxx14::invoke(PMF, 形参...)`，但 invoke 的 C++98 通用成员
 * 函数指针前转重载对**任意实参个数**均声明良构，且对象门控 remove_cv 丢 cv、
 * 参数类型未校验 → 4 类残例仍误报 true 且实际构造在库内深处硬错。
 * 修复：form 1/3 的 n 元探针改为**直接成员访问调用表达式**
 *   PMF: (对象表达式 .* declval<PMF&>())(declval<其余形参>()...)
 *   PMD: (对象表达式 .* declval<PMD&>())
 * 对象 cv、成员指针 cv 与实参可转换性全部由表达式本身判定。
 * ------------------------------------------------------------------------- */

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
