// tuple 模块 oracle 组 2（交换/移动/异常安全/ADL/tuple_cat 矩阵）—— 被测侧（C++98 / cxx14）。
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/utility/utility.hpp>

#include <gtest/gtest.h>

#include <cstddef>

namespace TUP = cxx14;

#include "oracle/tuple_misc_cases.hpp"

namespace
{

#define TUPLE_MISC_CASE(name, expr) {#name, static_cast<int>(expr)},

static const TUPLE_MISC_CASE kLocalCases[] = {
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

const int kLocalCount =
    static_cast<int>(sizeof(kLocalCases) / sizeof(kLocalCases[0]));

int g_matrix[54];

} // namespace

TEST(TupleMiscOracle, MatchesStdOracle)
{
  const TUPLE_MISC_CASE *std_cases = tuple_misc_std_cases();
  const int std_count = tuple_misc_std_count();
  ASSERT_TRUE(std_cases != 0);
  ASSERT_EQ(std_count, kLocalCount) << "两侧用例数不一致";
  for (int i = 0; i < std_count; ++i)
  {
    EXPECT_STREQ(kLocalCases[i].name, std_cases[i].name) << "case #" << i;
    EXPECT_EQ(kLocalCases[i].value, std_cases[i].value)
        << "case " << kLocalCases[i].name;
  }
}

// tuple_cat 54 组合矩阵：两侧各自穷举（单源 0~8 + 双源 a+b<=8），逐项一致。
extern "C" int tuple_misc_matrix_count(void);
extern "C" const int *tuple_misc_std_matrix(void);

TEST(TupleMiscOracle, TupleCatMatrix54)
{
  const int std_count = tuple_misc_matrix_count();
  ASSERT_EQ(54, std_count);
  tuple_misc_matrix_fill(g_matrix);
  const int *std_matrix = tuple_misc_std_matrix();
  for (int i = 0; i < std_count; ++i)
    EXPECT_EQ(1, g_matrix[i]) << "组合 #" << i;
  for (int i = 0; i < std_count; ++i)
    EXPECT_EQ(g_matrix[i], std_matrix[i]) << "组合 #" << i;
}
