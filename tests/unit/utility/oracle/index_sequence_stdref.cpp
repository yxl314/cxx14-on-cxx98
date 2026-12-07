/* ===========================================================================
 * utility 模块双标准 oracle 差分 —— integer_sequence 族的 **std:: 参考侧
 * （C++14 编译，[intseq] 20.5）**。
 * 参考侧只允许 include 标准库头与本 oracle 目录内资产。
 *
 * 可观察量（标准侧只有这些是公开的）：
 *   - integer_sequence<T,Idx...>::size() / value_type；
 *   - 元素值：经包展开取第 I 个（nth_value 辅助）。
 * 标准 **没有** 为 integer_sequence 提供 tuple_size/tuple_element 特化，
 * 因此差分表只用 size()/value_type/包展开值这三类可观察量；本库的
 * tuple_size/seq_at 读取接口属 C++98 适配层（B 类），在单元测试里另行断言。
 * =========================================================================== */

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

#include "index_sequence_cases.hpp"

namespace
{

/* 取 integer_sequence 的第 I 个元素值（包展开成数组后索引）。I 必须 < size。 */
template <typename T, T... Idx>
T nth_value(std::integer_sequence<T, Idx...>, std::size_t i)
{
	const T values[] = {Idx...};
	return values[i];
}

} // namespace

#define UT_SEQ_CASE(name, expr) { #name, (int)(expr) },
static const UT_SEQ_CASE ut_seq_cases[] = {
	UT_SEQ_CASE(size_0, (std::make_index_sequence<0>::size()))
	UT_SEQ_CASE(size_1, (std::make_index_sequence<1>::size()))
	UT_SEQ_CASE(size_3, (std::make_index_sequence<3>::size()))
	UT_SEQ_CASE(size_64, (std::make_index_sequence<64>::size()))
	UT_SEQ_CASE(size_255, (std::make_index_sequence<255>::size()))
	UT_SEQ_CASE(seq_at_0, (nth_value(std::make_index_sequence<3>(), 0)))
	UT_SEQ_CASE(seq_at_1, (nth_value(std::make_index_sequence<3>(), 1)))
	UT_SEQ_CASE(seq_at_2, (nth_value(std::make_index_sequence<3>(), 2)))
	UT_SEQ_CASE(seq_at_last_64, (nth_value(std::make_index_sequence<64>(), 63)))
	UT_SEQ_CASE(seq_at_last_255, (nth_value(std::make_index_sequence<255>(), 254)))
	UT_SEQ_CASE(int_seq_size, (std::make_integer_sequence<int, 5>::size()))
	UT_SEQ_CASE(int_seq_at_0,
	            (nth_value(std::make_integer_sequence<int, 5>(), 0)))
	UT_SEQ_CASE(int_seq_at_last,
	            (nth_value(std::make_integer_sequence<int, 5>(), 4)))
	UT_SEQ_CASE(value_type_size_index,
	            (sizeof(std::make_index_sequence<3>::value_type)))
	UT_SEQ_CASE(value_type_size_int,
	            (sizeof(std::make_integer_sequence<int, 5>::value_type)))
	UT_SEQ_CASE(value_type_is_size_t,
	            (std::is_same<std::make_index_sequence<3>::value_type,
	                          std::size_t>::value))
	UT_SEQ_CASE(index_seq_size_member, (std::make_index_sequence<3>::size()))
	UT_SEQ_CASE(index_seq_for_3,
	            (std::index_sequence_for<int, long, char>::size()))
	UT_SEQ_CASE(index_seq_for_0, (std::index_sequence_for<>::size()))
	UT_SEQ_CASE(signed_short_at_2,
	            (nth_value(std::make_integer_sequence<short, 3>(), 2)))
};
#undef UT_SEQ_CASE

extern "C" const UT_SEQ_CASE *ut_seq_std_cases(void)
{
	return ut_seq_cases;
}

extern "C" int ut_seq_std_count(void)
{
	return (int)(sizeof(ut_seq_cases) / sizeof(ut_seq_cases[0]));
}
