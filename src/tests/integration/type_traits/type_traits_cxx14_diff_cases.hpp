#ifndef CXX14_TYPE_TRAITS_CXX14_DIFF_CASES_HPP
#define CXX14_TYPE_TRAITS_CXX14_DIFF_CASES_HPP 1

/* ===========================================================================
 * BUG-TT-012：类型萃取实现 / std 参考 的**双标准**差分用例共享声明。
 *
 * 旧差分测试把 cxx14 实现和 <type_traits> 放在**同一个 C++14 TU** 里比较，
 * 结果是被测实现永远用 C++14 语义编译——"移植实现依赖 C++11 语义/内建"这类
 * 缺陷（例如 BUG-TT-003 的 deleted 语义、BUG-TT-005 的 C++98 内建差异）
 * 恰好被掩盖成假通过。
 *
 * 现在拆成两个 TU：
 *   - type_traits_cxx14_diff_std_ref.cpp：CMake 用 **C++14** 编译，只 include
 *     <type_traits>，把 std 结果导出为数据表；
 *   - type_traits_cxx14_diff_impl.cpp  ：CMake 用 **C++98** 编译，只 include
 *     cxx14 头，把被测实现结果导出为数据表；
 *   - type_traits_cxx14_diff_test.cpp  ：C++98 gtest TU，运行期逐项比对两张表。
 * 本头只放两边共用的 POD 声明，禁止出现任何 C++11 及以上语法（三个 TU 的
 * 公共语言子集是 C++98）。
 * =========================================================================== */

/* 一条用例：名字（稳定标识，用于已知差异清单/失败定位）+ 求值结果。 */
struct tt_diff_case
{
	const char *name;
	int value;
};

extern "C" const tt_diff_case *tt_diff_std_cases(void);
extern "C" int tt_diff_std_count(void);

extern "C" const tt_diff_case *tt_diff_cxx14_cases(void);
extern "C" int tt_diff_cxx14_count(void);

#endif /* CXX14_TYPE_TRAITS_CXX14_DIFF_CASES_HPP */
