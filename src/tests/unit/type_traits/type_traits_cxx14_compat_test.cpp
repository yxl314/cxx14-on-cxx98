// ===========================================================================
// type_traits_cxx14_compat_test.cpp
//
// cxx14/type_traits 的 C++14 <type_traits> 公开面对齐自测：
//   * 每个“已实现”的公开名至少一条编译期断言，覆盖正例与反例；
//   * 矩阵里标“不模拟”的名字不测试（见 docs/cxx14差分-01-类型萃取.md）；
//   * 全部检查在编译期完成（CXX14_STATIC_ASSERT），main 只做运行时收尾。
//
// 编译（在 src/ 或仓库根目录）：
//   g++ -std=c++98 -Wall -Wextra -pedantic -Werror
//       -I src/include src/tests/type_traits_cxx14_compat_test.cpp -o
//       /tmp/ttc14
//
// 说明：
//   - long long 族是 C++11 扩展类型，C++98 -pedantic 下直接书写会告警；本测试
//     用 __extension__ typedef 引入别名，验证库的 long long 支持。
// ===========================================================================

#include <gtest/gtest.h>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstdio>

/* C++11 扩展整型：long long 族在 -std=c++98 -pedantic 下的告警名与抑制方式
   随编译器版本不同（实测：GCC 4.4.7 只认 __extension__；GCC 13.3 对
   __extension__ 不认、需 -Wlong-long pragma；GCC 15.2 已放宽；Clang 22 的告警
   名是 -Wc++11-long-long）。这里与库头采用同一分档策略。 */
#if defined(__clang__)
#define CXX14_TEST_LL_PUSH                                                     \
  _Pragma("clang diagnostic push")                                             \
    _Pragma("clang diagnostic ignored \"-Wc++11-long-long\"")
#define CXX14_TEST_LL_POP _Pragma("clang diagnostic pop")
#elif defined(__GNUC__)                                                        \
  && (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 6))
#define CXX14_TEST_LL_PUSH                                                     \
  _Pragma("GCC diagnostic push")                                               \
    _Pragma("GCC diagnostic ignored \"-Wlong-long\"")
#define CXX14_TEST_LL_POP _Pragma("GCC diagnostic pop")
#else
#define CXX14_TEST_LL_PUSH
#define CXX14_TEST_LL_POP
#endif

CXX14_TEST_LL_PUSH
/* cxx14 适配（MSVC）：__extension__ 是 GNU 扩展关键字，MSVC 无；库的
   CXX14_EXTENSION 在 GCC 下展开为 __extension__（继续压 -pedantic 告警）、
   在 MSVC 下为空。语义相同，两族编译器均可编译。 */
CXX14_EXTENSION typedef long long tc_long_long;
CXX14_EXTENSION typedef unsigned long long tc_unsigned_long_long;
CXX14_TEST_LL_POP

/* 自测用类型。放全局作用域，避免 clang -Wunused-member-function
 * 对内链接类告警。 */

struct tc_empty
{
};

struct tc_non_empty
{
  int member;
};

struct tc_base
{
};

struct tc_derived : tc_base
{
};

struct tc_unrelated
{
};

struct tc_convertible
{
  operator int() const;
};

enum tc_enum
{
  tc_enum_value = 0
};

/* union：有 __is_union 内建时 is_class 判假、is_union 判真（精确）。 */
union tc_union
{
  int member;
};

struct tc_members
{
  int obj;
  void fn();
  void const_fn() const;
};

/* 多态类（虚函数）/ 虚析构类 / 抽象类（纯虚）：B 类属性判定用。 */
struct tc_polymorphic
{
  virtual void fn();
};

struct tc_virtual_dtor
{
  virtual ~tc_virtual_dtor();
};

struct tc_abstract
{
  virtual void pure() = 0;
};

/* 纯 C++98 普通布局类（无用户构造）与带用户默认构造的类：B 类分档测试用。 */
struct tc_plain
{
  int member;
};

struct tc_user_default_ctor
{
  tc_user_default_ctor();
};

/* 只有平凡构造成员但有虚析构的类：nothrow 语义边界测试用。 */
struct tc_virtual_dtor_implicit_ctor
{
  virtual ~tc_virtual_dtor_implicit_ctor();
};

/* 探测 T 是否有嵌套 type（验证 enable_if<false> 无 type 的 SFINAE 行为）。 */
template <typename T>
struct tc_has_type
{
  template <typename U>
  static char test(typename U::type *);

  template <typename U>
  static char (&test(...))[2];

  enum
  {
    value = sizeof(test<T>(0)) == 1 ? 1 : 0
  };
};

/* ────────────────────── 常量与逻辑 ────────────────────── */

CXX14_STATIC_ASSERT((cxx14::integral_constant<int, 7>::value == 7), ic_value_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::integral_constant<int, 7>::value_type, int>::value),
  ic_value_type_);
CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::integral_constant<int, 7>::type,
                                    cxx14::integral_constant<int, 7> >::value),
                    ic_type_);
CXX14_STATIC_ASSERT((cxx14::true_type::value), true_type_value_);
CXX14_STATIC_ASSERT((!cxx14::false_type::value), false_type_value_);
/* true_type/false_type 与 integral_constant<bool, true/false> 是同一类型。 */
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::true_type,
                  cxx14::integral_constant<bool, true> >::value),
  true_type_identity_);
/* 逻辑类型（conjunction/disjunction/negation）是 C++17 接口，按范围口径不提供；
   负向测试 neg_type_traits_conjunction 等固化。 */

/* ────────────────────── 条件选择 / enable_if / conditional
 * ────────────────────── */

CXX14_STATIC_ASSERT((tc_has_type<cxx14::enable_if<true, int> >::value),
                    enable_if_true_);
CXX14_STATIC_ASSERT((!tc_has_type<cxx14::enable_if<false, int> >::value),
                    enable_if_false_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::enable_if<true, long>::type, long>::value),
  enable_if_type_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::conditional<true, int, long>::type, int>::value),
  conditional_true_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::conditional<false, int, long>::type, long>::value),
  conditional_false_);

/* ────────────────────── decay ────────────────────── */

CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::decay<int>::type, int>::value),
                    decay_int_);
CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::decay<const int>::type, int>::value),
                    decay_const_);
CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::decay<int &>::type, int>::value),
                    decay_ref_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::decay<const int &>::type, int>::value),
  decay_const_ref_);
CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::decay<int[3]>::type, int *>::value),
                    decay_array_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::decay<int[3][4]>::type, int (*)[4]>::value),
  decay_array2_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::decay<const int[3]>::type, const int *>::value),
  decay_const_array_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::decay<void()>::type, void (*)()>::value),
  decay_function_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::decay<void (&)()>::type, void (*)()>::value),
  decay_function_ref_);
CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::decay<void>::type, void>::value),
                    decay_void_);

/* ────────────────────── common_type ────────────────────── */

CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::common_type<int>::type, int>::value),
                    common_one_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::common_type<const int &>::type, int>::value),
  common_one_decay_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::common_type<int, long>::type, long>::value),
  common_int_long_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::common_type<int, double>::type, double>::value),
  common_int_double_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::common_type<const int &, long>::type, long>::value),
  common_decay_first_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::common_type<tc_derived *, tc_base *>::type,
                  tc_base *>::value),
  common_ptr_derived_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::common_type<tc_base *, tc_derived *>::type,
                  tc_base *>::value),
  common_ptr_base_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::common_type<int *, void *>::type, void *>::value),
  common_ptr_void_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::common_type<void, void>::type, void>::value),
  common_void_void_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::common_type<int, long, double>::type, double>::value),
  common_three_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::common_type<int, long, double, char>::type,
                  double>::value),
  common_four_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::common_type<int, long, double, char, short>::type,
                  double>::value),
  common_five_);

/* ────────────────────── 基础类别判定 ────────────────────── */

CXX14_STATIC_ASSERT((cxx14::is_integral<bool>::value), integral_bool_);
CXX14_STATIC_ASSERT((cxx14::is_integral<char>::value), integral_char_);
CXX14_STATIC_ASSERT((cxx14::is_integral<unsigned long>::value),
                    integral_ulong_);
CXX14_STATIC_ASSERT((cxx14::is_integral<const int>::value), integral_const_);
CXX14_STATIC_ASSERT((cxx14::is_integral<tc_long_long>::value),
                    integral_long_long_);
CXX14_STATIC_ASSERT((cxx14::is_integral<tc_unsigned_long_long>::value),
                    integral_unsigned_long_long_);
CXX14_STATIC_ASSERT((!cxx14::is_integral<float>::value), integral_float_false_);
CXX14_STATIC_ASSERT((!cxx14::is_integral<int *>::value),
                    integral_pointer_false_);
CXX14_STATIC_ASSERT((!cxx14::is_integral<tc_enum>::value),
                    integral_enum_false_);
CXX14_STATIC_ASSERT((!cxx14::is_integral<tc_base>::value),
                    integral_class_false_);

CXX14_STATIC_ASSERT((cxx14::is_floating_point<float>::value), floating_float_);
CXX14_STATIC_ASSERT((cxx14::is_floating_point<long double>::value),
                    floating_ldouble_);
CXX14_STATIC_ASSERT((cxx14::is_floating_point<const double>::value),
                    floating_const_);
CXX14_STATIC_ASSERT((!cxx14::is_floating_point<int>::value),
                    floating_int_false_);

CXX14_STATIC_ASSERT((cxx14::is_arithmetic<double>::value), arithmetic_float_);
CXX14_STATIC_ASSERT((cxx14::is_arithmetic<int>::value), arithmetic_int_);
CXX14_STATIC_ASSERT((!cxx14::is_arithmetic<tc_enum>::value),
                    arithmetic_enum_false_);
CXX14_STATIC_ASSERT((!cxx14::is_arithmetic<int *>::value),
                    arithmetic_pointer_false_);

CXX14_STATIC_ASSERT((cxx14::is_fundamental<void>::value), fundamental_void_);
CXX14_STATIC_ASSERT((cxx14::is_fundamental<int>::value), fundamental_int_);
CXX14_STATIC_ASSERT((!cxx14::is_fundamental<int *>::value),
                    fundamental_pointer_false_);

CXX14_STATIC_ASSERT((cxx14::is_object<int>::value), object_int_);
CXX14_STATIC_ASSERT((cxx14::is_object<int *>::value), object_pointer_);
CXX14_STATIC_ASSERT((cxx14::is_object<int[3]>::value), object_array_);
CXX14_STATIC_ASSERT((cxx14::is_object<tc_base>::value), object_class_);
CXX14_STATIC_ASSERT((!cxx14::is_object<void>::value), object_void_false_);
CXX14_STATIC_ASSERT((!cxx14::is_object<void()>::value), object_function_false_);
CXX14_STATIC_ASSERT((!cxx14::is_object<int &>::value), object_ref_false_);

CXX14_STATIC_ASSERT((cxx14::is_scalar<int>::value), scalar_int_);
CXX14_STATIC_ASSERT((cxx14::is_scalar<tc_enum>::value), scalar_enum_);
CXX14_STATIC_ASSERT((cxx14::is_scalar<int *>::value), scalar_pointer_);
CXX14_STATIC_ASSERT((cxx14::is_scalar<int tc_members::*>::value),
                    scalar_member_pointer_);
CXX14_STATIC_ASSERT((!cxx14::is_scalar<tc_base>::value), scalar_class_false_);
CXX14_STATIC_ASSERT((!cxx14::is_scalar<int[3]>::value), scalar_array_false_);
CXX14_STATIC_ASSERT((!cxx14::is_scalar<void>::value), scalar_void_false_);

CXX14_STATIC_ASSERT((cxx14::is_compound<tc_base>::value), compound_class_);
CXX14_STATIC_ASSERT((cxx14::is_compound<int *>::value), compound_pointer_);
CXX14_STATIC_ASSERT((cxx14::is_compound<int[3]>::value), compound_array_);
CXX14_STATIC_ASSERT((!cxx14::is_compound<int>::value), compound_int_false_);
CXX14_STATIC_ASSERT((!cxx14::is_compound<void>::value), compound_void_false_);

/* ────────────────────── 引用 / 成员指针判定 ────────────────────── */

CXX14_STATIC_ASSERT((cxx14::is_lvalue_reference<int &>::value), lref_true_);
CXX14_STATIC_ASSERT((!cxx14::is_lvalue_reference<int>::value), lref_false_);
CXX14_STATIC_ASSERT((!cxx14::is_rvalue_reference<int &>::value), rref_false_);
/* C++98 类型空间里不存在右值引用：恒 false 是语言范围等价。 */
CXX14_STATIC_ASSERT((!cxx14::is_rvalue_reference<int>::value), rref_int_false_);

CXX14_STATIC_ASSERT((cxx14::is_member_pointer<int tc_members::*>::value),
                    member_ptr_obj_);
CXX14_STATIC_ASSERT((cxx14::is_member_pointer<void (tc_members::*)()>::value),
                    member_ptr_fn_);
CXX14_STATIC_ASSERT((cxx14::is_member_pointer<int>::value == false),
                    member_ptr_false_);
CXX14_STATIC_ASSERT((cxx14::is_member_pointer<int *>::value == false),
                    member_ptr_ptr_false_);

CXX14_STATIC_ASSERT((cxx14::is_member_object_pointer<int tc_members::*>::value),
                    member_obj_true_);
CXX14_STATIC_ASSERT(
  (!cxx14::is_member_object_pointer<void (tc_members::*)()>::value),
  member_obj_fn_false_);

CXX14_STATIC_ASSERT(
  (cxx14::is_member_function_pointer<void (tc_members::*)()>::value),
  member_fn_true_);
CXX14_STATIC_ASSERT(
  (cxx14::is_member_function_pointer<void (tc_members::*)() const>::value),
  member_fn_const_true_);
CXX14_STATIC_ASSERT(
  (!cxx14::is_member_function_pointer<int tc_members::*>::value),
  member_fn_obj_false_);

/* ────────────────────── is_enum（近似）────────────────────── */

CXX14_STATIC_ASSERT((cxx14::is_enum<tc_enum>::value), enum_true_);
CXX14_STATIC_ASSERT((cxx14::is_enum<const tc_enum>::value), enum_const_true_);
CXX14_STATIC_ASSERT((!cxx14::is_enum<int>::value), enum_int_false_);
CXX14_STATIC_ASSERT((!cxx14::is_enum<int *>::value), enum_pointer_false_);
CXX14_STATIC_ASSERT((!cxx14::is_enum<tc_base>::value), enum_class_false_);
CXX14_STATIC_ASSERT((!cxx14::is_enum<void>::value), enum_void_false_);
CXX14_STATIC_ASSERT((!cxx14::is_enum<tc_union>::value), enum_union_false_);

/* ────────────────────── 有符号 / 无符号 ────────────────────── */

CXX14_STATIC_ASSERT((cxx14::is_signed<int>::value), signed_int_);
CXX14_STATIC_ASSERT((cxx14::is_signed<signed char>::value), signed_char_);
CXX14_STATIC_ASSERT((!cxx14::is_signed<unsigned int>::value),
                    signed_uint_false_);
CXX14_STATIC_ASSERT((!cxx14::is_signed<bool>::value), signed_bool_false_);
/* std 语义：is_signed 对算术类型判 T(-1) < T(0)，浮点也判真。 */
CXX14_STATIC_ASSERT((cxx14::is_signed<float>::value), signed_float_);
CXX14_STATIC_ASSERT((cxx14::is_signed<double>::value), signed_double_);
CXX14_STATIC_ASSERT((cxx14::is_signed<long double>::value), signed_ldouble_);
CXX14_STATIC_ASSERT((cxx14::is_signed<const float>::value),
                    signed_const_float_);
CXX14_STATIC_ASSERT((!cxx14::is_signed<tc_enum>::value), signed_enum_false_);
/* char / wchar_t 的有符号性由实现定义：断言库的结论与语言事实一致。 */
CXX14_STATIC_ASSERT(((bool)(cxx14::is_signed<char>::value == ((char)-1 < 0))),
                    signed_char_impl_);
CXX14_STATIC_ASSERT(((bool)(cxx14::is_signed<wchar_t>::value
                            == ((wchar_t)-1 < 0))),
                    signed_wchar_impl_);

CXX14_STATIC_ASSERT((cxx14::is_unsigned<unsigned int>::value), unsigned_uint_);
CXX14_STATIC_ASSERT((cxx14::is_unsigned<bool>::value), unsigned_bool_);
CXX14_STATIC_ASSERT((!cxx14::is_unsigned<int>::value), unsigned_int_false_);
CXX14_STATIC_ASSERT((!cxx14::is_unsigned<float>::value), unsigned_float_false_);
CXX14_STATIC_ASSERT((!cxx14::is_unsigned<tc_enum>::value),
                    unsigned_enum_false_);

/* ────────────────────── 属性判定（新增部分）────────────────────── */

CXX14_STATIC_ASSERT((cxx14::is_same<int, int>::value), same_true_);
CXX14_STATIC_ASSERT((!cxx14::is_same<int, long>::value), same_false_);
CXX14_STATIC_ASSERT((cxx14::is_base_of<tc_base, tc_derived>::value),
                    base_of_true_);
CXX14_STATIC_ASSERT((cxx14::is_base_of<tc_base, tc_base>::value),
                    base_of_same_);
CXX14_STATIC_ASSERT((!cxx14::is_base_of<tc_derived, tc_base>::value),
                    base_of_false_);
CXX14_STATIC_ASSERT((cxx14::is_empty<tc_empty>::value), empty_true_);
CXX14_STATIC_ASSERT((!cxx14::is_empty<tc_non_empty>::value), empty_false_);
CXX14_STATIC_ASSERT((cxx14::is_convertible<int, long>::value),
                    convertible_true_);
CXX14_STATIC_ASSERT((!cxx14::is_convertible<int *, tc_unrelated *>::value),
                    convertible_false_);

/* is_final：C++98 无 final 语义（C 类），按 docs 不提供；负向测试
   neg_type_traits_is_final 固化。 */

/* ────────────────────── add_cv 变换 ────────────────────── */

CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_const<int>::type, const int>::value),
  add_const_int_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_volatile<int>::type, volatile int>::value),
  add_volatile_int_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_cv<int>::type, const volatile int>::value),
  add_cv_int_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_const<const int>::type, const int>::value),
  add_const_idempotent_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_const<int &>::type, int &>::value),
  add_const_reference_);
/* 函数类型加 cv 无意义：标准返回 T 本身。 */
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_const<void()>::type, void()>::value),
  add_const_function_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_volatile<void()>::type, void()>::value),
  add_volatile_function_);

/* ────────────────────── make_signed / make_unsigned ────────────────────── */

CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::make_signed<int>::type, int>::value),
                    make_signed_int_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::make_signed<unsigned int>::type, int>::value),
  make_signed_uint_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::make_signed<unsigned char>::type, signed char>::value),
  make_signed_uchar_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::make_signed<unsigned short>::type, short>::value),
  make_signed_ushort_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::make_signed<unsigned long>::type, long>::value),
  make_signed_ulong_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::make_signed<tc_unsigned_long_long>::type,
                  tc_long_long>::value),
  make_signed_ullong_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::make_signed<const int>::type, const int>::value),
  make_signed_cv_);
/* wchar_t 按**宽度**映射（BUG-TT-007）：4 字节实现（Linux/macOS LP64，
   libstdc++ __make_signed(wchar_t) 恒为 int）→ int / unsigned int；
   2 字节实现（Windows MSVC/MinGW、-fshort-wchar）→ short / unsigned short
   （对齐 MSVC/MinGW 的 std::make_signed<wchar_t>）。N2 修复：原断言把
   x86_64 Linux 的 libstdc++ 结果写死，MSVC 上 2 字节 wchar_t 必然不匹配。 */
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::make_signed<wchar_t>::type,
                  cxx14::conditional<(sizeof(wchar_t) >= sizeof(int)),
                                     int, short>::type>::value),
  make_signed_wchar_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::make_unsigned<wchar_t>::type,
                  cxx14::conditional<(sizeof(wchar_t) >= sizeof(int)),
                                     unsigned int, unsigned short>::type>::value),
  make_unsigned_wchar_);

CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::make_unsigned<int>::type, unsigned int>::value),
  make_unsigned_int_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::make_unsigned<char>::type, unsigned char>::value),
  make_unsigned_char_);
CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::make_unsigned<unsigned long>::type,
                                    unsigned long>::value),
                    make_unsigned_ulong_);
CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::make_unsigned<tc_long_long>::type,
                                    tc_unsigned_long_long>::value),
                    make_unsigned_llong_);
CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::make_unsigned<volatile int>::type,
                                    volatile unsigned int>::value),
                    make_unsigned_cv_);

/* ────────────────────── rank ────────────────────── */

CXX14_STATIC_ASSERT((cxx14::rank<int>::value == 0), rank_zero_);
CXX14_STATIC_ASSERT((cxx14::rank<int[3]>::value == 1), rank_one_);
CXX14_STATIC_ASSERT((cxx14::rank<int[3][4]>::value == 2), rank_two_);
CXX14_STATIC_ASSERT((cxx14::rank<int[][4]>::value == 2), rank_two_unsized_);
CXX14_STATIC_ASSERT((cxx14::rank<const int[3]>::value == 1), rank_const_);

/* ────────────────────── 对齐设施 ────────────────────── */

CXX14_STATIC_ASSERT((cxx14::alignment_of<char>::value >= 1), alignment_char_);
CXX14_STATIC_ASSERT((cxx14::alignment_of<int>::value >= 1), alignment_int_);

/* aligned_storage：至少 Len 字节，对齐为 Align。 */
CXX14_STATIC_ASSERT((sizeof(cxx14::aligned_storage<16>::type) >= 16),
                    aligned_storage_size_);
CXX14_STATIC_ASSERT(
  (cxx14::alignment_of<cxx14::aligned_storage<1, 8>::type>::value == 8),
  aligned_storage_align8_);
CXX14_STATIC_ASSERT(
  (cxx14::alignment_of<cxx14::aligned_storage<16, 16>::type>::value == 16),
  aligned_storage_align16_);
CXX14_STATIC_ASSERT((sizeof(cxx14::aligned_storage<3, 8>::type) >= 3),
                    aligned_storage_small_);

/* aligned_union：size_value / alignment_value / type 的关系。 */
typedef cxx14::aligned_union<8, int, double> au_one;
CXX14_STATIC_ASSERT((au_one::size_value == sizeof(double)),
                    aligned_union_size_);
CXX14_STATIC_ASSERT((au_one::alignment_value
                     == cxx14::alignment_of<double>::value),
                    aligned_union_align_);
CXX14_STATIC_ASSERT((sizeof(au_one::type) >= au_one::size_value),
                    aligned_union_type_size_);
CXX14_STATIC_ASSERT((cxx14::alignment_of<au_one::type>::value
                     == au_one::alignment_value),
                    aligned_union_type_align_);

typedef cxx14::aligned_union<32, char, int> au_three;
CXX14_STATIC_ASSERT((au_three::size_value == 32), aligned_union_len_);
CXX14_STATIC_ASSERT((au_three::alignment_value
                     == cxx14::alignment_of<int>::value),
                    aligned_union_align_int_);

/* ===========================================================================
 * A/B 项增量（2026-12 合规对齐，依据 docs/cxx14模拟-01-类型萃取.md）
 *
 * 全部断言按「三端（GCC 4.4.7 / GCC 9.1.1 / GCC 15.2 / Clang 22）共同成立」
 * 选取；只有“内建精确 vs 无内建近似”会不同的项，才用 CXX14_HAS_TT_* 分档。
 * ===========================================================================
 */

/* ── A：is_union / is_class 精确化 ── */
CXX14_STATIC_ASSERT((cxx14::is_union<tc_union>::value), union_true_);
CXX14_STATIC_ASSERT((!cxx14::is_union<tc_base>::value), union_class_false_);
CXX14_STATIC_ASSERT((!cxx14::is_union<int>::value), union_int_false_);
/* 有 __is_class 内建时 union 判假（旧成员指针回退会判真——回退端已知近似）。 */
CXX14_STATIC_ASSERT((!cxx14::is_class<tc_union>::value), class_union_false_);

/* ── A：add_rvalue_reference（C++98 无右值引用，退化为左值引用形态）── */
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_rvalue_reference<int>::type, int &>::value),
  add_rvalue_ref_int_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_rvalue_reference<int &>::type, int &>::value),
  add_rvalue_ref_ref_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_rvalue_reference<void>::type, void>::value),
  add_rvalue_ref_void_);
CXX14_STATIC_ASSERT((cxx14::is_same<
                      cxx14::add_rvalue_reference<const void>::type,
                      const void>::value),
                    add_rvalue_ref_const_void_);

/* ── B：属性判定（内建精确；无内建恒 false 近似）── */
CXX14_STATIC_ASSERT((cxx14::is_polymorphic<tc_polymorphic>::value),
                    polymorphic_true_);
CXX14_STATIC_ASSERT((!cxx14::is_polymorphic<tc_plain>::value),
                    polymorphic_plain_false_);
CXX14_STATIC_ASSERT((cxx14::is_abstract<tc_abstract>::value), abstract_true_);
CXX14_STATIC_ASSERT((!cxx14::is_abstract<tc_plain>::value),
                    abstract_plain_false_);
CXX14_STATIC_ASSERT(
  (cxx14::has_virtual_destructor<tc_virtual_dtor>::value),
  virtual_dtor_true_);
CXX14_STATIC_ASSERT(
  (!cxx14::has_virtual_destructor<tc_plain>::value),
  virtual_dtor_plain_false_);

/* ── B：trivial / standard-layout（各端共同成立的保守事实）── */
CXX14_STATIC_ASSERT((cxx14::is_trivial<int>::value), trivial_int_);
CXX14_STATIC_ASSERT((!cxx14::is_trivial<int &>::value), trivial_ref_false_);
CXX14_STATIC_ASSERT((cxx14::is_trivial<int[3]>::value), trivial_array_);
CXX14_STATIC_ASSERT((cxx14::is_trivial<tc_plain>::value), trivial_plain_);
CXX14_STATIC_ASSERT((!cxx14::is_trivial<tc_user_default_ctor>::value),
                    trivial_user_ctor_false_);
CXX14_STATIC_ASSERT((!cxx14::is_trivial<void>::value), trivial_void_false_);

CXX14_STATIC_ASSERT((cxx14::is_trivially_copyable<int>::value),
                    trivially_copyable_int_);
CXX14_STATIC_ASSERT((!cxx14::is_trivially_copyable<int &>::value),
                    trivially_copyable_ref_false_);
CXX14_STATIC_ASSERT((cxx14::is_trivially_copyable<int[3]>::value),
                    trivially_copyable_array_);
CXX14_STATIC_ASSERT((cxx14::is_trivially_copyable<tc_plain>::value),
                    trivially_copyable_plain_);
CXX14_STATIC_ASSERT(
  (cxx14::is_trivially_copyable<tc_user_default_ctor>::value),
  trivially_copyable_user_ctor_);
CXX14_STATIC_ASSERT((!cxx14::is_trivially_copyable<tc_polymorphic>::value),
                    trivially_copyable_polymorphic_false_);

CXX14_STATIC_ASSERT((cxx14::is_standard_layout<int>::value),
                    standard_layout_int_);
CXX14_STATIC_ASSERT((!cxx14::is_standard_layout<int &>::value),
                    standard_layout_ref_false_);
CXX14_STATIC_ASSERT((cxx14::is_standard_layout<int[3]>::value),
                    standard_layout_array_);
CXX14_STATIC_ASSERT((cxx14::is_standard_layout<tc_plain>::value),
                    standard_layout_plain_);
CXX14_STATIC_ASSERT((!cxx14::is_standard_layout<tc_polymorphic>::value),
                    standard_layout_polymorphic_false_);

CXX14_STATIC_ASSERT(
  (cxx14::is_trivially_default_constructible<int>::value),
  trivially_default_ctor_int_);
CXX14_STATIC_ASSERT(
  (cxx14::is_trivially_default_constructible<tc_plain>::value),
  trivially_default_ctor_plain_);
CXX14_STATIC_ASSERT(
  (!cxx14::is_trivially_default_constructible<tc_user_default_ctor>::value),
  trivially_default_ctor_user_false_);
CXX14_STATIC_ASSERT(
  (cxx14::is_trivially_copy_constructible<int>::value),
  trivially_copy_ctor_int_);
CXX14_STATIC_ASSERT(
  (cxx14::is_trivially_copy_constructible<int &>::value),
  trivially_copy_ctor_ref_);
CXX14_STATIC_ASSERT(
  (cxx14::is_trivially_copy_constructible<tc_plain>::value),
  trivially_copy_ctor_plain_);
CXX14_STATIC_ASSERT((cxx14::is_trivially_copy_assignable<int>::value),
                    trivially_copy_assign_int_);
CXX14_STATIC_ASSERT((cxx14::is_trivially_copy_assignable<tc_plain>::value),
                    trivially_copy_assign_plain_);
CXX14_STATIC_ASSERT((cxx14::is_trivially_destructible<int>::value),
                    trivially_dtor_int_);
CXX14_STATIC_ASSERT((cxx14::is_trivially_destructible<int &>::value),
                    trivially_dtor_ref_);
CXX14_STATIC_ASSERT((cxx14::is_trivially_destructible<tc_plain>::value),
                    trivially_dtor_plain_);
CXX14_STATIC_ASSERT(
  (!cxx14::is_trivially_destructible<tc_virtual_dtor>::value),
  trivially_dtor_virtual_false_);
CXX14_STATIC_ASSERT(
  (cxx14::is_trivially_constructible<tc_plain>::value),
  trivially_constructible_plain_);
CXX14_STATIC_ASSERT(
  (cxx14::is_trivially_constructible<tc_plain, const tc_plain &>::value),
  trivially_constructible_plain_copy_);
/* 移动即拷贝：move 形态与 copy 形态同值（C++98 无移动构造）。 */
CXX14_STATIC_ASSERT(
  (cxx14::is_trivially_move_constructible<tc_plain>::value
   == cxx14::is_trivially_copy_constructible<tc_plain>::value),
  trivially_move_ctor_copy_same_);
CXX14_STATIC_ASSERT(
  (cxx14::is_trivially_move_assignable<tc_plain>::value
   == cxx14::is_trivially_copy_assignable<tc_plain>::value),
  trivially_move_assign_copy_same_);

/* ── B：可构造 / 可赋值 / 可析构（各端共同成立的保守事实）── */
CXX14_STATIC_ASSERT((cxx14::is_default_constructible<int>::value),
                    default_constructible_int_);
CXX14_STATIC_ASSERT((cxx14::is_default_constructible<tc_plain>::value),
                    default_constructible_plain_);
CXX14_STATIC_ASSERT((!cxx14::is_default_constructible<void>::value),
                    default_constructible_void_false_);
CXX14_STATIC_ASSERT((!cxx14::is_default_constructible<int &>::value),
                    default_constructible_ref_false_);

CXX14_STATIC_ASSERT((cxx14::is_copy_constructible<int>::value),
                    copy_constructible_int_);
CXX14_STATIC_ASSERT((cxx14::is_copy_constructible<int &>::value),
                    copy_constructible_ref_);
CXX14_STATIC_ASSERT((cxx14::is_copy_constructible<tc_plain>::value),
                    copy_constructible_plain_);
CXX14_STATIC_ASSERT((!cxx14::is_copy_constructible<void>::value),
                    copy_constructible_void_false_);

CXX14_STATIC_ASSERT((cxx14::is_copy_assignable<int>::value),
                    copy_assignable_int_);
CXX14_STATIC_ASSERT((cxx14::is_copy_assignable<int &>::value),
                    copy_assignable_ref_);
CXX14_STATIC_ASSERT((!cxx14::is_copy_assignable<const int>::value),
                    copy_assignable_const_false_);
CXX14_STATIC_ASSERT((cxx14::is_copy_assignable<tc_plain>::value),
                    copy_assignable_plain_);
CXX14_STATIC_ASSERT((!cxx14::is_copy_assignable<void>::value),
                    copy_assignable_void_false_);
/* 移动即拷贝。 */
CXX14_STATIC_ASSERT(
  (cxx14::is_move_assignable<int>::value
   == cxx14::is_copy_assignable<int>::value),
  move_assign_copy_same_);
CXX14_STATIC_ASSERT(
  (cxx14::is_move_constructible<int>::value
   == cxx14::is_copy_constructible<int>::value),
  move_ctor_copy_same_);

CXX14_STATIC_ASSERT((cxx14::is_destructible<int>::value),
                    destructible_int_);
CXX14_STATIC_ASSERT((cxx14::is_destructible<int &>::value),
                    destructible_ref_);
CXX14_STATIC_ASSERT((!cxx14::is_destructible<void>::value),
                    destructible_void_false_);
CXX14_STATIC_ASSERT((cxx14::is_destructible<int[3]>::value),
                    destructible_array_);
CXX14_STATIC_ASSERT((cxx14::is_destructible<tc_plain>::value),
                    destructible_plain_);

CXX14_STATIC_ASSERT((cxx14::is_nothrow_default_constructible<int>::value),
                    nothrow_default_ctor_int_);
CXX14_STATIC_ASSERT(
  (cxx14::is_nothrow_default_constructible<tc_plain>::value),
  nothrow_default_ctor_plain_);
CXX14_STATIC_ASSERT(
  (!cxx14::is_nothrow_default_constructible<tc_user_default_ctor>::value),
  nothrow_default_ctor_user_false_);
CXX14_STATIC_ASSERT((cxx14::is_nothrow_copy_constructible<int>::value),
                    nothrow_copy_ctor_int_);
CXX14_STATIC_ASSERT((cxx14::is_nothrow_copy_constructible<tc_plain>::value),
                    nothrow_copy_ctor_plain_);
CXX14_STATIC_ASSERT((cxx14::is_nothrow_destructible<int>::value),
                    nothrow_dtor_int_);
CXX14_STATIC_ASSERT((cxx14::is_nothrow_destructible<tc_plain>::value),
                    nothrow_dtor_plain_);
CXX14_STATIC_ASSERT((!cxx14::is_nothrow_destructible<void>::value),
                    nothrow_dtor_void_false_);

CXX14_STATIC_ASSERT((cxx14::is_constructible<int>::value),
                    constructible_zero_);
CXX14_STATIC_ASSERT((cxx14::is_constructible<int, int>::value),
                    constructible_one_int_);
CXX14_STATIC_ASSERT(
  (cxx14::is_constructible<tc_plain, const tc_plain &>::value),
  constructible_one_plain_copy_);
CXX14_STATIC_ASSERT((!cxx14::is_constructible<int, int, int>::value),
                    constructible_two_false_);
CXX14_STATIC_ASSERT((cxx14::is_assignable<int &, int>::value),
                    assignable_ref_int_);
CXX14_STATIC_ASSERT((!cxx14::is_assignable<int, int>::value),
                    assignable_rvalue_false_);
CXX14_STATIC_ASSERT(
  (cxx14::is_assignable<tc_plain &, const tc_plain &>::value),
  assignable_plain_);

/* ── B：内建精确档专属断言（无内建的 GCC 4.4 上不成立，故意分档）── */
#if defined(CXX14_HAS_TT_CONSTRUCTIBLE)
CXX14_STATIC_ASSERT((cxx14::is_default_constructible<tc_user_default_ctor>::value),
                    exact_default_ctor_user_);
CXX14_STATIC_ASSERT((cxx14::is_default_constructible<int[3]>::value),
                    exact_default_ctor_array_);
CXX14_STATIC_ASSERT((cxx14::is_constructible<int, double>::value),
                    exact_constructible_double_);
#endif

#if defined(CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE)
CXX14_STATIC_ASSERT((cxx14::is_nothrow_constructible<int, int>::value),
                    exact_nothrow_constructible_one_);
CXX14_STATIC_ASSERT(
  (cxx14::is_nothrow_constructible<tc_plain, const tc_plain &>::value),
  exact_nothrow_constructible_copy_);
#endif

#if defined(CXX14_HAS_TT_DESTRUCTIBLE)
/* 有 __is_destructible（Clang）时非平凡公共析构类判真。 */
CXX14_STATIC_ASSERT((cxx14::is_destructible<tc_virtual_dtor>::value),
                    exact_destructible_virtual_dtor_);
#endif

#if defined(CXX14_HAS_TT_UNDERLYING_TYPE)
/* underlying_type：枚举的底层类型必须是无 cv 整型。 */
CXX14_STATIC_ASSERT(
  (cxx14::is_integral<cxx14::underlying_type<tc_enum>::type>::value),
  underlying_enum_);
CXX14_STATIC_ASSERT(
  (!cxx14::is_const<cxx14::underlying_type<tc_enum>::type>::value),
  underlying_enum_no_cv_);
#endif

/* ── B：common_type 6~8 元定长（1~5 元已有覆盖；>8 元编译失败=诚实失败）── */
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::common_type<int, long, double, char, short,
                                   unsigned>::type,
                  double>::value),
  common_six_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::common_type<int, long, double, char, short,
                                   unsigned, float>::type,
                  double>::value),
  common_seven_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::common_type<int, long, double, char, short,
                                   unsigned, float, unsigned long>::type,
                  double>::value),
  common_eight_);

/* ── B：aligned_union 6~8 元定长 ── */
typedef cxx14::aligned_union<64, int, char, double, short, long, float,
                             unsigned, char>
  au_eight;
CXX14_STATIC_ASSERT((au_eight::size_value == 64), aligned_union_eight_size_);
CXX14_STATIC_ASSERT((sizeof(au_eight::type) >= au_eight::size_value),
                    aligned_union_eight_type_);
CXX14_STATIC_ASSERT(
  (cxx14::alignment_of<au_eight::type>::value == au_eight::alignment_value),
  aligned_union_eight_align_);

/* ===========================================================================
 * 运行时收尾：value 成员可作普通常量读取，integral_constant 的 C++14
 * operator() 可调用。
 * ===========================================================================
 */

TEST(TypeTraitsCxx14Compat, main_cases)
{

  // 老编译器（如 GCC 4.4.7）无法解析「临时对象直接调用 operator()」的写法，
  // 改为具名对象调用（语义不变）。
  cxx14::integral_constant<int, 7> ic7;
  EXPECT_TRUE(ic7() == 7);
  EXPECT_TRUE(!!cxx14::is_enum<tc_enum>::value);

  std::printf("type_traits cxx14 compat: all compile-time checks passed\n");
}

