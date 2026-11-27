// ===========================================================================
// type_traits_cxx14_compat_test.cpp
//
// cxx14/type_traits 的 C++14 <type_traits> 公开面对齐自测：
//   * 每个“已实现”的公开名至少一条编译期断言，覆盖正例与反例；
//   * 矩阵里标“不模拟”的名字不测试（见 docs/类型萃取_C++14对齐.md）；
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
__extension__ typedef long long tc_long_long;
__extension__ typedef unsigned long long tc_unsigned_long_long;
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

/* union：本库 is_class 对 union 判真（已知近似），is_enum 因此判假。 */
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
CXX14_STATIC_ASSERT((cxx14::bool_constant<true>::value), bool_constant_true_);
CXX14_STATIC_ASSERT((!cxx14::bool_constant<false>::value),
                    bool_constant_false_);

CXX14_STATIC_ASSERT((cxx14::conjunction<cxx14::true_type>::value),
                    conjunction_one_);
CXX14_STATIC_ASSERT((cxx14::conjunction<cxx14::true_type,
                                        cxx14::true_type,
                                        cxx14::true_type>::value),
                    conjunction_three_);
CXX14_STATIC_ASSERT((!cxx14::conjunction<cxx14::true_type,
                                         cxx14::false_type,
                                         cxx14::true_type>::value),
                    conjunction_false_);
CXX14_STATIC_ASSERT(
  (!cxx14::conjunction<cxx14::false_type, cxx14::false_type>::value),
  conjunction_all_false_);

CXX14_STATIC_ASSERT((!cxx14::disjunction<cxx14::false_type>::value),
                    disjunction_one_false_);
CXX14_STATIC_ASSERT((cxx14::disjunction<cxx14::false_type,
                                        cxx14::true_type,
                                        cxx14::false_type>::value),
                    disjunction_true_);
CXX14_STATIC_ASSERT(
  (!cxx14::disjunction<cxx14::false_type, cxx14::false_type>::value),
  disjunction_all_false_);

CXX14_STATIC_ASSERT((!cxx14::negation<cxx14::true_type>::value),
                    negation_true_);
CXX14_STATIC_ASSERT((cxx14::negation<cxx14::false_type>::value),
                    negation_false_);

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

CXX14_STATIC_ASSERT((cxx14::is_null_pointer<int>::value == false),
                    null_pointer_int_);
CXX14_STATIC_ASSERT((cxx14::is_null_pointer<void *>::value == false),
                    null_pointer_void_ptr_);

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

/* is_final：近似实现，恒 false（不进 __is_final 内建，见头文件注释）。 */
CXX14_STATIC_ASSERT((!cxx14::is_final<tc_base>::value), final_class_false_);
CXX14_STATIC_ASSERT((!cxx14::is_final<int>::value), final_int_false_);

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
/* libstdc++ __make_signed(wchar_t) 在 x86_64 / aarch64 上都返回 int（即使
   wchar_t 自身有符号），__make_unsigned(wchar_t) 返回 unsigned int。 */
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::make_signed<wchar_t>::type, int>::value),
  make_signed_wchar_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::make_unsigned<wchar_t>::type, unsigned int>::value),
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
 * 运行时收尾：value 成员可作普通常量读取，integral_constant 的 C++14
 * operator() 可调用。
 * ===========================================================================
 */
int
main()
{
  if (cxx14::integral_constant<int, 7>()() != 7)
    {
      std::printf(
        "type_traits cxx14 compat: integral_constant::operator() broken\n");
      return 1;
    }
  if (cxx14::is_enum<tc_enum>::value != true)
    {
      std::printf("type_traits cxx14 compat: is_enum broken\n");
      return 1;
    }

  std::printf("type_traits cxx14 compat: all compile-time checks passed\n");
  return 0;
}
