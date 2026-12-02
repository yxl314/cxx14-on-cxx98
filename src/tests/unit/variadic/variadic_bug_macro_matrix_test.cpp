/* variadic_bug_macro_matrix_test.cpp —— BUG-5 回归：元数宏矩阵与统一入口
   的一致性（外加预处理边界固化为注释）。

   背景（缺陷）
     * CXX14_TYPELIST(...) 的 9 元负例原先只期望“CXX14_TYPELIST_9 未声明”；
       实际 GCC 先报 “expected initializer before 'nine_args'”，负向正则
       的 `not declared` 被后续的 “'nine_args' was not declared” **误命中**
       ——测试看似通过、实际没锁住失败原因（三端诊断也不一致）。
     * 统一入口与固定元数宏在 1~8 元下的“同型性”没有穷举；函数指针类型
       自带逗号（括号内）的展开边界没有覆盖。

   修复
     * detail/variadic_pp.hpp 把 9~16 元定义为显式错误宏，诊断稳定包含
       CXX14_TYPELIST_ARITY（负例 neg_typelist_unified_nine_args.cpp 同步
       收紧为匹配该 token）；
     * 本用例穷举 1~8 元“统一入口 == 固定元数宏”的型相等，并覆盖：
       函数指针类型（括号内逗号）、固定宏嵌套、同一 TU 重复展开、
       多次包含、NARG 直接计数（1/3/8/16）。

   预处理固有限制（不在修复范围，已同步写入 variadic.hpp 已知局限 8/9 条）：
     * CXX14_TYPELIST(CXX14_TYPELIST_1(int), char) 这类“实参先展开出裸
       逗号”的嵌套会错算元数——请改用 CXX14_TYPELIST_2(...)；
     * 模板实参裸逗号（如 std::pair<int, int>）请先 typedef；
     * CXX14_TYPELIST() 0 参不提供（空表写 cxx14::null_type）；
       >16 个实参超出计数哨兵表，不保证诊断文本。 */

#include <gtest/gtest.h>
#include <cxx14/cxx14.hpp>

/* 重复包含：宏只能定义一次（include guard），这里验证包含多少次都合法。 */
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/variadic/variadic.hpp>

#define SA(id, expr) typedef char cxx14_bug_sa_##id[(expr) ? 1 : -1]

/* 函数指针类型：类型里的逗号在括号内，预处理器安全。 */
typedef void (*fn2)(int, int);
typedef int (*fn3)(const char *, double, long);

/* 1~8 元：统一入口与固定元数宏完全同型 */
SA(u1,
   (cxx14::detail::same<CXX14_TYPELIST(int), CXX14_TYPELIST_1(int)>::value));
SA(u2,
   (cxx14::detail::same<CXX14_TYPELIST(int, char),
                        CXX14_TYPELIST_2(int, char)>::value));
SA(u3,
   (cxx14::detail::same<CXX14_TYPELIST(int, char, double),
                        CXX14_TYPELIST_3(int, char, double)>::value));
SA(u4,
   (cxx14::detail::same<CXX14_TYPELIST(int, char, double, long),
                        CXX14_TYPELIST_4(int, char, double, long)>::value));
SA(u5,
   (cxx14::detail::same<
     CXX14_TYPELIST(int, char, double, long, short),
     CXX14_TYPELIST_5(int, char, double, long, short)>::value));
SA(u6,
   (cxx14::detail::same<
     CXX14_TYPELIST(int, char, double, long, short, unsigned),
     CXX14_TYPELIST_6(int, char, double, long, short, unsigned)>::value));
SA(
  u7,
  (cxx14::detail::same<
    CXX14_TYPELIST(int, char, double, long, short, unsigned, float),
    CXX14_TYPELIST_7(int, char, double, long, short, unsigned, float)>::value));
SA(u8,
   (cxx14::detail::same<
     CXX14_TYPELIST(int, char, double, long, short, unsigned, float, bool),
     CXX14_TYPELIST_8(
       int, char, double, long, short, unsigned, float, bool)>::value));

/* 函数指针实参：1/2/8 元 */
SA(fn_a, (cxx14::tuple_size<CXX14_TYPELIST(fn2)>::value == 1));
SA(fn_b,
   (cxx14::detail::same<
     CXX14_TYPELIST(fn3, fn2),
     cxx14::typelist<fn3, cxx14::typelist<fn2, cxx14::null_type> > >::value));
SA(fn_c,
   (cxx14::tuple_size<
      CXX14_TYPELIST(fn2, fn2, fn2, fn2, fn2, fn2, fn2, fn2)>::value
    == 8));
SA(fn_c_tail,
   (cxx14::detail::same<
     cxx14::tuple_element<
       7,
       CXX14_TYPELIST(fn2, fn2, fn2, fn2, fn2, fn2, fn2, fn2)>::type,
     fn2>::value));

/* 固定元数宏嵌套（内层不产生裸逗号之外的展开问题：固定宏直接用，安全） */
typedef CXX14_TYPELIST_2(CXX14_TYPELIST_1(int), char) nested_fixed;
SA(nested, (cxx14::tuple_size<nested_fixed>::value == 2));
SA(nested_head,
   (cxx14::detail::same<cxx14::tuple_element<0, nested_fixed>::type,
                        CXX14_TYPELIST_1(int)>::value));

/* 同一 TU 重复展开：两次得到同一类型 */
typedef CXX14_TYPELIST(int, char) rep_a;
typedef CXX14_TYPELIST(int, char) rep_b;
SA(repeated, (cxx14::detail::same<rep_a, rep_b>::value));

/* NARG 直接计数：1 / 3 / 8 / 16 */
#if CXX14_PP_NARG(a) != 1
#error "NARG(a) != 1"
#endif
#if CXX14_PP_NARG(a, b, c) != 3
#error "NARG(a,b,c) != 3"
#endif
#if CXX14_PP_NARG(a, b, c, d, e, f, g, h) != 8
#error "NARG(8 个) != 8"
#endif
#if CXX14_PP_NARG(a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p) != 16
#error "NARG(16 个) != 16"
#endif


TEST(VariadicBugMacroMatrix, main_cases)
{
  /* 本文件全部断言在编译期（文件作用域 SA/static_assert 宏）；运行期只用 gtest 标记通过。 */
  SUCCEED();
}

