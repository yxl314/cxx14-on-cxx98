/* ===========================================================================
 * utility 模块双标准 oracle 差分 —— make_pair 的 **std:: 参考侧（C++14）**。
 * 参考侧只允许 include 标准库头与本 oracle 目录内资产。
 * =========================================================================== */

#include <functional>
#include <type_traits>
#include <utility>

#include "make_pair_cases.hpp"

namespace
{

int g_array[3] = {10, 20, 30};

int fn(int v) { return v + 1; }

struct Wrapper
{
	int value;
};

/* 精确类型探测：从实参推导 pair 的模板实参（C++98 无 decltype 的等价手法）。 */
template <typename T1, typename T2>
int first_type_is_int_ref(std::pair<T1, T2>)
{
	return std::is_same<T1, int &>::value ? 1 : 0;
}

template <typename T1, typename T2>
int first_type_is_int_ptr(std::pair<T1, T2>)
{
	return std::is_same<T1, int *>::value ? 1 : 0;
}

template <typename T1, typename T2>
int first_type_is_fn_ptr(std::pair<T1, T2>)
{
	return std::is_same<T1, int (*)(int)>::value ? 1 : 0;
}

template <typename T1, typename T2>
int first_type_is_const_int_ref(std::pair<T1, T2>)
{
	return std::is_same<T1, const int &>::value ? 1 : 0;
}

template <typename T1, typename T2>
int first_type_is_plain_int(std::pair<T1, T2>)
{
	return std::is_same<T1, int>::value ? 1 : 0;
}

int case_ref_first_is_int_ref()
{
	int x = 42;
	return first_type_is_int_ref(std::make_pair(std::ref(x), 1));
}

int case_cref_first_is_const_ref()
{
	int x = 42;
	return first_type_is_const_int_ref(std::make_pair(std::cref(x), 1));
}

int case_array_decay()
{
	return first_type_is_int_ptr(std::make_pair(g_array, 1));
}

int case_function_decay()
{
	return first_type_is_fn_ptr(std::make_pair(fn, 1));
}

int case_const_decay()
{
	int const ci = 5;
	return first_type_is_plain_int(std::make_pair(ci, 1));
}

int case_ref_write_through()
{
	int x = 42;
	std::pair<int &, int> p = std::make_pair(std::ref(x), 1);
	p.first = 77;
	return x;
}

int case_ref_value()
{
	int x = 42;
	return std::make_pair(std::ref(x), 1).first;
}

int case_plain_values()
{
	std::pair<int, long> p = std::make_pair(3, 4L);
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

extern "C" const UT_MAKE_PAIR_CASE *ut_make_pair_std_cases(void)
{
	return ut_make_pair_cases;
}

extern "C" int ut_make_pair_std_count(void)
{
	return (int)(sizeof(ut_make_pair_cases) / sizeof(ut_make_pair_cases[0]));
}
