// tuple 模块 oracle 组 1（核心值语义）—— 被测侧（C++98 / cxx14）。
//
// 与 oracle/tuple_core_oracle_stdref.cpp 的 std C++14 侧逐项比对。
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/utility/utility.hpp>

#include <gtest/gtest.h>

#include <cstddef>

namespace TUP = cxx14;

#include "oracle/tuple_core_cases.hpp"

namespace
{

#define TUPLE_CORE_CASE(name, expr) {#name, static_cast<int>(expr)},

static const TUPLE_CORE_CASE kLocalCases[] = {
    TUPLE_CORE_CASE(size_0, tuple_core_size_0())
    TUPLE_CORE_CASE(size_1, tuple_core_size_1())
    TUPLE_CORE_CASE(size_2, tuple_core_size_2())
    TUPLE_CORE_CASE(size_3, tuple_core_size_3())
    TUPLE_CORE_CASE(size_4, tuple_core_size_4())
    TUPLE_CORE_CASE(size_5, tuple_core_size_5())
    TUPLE_CORE_CASE(size_6, tuple_core_size_6())
    TUPLE_CORE_CASE(size_7, tuple_core_size_7())
    TUPLE_CORE_CASE(size_8, tuple_core_size_8())
    TUPLE_CORE_CASE(elem_0, tuple_core_elem_0())
    TUPLE_CORE_CASE(elem_1, tuple_core_elem_1())
    TUPLE_CORE_CASE(elem_cv, tuple_core_elem_cv())
    TUPLE_CORE_CASE(get_0, tuple_core_get_0())
    TUPLE_CORE_CASE(get_1, tuple_core_get_1())
    TUPLE_CORE_CASE(get_2, tuple_core_get_2())
    TUPLE_CORE_CASE(get_3, tuple_core_get_3())
    TUPLE_CORE_CASE(get_4, tuple_core_get_4())
    TUPLE_CORE_CASE(get_5, tuple_core_get_5())
    TUPLE_CORE_CASE(get_6, tuple_core_get_6())
    TUPLE_CORE_CASE(get_7, tuple_core_get_7())
    TUPLE_CORE_CASE(get_type_int, tuple_core_get_type_int())
    TUPLE_CORE_CASE(get_type_double, tuple_core_get_type_double())
    TUPLE_CORE_CASE(ref_identity, tuple_core_ref_identity())
    TUPLE_CORE_CASE(ref_write, tuple_core_ref_write())
    TUPLE_CORE_CASE(const_element, tuple_core_const_element())
    TUPLE_CORE_CASE(empty_size, tuple_core_empty_size())
#if !defined(_MSC_VER)
  /* task-162（D 类平台特性）：C++14 不要求 tuple 应用 EBO，sizeof(tuple) 是
   * 实现定义。libstdc++/libc++ 应用 EBO（与 cxx14 同为 1），MSVC STL 不应用
   * （0）→ 这两项只在应用 EBO 的实现上做跨实现差分。用 _MSC_VER 能力门控
   * （不硬编码版本号）；GCC/Clang 严格差分保留。 */
    TUPLE_CORE_CASE(ebo_tuple_int, tuple_core_ebo_tuple_int())
    TUPLE_CORE_CASE(ebo_empty_int, tuple_core_ebo_empty_int())
#endif
    TUPLE_CORE_CASE(make_literal, tuple_core_make_literal())
    TUPLE_CORE_CASE(make_array, tuple_core_make_array())
    TUPLE_CORE_CASE(make_ref_decay, tuple_core_make_ref_decay())
    TUPLE_CORE_CASE(tie_assign, tuple_core_tie_assign())
    TUPLE_CORE_CASE(tie_ignore, tuple_core_tie_ignore())
    TUPLE_CORE_CASE(cat_ref_write, tuple_core_cat_ref_write())
    TUPLE_CORE_CASE(cat_const, tuple_core_cat_const())
    TUPLE_CORE_CASE(cat_mixed, tuple_core_cat_mixed())
    TUPLE_CORE_CASE(cat_empty, tuple_core_cat_empty())
    TUPLE_CORE_CASE(cat_empty_single, tuple_core_cat_empty_single())
    TUPLE_CORE_CASE(pair_ctor, tuple_core_pair_ctor())
    TUPLE_CORE_CASE(pair_assign, tuple_core_pair_assign())
    TUPLE_CORE_CASE(convert_ctor, tuple_core_convert_ctor())
    TUPLE_CORE_CASE(convert_assign, tuple_core_convert_assign())
    TUPLE_CORE_CASE(cmp_eq, tuple_core_cmp_eq())
    TUPLE_CORE_CASE(cmp_lt, tuple_core_cmp_lt())
    TUPLE_CORE_CASE(cmp_le_gt, tuple_core_cmp_le_gt())
    TUPLE_CORE_CASE(swap_values, tuple_core_swap_values())
    TUPLE_CORE_CASE(swap_free, tuple_core_swap_free())
    TUPLE_CORE_CASE(cv_tuple_size, tuple_core_cv_tuple_size())
    TUPLE_CORE_CASE(nested_compare, tuple_core_nested_compare())
    TUPLE_CORE_CASE(forward_tuple_value, tuple_core_forward_tuple_value())
};
#undef TUPLE_CORE_CASE

const int kLocalCount = static_cast<int>(sizeof(kLocalCases) /
                                         sizeof(kLocalCases[0]));

} // namespace

TEST(TupleCoreOracle, MatchesStdOracle)
{
  const TUPLE_CORE_CASE *std_cases = tuple_core_std_cases();
  const int std_count = tuple_core_std_count();
  ASSERT_TRUE(std_cases != 0);
  ASSERT_EQ(std_count, kLocalCount) << "两侧用例数不一致";
  for (int i = 0; i < std_count; ++i)
  {
    EXPECT_STREQ(kLocalCases[i].name, std_cases[i].name) << "case #" << i;
    EXPECT_EQ(kLocalCases[i].value, std_cases[i].value)
        << "case " << kLocalCases[i].name;
  }
}
