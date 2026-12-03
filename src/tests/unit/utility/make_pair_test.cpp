/* ===========================================================================
 * utility 契约测试：make_pair（[pairs] 20.3 / [utility] 20.2）。
 *
 * 契约：
 *   - C++14 make_pair 按值形参 → 数组/函数/顶层 cv 自动 decay；
 *   - 返回 pair<decay_and_strip<T1>, decay_and_strip<T2>>，reference_wrapper<T>
 *     解包为 T&（C++14 语义，修正 GCC 6.4 C++98 分支不剥的偏离，
 *     BUG-UTILITY-006 回归）。
 * 类型契约用“模板实参推导探测函数”验证（C++98 无 decltype）：把结果传给
 * `template<class T1,class T2> int f(cxx14::pair<T1,T2>)`，从实参**精确**推导
 * 元素类型，再断言 T1/T2 是否为期望类型（不经隐式转换）。
 * 双标准差分：oracle/make_pair_stdref.cpp（C++14 std::make_pair）。
 * =========================================================================== */

#include <cxx14/functional/functional.hpp>
#include <cxx14/utility/utility.hpp>

#include <gtest/gtest.h>

#include "make_pair_cases.hpp"

namespace
{

int g_array[3] = {10, 20, 30};

int fn(int v) { return v + 1; }

/* 精确类型探测（推导自 pair 实参，不做转换）。 */
template <typename T1, typename T2>
int first_type_is_int_ref(cxx14::pair<T1, T2>)
{
	return cxx14::is_same<T1, int &>::value ? 1 : 0;
}

template <typename T1, typename T2>
int first_type_is_int_ptr(cxx14::pair<T1, T2>)
{
	return cxx14::is_same<T1, int *>::value ? 1 : 0;
}

template <typename T1, typename T2>
int first_type_is_fn_ptr(cxx14::pair<T1, T2>)
{
	return cxx14::is_same<T1, int (*)(int)>::value ? 1 : 0;
}

template <typename T1, typename T2>
int first_type_is_const_int_ref(cxx14::pair<T1, T2>)
{
	return cxx14::is_same<T1, const int &>::value ? 1 : 0;
}

template <typename T1, typename T2>
int first_type_is_plain_int(cxx14::pair<T1, T2>)
{
	return cxx14::is_same<T1, int>::value ? 1 : 0;
}

int case_ref_first_is_int_ref()
{
	int x = 42;
	return first_type_is_int_ref(cxx14::make_pair(cxx14::ref(x), 1));
}

int case_cref_first_is_const_ref()
{
	int x = 42;
	return first_type_is_const_int_ref(cxx14::make_pair(cxx14::cref(x), 1));
}

int case_array_decay()
{
	return first_type_is_int_ptr(cxx14::make_pair(g_array, 1));
}

int case_function_decay()
{
	return first_type_is_fn_ptr(cxx14::make_pair(fn, 1));
}

int case_const_decay()
{
	int const ci = 5;
	return first_type_is_plain_int(cxx14::make_pair(ci, 1));
}

int case_ref_write_through()
{
	int x = 42;
	cxx14::pair<int &, int> p = cxx14::make_pair(cxx14::ref(x), 1);
	p.first = 77;
	return x;
}

int case_ref_value()
{
	int x = 42;
	return cxx14::make_pair(cxx14::ref(x), 1).first;
}

int case_plain_values()
{
	cxx14::pair<int, long> p = cxx14::make_pair(3, 4L);
	return p.first + (int)p.second;
}

} // namespace

#define UT_MAKE_PAIR_CASE(name, expr) { #name, (int)(expr) },
static const UT_MAKE_PAIR_CASE ut_make_pair_cases[] = {
	UT_MAKE_PAIR_CASE(ref_first_is_int_ref, (case_ref_first_is_int_ref()))
	UT_MAKE_PAIR_CASE(cref_first_is_const_ref, (case_cref_first_is_const_ref()))
	UT_MAKE_PAIR_CASE(array_decay, (case_array_decay()))
	UT_MAKE_PAIR_CASE(function_decay, (case_function_decay()))
	UT_MAKE_PAIR_CASE(const_decay, (case_const_decay()))
	UT_MAKE_PAIR_CASE(ref_write_through, (case_ref_write_through()))
	UT_MAKE_PAIR_CASE(ref_value, (case_ref_value()))
	UT_MAKE_PAIR_CASE(plain_values, (case_plain_values()))
};
#undef UT_MAKE_PAIR_CASE

/* ------------------------------------------------------------------------- */
/* 1. oracle 差分：与 std::make_pair 一致                                    */
/* ------------------------------------------------------------------------- */
TEST(UtilityMakePair, OracleMatchesStd)
{
	const UT_MAKE_PAIR_CASE *std_cases = ut_make_pair_std_cases();
	const int std_count = ut_make_pair_std_count();
	const int local_count =
	    (int)(sizeof(ut_make_pair_cases) / sizeof(ut_make_pair_cases[0]));
	ASSERT_EQ(std_count, local_count) << "两侧用例数不一致";
	for (int i = 0; i < std_count; ++i)
	{
		EXPECT_STREQ(ut_make_pair_cases[i].name, std_cases[i].name) << "case #" << i;
		EXPECT_EQ(std_cases[i].value, ut_make_pair_cases[i].value)
		    << "case " << ut_make_pair_cases[i].name;
	}
}

/* ------------------------------------------------------------------------- */
/* 2. decay：数组/函数/顶层 cv 按值形参退化                                  */
/* ------------------------------------------------------------------------- */
TEST(UtilityMakePair, DecayArrayFunctionConst)
{
	cxx14::pair<int *, int> ap = cxx14::make_pair(g_array, 1);
	EXPECT_TRUE(ap.first == &g_array[0]);
	EXPECT_EQ(10, *ap.first);
	EXPECT_EQ(1, ap.second);

	cxx14::pair<int (*)(int), int> fp = cxx14::make_pair(fn, 2);
	EXPECT_EQ(3, fp.first(2));
	EXPECT_EQ(2, fp.second);

	int const ci = 5;
	cxx14::pair<int, int> cp = cxx14::make_pair(ci, 6);
	EXPECT_EQ(5, cp.first);
	EXPECT_EQ(6, cp.second);
}

/* ------------------------------------------------------------------------- */
/* 3. reference_wrapper 解包成 T&（BUG-UTILITY-006 回归）                    */
/* ------------------------------------------------------------------------- */
TEST(UtilityMakePair, ReferenceWrapperStrip)
{
	int x = 42;
	cxx14::pair<int &, int> rp = cxx14::make_pair(cxx14::ref(x), 1);
	EXPECT_EQ(42, rp.first);
	rp.first = 77;
	EXPECT_EQ(77, x);

	int y = 9;
	cxx14::pair<const int &, int> crp = cxx14::make_pair(cxx14::cref(y), 2);
	EXPECT_EQ(9, crp.first);
	EXPECT_EQ(2, crp.second);
}

/* ------------------------------------------------------------------------- */
/* 4. 引用与值混合的元素类型：解包只作用于 reference_wrapper，其余按值 decay */
/* ------------------------------------------------------------------------- */
TEST(UtilityMakePair, MixedElementTypes)
{
	int x = 1;
	long y = 2L;
	cxx14::pair<int &, long> p = cxx14::make_pair(cxx14::ref(x), y);
	EXPECT_EQ(1, p.first);
	EXPECT_EQ(2L, p.second);
	p.first = 11;
	EXPECT_EQ(11, x);
	EXPECT_EQ(2L, y); /* 值元素是副本，不随源变化 */
}
