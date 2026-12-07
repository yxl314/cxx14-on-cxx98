/* ===========================================================================
 * utility 模块双标准 oracle 差分 —— **std:: 参考侧（C++14 编译）**。
 *
 * 与 pair_test.cpp 配对：两侧按同一用例名表求值，运行期逐项比对。
 * 参考侧只允许 include 标准库头与本 oracle 目录内资产，禁止 include
 * <cxx14/...>（否则差分退化成自我比较）。
 * =========================================================================== */

#include <type_traits>
#include <utility>

#include "pair_cases.hpp"

namespace
{

struct NoDef
{
	NoDef(int) {}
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
	explicit Expl(int) {}
};

/* 逐用例的求值函数：每例独立作用域，避免临时量泄漏/副作用串扰。 */
int case_default_first()
{
	std::pair<int, int> p;
	return p.first;
}

int case_two_arg_second()
{
	return std::pair<int, int>(11, 22).second;
}

int case_copy_first()
{
	std::pair<int, int> src(7, 8);
	std::pair<int, int> dst(src);
	return dst.first;
}

int case_convert_first()
{
	std::pair<int, short> src(5, static_cast<short>(6));
	std::pair<long, double> dst(src);
	return (int)dst.first;
}

int case_convert_second()
{
	std::pair<int, short> src(5, static_cast<short>(6));
	std::pair<long, double> dst(src);
	return (int)dst.second;
}

int case_const_first()
{
	std::pair<const int, int> p(3, 4);
	return p.first;
}

int case_const_copy_second()
{
	std::pair<const int, int> src(3, 9);
	std::pair<const int, int> dst(src);
	return dst.second;
}

int case_ref_read()
{
	int x = 42;
	std::pair<int &, int &> p(x, x);
	return p.first;
}

int case_assign_first()
{
	std::pair<int, int> dst(1, 2);
	dst = std::pair<int, int>(13, 14);
	return dst.first;
}

int case_assign_second()
{
	std::pair<int, int> dst(1, 2);
	dst = std::pair<int, int>(13, 14);
	return dst.second;
}

int case_conv_assign_second()
{
	std::pair<int, int> dst(1, 2);
	dst = std::pair<short, short>(static_cast<short>(15), static_cast<short>(16));
	return dst.second;
}

int case_swap_first()
{
	std::pair<int, int> a(1, 2);
	std::pair<int, int> b(3, 4);
	a.swap(b);
	return a.first;
}

int case_free_swap_second()
{
	std::pair<int, int> a(1, 2);
	std::pair<int, int> b(3, 4);
	using std::swap;
	swap(a, b);
	return a.second;
}

int case_ref_swap_first()
{
	int x = 1, y = 2, z = 10, w = 20;
	std::pair<int &, int &> a(x, y);
	std::pair<int &, int &> b(z, w);
	a.swap(b);
	return x;
}

int case_ref_swap_second()
{
	int x = 1, y = 2, z = 10, w = 20;
	std::pair<int &, int &> a(x, y);
	std::pair<int &, int &> b(z, w);
	a.swap(b);
	return y;
}

int case_ref_assign_first()
{
	int x = 1, y = 2, z = 10, w = 20;
	std::pair<int &, int &> a(x, y);
	std::pair<int &, int &> b(z, w);
	a = b;
	return x;
}

int case_get0()
{
	// SD-03：原实现 `std::get<0>(*new std::pair<int,int>(11,22))` 泄漏 8B（LSan）；
	// 参考侧用例与所有权无关，改用栈对象，语义不变（返回值仍是 11）。
	std::pair<int, int> __p(11, 22);
	return std::get<0>(__p);
}

int case_get1()
{
	std::pair<int, int> p(11, 22);
	std::pair<int, int> const &cp = p;
	return std::get<1>(cp);
}

int case_std_interop_first()
{
	std::pair<int, int> src(3, 4);
	std::pair<long, long> dst(src);
	return (int)dst.first;
}

int case_std_interop_second()
{
	std::pair<int, int> src(3, 4);
	std::pair<long, long> dst(src);
	return (int)dst.second;
}

} // namespace

/* 用例表：名字与顺序必须与 pair_test.cpp 侧逐项一致。 */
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
	UT_PAIR_CASE(pair_eq_same, (std::pair<int, int>(1, 2) == std::pair<int, int>(1, 2)))
	UT_PAIR_CASE(pair_eq_diff, (std::pair<int, int>(1, 2) == std::pair<int, int>(1, 3)))
	UT_PAIR_CASE(pair_ne, (std::pair<int, int>(1, 2) != std::pair<int, int>(1, 3)))
	UT_PAIR_CASE(pair_lt_first, (std::pair<int, int>(1, 9) < std::pair<int, int>(2, 0)))
	UT_PAIR_CASE(pair_lt_tie_second, (std::pair<int, int>(1, 2) < std::pair<int, int>(1, 3)))
	UT_PAIR_CASE(pair_lt_false, (std::pair<int, int>(1, 2) < std::pair<int, int>(1, 2)))
	UT_PAIR_CASE(pair_gt, (std::pair<int, int>(2, 0) > std::pair<int, int>(1, 9)))
	UT_PAIR_CASE(pair_le, (std::pair<int, int>(1, 2) <= std::pair<int, int>(1, 2)))
	UT_PAIR_CASE(pair_ge_false, (std::pair<int, int>(1, 2) >= std::pair<int, int>(1, 3)))
	UT_PAIR_CASE(pair_get0, (case_get0()))
	UT_PAIR_CASE(pair_get1, (case_get1()))
	UT_PAIR_CASE(pair_tuple_size, (std::tuple_size<std::pair<int, char> >::value))
	UT_PAIR_CASE(pair_element_type_second, (sizeof(std::tuple_element<1, std::pair<int, char> >::type)))
	UT_PAIR_CASE(pair_noncopy_copy, (std::is_copy_constructible<std::pair<NonCopy, int> >::value))
	UT_PAIR_CASE(pair_const_assign, (std::is_assignable<std::pair<const int, int> &, const std::pair<int, int> &>::value))
	UT_PAIR_CASE(pair_conv_expl, (std::is_convertible<std::pair<int, int>, std::pair<Expl, int> >::value))
	UT_PAIR_CASE(pair_conv_impl, (std::is_convertible<std::pair<int, int>, std::pair<long, long> >::value))
	UT_PAIR_CASE(pair_std_interop_first, (case_std_interop_first()))
	UT_PAIR_CASE(pair_std_interop_second, (case_std_interop_second()))
};
#undef UT_PAIR_CASE

extern "C" const UT_PAIR_CASE *ut_pair_std_cases(void)
{
	return ut_pair_cases;
}

extern "C" int ut_pair_std_count(void)
{
	return (int)(sizeof(ut_pair_cases) / sizeof(ut_pair_cases[0]));
}

extern "C" int ut_pair_std_no_def_default_ctor(void)
{
#if defined(__clang__) && (__clang_major__ < 4)
	/* 参考侧宿主工具链限制（不是被测库行为）：Clang 3.x 搭配 libstdc++ 5.x 时，
	   libstdc++ 的 std::is_default_constructible 用 `decltype(_Tp())` 表达式探针
	   实现，会实例化 std::pair 的**未约束**默认构造函数 → 在 stl_pair.h 的
	   `first()` 处硬错误（GCC 同版本不报）。ubuntu16 的 clang3.8 + libstdc++5.4
	   实测如此；不处理会让 pair_test 在该组 LINK-FAIL。
	   该版本 libstdc++ 尚未应用 LWG2510（pair 默认构造未 SFINAE 约束），std 侧
	   语义值就是 1，故按文档值返回；被测侧在近似档只做 0/1 宽容断言
	   （严格断言只在精确档 CXX14_TT_CONSTRUCTIBLE，见 pair_test.cpp）。 */
	return 1;
#else
	return std::is_default_constructible<std::pair<NoDef, int> >::value ? 1 : 0;
#endif
}
