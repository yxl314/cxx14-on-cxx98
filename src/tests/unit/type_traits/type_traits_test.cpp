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

/* ── task-33 修复回归类型（BUG-TT-001/003/004/008/010） ── */

/* 含 const 成员的类：C++14 std 的隐式拷贝赋值被 deleted（BUG-TT-003 的
   跨方言差异对象；C++98 下见下方断言的分支说明）。 */
struct tt_const_member
{
  const int x;
  tt_const_member();
};

/* 含引用成员的类（同上）。 */
struct tt_ref_member
{
  int &r;
  tt_ref_member(int &);
};

/* 私有析构类：is_destructible / is_nothrow_destructible 数组回归用。 */
struct tt_priv_dtor
{
private:
  ~tt_priv_dtor();
};

/* 抽象类：is_convertible 按值目标、is_copy_constructible 等硬错误回归用。 */
struct tt_abstract
{
  virtual void f() = 0;
  virtual ~tt_abstract();
};

/* 9/16 形参函数类型（BUG-TT-001：旧实现 0~8 元枚举上限后判假）。 */
typedef void tt_fn9(int, int, int, int, int, int, int, int, int);
typedef void tt_fn16(int, int, int, int, int, int, int, int, int, int, int, int,
                     int, int, int, int);
typedef void (tt_base::*tt_mfn9)(int, int, int, int, int, int, int, int, int) const;

/* 成员函数指针的 pointee 取型（C++98 无法直接拼写 abominable function 类型）。 */
template <typename MP>
struct tt_pointee;

template <typename M, typename C>
struct tt_pointee<M C::*>
{
  typedef M type;
};

/* 探测 U 是否有嵌套 value_type（用于验证 alignment_of<void> 的诚实失败：
   void 特化不提供 integral_constant 基类，故没有 value_type/value）。 */
template <typename T>
struct tt_has_value_type
{
  template <typename U>
  static char test(typename U::value_type *);

  template <typename U>
  static char (&test(...))[2];

  enum
  {
    value = sizeof(test<T>(0)) == 1 ? 1 : 0
  };
};

typedef int tt_arr3[3];
typedef int tt_arr_unbound[];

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
/* BUG-TT-001 回归：>8 形参函数类型也必须判真（旧实现枚举 0~8 元，9 元判假；
   现实现形态无关，任意元数正确）。 */
CXX14_STATIC_ASSERT((cxx14::is_function<void(
                       int, int, int, int, int, int, int, int, int)>::value),
                    fn_nine_arg_true_);
CXX14_STATIC_ASSERT((cxx14::is_function<void(
                       int, int, int, int, int, int, int, int, int, int, int,
                       int, int, int, int, int)>::value),
                    fn_sixteen_arg_true_);
CXX14_STATIC_ASSERT((!cxx14::is_function<void (*)(
                       int, int, int, int, int, int, int, int, int)>::value),
                    fn_nine_arg_pointer_false_);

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
/* ═══════════════════════════════════════════════════════════════════════
 * task-33 修复回归：每条缺陷至少一条编译期断言（与集成差分测试互补：
 * 本文件在 C++98 交付口径下编译；差分测试另有 C++14 std 参考侧）。
 * ═══════════════════════════════════════════════════════════════════════ */

/* BUG-TT-001：is_function 任意元数 / abominable function（旧实现 0~8 元上限）。 */
CXX14_STATIC_ASSERT((cxx14::is_function<tt_fn9>::value), bug001_fn9_);
CXX14_STATIC_ASSERT((cxx14::is_function<tt_fn16>::value), bug001_fn16_);
CXX14_STATIC_ASSERT((!cxx14::is_function<tt_fn9 *>::value), bug001_fn9ptr_);
CXX14_STATIC_ASSERT(
  (cxx14::is_function<tt_pointee<tt_member_vararg_cv_fn>::type>::value),
  bug001_abom_vararg_);
CXX14_STATIC_ASSERT((cxx14::is_function<tt_pointee<tt_mfn9>::type>::value),
                    bug001_abom9_);
CXX14_STATIC_ASSERT((cxx14::is_member_function_pointer<tt_mfn9>::value),
                    bug001_mfn9_);
CXX14_STATIC_ASSERT((!cxx14::is_object<tt_fn9>::value), bug001_obj_fn9_);
/* abominable function 的变换返回自身（旧实现 >8 元时是硬错误）。 */
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::add_lvalue_reference<
                    tt_pointee<tt_mfn9>::type>::type,
                  tt_pointee<tt_mfn9>::type>::value),
  bug001_add_lref_abom9_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<
    cxx14::add_pointer<tt_pointee<tt_mfn9>::type>::type,
    tt_pointee<tt_mfn9>::type>::value),
  bug001_add_ptr_abom9_);

/* BUG-TT-002：::type 必须是 true_type/false_type（旧实现是 minimal::bool_constant）。 */
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::is_same<int, int>::type, cxx14::true_type>::value),
  bug002_same_true_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::is_same<int, long>::type, cxx14::false_type>::value),
  bug002_same_false_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::is_const<const int>::type, cxx14::true_type>::value),
  bug002_const_true_);
CXX14_STATIC_ASSERT(
  (cxx14::is_same<cxx14::is_volatile<int>::type, cxx14::false_type>::value),
  bug002_volatile_false_);

/* BUG-TT-003：C++98 语言边界（详见 detail::assign_impl 与 README 已知差异）。
   C++14 语义下这两条应为假（same header 以 C++14 编译即如此）；C++98 交付
   口径下表达式合法、故为真——断言按语言模式分派，把该边界固定成可观测行为。 */
/* 语言模式判定：MSVC 默认不定义 __cplusplus（/Zc:__cplusplus 才给出真实值，
   未开启时恒为 199711L），但 /std:c++14 下编译器实际按 C++14 语义处理
   （库的 B 类内建在 _MSC_VER 下整体启用精确语义，见 type_traits_probe.hpp）。
   因此优先看 _MSVC_LANG，保证 MSVC 的 /std:c++14 落到 C++11+ 断言分支
   （N2 修复：旧判定在 MSVC 上走 C++98 分支 → static_assert 值不匹配）。 */
#if (defined(_MSVC_LANG) && (_MSVC_LANG >= 201103L)) \
    || (defined(__cplusplus) && (__cplusplus >= 201103L))
CXX14_STATIC_ASSERT((!cxx14::is_copy_assignable<tt_const_member>::value),
                    bug003_const_member_cxx11_);
CXX14_STATIC_ASSERT(
  (!cxx14::is_assignable<tt_ref_member &, const tt_ref_member &>::value),
  bug003_ref_member_cxx11_);
#else
CXX14_STATIC_ASSERT((cxx14::is_copy_assignable<tt_const_member>::value),
                    bug003_const_member_cxx98_);
CXX14_STATIC_ASSERT(
  (cxx14::is_assignable<tt_ref_member &, const tt_ref_member &>::value),
  bug003_ref_member_cxx98_);
#endif
/* 普通类赋值不受影响（二者恒真）。 */
CXX14_STATIC_ASSERT((cxx14::is_copy_assignable<tt_non_empty>::value),
                    bug003_normal_assign_);
CXX14_STATIC_ASSERT((!cxx14::is_assignable<int, int>::value),
                    bug003_assign_nonref_);

/* BUG-TT-004：数组析构语义（已知界按元素递归、未知界为假；旧实现恒真）。 */
CXX14_STATIC_ASSERT((cxx14::is_destructible<tt_arr3>::value), bug004_des_arr3_);
CXX14_STATIC_ASSERT((!cxx14::is_destructible<tt_arr_unbound>::value),
                    bug004_des_unbound_);
CXX14_STATIC_ASSERT((cxx14::is_destructible<tt_non_empty[2]>::value),
                    bug004_des_pod_arr_);
CXX14_STATIC_ASSERT((!cxx14::is_destructible<tt_priv_dtor[2]>::value),
                    bug004_des_priv_arr_);
CXX14_STATIC_ASSERT((cxx14::is_destructible<int[3][4]>::value),
                    bug004_des_2d_arr_);
CXX14_STATIC_ASSERT((cxx14::is_nothrow_destructible<tt_arr3>::value),
                    bug004_ndes_arr3_);
CXX14_STATIC_ASSERT((!cxx14::is_nothrow_destructible<tt_priv_dtor[2]>::value),
                    bug004_ndes_priv_arr_);

/* BUG-TT-005：1 元 trivial 构造的非类类型矩阵（g++5.4 旧内建对非类类型错真）。 */
CXX14_STATIC_ASSERT((!cxx14::is_trivially_constructible<int *, int>::value),
                    bug005_intptr_int_);
CXX14_STATIC_ASSERT(
  (!cxx14::is_trivially_constructible<int *, char *>::value),
  bug005_intptr_charptr_);
CXX14_STATIC_ASSERT((!cxx14::is_trivially_constructible<void, int>::value),
                    bug005_void_int_);
CXX14_STATIC_ASSERT((!cxx14::is_trivially_constructible<int &, int>::value),
                    bug005_intref_int_);
CXX14_STATIC_ASSERT(
  (!cxx14::is_trivially_constructible<tt_arr3, int>::value),
  bug005_arr_int_);
CXX14_STATIC_ASSERT((!cxx14::is_trivially_constructible<int, int *>::value),
                    bug005_int_intptr_);
CXX14_STATIC_ASSERT(
  (cxx14::is_trivially_constructible<int, double>::value), bug005_int_double_);
CXX14_STATIC_ASSERT((cxx14::is_trivially_constructible<int, int>::value),
                    bug005_int_int_);
CXX14_STATIC_ASSERT(
  (cxx14::is_trivially_constructible<const int &, int>::value),
  bug005_constref_int_);

/* BUG-TT-006：枚举 make_signed/make_unsigned（有 __underlying_type 时按底层类型）。 */
#if defined(CXX14_TT_UNDERLYING_TYPE)
CXX14_STATIC_ASSERT(
  (cxx14::is_signed<cxx14::make_signed<tt_enum>::type>::value),
  bug006_enum_signed_);
CXX14_STATIC_ASSERT(
  (sizeof(cxx14::make_signed<tt_enum>::type)
   == sizeof(cxx14::underlying_type<tt_enum>::type)),
  bug006_enum_width_);
CXX14_STATIC_ASSERT(
  (!cxx14::is_signed<cxx14::make_unsigned<tt_enum>::type>::value),
  bug006_enum_unsigned_);
CXX14_STATIC_ASSERT(
  (cxx14::is_signed<cxx14::make_signed<const tt_enum>::type>::value),
  bug006_enum_cv_);
#endif

/* BUG-TT-007：wchar_t 按宽度映射（4 字节 → int，2 字节 → short；
   -fshort-wchar / Windows 下为 2 字节）。 */
CXX14_STATIC_ASSERT(
  (sizeof(cxx14::make_signed<wchar_t>::type)
   == (sizeof(wchar_t) == 2 ? sizeof(short) : sizeof(int))),
  bug007_wchar_signed_width_);
CXX14_STATIC_ASSERT(
  (cxx14::is_signed<cxx14::make_signed<wchar_t>::type>::value),
  bug007_wchar_signed_);
CXX14_STATIC_ASSERT(
  (sizeof(cxx14::make_unsigned<wchar_t>::type)
   == (sizeof(wchar_t) == 2 ? sizeof(unsigned short) : sizeof(unsigned int))),
  bug007_wchar_unsigned_width_);

/* BUG-TT-008：抽象类作按值转换目标 → 假（旧实现是硬错误）。 */
CXX14_STATIC_ASSERT((!cxx14::is_convertible<int, tt_abstract>::value),
                    bug008_int_abstract_);
CXX14_STATIC_ASSERT((!cxx14::is_convertible<tt_abstract, int>::value),
                    bug008_abstract_int_);
CXX14_STATIC_ASSERT(
  (cxx14::is_convertible<tt_abstract *, void *>::value),
  bug008_abstract_ptr_void_);
CXX14_STATIC_ASSERT(
  (!cxx14::is_convertible<int, tt_abstract &>::value),
  bug008_int_abstract_ref_);

/* BUG-TT-009：alignment_of<void> 诚实失败（不提供 value/value_type，读即编译错误；
   旧实现返回 1 并触发 __alignof__(void) 告警）。 */
CXX14_STATIC_ASSERT(
  (!tt_has_value_type<cxx14::alignment_of<void> >::value),
  bug009_align_void_no_value_);
CXX14_STATIC_ASSERT(
  (!tt_has_value_type<cxx14::alignment_of<const volatile void> >::value),
  bug009_align_cv_void_no_value_);
CXX14_STATIC_ASSERT(
  (tt_has_value_type<cxx14::alignment_of<int> >::value),
  bug009_align_int_has_value_);

/* BUG-TT-010：抽象类构造类 trait → 假（旧 g++5.4/4.4.7 无内建路径硬错误）。 */
CXX14_STATIC_ASSERT((!cxx14::is_copy_constructible<tt_abstract>::value),
                    bug010_copy_ctor_abstract_);
CXX14_STATIC_ASSERT((!cxx14::is_default_constructible<tt_abstract>::value),
                    bug010_default_ctor_abstract_);
CXX14_STATIC_ASSERT((!cxx14::is_constructible<tt_abstract, int>::value),
                    bug010_ctor_abstract_int_);
CXX14_STATIC_ASSERT((cxx14::is_copy_constructible<tt_non_empty>::value),
                    bug010_copy_ctor_normal_);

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

/* ─────────────────── BUG-TT-014：value 的 odr-use 回归 ───────────────────
 *
 * `static const` 成员只在类内初始化不隐含定义：一旦被 odr-use（绑定
 * `const bool&` 形参、取地址等）链接器就需要类外定义。回归方式就是在
 * -O0 / san 构建里真的把 trait::value 传给按引用接收的函数——若头文件缺类外
 * 定义，本 TU 链接失败（不是运行期失败，所以必须保留真实调用，不能只写
 * static_assert）。 */
namespace
{
const bool &tt_value_ref(const bool &b)
{
	return b;
}

bool tt_value_hold(const bool &b)
{
	return b;
}
} // namespace

TEST(TypeTraits, value_odr_use)
{
	EXPECT_TRUE(tt_value_hold(cxx14::is_same<int, int>::value));
	EXPECT_FALSE(tt_value_hold(cxx14::is_same<int, long>::value));
	EXPECT_TRUE(tt_value_hold(cxx14::is_const<const int>::value));
	EXPECT_FALSE(tt_value_hold(cxx14::is_volatile<int>::value));
	EXPECT_TRUE(tt_value_hold(cxx14::is_function<void()>::value));

	/* 取地址/绑定引用：同样是 odr-use。 */
	const bool &r = tt_value_ref(cxx14::is_same<int, int>::value);
	EXPECT_TRUE(r);
	EXPECT_FALSE(tt_value_ref(cxx14::is_same<int, long>::value));

	/* detail::minimal::bool_constant 的 value 也补了类外定义（低层模块共用）。 */
	EXPECT_TRUE(cxx14::detail::minimal::true_type::value);
	EXPECT_FALSE(cxx14::detail::minimal::false_type::value);
	const bool &mr = tt_value_ref(cxx14::detail::minimal::true_type::value);
	EXPECT_TRUE(mr);
}

