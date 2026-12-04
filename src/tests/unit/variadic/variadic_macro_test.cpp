// ===========================================================================
// src/tests/unit/variadic/variadic_macro_test.cpp
//
// 契约簇：元数宏族（variadic.hpp §5 + 平台扩展头，公开便利层）：
//   * CXX14_TYPELIST_1..8：固定元数宏，严格标准路径（不依赖 C99 变参宏）；
//   * CXX14_TYPELIST(...)：1~8 元统一入口（依赖 GNU/C99 __VA_ARGS__ 扩展，
//     仅 g++/clang++；9 元以上命中显式错误宏，见负向用例）；
//   * CXX14_PP_NARG(...)：计数 1~16（哨兵表上限 16，9~16 只用于诊断）；
//   * 宏展开结果可直接用于 typedef / 模板实参 / construct 的类型表实参；
//   * 空表请直接写 cxx14::null_type（不提供 CXX14_TYPELIST_0 / 空调用）。
// ===========================================================================

#include <cxx14/variadic/variadic.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "variadic_test_util.hpp"

int vtest::variadic_target::ctor_calls = 0;

namespace
{

typedef ::cxx14::null_type null_type;

// 手写期望结构，逐元数比对宏展开结果（元素类型相同 + 顺序相同）。
typedef ::cxx14::typelist<int> expected1;
typedef ::cxx14::typelist<int, ::cxx14::typelist<char> > expected2;
typedef ::cxx14::typelist<int, ::cxx14::typelist<char,
                                               ::cxx14::typelist<double> > >
    expected3;
typedef CXX14_TYPELIST_4(int, char, double, long) expected4;
typedef CXX14_TYPELIST_5(int, char, double, long, short) expected5;
typedef CXX14_TYPELIST_6(int, char, double, long, short, unsigned) expected6;
typedef CXX14_TYPELIST_7(int, char, double, long, short, unsigned, float) expected7;
typedef CXX14_TYPELIST_8(int, char, double, long, short, unsigned, float,
                         bool) expected8;

// 含裸模板逗号的类型：宏实参不能直接写 `two<int, char>`，必须先 typedef 中转
// （VARIADIC-001 契约 #32；负向见 neg_variadic_paren_workaround.cpp /
// neg_variadic_bare_template_comma.cpp）。
template <class A, class B>
struct two_types
{
  typedef A first;
  typedef B second;
};

} // namespace

// ---------------------------------------------------------------------------
// 固定元数宏 1..8
// ---------------------------------------------------------------------------
TEST(VariadicMacro, FixedArityMacros)
{
  typedef CXX14_TYPELIST_1(int) m1;
  EXPECT_TRUE((vtest::same<m1, expected1>::value));

  typedef CXX14_TYPELIST_2(int, char) m2;
  EXPECT_TRUE((vtest::same<m2, expected2>::value));

  typedef CXX14_TYPELIST_3(int, char, double) m3;
  EXPECT_TRUE((vtest::same<m3, expected3>::value));

  typedef CXX14_TYPELIST_4(int, char, double, long) m4;
  EXPECT_TRUE((vtest::same<m4, expected4>::value));

  typedef CXX14_TYPELIST_5(int, char, double, long, short) m5;
  EXPECT_TRUE((vtest::same<m5, expected5>::value));

  typedef CXX14_TYPELIST_6(int, char, double, long, short, unsigned) m6;
  EXPECT_TRUE((vtest::same<m6, expected6>::value));

  typedef CXX14_TYPELIST_7(int, char, double, long, short, unsigned, float) m7;
  EXPECT_TRUE((vtest::same<m7, expected7>::value));

  typedef CXX14_TYPELIST_8(int, char, double, long, short, unsigned, float,
                           bool) m8;
  EXPECT_TRUE((vtest::same<m8, expected8>::value));

  // 元数正确
  EXPECT_TRUE(::cxx14::tuple_size<m8>::value == 8u);
  EXPECT_TRUE((vtest::same< ::cxx14::tuple_element<7, m8>::type, bool>::value));
}

// ---------------------------------------------------------------------------
// 统一入口 CXX14_TYPELIST(...)（1~8 元）
// ---------------------------------------------------------------------------
TEST(VariadicMacro, UnifiedEntry)
{
  typedef CXX14_TYPELIST(int) u1;
  EXPECT_TRUE((vtest::same<u1, expected1>::value));

  typedef CXX14_TYPELIST(int, char) u2;
  EXPECT_TRUE((vtest::same<u2, expected2>::value));

  typedef CXX14_TYPELIST(int, char, double) u3;
  EXPECT_TRUE((vtest::same<u3, expected3>::value));

  typedef CXX14_TYPELIST(int, char, double, long) u4;
  EXPECT_TRUE((vtest::same<u4, expected4>::value));
  typedef CXX14_TYPELIST(int, char, double, long, short) u5;
  EXPECT_TRUE((vtest::same<u5, expected5>::value));
  typedef CXX14_TYPELIST(int, char, double, long, short, unsigned) u6;
  EXPECT_TRUE((vtest::same<u6, expected6>::value));
  typedef CXX14_TYPELIST(int, char, double, long, short, unsigned, float) u7;
  EXPECT_TRUE((vtest::same<u7, expected7>::value));
  typedef CXX14_TYPELIST(int, char, double, long, short, unsigned, float, bool)
      u8;
  EXPECT_TRUE((vtest::same<u8, expected8>::value));

  // 统一入口 1..8 元与固定宏完全同型
  typedef CXX14_TYPELIST_3(int, char, double) f3;
  EXPECT_TRUE((vtest::same<u3, f3>::value));
}

// ---------------------------------------------------------------------------
// CXX14_PP_NARG：1~16 计数
// ---------------------------------------------------------------------------
TEST(VariadicMacro, NargCount)
{
  EXPECT_EQ(1, CXX14_PP_NARG(a));
  EXPECT_EQ(2, CXX14_PP_NARG(a, b));
  EXPECT_EQ(3, CXX14_PP_NARG(a, b, c));
  EXPECT_EQ(4, CXX14_PP_NARG(a, b, c, d));
  EXPECT_EQ(5, CXX14_PP_NARG(a, b, c, d, e));
  EXPECT_EQ(6, CXX14_PP_NARG(a, b, c, d, e, f));
  EXPECT_EQ(7, CXX14_PP_NARG(a, b, c, d, e, f, g));
  EXPECT_EQ(8, CXX14_PP_NARG(a, b, c, d, e, f, g, h));
  EXPECT_EQ(9, CXX14_PP_NARG(a, b, c, d, e, f, g, h, i));
  EXPECT_EQ(10, CXX14_PP_NARG(a, b, c, d, e, f, g, h, i, j));
  EXPECT_EQ(11, CXX14_PP_NARG(a, b, c, d, e, f, g, h, i, j, k));
  EXPECT_EQ(12, CXX14_PP_NARG(a, b, c, d, e, f, g, h, i, j, k, l));
  EXPECT_EQ(13, CXX14_PP_NARG(a, b, c, d, e, f, g, h, i, j, k, l, m));
  EXPECT_EQ(14, CXX14_PP_NARG(a, b, c, d, e, f, g, h, i, j, k, l, m, n));
  EXPECT_EQ(15, CXX14_PP_NARG(a, b, c, d, e, f, g, h, i, j, k, l, m, n, o));
  EXPECT_EQ(16,
            CXX14_PP_NARG(a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p));
}

// ---------------------------------------------------------------------------
// 宏展开结果直接作为 construct 的类型表 / 模板实参使用
// ---------------------------------------------------------------------------
TEST(VariadicMacro, MacroAsTypeArgument)
{
  typedef CXX14_TYPELIST(int, int, int) tl3;
  vtest::variadic_target *__p =
      ::cxx14::variadic::construct<vtest::variadic_target, tl3>::apply(4, 5, 6);
  ASSERT_TRUE(__p != 0);
  EXPECT_EQ(3, __p->arity);
  EXPECT_EQ(15, __p->sum);
  delete __p;

  // 直接内联在模板实参位
  vtest::variadic_target *__q =
      ::cxx14::variadic::construct<vtest::variadic_target,
                                   CXX14_TYPELIST(int, int)>::apply(7, 8);
  EXPECT_EQ(2, __q->arity);
  EXPECT_EQ(15, __q->sum);
  delete __q;

  // 类型表作为模板的普通类型参数（而非宏实参）传递
  struct wrapper
  {
    typedef CXX14_TYPELIST(int, char) list_type;
  };
  EXPECT_TRUE(::cxx14::tuple_size<wrapper::list_type>::value == 2u);
}

// ---------------------------------------------------------------------------
// 含裸模板逗号的类型实参：必须 typedef 中转（VARIADIC-001 契约 #32 正向侧）
// ---------------------------------------------------------------------------
TEST(VariadicMacro, CommaTypeViaTypedef)
{
  // 预处理阶段 `two_types<int, char>` 的逗号会被当成宏实参分隔符 → 元数错算/
  // 模板实参语法错误；先 typedef 中转后即可正常作为 1 个类型实参传递。
  typedef two_types<int, char> int_char;
  typedef CXX14_TYPELIST(int_char) via_typedef;
  EXPECT_TRUE(::cxx14::tuple_size<via_typedef>::value == 1u);
  EXPECT_TRUE(
      (vtest::same< ::cxx14::tuple_element<0, via_typedef>::type, int_char>::value));

  // 与普通类型混用：typedef 中转类型作为首/中/尾实参
  typedef CXX14_TYPELIST(int, int_char, char) mixed3;
  EXPECT_TRUE(::cxx14::tuple_size<mixed3>::value == 3u);
  EXPECT_TRUE((vtest::same< ::cxx14::tuple_element<1, mixed3>::type, int_char>::value));
  EXPECT_TRUE((vtest::same< ::cxx14::tuple_element<2, mixed3>::type, char>::value));

  // 固定元数宏遵守同一契约（固定宏的宏实参同样不能被裸逗号分隔）
  typedef CXX14_TYPELIST_2(int_char, long) fixed2;
  EXPECT_TRUE((vtest::same<fixed2,
                           ::cxx14::typelist<int_char,
                                             ::cxx14::typelist<long> > >::value));

  // 枚举式类型表编码：typedef 中转后的含逗号类型可作为 construct 类型表元素
  typedef ::cxx14::typelist<int_char, ::cxx14::null_type> ctor_args;
  EXPECT_TRUE(::cxx14::tuple_size<ctor_args>::value == 1u);
}
