/* ===========================================================================
 * 伞头聚合导出 · 双标准差分（cxx14 伞头模块 task-63）
 *
 * 被测侧（本 TU，-std=c++98）：只 include 伞头，验证伞头「一次性聚合导出 17
 * 个模块公开面」后的行为；参考侧 oracle/umbrella_stdref.cpp 用 -std=c++14
 * 逐模块 include 标准头求值同一张用例表。两侧逐项 {name,value} 比对。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <cstddef>

namespace UMB = cxx14;

#include "umbrella_cases.hpp"

#define UMB_CASE(fn) { #fn, (int)(fn()) },
static const UMB_ORACLE_CASE umb_local_cases[] = {
	UMB_CASE(umb_tt_is_same_int_int)
	UMB_CASE(umb_tt_is_same_int_long)
	UMB_CASE(umb_tt_remove_const)
	UMB_CASE(umb_tt_decay_array)
	UMB_CASE(umb_tt_is_pointer_int)
	UMB_CASE(umb_tt_is_pointer_int_ptr)
	UMB_CASE(umb_move_trivial)
	UMB_CASE(umb_utility_pair_first)
	UMB_CASE(umb_utility_pair_second)
	UMB_CASE(umb_utility_pair_get0)
	UMB_CASE(umb_utility_pair_size)
	UMB_CASE(umb_utility_pair_eq)
	UMB_CASE(umb_utility_pair_lt)
	UMB_CASE(umb_utility_exchange)
	UMB_CASE(umb_tuple_get0)
	UMB_CASE(umb_tuple_size)
	UMB_CASE(umb_tuple_tie_roundtrip)
	UMB_CASE(umb_tuple_cat_get0)
	UMB_CASE(umb_functional_less)
	UMB_CASE(umb_functional_plus)
	UMB_CASE(umb_functional_hash_stable)
	UMB_CASE(umb_functional_hash_long_7)
	UMB_CASE(umb_functional_hash_int_42)
	UMB_CASE(umb_functional_hash_long_0)
	UMB_CASE(umb_container_vector_size)
	UMB_CASE(umb_container_map_find)
	UMB_CASE(umb_algorithm_sort_first)
	UMB_CASE(umb_algorithm_count)
	UMB_CASE(umb_iterator_distance)
	UMB_CASE(umb_iterator_next_value)
	UMB_CASE(umb_bitset_count)
	UMB_CASE(umb_bitset_to_ulong)
	UMB_CASE(umb_typeindex_eq)
	UMB_CASE(umb_typeindex_name_nonnull)
	UMB_CASE(umb_error_code_bool)
	UMB_CASE(umb_chrono_seconds)
	UMB_CASE(umb_ratio_num)
	UMB_CASE(umb_ratio_den)
	UMB_CASE(umb_atomic_fetch_add)
	UMB_CASE(umb_smart_shared_value)
	UMB_CASE(umb_memory_addressof)
};
#undef UMB_CASE

namespace
{
const int umb_local_count =
    (int)(sizeof(umb_local_cases) / sizeof(umb_local_cases[0]));
}

TEST(UmbrellaOracle, AggregatedExportsMatchStdAggregate)
{
	const UMB_ORACLE_CASE *std_cases = umb_oracle_std_cases();
	const int std_count = umb_oracle_std_count();
	ASSERT_GT(std_count, 35) << "oracle 表被截断（表规模哨兵）";
	ASSERT_EQ(umb_local_count, std_count);
	for (int i = 0; i < std_count; ++i)
	{
		EXPECT_STREQ(umb_local_cases[i].name, std_cases[i].name) << "case #" << i;
		EXPECT_EQ(umb_local_cases[i].value, std_cases[i].value)
		    << umb_local_cases[i].name;
	}
}
