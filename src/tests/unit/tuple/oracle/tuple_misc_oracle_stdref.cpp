/* ===========================================================================
 * tuple 模块 oracle 组 2 —— **std:: 参考侧（C++14 编译）**。
 * =========================================================================== */
#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

/* task-154：参考侧（C++14 std）显式声明语言侧，见 cases.hpp 的侧判定说明。 */
#define TUPLE_MISC_ORACLE_USE_STD 1

namespace TUP = std;

#include "tuple_misc_cases.hpp"

namespace
{

#define TUPLE_MISC_CASE(name, expr) {#name, static_cast<int>(expr)},

static const TUPLE_MISC_CASE kCases[] = {
    TUPLE_MISC_CASE(adl_swap, tuple_misc_adl_swap())
    TUPLE_MISC_CASE(move_only_swap, tuple_misc_move_only_swap())
    TUPLE_MISC_CASE(ref_move_identity, tuple_misc_ref_move_identity())
    TUPLE_MISC_CASE(ref_pair_move_identity,
                    tuple_misc_ref_pair_move_identity())
    TUPLE_MISC_CASE(convert_move_ctor, tuple_misc_convert_move_ctor())
    TUPLE_MISC_CASE(convert_move_assign, tuple_misc_convert_move_assign())
    TUPLE_MISC_CASE(tracked_lvalue_copy_count,
                    tuple_misc_tracked_lvalue_copy_count())
    TUPLE_MISC_CASE(exception_constructed, tuple_misc_exception_constructed())
    TUPLE_MISC_CASE(exception_destroyed, tuple_misc_exception_destroyed())
    TUPLE_MISC_CASE(ebo_same_type_distinct,
                    tuple_misc_ebo_same_type_distinct())
    TUPLE_MISC_CASE(empty_size, tuple_misc_empty_size())
    TUPLE_MISC_CASE(compare_short_circuit,
                    tuple_misc_compare_short_circuit())
    TUPLE_MISC_CASE(compare_second_element,
                    tuple_misc_compare_second_element())
    TUPLE_MISC_CASE(cat_ref_write, tuple_misc_cat_ref_write())
    TUPLE_MISC_CASE(cat_const_keep, tuple_misc_cat_const_keep())
    TUPLE_MISC_CASE(swap_values, tuple_misc_swap_values())
};
// 注：tracked_move_clears_source / tracked_rvalue_move_count 两个用例
// 属**语言方言差异**（C++11+ 真右值移动 vs C++98 tag 载体移动的源对象状态
// 在 -O0/-O2 下也不同），已移出跨方言等值表，改由
// tuple_move_semantics_test.cpp 做可移植语义断言。
#undef TUPLE_MISC_CASE

int g_matrix[54];

} // namespace

extern "C" const TUPLE_MISC_CASE *tuple_misc_std_cases(void)
{
  return kCases;
}

extern "C" int tuple_misc_std_count(void)
{
  return static_cast<int>(sizeof(kCases) / sizeof(kCases[0]));
}

extern "C" int tuple_misc_matrix_count(void) { return 54; }

extern "C" const int *tuple_misc_std_matrix(void)
{
  tuple_misc_matrix_fill(g_matrix);
  return g_matrix;
}
