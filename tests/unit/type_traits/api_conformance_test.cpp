/* ===========================================================================
 * type_traits 模块 · 公开接口签名级一致性探针（v8.3 接口级防逃逸，task-66）
 *
 * 目的：把 docs/test-contract/type_traits.md §1 的每一条 A/B 契约行（共 89 行）
 * 变成「可编译的实例化检查 + 真实触发」：
 *   - 变换 trait：用 CXX14_CONFORMANCE_SAME 精确锁定 ::type（别名/模板不存在
 *     → 编译失败，这是我们要的 bug 信号）；
 *   - 判定/关系 trait：锁定 ::type 为 integral_constant<bool, value> 的
 *     真/假类型（C++98 无 static_assert，用 static_require 载体在编译期断言）；
 *   - 类/函数/成员/别名存在性：CXX14_CONFORMANCE_TYPE / _FUNC / _MEMBER。
 *
 * 边界覆盖：void / const / volatile / 引用 / 数组（含未知界）/ 函数 /
 * 成员指针 / 空类 / 不完整类型 / 枚举 / 整型长宽（64 位载体用
 * cxx14::detail::uint64_t，不使用 long long 词法）。B 类契约行的近似档位
 * 决定的取值（例如无内建老编译器的保守假阴性）不在此断言——那些由
 * tests/unit/type_traits/construct_test.cpp 按能力宏分档覆盖；本文件只断言
 * 「所有受支持编译器档位取值一致」的形态，保证 gcc4.4/clang3.4/MSVC2015 可编。
 *
 * 门禁：tools/conformance_guard.py（每个 A/B 行一个 CONFORMANCE-ROW 标记，
 * 标记块内必须有 CXX14_CONFORMANCE_* 宏；探针文件禁止条件编译）。
 * 行为正确性由既有 5 个 gtest TU + oracle 差分 + 43 负向用例保证。
 * =========================================================================== */

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "api_probe/conformance.hpp"

namespace
{

/* ── 边界类型矩阵（与契约 §1 的边界列对齐） ───────────────────────────── */
struct tt_Empty
{
};
struct tt_OneChar
{
  char c;
};
struct tt_OneInt
{
  int x;
};
struct tt_Pod
{
  int a;
  double b;
};
struct tt_NonPod
{
  tt_NonPod() {}
  int a;
};
struct tt_Poly
{
  virtual ~tt_Poly() {}
};
struct tt_Abstract
{
  virtual void f() = 0;
};
struct tt_Derived : tt_Empty
{
};
class tt_PrivDerived : private tt_Empty
{
};
struct tt_Mid1 : tt_Empty
{
};
struct tt_Mid2 : tt_Empty
{
};
struct tt_Ambiguous : tt_Mid1, tt_Mid2
{
};
union tt_Union
{
  int i;
  char c;
};
enum tt_Enum
{
  tt_e0,
  tt_e1
};
struct tt_Incomplete;
struct tt_C0
{
  tt_C0() {}
};
struct tt_C1
{
  tt_C1(int) {}
};
struct tt_C2
{
  tt_C2(int, int) {}
};
struct tt_PrivateDtor
{
 private:
  ~tt_PrivateDtor();
 public:
  tt_PrivateDtor() {}
};
struct tt_ThrowDtor
{
  ~tt_ThrowDtor() throw(int) {}
};

typedef void tt_Fn0();
typedef int tt_Fn1(int);
typedef int (*tt_Fn1Ptr)(int);
typedef int tt_Arr3[3];
typedef int tt_Arr4[4];
typedef int tt_Arr34[3][4];
typedef int tt_ArrUnspec[];
typedef int (*tt_PArr4)[4];
typedef void (tt_Empty::*tt_MemFn)();
typedef int tt_Empty::*tt_MemObj;

/* ── 契约行用到的复合类型（宏实参含逗号 → 必须先 typedef） ─────────────── */
typedef cxx14::is_same<int, int> tt_is_same_ii;
typedef cxx14::is_same<int, long> tt_is_same_il;
typedef cxx14::is_same<int, const int> tt_is_same_cv;
typedef cxx14::is_same<int, int &> tt_is_same_ref;
typedef cxx14::is_base_of<tt_Empty, tt_Derived> tt_is_base_pub;
typedef cxx14::is_base_of<tt_Empty, tt_PrivDerived> tt_is_base_priv;
typedef cxx14::is_base_of<tt_Empty, tt_Ambiguous> tt_is_base_amb;
typedef cxx14::is_base_of<tt_Empty, tt_OneInt> tt_is_base_unrelated;
typedef cxx14::is_base_of<tt_Empty, tt_Empty> tt_is_base_same;
typedef cxx14::is_base_of<tt_Union, tt_Union> tt_is_base_union;
typedef cxx14::integral_constant<int, 5> tt_ic5;
typedef cxx14::integral_constant<bool, true> tt_ic_bool_true;
typedef cxx14::integral_constant<bool, false> tt_ic_bool_false;
typedef cxx14::integral_constant<int, 7> tt_ic7;
typedef cxx14::enable_if<true, int> tt_eif_i;
typedef cxx14::enable_if<true, int &> tt_eif_ir;
typedef cxx14::enable_if<true, tt_Arr3> tt_eif_arr;
typedef cxx14::extent<tt_Arr34, 0> tt_ext34_0;
typedef cxx14::extent<tt_Arr34, 1> tt_ext34_1;
typedef cxx14::extent<tt_Arr34, 2> tt_ext34_2;
typedef cxx14::extent<int, 0> tt_ext_int0;
typedef cxx14::extent<tt_ArrUnspec, 0> tt_ext_unspec0;
typedef cxx14::conditional<true, int, long> tt_cond_til;
typedef cxx14::conditional<false, int, long> tt_cond_fil;
typedef cxx14::conditional<true, int &, long &> tt_cond_tir;
typedef cxx14::conditional<false, int &, long &> tt_cond_fir;
typedef cxx14::common_type<int, long> tt_common_il;
typedef cxx14::common_type<int, double> tt_common_id;
typedef cxx14::common_type<const int &, int &> tt_common_ref;
typedef cxx14::common_type<int, int> tt_common_ii;
typedef cxx14::integral_constant< ::std::size_t, 0> tt_ic_size0;
typedef cxx14::integral_constant< ::std::size_t, 1> tt_ic_size1;
typedef cxx14::integral_constant< ::std::size_t, 2> tt_ic_size2;
typedef cxx14::integral_constant< ::std::size_t, 3> tt_ic_size3;
typedef cxx14::integral_constant< ::std::size_t, 4> tt_ic_size4;

/* A52：declval 只在未求值上下文可用（头内只声明不定义），用重载绑定
   锁定返回类型（C++98 无 decltype/typeof 的可移植写法）。 */
void tt_bind_int_ref(int &) {}
void tt_bind_const_int_ref(const int &) {}

/* A53：数组版 swap 的签名载体（模板实参含逗号，无法直接写进宏） */
void tt_probe_array_swap(tt_Arr3 &__a, tt_Arr3 &__b)
{
  cxx14::swap(__a, __b);
}

}  // namespace

TEST(ApiConformanceTypeTraits, A01)
{
  // CONFORMANCE-ROW: type_traits:A01
  CXX14_CONFORMANCE_SAME(cxx14::is_void<void>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_void<const void>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_void<volatile void>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_void<const volatile void>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_void<int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_void<tt_Incomplete>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_void<void>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A02)
{
  // CONFORMANCE-ROW: type_traits:A02
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<bool>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<char>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<signed char>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<unsigned char>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<wchar_t>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<short>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<unsigned short>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<int>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<unsigned int>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<long>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<unsigned long>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<cxx14::detail::uint64_t>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<float>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<double>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<tt_Enum>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<int *>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<int &>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<int[3]>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<void>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_integral<bool>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A03)
{
  // CONFORMANCE-ROW: type_traits:A03
  CXX14_CONFORMANCE_SAME(cxx14::is_floating_point<float>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_floating_point<double>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_floating_point<long double>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_floating_point<const double>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_floating_point<int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_floating_point<bool>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_floating_point<double *>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_floating_point<float>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A04)
{
  // CONFORMANCE-ROW: type_traits:A04
  CXX14_CONFORMANCE_SAME(cxx14::is_array<int[3]>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_array<int[3][4]>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_array<int[]>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_array<int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_array<int *>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_array<int &>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_array<tt_Incomplete>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_array<int[3]>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A05)
{
  // CONFORMANCE-ROW: type_traits:A05
  CXX14_CONFORMANCE_SAME(cxx14::is_pointer<int *>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_pointer<const int *>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_pointer<int * const>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_pointer<void *>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_pointer<tt_Fn1Ptr>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_pointer<int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_pointer<int &>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_pointer<int[3]>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_pointer<tt_MemObj>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_pointer<int *>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A06)
{
  // CONFORMANCE-ROW: type_traits:A06
  CXX14_CONFORMANCE_SAME(cxx14::is_lvalue_reference<int &>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_lvalue_reference<const int &>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_lvalue_reference<int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_lvalue_reference<int *>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_lvalue_reference<int &>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A07)
{
  // CONFORMANCE-ROW: type_traits:A07
  CXX14_CONFORMANCE_SAME(cxx14::is_rvalue_reference<int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_rvalue_reference<int &>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_rvalue_reference<const int &>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_rvalue_reference<int *>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_rvalue_reference<void>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_rvalue_reference<int>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A08)
{
  // CONFORMANCE-ROW: type_traits:A08
  CXX14_CONFORMANCE_SAME(cxx14::is_reference<int &>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_reference<const int &>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_reference<volatile int &>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_reference<int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_reference<int *>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_reference<void>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_reference<int &>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A09)
{
  // CONFORMANCE-ROW: type_traits:A09
  CXX14_CONFORMANCE_SAME(cxx14::is_enum<tt_Enum>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_enum<const tt_Enum>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_enum<int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_enum<tt_Empty>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_enum<tt_Union>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_enum<tt_Enum>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A10)
{
  // CONFORMANCE-ROW: type_traits:A10
  CXX14_CONFORMANCE_SAME(cxx14::is_union<tt_Union>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_union<tt_Empty>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_union<int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_union<tt_Enum>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_union<tt_Union>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A11)
{
  // CONFORMANCE-ROW: type_traits:A11
  CXX14_CONFORMANCE_SAME(cxx14::is_class<tt_Empty>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_class<tt_Poly>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_class<tt_Incomplete>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_class<tt_Union>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_class<tt_Enum>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_class<int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_class<int[3]>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_class<tt_Empty>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A12)
{
  // CONFORMANCE-ROW: type_traits:A12
  CXX14_CONFORMANCE_SAME(cxx14::is_function<int()>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_function<int(int)>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_function<void()>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_function<tt_Fn1Ptr>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_function<int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_function<int[3]>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_function<int &>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_function<int()>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A13)
{
  // CONFORMANCE-ROW: type_traits:A13
  CXX14_CONFORMANCE_SAME(cxx14::is_member_pointer<tt_MemObj>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_member_pointer<tt_MemFn>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_member_pointer<int *>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_member_pointer<int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_member_pointer<tt_MemObj>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A14)
{
  // CONFORMANCE-ROW: type_traits:A14
  CXX14_CONFORMANCE_SAME(cxx14::is_member_object_pointer<tt_MemObj>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_member_object_pointer<tt_MemFn>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_member_object_pointer<int *>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_member_object_pointer<int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_member_object_pointer<tt_MemObj>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A15)
{
  // CONFORMANCE-ROW: type_traits:A15
  CXX14_CONFORMANCE_SAME(cxx14::is_member_function_pointer<tt_MemFn>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_member_function_pointer<int (tt_Empty::*)(int) const>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_member_function_pointer<tt_MemObj>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_member_function_pointer<int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_member_function_pointer<tt_MemFn>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A16)
{
  // CONFORMANCE-ROW: type_traits:A16
  CXX14_CONFORMANCE_SAME(cxx14::is_fundamental<void>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_fundamental<const void>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_fundamental<int>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_fundamental<float>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_fundamental<cxx14::detail::uint64_t>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_fundamental<tt_Enum>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_fundamental<int *>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_fundamental<int[3]>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_fundamental<void>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A17)
{
  // CONFORMANCE-ROW: type_traits:A17
  CXX14_CONFORMANCE_SAME(cxx14::is_arithmetic<int>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_arithmetic<double>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_arithmetic<long double>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_arithmetic<cxx14::detail::uint64_t>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_arithmetic<tt_Enum>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_arithmetic<int *>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_arithmetic<void>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_arithmetic<int &>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_arithmetic<int>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A18)
{
  // CONFORMANCE-ROW: type_traits:A18
  CXX14_CONFORMANCE_SAME(cxx14::is_scalar<int>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_scalar<float>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_scalar<tt_Enum>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_scalar<int *>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_scalar<tt_MemObj>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_scalar<int[3]>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_scalar<tt_Empty>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_scalar<int &>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_scalar<void>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_scalar<int>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A19)
{
  // CONFORMANCE-ROW: type_traits:A19
  CXX14_CONFORMANCE_SAME(cxx14::is_object<int>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_object<int[3]>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_object<int *>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_object<tt_Empty>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_object<int &>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_object<void>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_object<int()>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_object<int>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A20)
{
  // CONFORMANCE-ROW: type_traits:A20
  CXX14_CONFORMANCE_SAME(cxx14::is_compound<tt_Empty>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_compound<int[3]>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_compound<int *>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_compound<int &>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_compound<tt_MemObj>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_compound<int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_compound<void>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_compound<tt_Enum>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_compound<tt_Empty>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A21)
{
  // CONFORMANCE-ROW: type_traits:A21
  CXX14_CONFORMANCE_SAME(cxx14::is_const<const int>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_const<const volatile int>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_const<const int *>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_const<int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_const<int &>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_const<const int>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A22)
{
  // CONFORMANCE-ROW: type_traits:A22
  CXX14_CONFORMANCE_SAME(cxx14::is_volatile<volatile int>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_volatile<const volatile int>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_volatile<volatile int *>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_volatile<int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_volatile<volatile int>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A23)
{
  // CONFORMANCE-ROW: type_traits:A23
  CXX14_CONFORMANCE_SAME(cxx14::is_empty<tt_Empty>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_empty<tt_OneInt>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_empty<tt_Poly>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_empty<tt_Empty>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A24)
{
  // CONFORMANCE-ROW: type_traits:A24
  CXX14_CONFORMANCE_SAME(cxx14::is_signed<int>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_signed<signed char>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_signed<short>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_signed<long>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_signed<unsigned int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_signed<bool>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_signed<float>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_signed<cxx14::detail::uint64_t>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_signed<int>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A25)
{
  // CONFORMANCE-ROW: type_traits:A25
  CXX14_CONFORMANCE_SAME(cxx14::is_unsigned<unsigned int>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_unsigned<unsigned char>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_unsigned<unsigned short>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_unsigned<unsigned long>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_unsigned<int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_unsigned<bool>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_unsigned<float>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_unsigned<cxx14::detail::uint64_t>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::is_unsigned<unsigned int>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A26)
{
  // CONFORMANCE-ROW: type_traits:A26
  CXX14_CONFORMANCE_SAME(cxx14::has_virtual_destructor<tt_Poly>::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::has_virtual_destructor<tt_Abstract>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::has_virtual_destructor<tt_Empty>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::has_virtual_destructor<int>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::has_virtual_destructor<tt_OneInt>::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(cxx14::has_virtual_destructor<tt_Poly>::value_type, bool);
}

TEST(ApiConformanceTypeTraits, A27)
{
  // CONFORMANCE-ROW: type_traits:A27
  CXX14_CONFORMANCE_SAME(tt_is_same_ii::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(tt_is_same_il::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(tt_is_same_cv::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(tt_is_same_ref::type, cxx14::false_type);
}

TEST(ApiConformanceTypeTraits, A28)
{
  // CONFORMANCE-ROW: type_traits:A28
  CXX14_CONFORMANCE_SAME(tt_is_base_pub::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(tt_is_base_priv::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(tt_is_base_amb::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(tt_is_base_unrelated::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(tt_is_base_same::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(tt_is_base_union::type, cxx14::false_type);
}

TEST(ApiConformanceTypeTraits, A29)
{
  // CONFORMANCE-ROW: type_traits:A29
  CXX14_CONFORMANCE_SAME(tt_ic5::value_type, int);
  CXX14_CONFORMANCE_SAME(tt_ic5::type, tt_ic5);
  CXX14_CONFORMANCE_MEMBER(tt_ic5, int, operator(), () const);
  CXX14_CONFORMANCE_SAME(tt_ic_bool_true::type, cxx14::true_type);
  tt_ic5 ic;
  EXPECT_EQ(5, ic());
  EXPECT_EQ(5, (int)ic);
}

TEST(ApiConformanceTypeTraits, A30)
{
  // CONFORMANCE-ROW: type_traits:A30
  CXX14_CONFORMANCE_SAME(cxx14::true_type, tt_ic_bool_true);
  CXX14_CONFORMANCE_SAME(cxx14::false_type, tt_ic_bool_false);
  CXX14_CONFORMANCE_SAME(cxx14::true_type::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::false_type::type, cxx14::false_type);
}

TEST(ApiConformanceTypeTraits, A31)
{
  // CONFORMANCE-ROW: type_traits:A31
  CXX14_CONFORMANCE_SAME(tt_ic7::value_type, int);
  const int *p = &tt_ic7::value;
  EXPECT_EQ(7, *p);
}

TEST(ApiConformanceTypeTraits, A32)
{
  // CONFORMANCE-ROW: type_traits:A32
  CXX14_CONFORMANCE_SAME(cxx14::remove_const<const int>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_const<const volatile int>::type, volatile int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_const<int>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_const<int &>::type, int &);
}

TEST(ApiConformanceTypeTraits, A33)
{
  // CONFORMANCE-ROW: type_traits:A33
  CXX14_CONFORMANCE_SAME(cxx14::remove_volatile<volatile int>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_volatile<const volatile int>::type, const int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_volatile<int>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_volatile<int &>::type, int &);
}

TEST(ApiConformanceTypeTraits, A34)
{
  // CONFORMANCE-ROW: type_traits:A34
  CXX14_CONFORMANCE_SAME(cxx14::remove_cv<const volatile int>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_cv<const int>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_cv<int>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_cv<int &>::type, int &);
  CXX14_CONFORMANCE_SAME(cxx14::remove_cv<const int *>::type, const int *);
}

TEST(ApiConformanceTypeTraits, A35)
{
  // CONFORMANCE-ROW: type_traits:A35
  CXX14_CONFORMANCE_SAME(cxx14::add_const<int>::type, const int);
  CXX14_CONFORMANCE_SAME(cxx14::add_const<int &>::type, int &);
  CXX14_CONFORMANCE_SAME(cxx14::add_const<tt_Arr3>::type, const tt_Arr3);
  CXX14_CONFORMANCE_SAME(cxx14::add_const<void>::type, const void);
}

TEST(ApiConformanceTypeTraits, A36)
{
  // CONFORMANCE-ROW: type_traits:A36
  CXX14_CONFORMANCE_SAME(cxx14::add_volatile<int>::type, volatile int);
  CXX14_CONFORMANCE_SAME(cxx14::add_volatile<int &>::type, int &);
  CXX14_CONFORMANCE_SAME(cxx14::add_volatile<tt_Arr3>::type, volatile tt_Arr3);
  CXX14_CONFORMANCE_SAME(cxx14::add_volatile<void>::type, volatile void);
}

TEST(ApiConformanceTypeTraits, A37)
{
  // CONFORMANCE-ROW: type_traits:A37
  CXX14_CONFORMANCE_SAME(cxx14::add_cv<int>::type, const volatile int);
  CXX14_CONFORMANCE_SAME(cxx14::add_cv<const int>::type, const volatile int);
  CXX14_CONFORMANCE_SAME(cxx14::add_cv<int &>::type, int &);
}

TEST(ApiConformanceTypeTraits, A38)
{
  // CONFORMANCE-ROW: type_traits:A38
  CXX14_CONFORMANCE_SAME(cxx14::remove_reference<int &>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_reference<const int &>::type, const int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_reference<int>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_reference<int *>::type, int *);
}

TEST(ApiConformanceTypeTraits, A39)
{
  // CONFORMANCE-ROW: type_traits:A39
  CXX14_CONFORMANCE_SAME(cxx14::add_lvalue_reference<int>::type, int &);
  CXX14_CONFORMANCE_SAME(cxx14::add_lvalue_reference<const int>::type, const int &);
  CXX14_CONFORMANCE_SAME(cxx14::add_lvalue_reference<void>::type, void);
  CXX14_CONFORMANCE_SAME(cxx14::add_lvalue_reference<tt_Fn0>::type, tt_Fn0 &);
  CXX14_CONFORMANCE_SAME(cxx14::add_lvalue_reference<int &>::type, int &);
}

TEST(ApiConformanceTypeTraits, A40)
{
  // CONFORMANCE-ROW: type_traits:A40
  CXX14_CONFORMANCE_SAME(cxx14::remove_pointer<int *>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_pointer<int * const>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_pointer<int **>::type, int *);
  CXX14_CONFORMANCE_SAME(cxx14::remove_pointer<int>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_pointer<tt_Fn1Ptr>::type, tt_Fn1);
}

TEST(ApiConformanceTypeTraits, A41)
{
  // CONFORMANCE-ROW: type_traits:A41
  CXX14_CONFORMANCE_SAME(cxx14::add_pointer<int>::type, int *);
  CXX14_CONFORMANCE_SAME(cxx14::add_pointer<int &>::type, int *);
  CXX14_CONFORMANCE_SAME(cxx14::add_pointer<void>::type, void *);
  CXX14_CONFORMANCE_SAME(cxx14::add_pointer<tt_Fn1>::type, tt_Fn1Ptr);
}

TEST(ApiConformanceTypeTraits, A42)
{
  // CONFORMANCE-ROW: type_traits:A42
  CXX14_CONFORMANCE_SAME(cxx14::make_signed<unsigned int>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::make_signed<unsigned char>::type, signed char);
  CXX14_CONFORMANCE_SAME(cxx14::make_signed<unsigned short>::type, short);
  CXX14_CONFORMANCE_SAME(cxx14::make_signed<unsigned long>::type, long);
}

TEST(ApiConformanceTypeTraits, A43)
{
  // CONFORMANCE-ROW: type_traits:A43
  CXX14_CONFORMANCE_SAME(cxx14::make_unsigned<int>::type, unsigned int);
  CXX14_CONFORMANCE_SAME(cxx14::make_unsigned<signed char>::type, unsigned char);
  CXX14_CONFORMANCE_SAME(cxx14::make_unsigned<short>::type, unsigned short);
}

TEST(ApiConformanceTypeTraits, A44)
{
  // CONFORMANCE-ROW: type_traits:A44
  CXX14_CONFORMANCE_SAME(cxx14::remove_extent<tt_Arr3>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_extent<tt_Arr34>::type, tt_Arr4);
  CXX14_CONFORMANCE_SAME(cxx14::remove_extent<int>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_extent<tt_ArrUnspec>::type, int);
}

TEST(ApiConformanceTypeTraits, A45)
{
  // CONFORMANCE-ROW: type_traits:A45
  CXX14_CONFORMANCE_SAME(cxx14::remove_all_extents<tt_Arr34>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_all_extents<tt_Arr3>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_all_extents<int>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::remove_all_extents<tt_ArrUnspec>::type, int);
}

TEST(ApiConformanceTypeTraits, A46)
{
  // CONFORMANCE-ROW: type_traits:A46
  CXX14_CONFORMANCE_SAME(cxx14::decay<tt_Arr3>::type, int *);
  CXX14_CONFORMANCE_SAME(cxx14::decay<tt_Arr34>::type, tt_PArr4);
  CXX14_CONFORMANCE_SAME(cxx14::decay<tt_Fn1>::type, tt_Fn1Ptr);
  CXX14_CONFORMANCE_SAME(cxx14::decay<int &>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::decay<const int &>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::decay<int>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::decay<void>::type, void);
}

TEST(ApiConformanceTypeTraits, A47)
{
  // CONFORMANCE-ROW: type_traits:A47
  CXX14_CONFORMANCE_SAME(tt_cond_til::type, int);
  CXX14_CONFORMANCE_SAME(tt_cond_fil::type, long);
  CXX14_CONFORMANCE_SAME(tt_cond_tir::type, int &);
  CXX14_CONFORMANCE_SAME(tt_cond_fir::type, long &);
}

TEST(ApiConformanceTypeTraits, A48)
{
  // CONFORMANCE-ROW: type_traits:A48
  CXX14_CONFORMANCE_SAME(tt_eif_i::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::enable_if<true>::type, void);
  CXX14_CONFORMANCE_SAME(tt_eif_ir::type, int &);
  CXX14_CONFORMANCE_SAME(tt_eif_arr::type, tt_Arr3);
}

TEST(ApiConformanceTypeTraits, A49)
{
  // CONFORMANCE-ROW: type_traits:A49
  CXX14_CONFORMANCE_SAME(tt_common_il::type, long);
  CXX14_CONFORMANCE_SAME(tt_common_id::type, double);
  CXX14_CONFORMANCE_SAME(tt_common_ref::type, int);
  CXX14_CONFORMANCE_SAME(tt_common_ii::type, int);
}

TEST(ApiConformanceTypeTraits, A50)
{
  // CONFORMANCE-ROW: type_traits:A50
  CXX14_CONFORMANCE_SAME(cxx14::rank<int>::type, tt_ic_size0);
  CXX14_CONFORMANCE_SAME(cxx14::rank<tt_Arr3>::type, tt_ic_size1);
  CXX14_CONFORMANCE_SAME(cxx14::rank<tt_Arr34>::type, tt_ic_size2);
  CXX14_CONFORMANCE_SAME(cxx14::rank<tt_ArrUnspec>::type, tt_ic_size1);
}

TEST(ApiConformanceTypeTraits, A51)
{
  // CONFORMANCE-ROW: type_traits:A51
  CXX14_CONFORMANCE_SAME(cxx14::extent<tt_Arr3>::type, tt_ic_size3);
  CXX14_CONFORMANCE_SAME(tt_ext34_0::type, tt_ic_size3);
  CXX14_CONFORMANCE_SAME(tt_ext34_1::type, tt_ic_size4);
  CXX14_CONFORMANCE_SAME(tt_ext_int0::type, tt_ic_size0);
  CXX14_CONFORMANCE_SAME(tt_ext_unspec0::type, tt_ic_size0);
  CXX14_CONFORMANCE_SAME(tt_ext34_2::type, tt_ic_size0);
}

TEST(ApiConformanceTypeTraits, A52)
{
  // CONFORMANCE-ROW: type_traits:A52
  typedef char chk1[(int)sizeof((tt_bind_int_ref(cxx14::declval<int>()), 0)) ==
                            (int)sizeof(int) ? 1 : -1];
  typedef char chk2[(int)sizeof((tt_bind_const_int_ref(cxx14::declval<const int>()), 0)) ==
                            (int)sizeof(int) ? 1 : -1];
  typedef char chk3[(int)sizeof((tt_bind_int_ref(cxx14::declval<int &>()), 0)) ==
                            (int)sizeof(int) ? 1 : -1];
  typedef char chk4[(int)sizeof((cxx14::declval<void>(), 0)) ==
                            (int)sizeof(int) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(chk1);
  CXX14_CONFORMANCE_TYPE(chk2);
  CXX14_CONFORMANCE_TYPE(chk3);
  CXX14_CONFORMANCE_TYPE(chk4);
  int v0 = 0;
  const int v1 = 0;
  tt_bind_int_ref(v0);
  tt_bind_const_int_ref(v1);
  EXPECT_EQ((int)sizeof(int), (int)sizeof(cxx14::declval<int>()));
}

TEST(ApiConformanceTypeTraits, A53)
{
  // CONFORMANCE-ROW: type_traits:A53
  CXX14_CONFORMANCE_FUNC(void, tt_probe_array_swap, (tt_Arr3 &, tt_Arr3 &));
  int a[3] = {1, 2, 3};
  int b[3] = {4, 5, 6};
  cxx14::swap(a, b);
  EXPECT_EQ(4, a[0]);
  EXPECT_EQ(1, b[0]);
}

TEST(ApiConformanceTypeTraits, B01)
{
  // CONFORMANCE-ROW: type_traits:B01
  typedef cxx14::is_constructible<int> b01_0;
  typedef cxx14::is_constructible<int, int> b01_1;
  typedef cxx14::is_constructible<int, int, int> b01_2;
  typedef cxx14::is_constructible<tt_C1, int> b01_3;
  typedef cxx14::is_constructible<tt_C1> b01_4;
  typedef cxx14::is_constructible<tt_Empty> b01_5;
  typedef cxx14::is_constructible<tt_Abstract> b01_6;
  typedef cxx14::is_constructible<tt_C2, int> b01_8;
  typedef cxx14::is_constructible<void> b01_9;
  typedef char b01_0_chk[(b01_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b01_0_chk);
  typedef char b01_1_chk[(b01_1::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b01_1_chk);
  typedef char b01_2_chk[(b01_2::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b01_2_chk);
  typedef char b01_3_chk[(b01_3::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b01_3_chk);
  typedef char b01_4_chk[(b01_4::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b01_4_chk);
  typedef char b01_5_chk[(b01_5::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b01_5_chk);
  typedef char b01_6_chk[(b01_6::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b01_6_chk);
  typedef char b01_8_chk[(b01_8::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b01_8_chk);
  typedef char b01_9_chk[(b01_9::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b01_9_chk);
}

TEST(ApiConformanceTypeTraits, B02)
{
  // CONFORMANCE-ROW: type_traits:B02
  typedef cxx14::is_trivially_constructible<tt_Pod> b02_0;
  typedef cxx14::is_trivially_constructible<tt_C0> b02_1;
  typedef cxx14::is_trivially_constructible<int> b02_2;
  typedef char b02_0_chk[(b02_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b02_0_chk);
  typedef char b02_1_chk[(b02_1::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b02_1_chk);
  typedef char b02_2_chk[(b02_2::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b02_2_chk);
}

TEST(ApiConformanceTypeTraits, B03)
{
  // CONFORMANCE-ROW: type_traits:B03
  typedef cxx14::is_nothrow_constructible<int> b03_0;
  typedef cxx14::is_nothrow_constructible<tt_Pod> b03_1;
  typedef char b03_0_chk[(b03_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b03_0_chk);
  typedef char b03_1_chk[(b03_1::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b03_1_chk);
}

TEST(ApiConformanceTypeTraits, B04)
{
  // CONFORMANCE-ROW: type_traits:B04
  typedef cxx14::is_default_constructible<int> b04_0;
  typedef cxx14::is_default_constructible<tt_Empty> b04_1;
  typedef cxx14::is_default_constructible<tt_Pod> b04_2;
  typedef cxx14::is_default_constructible<tt_C1> b04_3;
  typedef cxx14::is_default_constructible<tt_Abstract> b04_4;
  typedef cxx14::is_default_constructible<void> b04_5;
  typedef cxx14::is_default_constructible<int &> b04_6;
  typedef char b04_0_chk[(b04_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b04_0_chk);
  typedef char b04_1_chk[(b04_1::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b04_1_chk);
  typedef char b04_2_chk[(b04_2::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b04_2_chk);
  typedef char b04_3_chk[(b04_3::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b04_3_chk);
  typedef char b04_4_chk[(b04_4::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b04_4_chk);
  typedef char b04_5_chk[(b04_5::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b04_5_chk);
  typedef char b04_6_chk[(b04_6::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b04_6_chk);
}

TEST(ApiConformanceTypeTraits, B05)
{
  // CONFORMANCE-ROW: type_traits:B05
  typedef cxx14::is_trivially_default_constructible<int> b05_0;
  typedef cxx14::is_trivially_default_constructible<tt_Pod> b05_1;
  typedef cxx14::is_trivially_default_constructible<tt_C0> b05_2;
  typedef char b05_0_chk[(b05_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b05_0_chk);
  typedef char b05_1_chk[(b05_1::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b05_1_chk);
  typedef char b05_2_chk[(b05_2::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b05_2_chk);
}

TEST(ApiConformanceTypeTraits, B06)
{
  // CONFORMANCE-ROW: type_traits:B06
  typedef cxx14::is_nothrow_default_constructible<int> b06_0;
  typedef char b06_0_chk[(b06_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b06_0_chk);
}

TEST(ApiConformanceTypeTraits, B07)
{
  // CONFORMANCE-ROW: type_traits:B07
  typedef cxx14::is_copy_constructible<int> b07_0;
  typedef cxx14::is_copy_constructible<tt_Pod> b07_1;
  typedef cxx14::is_copy_constructible<tt_Abstract> b07_2;
  typedef char b07_0_chk[(b07_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b07_0_chk);
  typedef char b07_1_chk[(b07_1::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b07_1_chk);
  typedef char b07_2_chk[(b07_2::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b07_2_chk);
}

TEST(ApiConformanceTypeTraits, B08)
{
  // CONFORMANCE-ROW: type_traits:B08
  typedef cxx14::is_trivially_copy_constructible<int> b08_0;
  typedef char b08_0_chk[(b08_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b08_0_chk);
}

TEST(ApiConformanceTypeTraits, B09)
{
  // CONFORMANCE-ROW: type_traits:B09
  typedef cxx14::is_nothrow_copy_constructible<int> b09_0;
  typedef char b09_0_chk[(b09_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b09_0_chk);
}

TEST(ApiConformanceTypeTraits, B10)
{
  // CONFORMANCE-ROW: type_traits:B10
  typedef cxx14::is_move_constructible<int> b10_0;
  typedef cxx14::is_move_constructible<tt_Abstract> b10_1;
  typedef char b10_0_chk[(b10_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b10_0_chk);
  typedef char b10_1_chk[(b10_1::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b10_1_chk);
}

TEST(ApiConformanceTypeTraits, B11)
{
  // CONFORMANCE-ROW: type_traits:B11
  typedef cxx14::is_trivially_move_constructible<int> b11_0;
  typedef char b11_0_chk[(b11_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b11_0_chk);
}

TEST(ApiConformanceTypeTraits, B12)
{
  // CONFORMANCE-ROW: type_traits:B12
  typedef cxx14::is_nothrow_move_constructible<int> b12_0;
  typedef char b12_0_chk[(b12_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b12_0_chk);
}

TEST(ApiConformanceTypeTraits, B13)
{
  // CONFORMANCE-ROW: type_traits:B13
  typedef cxx14::is_assignable<int &, int> b13_0;
  typedef cxx14::is_assignable<int, int> b13_1;
  typedef cxx14::is_assignable<const int &, int> b13_2;
  typedef cxx14::is_assignable<tt_Empty &, const tt_Empty &> b13_3;
  typedef char b13_0_chk[(b13_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b13_0_chk);
  typedef char b13_1_chk[(b13_1::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b13_1_chk);
  typedef char b13_2_chk[(b13_2::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b13_2_chk);
  typedef char b13_3_chk[(b13_3::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b13_3_chk);
}

TEST(ApiConformanceTypeTraits, B14)
{
  // CONFORMANCE-ROW: type_traits:B14
  typedef cxx14::is_trivially_assignable<int, int> b14_0;
  typedef cxx14::is_trivially_assignable<const int &, int> b14_1;
  typedef char b14_0_chk[(b14_0::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b14_0_chk);
  typedef char b14_1_chk[(b14_1::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b14_1_chk);
}

TEST(ApiConformanceTypeTraits, B15)
{
  // CONFORMANCE-ROW: type_traits:B15
  typedef cxx14::is_nothrow_assignable<int, int> b15_0;
  typedef cxx14::is_nothrow_assignable<const int &, int> b15_1;
  typedef char b15_0_chk[(b15_0::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b15_0_chk);
  typedef char b15_1_chk[(b15_1::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b15_1_chk);
}

TEST(ApiConformanceTypeTraits, B16)
{
  // CONFORMANCE-ROW: type_traits:B16
  typedef cxx14::is_copy_assignable<int> b16_0;
  typedef cxx14::is_copy_assignable<const int> b16_1;
  typedef char b16_0_chk[(b16_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b16_0_chk);
  typedef char b16_1_chk[(b16_1::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b16_1_chk);
}

TEST(ApiConformanceTypeTraits, B17)
{
  // CONFORMANCE-ROW: type_traits:B17
  typedef cxx14::is_trivially_copy_assignable<int> b17_0;
  typedef char b17_0_chk[(b17_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b17_0_chk);
}

TEST(ApiConformanceTypeTraits, B18)
{
  // CONFORMANCE-ROW: type_traits:B18
  typedef cxx14::is_nothrow_copy_assignable<int> b18_0;
  typedef char b18_0_chk[(b18_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b18_0_chk);
}

TEST(ApiConformanceTypeTraits, B19)
{
  // CONFORMANCE-ROW: type_traits:B19
  typedef cxx14::is_move_assignable<int> b19_0;
  typedef char b19_0_chk[(b19_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b19_0_chk);
}

TEST(ApiConformanceTypeTraits, B20)
{
  // CONFORMANCE-ROW: type_traits:B20
  typedef cxx14::is_trivially_move_assignable<int> b20_0;
  typedef char b20_0_chk[(b20_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b20_0_chk);
}

TEST(ApiConformanceTypeTraits, B21)
{
  // CONFORMANCE-ROW: type_traits:B21
  typedef cxx14::is_nothrow_move_assignable<int> b21_0;
  typedef char b21_0_chk[(b21_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b21_0_chk);
}

TEST(ApiConformanceTypeTraits, B22)
{
  // CONFORMANCE-ROW: type_traits:B22
  typedef cxx14::is_destructible<int> b22_0;
  typedef cxx14::is_destructible<tt_Pod> b22_1;
  typedef cxx14::is_destructible<int &> b22_2;
  typedef cxx14::is_destructible<void> b22_3;
  typedef cxx14::is_destructible<tt_Fn0> b22_4;
  typedef cxx14::is_destructible<tt_PrivateDtor> b22_5;
  typedef cxx14::is_destructible<tt_OneChar[3]> b22_6;
  typedef cxx14::is_destructible<int[2][3]> b22_7;
  typedef char b22_0_chk[(b22_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b22_0_chk);
  typedef char b22_1_chk[(b22_1::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b22_1_chk);
  typedef char b22_2_chk[(b22_2::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b22_2_chk);
  typedef char b22_3_chk[(b22_3::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b22_3_chk);
  typedef char b22_4_chk[(b22_4::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b22_4_chk);
  typedef char b22_5_chk[(b22_5::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b22_5_chk);
  typedef char b22_6_chk[(b22_6::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b22_6_chk);
  typedef char b22_7_chk[(b22_7::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b22_7_chk);
}

TEST(ApiConformanceTypeTraits, B23)
{
  // CONFORMANCE-ROW: type_traits:B23
  typedef cxx14::is_trivially_destructible<int> b23_0;
  typedef cxx14::is_trivially_destructible<tt_Pod> b23_1;
  typedef cxx14::is_trivially_destructible<tt_ThrowDtor> b23_2;
  typedef cxx14::is_trivially_destructible<int[3]> b23_3;
  typedef char b23_0_chk[(b23_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b23_0_chk);
  typedef char b23_1_chk[(b23_1::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b23_1_chk);
  typedef char b23_2_chk[(b23_2::value == 0) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b23_2_chk);
  typedef char b23_3_chk[(b23_3::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b23_3_chk);
}

TEST(ApiConformanceTypeTraits, B24)
{
  // CONFORMANCE-ROW: type_traits:B24
  typedef cxx14::is_nothrow_destructible<int> b24_0;
  typedef char b24_0_chk[(b24_0::value == 1) ? 1 : -1];
  CXX14_CONFORMANCE_TYPE(b24_0_chk);
}

TEST(ApiConformanceTypeTraits, B25)
{
  // CONFORMANCE-ROW: type_traits:B25
  typedef cxx14::is_trivial<int> b25_0;
  typedef cxx14::is_trivial<tt_Pod> b25_1;
  typedef cxx14::is_trivial<tt_NonPod> b25_2;
  typedef cxx14::is_trivial<tt_C1> b25_3;
  typedef cxx14::is_trivial<tt_Poly> b25_4;
  CXX14_CONFORMANCE_SAME(b25_0::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(b25_1::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(b25_2::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(b25_3::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(b25_4::type, cxx14::false_type);
}

TEST(ApiConformanceTypeTraits, B26)
{
  // CONFORMANCE-ROW: type_traits:B26
  typedef cxx14::is_trivially_copyable<int> b26_0;
  typedef cxx14::is_trivially_copyable<tt_Pod> b26_1;
  typedef cxx14::is_trivially_copyable<tt_Poly> b26_2;
  CXX14_CONFORMANCE_SAME(b26_0::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(b26_1::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(b26_2::type, cxx14::false_type);
}

TEST(ApiConformanceTypeTraits, B27)
{
  // CONFORMANCE-ROW: type_traits:B27
  typedef cxx14::is_standard_layout<tt_Pod> b27_0;
  typedef cxx14::is_standard_layout<tt_Poly> b27_1;
  CXX14_CONFORMANCE_SAME(b27_0::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(b27_1::type, cxx14::false_type);
}

TEST(ApiConformanceTypeTraits, B28)
{
  // CONFORMANCE-ROW: type_traits:B28
  typedef cxx14::is_polymorphic<tt_Poly> b28_0;
  typedef cxx14::is_polymorphic<tt_Abstract> b28_1;
  typedef cxx14::is_polymorphic<tt_Empty> b28_2;
  typedef cxx14::is_polymorphic<int> b28_3;
  CXX14_CONFORMANCE_SAME(b28_0::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(b28_1::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(b28_2::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(b28_3::type, cxx14::false_type);
}

TEST(ApiConformanceTypeTraits, B29)
{
  // CONFORMANCE-ROW: type_traits:B29
  typedef cxx14::is_abstract<tt_Abstract> b29_0;
  typedef cxx14::is_abstract<tt_Empty> b29_1;
  typedef cxx14::is_abstract<tt_Poly> b29_2;
  CXX14_CONFORMANCE_SAME(b29_0::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(b29_1::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(b29_2::type, cxx14::false_type);
}

TEST(ApiConformanceTypeTraits, B30)
{
  // CONFORMANCE-ROW: type_traits:B30
  typedef cxx14::is_convertible<int, long> b30_0;
  typedef cxx14::is_convertible<int, void> b30_1;
  typedef cxx14::is_convertible<int *, void *> b30_2;
  typedef cxx14::is_convertible<void *, int *> b30_3;
  typedef cxx14::is_convertible<int, int &> b30_4;
  typedef cxx14::is_convertible<int &, int> b30_5;
  typedef cxx14::is_convertible<tt_Abstract, int> b30_6;
  typedef cxx14::is_convertible<tt_Abstract, tt_Abstract> b30_7;
  CXX14_CONFORMANCE_SAME(b30_0::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(b30_1::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(b30_2::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(b30_3::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(b30_4::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(b30_5::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(b30_6::type, cxx14::false_type);
  CXX14_CONFORMANCE_SAME(b30_7::type, cxx14::false_type);
}

TEST(ApiConformanceTypeTraits, B31)
{
  // CONFORMANCE-ROW: type_traits:B31
  typedef cxx14::aligned_storage<16, 8> b31_0;
  typedef cxx14::aligned_storage<8> b31_1;
  typedef cxx14::integral_constant<bool, (cxx14::alignment_of<b31_0::type>::value >= 8)> b31_chk_align;
  typedef cxx14::integral_constant<bool, (sizeof(b31_0::type) >= 16)> b31_chk_size;
  typedef cxx14::integral_constant<bool, (sizeof(b31_1::type) >= 8)> b31_chk_size2;
  CXX14_CONFORMANCE_TYPE(b31_0::type);
  CXX14_CONFORMANCE_TYPE(b31_1::type);
  CXX14_CONFORMANCE_SAME(b31_chk_align::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(b31_chk_size::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(b31_chk_size2::type, cxx14::true_type);
}

TEST(ApiConformanceTypeTraits, B32)
{
  // CONFORMANCE-ROW: type_traits:B32
  typedef cxx14::aligned_union<16, char, double> b32_0;
  typedef cxx14::aligned_union<8, char, char, char, char, char, char, char, char> b32_1;
  typedef cxx14::integral_constant<bool, (b32_0::size_value >= 16)> b32_chk_size;
  typedef cxx14::integral_constant<bool, (b32_0::alignment_value >= 1)> b32_chk_align;
  typedef cxx14::integral_constant<bool, (sizeof(b32_1::type) >= 8)> b32_chk_size2;
  CXX14_CONFORMANCE_TYPE(b32_0::type);
  CXX14_CONFORMANCE_TYPE(b32_1::type);
  CXX14_CONFORMANCE_SAME(b32_chk_size::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(b32_chk_align::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(b32_chk_size2::type, cxx14::true_type);
}

TEST(ApiConformanceTypeTraits, B33)
{
  // CONFORMANCE-ROW: type_traits:B33
  typedef cxx14::integral_constant<bool, (cxx14::alignment_of<char>::value == 1)> b33_chk_char;
  typedef cxx14::integral_constant<bool, (cxx14::alignment_of<int>::value == 4)> b33_chk_int;
  typedef cxx14::integral_constant<bool, (cxx14::alignment_of<tt_Empty>::value >= 1)> b33_chk_empty;
  CXX14_CONFORMANCE_SAME(b33_chk_char::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(b33_chk_int::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(b33_chk_empty::type, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::alignment_of<int>::value_type, ::std::size_t);
  CXX14_CONFORMANCE_SAME(cxx14::alignment_of<int>::type, tt_ic_size4);
}

TEST(ApiConformanceTypeTraits, B34)
{
  // CONFORMANCE-ROW: type_traits:B34
  // 双模式：C++98 无右值引用 → add_rvalue_reference 退化为 add_lvalue_reference；
  // C++11+ 消费方言按标准返回 T&&（契约 B34 双模式说明）。
#if CXX14_LANG_VERSION >= 201103L
  CXX14_CONFORMANCE_SAME(cxx14::add_rvalue_reference<int>::type, int &&);
  CXX14_CONFORMANCE_SAME(cxx14::add_rvalue_reference<int &>::type, int &);
  CXX14_CONFORMANCE_SAME(cxx14::add_rvalue_reference<int &&>::type, int &&);
#else
  CXX14_CONFORMANCE_SAME(cxx14::add_rvalue_reference<int>::type, cxx14::add_lvalue_reference<int>::type);
  CXX14_CONFORMANCE_SAME(cxx14::add_rvalue_reference<int &>::type, cxx14::add_lvalue_reference<int &>::type);
#endif
  CXX14_CONFORMANCE_SAME(cxx14::add_rvalue_reference<void>::type, void);
}

TEST(ApiConformanceTypeTraits, B35)
{
  // CONFORMANCE-ROW: type_traits:B35
  CXX14_CONFORMANCE_TYPE(cxx14::underlying_type<tt_Enum>);
}

TEST(ApiConformanceTypeTraits, B36)
{
  // CONFORMANCE-ROW: type_traits:B36
  typedef cxx14::common_type<int, long, char> b36_0;
  typedef cxx14::common_type<int, long, double> b36_1;
  typedef cxx14::common_type<const int &, int &, long> b36_2;
  typedef cxx14::common_type<int, long, char, short, unsigned int, float, double, long double> b36_3;
  CXX14_CONFORMANCE_SAME(b36_0::type, long);
  CXX14_CONFORMANCE_SAME(b36_1::type, double);
  CXX14_CONFORMANCE_SAME(b36_2::type, long);
  CXX14_CONFORMANCE_SAME(b36_3::type, long double);
}
