/* ===========================================================================
 * 伞头聚合导出 · 双标准差分的 **std:: 参考侧**（cxx14 伞头模块 task-63）。
 *
 * 只 include 标准库头（不得 include <cxx14/...>）：与 17 个模块聚合头的 std
 * 等价物逐项对照。因为 C++14 没有「std 聚合头」，这里逐模块 include（vector/
 * tuple/utility/functional/algorithm/bitset/chrono/atomic/memory/...）模拟
 * 用户 std 侧聚合使用的公开面。
 * =========================================================================== */

#include <type_traits>
#include <utility>
#include <tuple>
#include <functional>
#include <vector>
#include <map>
#include <algorithm>
#include <iterator>
#include <bitset>
#include <typeindex>
#include <system_error>
#include <chrono>
#include <ratio>
#include <atomic>
#include <memory>
#include <typeinfo>

namespace UMB = std;

#include "umbrella_cases.hpp"

#define UMB_CASE(fn) { #fn, (int)(fn()) },
static const UMB_ORACLE_CASE umb_std_cases[] = {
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

extern "C" const UMB_ORACLE_CASE *umb_oracle_std_cases(void)
{
	return umb_std_cases;
}

extern "C" int umb_oracle_std_count(void)
{
	return (int)(sizeof(umb_std_cases) / sizeof(umb_std_cases[0]));
}
