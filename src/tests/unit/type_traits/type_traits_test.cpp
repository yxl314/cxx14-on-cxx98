// 纯 C++98 类型萃取模块自测：全部检查放在编译期（static_assert 式），
// main 只做运行时收尾，返回 0 表示通过。
//
// 编译 & 运行（在 worktree 根目录，编译期断言全部通过、运行时返回 0）：
//   g++ -std=c++98 -Wall -Wextra -pedantic -Werror
//       -I src/include src/tests/type_traits_test.cpp -o /tmp/tt && /tmp/tt

#include <gtest/gtest.h>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstdio>

/* 自测用的类型集合。放在全局作用域（而非匿名命名空间），避免 clang 的
   -Wunused-member-function 对内链接类成员告警。 */

struct tt_empty
{
};

struct tt_non_empty
{
  int member;
};

struct tt_base
{
};

struct tt_derived : tt_base
{
};

struct tt_derived_twice : tt_derived
{
};

struct tt_empty_derived : tt_empty
{
};

struct tt_unrelated
{
};

/* 联合类型：成员指针技巧无法与类区分（已知近似，见 is_class 注释）。 */
union tt_union
{
  int member;
};

struct tt_convert_target
{
  tt_convert_target(int);
};

struct tt_convert_source
{
  operator int() const;
};

/* is_convertible 引用目标回归用：转换运算符返回左值引用（C++14 std 语义下
   仍可从 prvalue 源绑定 Base&，不能被"非 const 左值引用目标"修正误判为假）。 */
struct tt_convert_to_base_ref
{
  operator tt_base &() const;
};

/* 成员指针边界回归类型（测试类无需真正含对应成员，类型层面即可验证转换序列）。 */
typedef int tt_base::*tt_member_data_ptr;
typedef int tt_derived::*tt_derived_member_data_ptr;
typedef const int tt_base::*tt_const_member_data_ptr;

enum tt_enum
{
  tt_enum_value = 0
};

/* cv 限定函数类型（C++11 术语 abominable function）：C++98 无法直接书写
   这种类型，但它可以作为成员函数指针的 pointee（模板实参允许该形态）；
   GCC/Clang 在 -std=c++98 -pedantic 下接受下面的 typedef。 */
typedef void tt_cv_fn() const;
typedef void tt_volatile_fn() volatile;
typedef void tt_cv_volatile_fn() const volatile;
typedef void tt_vararg_fn(int, ...);
typedef void tt_vararg_fn8(int, int, int, int, int, int, int, int, ...);
typedef void (tt_base::*tt_member_vararg_cv_fn)(int, ...) const;

/* 探测 T 是否有嵌套 type：用来验证 enable_if<false> 的 SFINAE 行为
   （C++98 无 void_t，手工写尺寸探针）。 */
template <typename T>
struct tt_has_type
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

/* ─────────────────────── integral_constant / 布尔常量 ───────────────────────
 */

CXX14_STATIC_ASSERT((cxx14::integral_constant<int, 7>::value == 7), ic_value_);
CXX14_STATIC_ASSERT((cxx14::integral_constant<bool, true>::value), ic_bool_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::integral_constant<int, 7>::value_type, int>::value),
  ic_value_type_);
CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::integral_constant<int, 7>::type,
                                    cxx14::integral_constant<int, 7> >::value),
                    ic_type_);
CXX14_STATIC_ASSERT((cxx14::true_type::value), true_type_);
CXX14_STATIC_ASSERT((!cxx14::false_type::value), false_type_);
/* true_type/false_type 的**类型身份**就是 integral_constant<bool, true/false>。 */
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::true_type,
                  cxx14::integral_constant<bool, true> >::value),
  true_type_alias_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::false_type,
                  cxx14::integral_constant<bool, false> >::value),
  false_type_alias_);

/* ────────────────────────────── enable_if / conditional
 * ─────────────────────── */

CXX14_STATIC_ASSERT((tt_has_type<cxx14::enable_if<true, int> >::value),
                    enable_if_true_);
CXX14_STATIC_ASSERT((!tt_has_type<cxx14::enable_if<false, int> >::value),
                    enable_if_false_);
CXX14_STATIC_ASSERT((!tt_has_type<cxx14::enable_if<false> >::value),
                    enable_if_false_default_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::enable_if<true, int>::type, int>::value),
  enable_if_type_);

CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::conditional<true, int, long>::type, int>::value),
  conditional_true_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::conditional<false, int, long>::type, long>::value),
  conditional_false_);

/* ────────────────────────────── is_same / cv 判定
 * ───────────────────────────── */

CXX14_STATIC_ASSERT((cxx14::is_same<int, int>::value), same_true_);
CXX14_STATIC_ASSERT((!cxx14::is_same<int, long>::value), same_false_);
CXX14_STATIC_ASSERT((!cxx14::is_same<int, const int>::value), same_cv_false_);
CXX14_STATIC_ASSERT((cxx14::is_same<void, void>::value), same_void_);

CXX14_STATIC_ASSERT((cxx14::is_const<const int>::value), const_true_);
CXX14_STATIC_ASSERT((cxx14::is_const<const volatile int>::value),
                    const_volatile_true_);
CXX14_STATIC_ASSERT((!cxx14::is_const<int>::value), const_false_);
CXX14_STATIC_ASSERT((!cxx14::is_const<const int &>::value),
                    const_reference_false_);

CXX14_STATIC_ASSERT((cxx14::is_volatile<volatile int>::value), volatile_true_);
CXX14_STATIC_ASSERT((!cxx14::is_volatile<int>::value), volatile_false_);
CXX14_STATIC_ASSERT((!cxx14::is_volatile<const int>::value),
                    volatile_const_false_);

/* ────────────────────────────── cv / 引用变换 ────────────────────────────────
 */

CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::remove_cv<const volatile int>::type, int>::value),
  remove_cv_);
CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::remove_cv<int>::type, int>::value),
                    remove_cv_id_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::remove_const<const int>::type, int>::value),
  remove_const_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::remove_const<const volatile int>::type,
                  volatile int>::value),
  remove_const_keeps_volatile_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::remove_volatile<volatile int>::type, int>::value),
  remove_volatile_);

CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::remove_reference<int &>::type, int>::value),
  remove_ref_);
CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::remove_reference<const int &>::type,
                                    const int>::value),
                    remove_ref_const_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::remove_reference<int>::type, int>::value),
  remove_ref_id_);
CXX14_STATIC_ASSERT(
  (cxx14::is_function<cxx14::remove_reference<void (&)()>::type>::value),
  remove_ref_function_);

/* ────────────────────────────── 指针变换 ────────────────────────────── */

CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::remove_pointer<int *>::type, int>::value),
  remove_ptr_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::remove_pointer<int **>::type, int *>::value),
  remove_ptr_nested_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::remove_pointer<int>::type, int>::value),
  remove_ptr_id_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::remove_pointer<int *const>::type, int>::value),
  remove_ptr_const_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::remove_pointer<void *volatile>::type, void>::value),
  remove_ptr_volatile_);

CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_pointer<int>::type, int *>::value), add_ptr_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_pointer<int &>::type, int *>::value),
  add_ptr_ref_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_pointer<const int &>::type, const int *>::value),
  add_ptr_ref_const_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_pointer<void>::type, void *>::value),
  add_ptr_void_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_pointer<void()>::type, void (*)()>::value),
  add_ptr_function_);

/* ────────────────────────────── add_lvalue_reference
 * ────────────────────────── */

CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_lvalue_reference<int>::type, int &>::value),
  add_lref_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_lvalue_reference<int &>::type, int &>::value),
  add_lref_ref_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_lvalue_reference<void>::type, void>::value),
  add_lref_void_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_lvalue_reference<const void>::type,
                  const void>::value),
  add_lref_const_void_);
CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::add_lvalue_reference<void()>::type,
                                    void (&)()>::value),
                    add_lref_function_);

/* ────────────────────────────── 复合类型判定 ────────────────────────────── */

CXX14_STATIC_ASSERT((cxx14::is_pointer<int *>::value), ptr_true_);
CXX14_STATIC_ASSERT((cxx14::is_pointer<int *const>::value), ptr_const_true_);
CXX14_STATIC_ASSERT((cxx14::is_pointer<void (*)()>::value), ptr_function_true_);
CXX14_STATIC_ASSERT((!cxx14::is_pointer<int>::value), ptr_false_);
CXX14_STATIC_ASSERT((!cxx14::is_pointer<int &>::value), ptr_ref_false_);
CXX14_STATIC_ASSERT((!cxx14::is_pointer<int[3]>::value), ptr_array_false_);

CXX14_STATIC_ASSERT((cxx14::is_reference<int &>::value), ref_true_);
CXX14_STATIC_ASSERT((cxx14::is_reference<const int &>::value), ref_const_true_);
CXX14_STATIC_ASSERT((!cxx14::is_reference<int>::value), ref_false_);
CXX14_STATIC_ASSERT((!cxx14::is_reference<int *>::value), ref_ptr_false_);

CXX14_STATIC_ASSERT((cxx14::is_array<int[3]>::value), array_true_);
CXX14_STATIC_ASSERT((cxx14::is_array<int[]>::value), array_unsized_true_);
CXX14_STATIC_ASSERT((cxx14::is_array<const int[3]>::value), array_const_true_);
CXX14_STATIC_ASSERT((!cxx14::is_array<int>::value), array_false_);
CXX14_STATIC_ASSERT((!cxx14::is_array<int *>::value), array_ptr_false_);

CXX14_STATIC_ASSERT((cxx14::is_void<void>::value), void_true_);
CXX14_STATIC_ASSERT((cxx14::is_void<const void>::value), void_const_true_);
CXX14_STATIC_ASSERT((cxx14::is_void<volatile void>::value),
                    void_volatile_true_);
CXX14_STATIC_ASSERT((!cxx14::is_void<void *>::value), void_ptr_false_);
CXX14_STATIC_ASSERT((!cxx14::is_void<int>::value), void_false_);

/* ────────────────────────────── 数组变换 / extent
 * ───────────────────────────── */

CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::remove_extent<int[3]>::type, int>::value),
  remove_extent_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::remove_extent<int[3][4]>::type, int[4]>::value),
  remove_extent_multi_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::remove_extent<int[]>::type, int>::value),
  remove_extent_unsized_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::remove_extent<int>::type, int>::value),
  remove_extent_id_);

CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::remove_all_extents<int[3][4]>::type, int>::value),
  remove_all_extents_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::remove_all_extents<int[][5]>::type, int>::value),
  remove_all_extents_unsized_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::remove_all_extents<int>::type, int>::value),
  remove_all_extents_id_);

CXX14_STATIC_ASSERT((cxx14::extent<int[3]>::value == 3), extent_);
CXX14_STATIC_ASSERT((cxx14::extent<int[3][4]>::value == 3), extent_dim0_);
CXX14_STATIC_ASSERT((cxx14::extent<int[3][4], 1>::value == 4), extent_dim1_);
CXX14_STATIC_ASSERT((cxx14::extent<int[3][4], 2>::value == 0), extent_oob_);
CXX14_STATIC_ASSERT((cxx14::extent<int[]>::value == 0), extent_unsized_);
/* 回归：无界数组的第 1 维必须继续向内取（旧实现一律返回 0 是 bug）。 */
CXX14_STATIC_ASSERT((cxx14::extent<int[][4], 1>::value == 4),
                    extent_unsized_dim1_);
CXX14_STATIC_ASSERT((cxx14::extent<int[][4], 2>::value == 0),
                    extent_unsized_dim2_);
CXX14_STATIC_ASSERT((cxx14::extent<int[][4]>::value == 0),
                    extent_unsized_dim0_);
CXX14_STATIC_ASSERT((cxx14::extent<int>::value == 0), extent_non_array_);

/* ────────────────────────────── is_class ────────────────────────────── */

CXX14_STATIC_ASSERT((cxx14::is_class<tt_empty>::value), class_true_);
CXX14_STATIC_ASSERT((cxx14::is_class<tt_base>::value), class_base_true_);
CXX14_STATIC_ASSERT((!cxx14::is_class<int>::value), class_int_false_);
CXX14_STATIC_ASSERT((!cxx14::is_class<void>::value), class_void_false_);
CXX14_STATIC_ASSERT((!cxx14::is_class<int *>::value), class_ptr_false_);
CXX14_STATIC_ASSERT((!cxx14::is_class<int &>::value), class_ref_false_);
CXX14_STATIC_ASSERT((!cxx14::is_class<int[3]>::value), class_array_false_);
CXX14_STATIC_ASSERT((!cxx14::is_class<tt_enum>::value), class_enum_false_);
CXX14_STATIC_ASSERT((!cxx14::is_class<void()>::value), class_function_false_);
CXX14_STATIC_ASSERT((cxx14::is_class<const tt_base>::value), class_const_true_);
CXX14_STATIC_ASSERT((cxx14::is_class<volatile tt_base>::value),
                    class_volatile_true_);
/* 已知近似修正（2026-12 合规清理）：有 __is_class 内建（GCC 4.4+/Clang）时
   is_class 精确，union 按标准判假；无内建编译器的成员指针回退仍会判真。 */
CXX14_STATIC_ASSERT((!cxx14::is_class<tt_union>::value),
                    class_union_false_);
/* is_union（A 项）：内建可用时精确。 */
CXX14_STATIC_ASSERT((cxx14::is_union<tt_union>::value), union_true_);
CXX14_STATIC_ASSERT((!cxx14::is_union<tt_base>::value), union_class_false_);
CXX14_STATIC_ASSERT((!cxx14::is_union<int>::value), union_int_false_);

/* ────────────────────────────── is_base_of ────────────────────────────── */

CXX14_STATIC_ASSERT((cxx14::is_base_of<tt_base, tt_derived>::value),
                    base_of_true_);
CXX14_STATIC_ASSERT((cxx14::is_base_of<tt_base, tt_derived_twice>::value),
                    base_of_transitive_true_);
/* 与 std 一致：B == D 时为真。 */
CXX14_STATIC_ASSERT((cxx14::is_base_of<tt_base, tt_base>::value),
                    base_of_same_);
CXX14_STATIC_ASSERT((!cxx14::is_base_of<tt_derived, tt_base>::value),
                    base_of_reverse_false_);
CXX14_STATIC_ASSERT((!cxx14::is_base_of<tt_base, tt_unrelated>::value),
                    base_of_unrelated_false_);
/* 非类类型一律为假（用 is_class 前置过滤，避免退化成恒真）。 */
CXX14_STATIC_ASSERT((!cxx14::is_base_of<int, int>::value), base_of_int_false_);
CXX14_STATIC_ASSERT((!cxx14::is_base_of<tt_base, int>::value),
                    base_of_derived_int_false_);
CXX14_STATIC_ASSERT((!cxx14::is_base_of<int, tt_base>::value),
                    base_of_int_derived_false_);
CXX14_STATIC_ASSERT((!cxx14::is_base_of<tt_base, tt_base *>::value),
                    base_of_pointer_false_);
/* 标准 is_base_of 忽略 cv。 */
CXX14_STATIC_ASSERT((cxx14::is_base_of<const tt_base, tt_derived>::value),
                    base_of_const_base_);
CXX14_STATIC_ASSERT((cxx14::is_base_of<tt_base, const tt_derived>::value),
                    base_of_const_derived_);
CXX14_STATIC_ASSERT(
  (cxx14::is_base_of<const tt_base, volatile tt_derived>::value),
  base_of_cv_both_);

/* ────────────────────────────── is_empty（近似实现）──────────────────────────
 */

CXX14_STATIC_ASSERT((cxx14::is_empty<tt_empty>::value), empty_true_);
CXX14_STATIC_ASSERT((!cxx14::is_empty<tt_non_empty>::value), empty_non_empty_);
CXX14_STATIC_ASSERT((!cxx14::is_empty<int>::value), empty_int_false_);
CXX14_STATIC_ASSERT((!cxx14::is_empty<void>::value), empty_void_false_);
CXX14_STATIC_ASSERT((!cxx14::is_empty<int *>::value), empty_ptr_false_);
CXX14_STATIC_ASSERT((cxx14::is_empty<const tt_empty>::value),
                    empty_const_true_);
CXX14_STATIC_ASSERT((cxx14::is_empty<tt_empty_derived>::value),
                    empty_derived_true_);

/* ────────────────────────────── is_function ────────────────────────────── */

CXX14_STATIC_ASSERT((cxx14::is_function<void()>::value), fn_zero_arg_);
CXX14_STATIC_ASSERT((cxx14::is_function<int(int)>::value), fn_one_arg_);
CXX14_STATIC_ASSERT((cxx14::is_function<void(int, int)>::value), fn_two_arg_);
CXX14_STATIC_ASSERT(
  (cxx14::is_function<void(int, int, int, int, int, int, int, int)>::value),
  fn_eight_arg_);
CXX14_STATIC_ASSERT((cxx14::is_function<void(...)>::value), fn_ellipsis_);
/* 混合省略号形态（C++98 可表达）：R(A1, ..., An, ...)。 */
CXX14_STATIC_ASSERT((cxx14::is_function<tt_vararg_fn>::value),
                    fn_mixed_vararg_);
CXX14_STATIC_ASSERT((cxx14::is_function<tt_vararg_fn8>::value),
                    fn_mixed_vararg8_);
/* cv 限定函数类型：std::is_function 判真；且不可引用/取指针，变换返回自身。 */
CXX14_STATIC_ASSERT((cxx14::is_function<tt_cv_fn>::value), fn_cv_);
CXX14_STATIC_ASSERT((cxx14::is_function<tt_volatile_fn>::value), fn_volatile_);
CXX14_STATIC_ASSERT((cxx14::is_function<tt_cv_volatile_fn>::value),
                    fn_cv_volatile_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_pointer<tt_cv_fn>::type, tt_cv_fn>::value),
  add_pointer_cv_fn_);
CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::add_lvalue_reference<tt_cv_fn>::type,
                                    tt_cv_fn>::value),
                    add_lvalue_ref_cv_fn_);
CXX14_STATIC_ASSERT((!cxx14::is_object<tt_cv_fn>::value), object_cv_fn_false_);
CXX14_STATIC_ASSERT((!cxx14::is_scalar<tt_cv_fn>::value), scalar_cv_fn_false_);
CXX14_STATIC_ASSERT((!cxx14::is_enum<tt_cv_fn>::value), enum_cv_fn_false_);
/* 成员函数指针 pointee 为 cv 限定 + 混合省略号形态。 */
CXX14_STATIC_ASSERT(
  (cxx14::is_member_function_pointer<tt_member_vararg_cv_fn>::value),
  member_fn_vararg_cv_);
/* decay 回归（task-16 B6）：cv 限定函数类型返回自身（不可加指针），
   混合省略号函数类型返回函数指针；旧实现对前者硬错误、对后者返回自身。 */
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::decay<tt_cv_fn>::type, tt_cv_fn>::value),
  decay_cv_fn_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::decay<tt_vararg_fn>::type, tt_vararg_fn *>::value),
  decay_mixed_vararg_fn_);
CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::decay<void(int, ...)>::type,
                                    void (*)(int, ...)>::value),
                    decay_mixed_vararg_inline_);
CXX14_STATIC_ASSERT((!cxx14::is_function<void (*)()>::value),
                    fn_pointer_false_);
CXX14_STATIC_ASSERT((!cxx14::is_function<void (&)()>::value),
                    fn_reference_false_);
CXX14_STATIC_ASSERT((!cxx14::is_function<int>::value), fn_int_false_);
CXX14_STATIC_ASSERT((!cxx14::is_function<int tt_base::*>::value),
                    fn_member_pointer_false_);
CXX14_STATIC_ASSERT((!cxx14::is_function<int (tt_base::*)()>::value),
                    fn_member_function_pointer_false_);
/* 覆盖上限：>8 个形参的形态落到主模板判假（已知局限，见头文件注释）。 */
CXX14_STATIC_ASSERT((!cxx14::is_function<void(
                       int, int, int, int, int, int, int, int, int)>::value),
                    fn_nine_arg_false_);

/* ────────────────────────────── declval ────────────────────────────── */

CXX14_STATIC_ASSERT((sizeof(cxx14::declval<int>()) == sizeof(int)),
                    declval_int_);
CXX14_STATIC_ASSERT((sizeof(cxx14::declval<const int>()) == sizeof(int)),
                    declval_const_int_);

/* declval<引用类型> 也要能用（剥引用再加 &，避免"引用的引用"）。 */
CXX14_STATIC_ASSERT((sizeof(cxx14::declval<int &>()) == sizeof(int)),
                    declval_ref_);
CXX14_STATIC_ASSERT((sizeof(cxx14::declval<const int &>()) == sizeof(int)),
                    declval_const_ref_);

/* ────────────────────────────── is_convertible ──────────────────────────────
 */

/* 真：算术隐式转换 / 同类型。 */
CXX14_STATIC_ASSERT((cxx14::is_convertible<int, long>::value), conv_arith_);
CXX14_STATIC_ASSERT((cxx14::is_convertible<long, int>::value),
                    conv_narrowing_ok_);
CXX14_STATIC_ASSERT((cxx14::is_convertible<int, double>::value),
                    conv_to_double_);
CXX14_STATIC_ASSERT((cxx14::is_convertible<double, int>::value),
                    conv_from_double_);
CXX14_STATIC_ASSERT((cxx14::is_convertible<int, int>::value), conv_same_);

/* 真：指针 / 派生类 / void* 隐式转换。 */
CXX14_STATIC_ASSERT((cxx14::is_convertible<tt_derived *, tt_base *>::value),
                    conv_derived_to_base_);
CXX14_STATIC_ASSERT((cxx14::is_convertible<int *, void *>::value),
                    conv_ptr_to_void_ptr_);
CXX14_STATIC_ASSERT((cxx14::is_convertible<int *, const int *>::value),
                    conv_add_const_);
CXX14_STATIC_ASSERT((cxx14::is_convertible<int[3], int *>::value),
                    conv_array_decay_);

/* 真：用户定义转换。 */
CXX14_STATIC_ASSERT((cxx14::is_convertible<tt_convert_source, int>::value),
                    conv_user_source_);
CXX14_STATIC_ASSERT((cxx14::is_convertible<int, tt_convert_target>::value),
                    conv_user_target_);

/* 假：方向反了 / 无转换。 */
CXX14_STATIC_ASSERT((!cxx14::is_convertible<tt_base *, tt_derived *>::value),
                    conv_base_to_derived_false_);
CXX14_STATIC_ASSERT((!cxx14::is_convertible<void *, int *>::value),
                    conv_void_ptr_to_ptr_false_);
CXX14_STATIC_ASSERT((!cxx14::is_convertible<const int *, int *>::value),
                    conv_drop_const_false_);
CXX14_STATIC_ASSERT((!cxx14::is_convertible<tt_convert_target, int>::value),
                    conv_user_target_false_);
CXX14_STATIC_ASSERT((!cxx14::is_convertible<int *, tt_derived *>::value),
                    conv_ptr_to_class_false_);

/* 假：目标为函数/数组时按标准一律判假。 */
CXX14_STATIC_ASSERT((!cxx14::is_convertible<void (*)(), void()>::value),
                    conv_function_target_false_);
CXX14_STATIC_ASSERT((!cxx14::is_convertible<int *, int[3]>::value),
                    conv_array_target_false_);

/* ───────── is_convertible 引用目标语义回归（P70 差分暴露的真实差异）─────────
 * 依据 C++14 std::is_convertible 语义：From 为 prvalue 时不能绑定非 const
 * 左值引用（含 volatile），故以下 5 条必须判假；const T& 可绑定 prvalue，
 * 用户定义转换返回左值引用、左值引用源到兼容引用目标仍判真。任何回退都会
 * 使这些编译期断言失败。 */
CXX14_STATIC_ASSERT(
  (!cxx14::is_convertible<tt_derived_twice, tt_base &>::value),
  conv_ref_rvalue_derived_twice_to_base_false_);
CXX14_STATIC_ASSERT(
  (!cxx14::is_convertible<tt_derived, tt_derived &>::value),
  conv_ref_rvalue_derived_to_self_false_);
CXX14_STATIC_ASSERT((!cxx14::is_convertible<int, int &>::value),
                    conv_ref_rvalue_int_to_int_ref_false_);
CXX14_STATIC_ASSERT((!cxx14::is_convertible<int, volatile int &>::value),
                    conv_ref_rvalue_int_to_volatile_ref_false_);
CXX14_STATIC_ASSERT(
  (!cxx14::is_convertible<tt_derived_twice, tt_derived &>::value),
  conv_ref_rvalue_derived_twice_to_derived_false_);

/* 同族边界：派生类 prvalue、const 源、const/const volatile 引用目标。 */
CXX14_STATIC_ASSERT((!cxx14::is_convertible<tt_derived, tt_base &>::value),
                    conv_ref_rvalue_derived_to_base_false_);
CXX14_STATIC_ASSERT(
  (!cxx14::is_convertible<int, const volatile int &>::value),
  conv_ref_rvalue_int_to_const_volatile_ref_false_);
CXX14_STATIC_ASSERT((!cxx14::is_convertible<const int, int &>::value),
                    conv_ref_const_rvalue_to_mutable_ref_false_);
CXX14_STATIC_ASSERT((!cxx14::is_convertible<const int &, int &>::value),
                    conv_ref_const_lvalue_to_mutable_ref_false_);

/* 真：const T& 可绑定 prvalue；左值引用源可绑定兼容左值引用；用户定义转换
   返回左值引用仍合法。 */
CXX14_STATIC_ASSERT((cxx14::is_convertible<int, const int &>::value),
                    conv_ref_int_to_const_ref_true_);
CXX14_STATIC_ASSERT(
  (cxx14::is_convertible<tt_derived &, tt_base &>::value),
  conv_ref_lvalue_derived_to_base_true_);
CXX14_STATIC_ASSERT(
  (cxx14::is_convertible<tt_derived_twice &, tt_base &>::value),
  conv_ref_lvalue_derived_twice_to_base_true_);
CXX14_STATIC_ASSERT(
  (cxx14::is_convertible<tt_convert_to_base_ref, tt_base &>::value),
  conv_ref_user_convert_to_base_ref_true_);
CXX14_STATIC_ASSERT(
  (cxx14::is_convertible<tt_convert_to_base_ref &, tt_base &>::value),
  conv_ref_user_convert_lvalue_to_base_ref_true_);
CXX14_STATIC_ASSERT(
  (cxx14::is_convertible<tt_derived, const tt_base &>::value),
  conv_ref_rvalue_derived_to_const_base_ref_true_);
CXX14_STATIC_ASSERT(
  (cxx14::is_convertible<tt_derived_twice, const tt_derived &>::value),
  conv_ref_rvalue_derived_twice_to_const_derived_ref_true_);
CXX14_STATIC_ASSERT((cxx14::is_convertible<int &, int &>::value),
                    conv_ref_lvalue_int_to_int_ref_true_);

/* 数组/函数边界：数组右值不能绑定数组左值引用，但可退化为指针；函数表达式
   在 C++98 中恒为左值，函数左值引用目标判真。 */
CXX14_STATIC_ASSERT((!cxx14::is_convertible<int[3], int (&)[3]>::value),
                    conv_ref_array_rvalue_to_array_ref_false_);
CXX14_STATIC_ASSERT((!cxx14::is_convertible<int[3], int *&>::value),
                    conv_ref_array_rvalue_to_ptr_ref_false_);
CXX14_STATIC_ASSERT(
  (cxx14::is_convertible<int (&)[3], int (&)[3]>::value),
  conv_ref_array_lvalue_to_array_ref_true_);
CXX14_STATIC_ASSERT((!cxx14::is_convertible<void (*)(), void (&)()>::value),
                    conv_ref_ptr_to_fn_to_fn_ref_false_);
CXX14_STATIC_ASSERT((cxx14::is_convertible<void (), void (&)()>::value),
                    conv_ref_fn_to_fn_ref_true_);
CXX14_STATIC_ASSERT(
  (cxx14::is_convertible<void (&)(), void (&)()>::value),
  conv_ref_fn_lvalue_to_fn_ref_true_);

/* 成员指针边界：prvalue 不能绑定非 const 左值引用；可加 const 引用绑定；
   基类成员指针可转派生类成员指针（反向不可）。 */
CXX14_STATIC_ASSERT(
  (!cxx14::is_convertible<tt_member_data_ptr, tt_member_data_ptr &>::value),
  conv_ref_member_ptr_to_member_ptr_ref_false_);
CXX14_STATIC_ASSERT(
  (!cxx14::is_convertible<tt_derived_member_data_ptr,
                          tt_member_data_ptr>::value),
  conv_ref_derived_member_ptr_to_base_false_);
CXX14_STATIC_ASSERT(
  (!cxx14::is_convertible<tt_derived_member_data_ptr,
                          tt_member_data_ptr &>::value),
  conv_ref_derived_member_ptr_to_base_ref_false_);
CXX14_STATIC_ASSERT(
  (cxx14::is_convertible<tt_member_data_ptr,
                         tt_member_data_ptr const &>::value),
  conv_ref_member_ptr_to_const_member_ptr_ref_true_);
CXX14_STATIC_ASSERT(
  (cxx14::is_convertible<tt_member_data_ptr,
                         tt_derived_member_data_ptr>::value),
  conv_ref_member_ptr_base_to_derived_true_);
CXX14_STATIC_ASSERT(
  (cxx14::is_convertible<tt_member_data_ptr,
                         tt_const_member_data_ptr>::value),
  conv_ref_member_ptr_add_const_pointee_true_);
CXX14_STATIC_ASSERT(
  (cxx14::is_convertible<tt_member_data_ptr &,
                         tt_member_data_ptr &>::value),
  conv_ref_member_ptr_lvalue_to_member_ptr_ref_true_);

/* 假：非 void 不能转换为 void；void 之间为真。 */
CXX14_STATIC_ASSERT((!cxx14::is_convertible<int, void>::value),
                    conv_to_void_false_);
CXX14_STATIC_ASSERT((!cxx14::is_convertible<void, int>::value),
                    conv_from_void_false_);
CXX14_STATIC_ASSERT((cxx14::is_convertible<void, void>::value),
                    conv_void_void_);
CXX14_STATIC_ASSERT((cxx14::is_convertible<const void, void>::value),
                    conv_cv_void_void_);

/* ────────────────── C++14 对齐扩展（增量）────────────────── */

/* 完整覆盖见 src/tests/type_traits_cxx14_compat_test.cpp；这里补几条与新接
   口相关的回归断言（decay / common_type / add_rvalue_reference / rank / 对齐）。 */
CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::decay<int[3]>::type, int *>::value),
                    ext_decay_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::common_type<int, long>::type, long>::value),
  ext_common_type_);
CXX14_STATIC_ASSERT((cxx14::rank<int[3][4]>::value == 2), ext_rank_);
CXX14_STATIC_ASSERT((cxx14::alignment_of<int>::value >= 1), ext_alignment_);
CXX14_STATIC_ASSERT(
  (cxx14::alignment_of<cxx14::aligned_storage<1, 8>::type>::value == 8),
  ext_aligned_storage_);
CXX14_STATIC_ASSERT((cxx14::is_integral<unsigned long>::value),
                    ext_is_integral_);
/* add_rvalue_reference：C++98 无右值引用，按文档退化为“唯一可用的引用形态”。 */
CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::add_rvalue_reference<int>::type,
                                    int &>::value),
                    ext_add_rvalue_ref_);
CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::add_rvalue_reference<int &>::type,
                                    int &>::value),
                    ext_add_rvalue_ref_ref_);
CXX14_STATIC_ASSERT((cxx14::is_same<cxx14::add_rvalue_reference<void>::type,
                                    void>::value),
                    ext_add_rvalue_ref_void_);
/* ────────────────────────────── 静态断言宏 ────────────────────────────── */

/* 这里再在函数作用域内用一次宏，确认不触发 -Wunused-local-typedefs。 */

TEST(TypeTraits, main_cases)
{

  CXX14_STATIC_ASSERT((cxx14::is_same<int, int>::value), in_main_);
  CXX14_STATIC_ASSERT((!cxx14::is_same<int, long>::value), in_main_second_);

  /* 运行期再确认一次 value 成员可作普通常量读取。 */
  EXPECT_TRUE(!!cxx14::is_class<tt_base>::value);

  std::printf("type_traits: all compile-time checks passed\n");
}

