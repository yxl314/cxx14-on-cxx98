/* ===========================================================================
 * C++14 std / C++98 cxx14 双标准差分用例表（BUG-TT-012）。
 *
 * 本 .inc 由两个 TU 各包含一次：
 *   - type_traits_cxx14_diff_std_ref.cpp（C++14，NS=std）
 *   - type_traits_cxx14_diff_impl.cpp  （C++98，NS=cxx14）
 * 包含方必须先行 define：
 *   TT_DIFF_NS   —— std 或 cxx14
 *   TT_DIFF_ACC  —— 导出的访问器前缀（tt_diff_std / tt_diff_cxx14）
 *
 * 约束：只允许 C++98 语法（两边公共语言子集）。表达式里的命名空间由 NS 给出；
 * 每个 case 的表达式必须用**外层括号**包住（防宏实参里的逗号）。
 * =========================================================================== */

#include "type_traits_cxx14_diff_cases.hpp"

#if !defined(TT_DIFF_NS)
# error "TT_DIFF_NS 未定义"
#endif
#if !defined(TT_DIFF_ACC)
# error "TT_DIFF_ACC 未定义"
#endif

/* 用例表统一用 NS:: 前缀引用被测命名空间（std / cxx14）。 */
#define NS TT_DIFF_NS

/* ── 两方言共用的测试类型（两个 TU 的 token 序列完全相同，ODR 安全）── */
struct tt_diff_pod
{
	int x;
};

struct tt_diff_empty
{
};

struct tt_diff_const_member
{
	const int x;
	tt_diff_const_member();
};

struct tt_diff_ref_member
{
	int &r;
	tt_diff_ref_member(int &);
};

struct tt_diff_priv_dtor
{
private:
	~tt_diff_priv_dtor();
};

struct tt_diff_abstract
{
	virtual void f() = 0;
	virtual ~tt_diff_abstract();
};

struct tt_diff_base
{
};

struct tt_diff_derived : tt_diff_base
{
};

struct tt_diff_convertible
{
	tt_diff_convertible(int);
};

struct tt_diff_convert_source
{
	operator int() const;
};

struct tt_diff_ctor_user
{
	tt_diff_ctor_user();
};

union tt_diff_union
{
	int i;
};

enum tt_diff_enum
{
	tt_diff_enum_a,
	tt_diff_enum_b
};

typedef void tt_diff_fn0();
typedef void tt_diff_fn9(int, int, int, int, int, int, int, int, int);
typedef void tt_diff_fn16(int, int, int, int, int, int, int, int, int, int,
                          int, int, int, int, int, int);
typedef void (*tt_diff_fnptr)();
typedef void (*tt_diff_fn9ptr)(int, int, int, int, int, int, int, int, int);
typedef void (tt_diff_pod::*tt_diff_mfn0)() const;
typedef void (tt_diff_pod::*tt_diff_mfn9)(int, int, int, int, int, int, int,
                                          int, int) const;
typedef void (tt_diff_pod::*tt_diff_cmfn9)(int, int, int, int, int, int, int,
                                           int, int) const volatile;
typedef int tt_diff_mobj;
typedef int tt_diff_arr3[3];
typedef int tt_diff_arr_unbound[];
typedef int tt_diff_arr2d[3][4];

template <typename MP>
struct tt_diff_pointee;

template <typename M, typename C>
struct tt_diff_pointee<M C::*>
{
	typedef M type;
};

/* 枚举 make_signed 的可用性探针（BUG-TT-006）：C++98 头只在有
   __underlying_type 内建时支持枚举；标准参考侧恒支持。用 SFINAE 探测
   "NS::make_signed<T>::type 是否存在"（两边各自实例化自己的 NS），
   不存在时该用例退化为恒真 1（不产生跨方言假差异），存在时真正验证映射。 */
template <typename T>
struct tt_diff_has_make_signed
{
	template <typename U>
	static char test(typename NS::make_signed<U>::type *);

	template <typename U>
	static char (&test(...))[2];

	static const bool value = sizeof(test<T>(0)) == 1;
};

template <typename T, bool = tt_diff_has_make_signed<T>::value>
struct tt_diff_make_signed_is_signed
{
	/* 无 make_signed<enum> 时退化为 1（两边一致，不制造假差异）。 */
	static const int value = 1;
};

template <typename T>
struct tt_diff_make_signed_is_signed<T, true>
{
	static const int value = NS::is_signed<typename NS::make_signed<T>::type>::value;
};

/* 带 cv 的枚举：若非 cv 形态都没有 make_signed<enum>::type，直接退化为 1；
   有则再验证 const 形态（cv 特化内部引用非 cv 形态，不能直接拿来做 SFINAE
   探针——无 __underlying_type 时那条路径是硬错误）。 */
template <typename T, bool = tt_diff_has_make_signed<T>::value>
struct tt_diff_make_signed_cv_is_signed
{
	static const int value = 1;
};

template <typename T>
struct tt_diff_make_signed_cv_is_signed<T, true>
{
	static const int value =
		NS::is_signed<typename NS::make_signed<const T>::type>::value;
};

template <typename T, bool = tt_diff_has_make_signed<T>::value>
struct tt_diff_make_signed_width
{
	static const int value = 1;
};

template <typename T>
struct tt_diff_make_signed_width<T, true>
{
	static const int value =
		sizeof(typename NS::make_signed<T>::type)
		== sizeof(typename NS::underlying_type<T>::type);
};

#define TT_DIFF_CASE(name, expr) { #name, (int)(expr) },
static const tt_diff_case tt_diff_cases[] = {
	/* ── 基础类别判定（A 类，全部平台应精确）── */
	TT_DIFF_CASE(is_void_int, (NS::is_void<int>::value))
	TT_DIFF_CASE(is_void_void, (NS::is_void<void>::value))
	TT_DIFF_CASE(is_void_cv_void, (NS::is_void<const volatile void>::value))
	TT_DIFF_CASE(is_integral_int, (NS::is_integral<int>::value))
	TT_DIFF_CASE(is_integral_double, (NS::is_integral<double>::value))
	TT_DIFF_CASE(is_floating_point_double, (NS::is_floating_point<double>::value))
	TT_DIFF_CASE(is_floating_point_int, (NS::is_floating_point<int>::value))
	TT_DIFF_CASE(is_arithmetic_int, (NS::is_arithmetic<int>::value))
	TT_DIFF_CASE(is_arithmetic_pod, (NS::is_arithmetic<tt_diff_pod>::value))
	TT_DIFF_CASE(is_pointer_ptr, (NS::is_pointer<int *>::value))
	TT_DIFF_CASE(is_pointer_int, (NS::is_pointer<int>::value))
	TT_DIFF_CASE(is_pointer_fnptr, (NS::is_pointer<tt_diff_fnptr>::value))
	TT_DIFF_CASE(is_reference_ref, (NS::is_reference<int &>::value))
	TT_DIFF_CASE(is_reference_val, (NS::is_reference<int>::value))
	TT_DIFF_CASE(is_member_pointer_obj, (NS::is_member_pointer<tt_diff_mobj tt_diff_pod::*>::value))
	TT_DIFF_CASE(is_member_pointer_fn, (NS::is_member_pointer<tt_diff_mfn9>::value))
	TT_DIFF_CASE(is_member_pointer_int, (NS::is_member_pointer<int>::value))
	TT_DIFF_CASE(is_member_function_pointer_fn, (NS::is_member_function_pointer<tt_diff_mfn9>::value))
	TT_DIFF_CASE(is_member_function_pointer_obj, (NS::is_member_function_pointer<tt_diff_mobj tt_diff_pod::*>::value))
	TT_DIFF_CASE(is_member_object_pointer_obj, (NS::is_member_object_pointer<tt_diff_mobj tt_diff_pod::*>::value))
	TT_DIFF_CASE(is_member_object_pointer_fn, (NS::is_member_object_pointer<tt_diff_mfn9>::value))

	/* ── BUG-TT-001：任意元数 / abominable function 的 is_function ── */
	TT_DIFF_CASE(is_function_fn0, (NS::is_function<tt_diff_fn0>::value))
	TT_DIFF_CASE(is_function_fn9, (NS::is_function<tt_diff_fn9>::value))
	TT_DIFF_CASE(is_function_fn16, (NS::is_function<tt_diff_fn16>::value))
	TT_DIFF_CASE(is_function_fnptr, (NS::is_function<tt_diff_fnptr>::value))
	TT_DIFF_CASE(is_function_int, (NS::is_function<int>::value))
	TT_DIFF_CASE(is_function_abom0, (NS::is_function<tt_diff_pointee<tt_diff_mfn0>::type>::value))
	TT_DIFF_CASE(is_function_abom9, (NS::is_function<tt_diff_pointee<tt_diff_mfn9>::type>::value))
	TT_DIFF_CASE(is_function_abomcv9, (NS::is_function<tt_diff_pointee<tt_diff_cmfn9>::type>::value))
	TT_DIFF_CASE(is_mfn9, (NS::is_member_function_pointer<tt_diff_mfn9>::value))
	TT_DIFF_CASE(is_object_fn9, (NS::is_object<tt_diff_fn9>::value))
	TT_DIFF_CASE(is_object_fnptr, (NS::is_object<tt_diff_fn9ptr>::value))
	TT_DIFF_CASE(add_lref_abom9, (NS::is_same<NS::add_lvalue_reference<tt_diff_pointee<tt_diff_mfn9>::type>::type, tt_diff_pointee<tt_diff_mfn9>::type>::value))
	TT_DIFF_CASE(add_ptr_abom9, (NS::is_same<NS::add_pointer<tt_diff_pointee<tt_diff_mfn9>::type>::type, tt_diff_pointee<tt_diff_mfn9>::type>::value))
	TT_DIFF_CASE(add_lref_fn9, (NS::is_same<NS::add_lvalue_reference<tt_diff_fn9>::type, tt_diff_fn9 &>::value))
	TT_DIFF_CASE(add_ptr_fn9, (NS::is_same<NS::add_pointer<tt_diff_fn9>::type, void (*)(int, int, int, int, int, int, int, int, int)>::value))

	/* ── is_object / is_array / is_class / is_union / is_enum ── */
	TT_DIFF_CASE(is_object_pod, (NS::is_object<tt_diff_pod>::value))
	TT_DIFF_CASE(is_object_ref, (NS::is_object<int &>::value))
	TT_DIFF_CASE(is_array_arr3, (NS::is_array<tt_diff_arr3>::value))
	TT_DIFF_CASE(is_array_unbound, (NS::is_array<tt_diff_arr_unbound>::value))
	TT_DIFF_CASE(is_array_int, (NS::is_array<int>::value))
	TT_DIFF_CASE(is_class_pod, (NS::is_class<tt_diff_pod>::value))
	TT_DIFF_CASE(is_class_union, (NS::is_class<tt_diff_union>::value))
	TT_DIFF_CASE(is_class_int, (NS::is_class<int>::value))
	TT_DIFF_CASE(is_union_union, (NS::is_union<tt_diff_union>::value))
	TT_DIFF_CASE(is_union_pod, (NS::is_union<tt_diff_pod>::value))
	TT_DIFF_CASE(is_enum_enum, (NS::is_enum<tt_diff_enum>::value))
	TT_DIFF_CASE(is_enum_int, (NS::is_enum<int>::value))
	TT_DIFF_CASE(is_scalar_int, (NS::is_scalar<int>::value))
	TT_DIFF_CASE(is_scalar_ptr, (NS::is_scalar<int *>::value))
	TT_DIFF_CASE(is_scalar_enum, (NS::is_scalar<tt_diff_enum>::value))
	TT_DIFF_CASE(is_scalar_pod, (NS::is_scalar<tt_diff_pod>::value))
	TT_DIFF_CASE(is_compound_int, (NS::is_compound<int>::value))
	TT_DIFF_CASE(is_compound_pod, (NS::is_compound<tt_diff_pod>::value))
	TT_DIFF_CASE(is_compound_void, (NS::is_compound<void>::value))
	TT_DIFF_CASE(is_fundamental_int, (NS::is_fundamental<int>::value))
	TT_DIFF_CASE(is_fundamental_void, (NS::is_fundamental<void>::value))
	TT_DIFF_CASE(is_fundamental_pod, (NS::is_fundamental<tt_diff_pod>::value))

	/* ── BUG-TT-002：::type 身份必须是 true_type / false_type ── */
	TT_DIFF_CASE(same_type_true, (NS::is_same<NS::is_same<int, int>::type, NS::true_type>::value))
	TT_DIFF_CASE(same_type_false, (NS::is_same<NS::is_same<int, long>::type, NS::false_type>::value))
	TT_DIFF_CASE(const_type_true, (NS::is_same<NS::is_const<const int>::type, NS::true_type>::value))
	TT_DIFF_CASE(volatile_type_false, (NS::is_same<NS::is_volatile<int>::type, NS::false_type>::value))

	/* ── cv / 引用 / 指针变换 ── */
	TT_DIFF_CASE(remove_cv_const, (NS::is_same<NS::remove_cv<const volatile int>::type, int>::value))
	TT_DIFF_CASE(remove_const, (NS::is_same<NS::remove_const<const int>::type, int>::value))
	TT_DIFF_CASE(remove_volatile, (NS::is_same<NS::remove_volatile<volatile int>::type, int>::value))
	TT_DIFF_CASE(remove_pointer, (NS::is_same<NS::remove_pointer<int *const>::type, int>::value))
	TT_DIFF_CASE(add_const, (NS::is_same<NS::add_const<int>::type, const int>::value))
	TT_DIFF_CASE(add_pointer_int, (NS::is_same<NS::add_pointer<int>::type, int *>::value))
	TT_DIFF_CASE(add_pointer_void, (NS::is_same<NS::add_pointer<void>::type, void *>::value))
	TT_DIFF_CASE(add_pointer_ref, (NS::is_same<NS::add_pointer<int &>::type, int *>::value))
	TT_DIFF_CASE(add_lref_int, (NS::is_same<NS::add_lvalue_reference<int>::type, int &>::value))
	TT_DIFF_CASE(add_lref_void, (NS::is_same<NS::add_lvalue_reference<void>::type, void>::value))

	/* ── decay ── */
	TT_DIFF_CASE(decay_int, (NS::is_same<NS::decay<int>::type, int>::value))
	TT_DIFF_CASE(decay_const_int, (NS::is_same<NS::decay<const int>::type, int>::value))
	TT_DIFF_CASE(decay_ref, (NS::is_same<NS::decay<int &>::type, int>::value))
	TT_DIFF_CASE(decay_arr3, (NS::is_same<NS::decay<tt_diff_arr3>::type, int *>::value))
	TT_DIFF_CASE(decay_arr2d, (NS::is_same<NS::decay<tt_diff_arr2d>::type, int (*)[4]>::value))
	TT_DIFF_CASE(decay_const_arr, (NS::is_same<NS::decay<const int[3]>::type, const int *>::value))
	TT_DIFF_CASE(decay_fn0, (NS::is_same<NS::decay<tt_diff_fn0>::type, tt_diff_fnptr>::value))
	TT_DIFF_CASE(decay_void, (NS::is_same<NS::decay<void>::type, void>::value))

	/* ── common_type（C++14 语义对照；只列 C++98 可表达的常规组合）─ */
	TT_DIFF_CASE(common_int_long, (NS::is_same<NS::common_type<int, long>::type, long>::value))
	TT_DIFF_CASE(common_int_double, (NS::is_same<NS::common_type<int, double>::type, double>::value))
	TT_DIFF_CASE(common_const_ref, (NS::is_same<NS::common_type<const int &, long>::type, long>::value))
	TT_DIFF_CASE(common_same, (NS::is_same<NS::common_type<int, int>::type, int>::value))
	TT_DIFF_CASE(common_void, (NS::is_same<NS::common_type<void, void>::type, void>::value))
	TT_DIFF_CASE(common_ptr, (NS::is_same<NS::common_type<tt_diff_derived *, tt_diff_base *>::type, tt_diff_base *>::value))

	/* ── 类属性（A/经典内建应精确；近似档见头文件档位说明）── */
	TT_DIFF_CASE(is_empty_empty, (NS::is_empty<tt_diff_empty>::value))
	TT_DIFF_CASE(is_empty_pod, (NS::is_empty<tt_diff_pod>::value))
	TT_DIFF_CASE(is_abstract_abstract, (NS::is_abstract<tt_diff_abstract>::value))
	TT_DIFF_CASE(is_abstract_pod, (NS::is_abstract<tt_diff_pod>::value))
	TT_DIFF_CASE(is_polymorphic_abstract, (NS::is_polymorphic<tt_diff_abstract>::value))
	TT_DIFF_CASE(is_polymorphic_pod, (NS::is_polymorphic<tt_diff_pod>::value))
	TT_DIFF_CASE(has_virtual_dtor_abstract, (NS::has_virtual_destructor<tt_diff_abstract>::value))
	TT_DIFF_CASE(has_virtual_dtor_pod, (NS::has_virtual_destructor<tt_diff_pod>::value))

	/* ── is_base_of ── */
	TT_DIFF_CASE(base_of_true, (NS::is_base_of<tt_diff_base, tt_diff_derived>::value))
	TT_DIFF_CASE(base_of_same, (NS::is_base_of<tt_diff_base, tt_diff_base>::value))
	TT_DIFF_CASE(base_of_false, (NS::is_base_of<tt_diff_derived, tt_diff_base>::value))
	TT_DIFF_CASE(base_of_nonclass, (NS::is_base_of<int, int>::value))

	/* ── is_convertible ── */
	TT_DIFF_CASE(conv_arith, (NS::is_convertible<int, long>::value))
	TT_DIFF_CASE(conv_narrow, (NS::is_convertible<long, int>::value))
	TT_DIFF_CASE(conv_to_void, (NS::is_convertible<int, void>::value))
	TT_DIFF_CASE(conv_from_void, (NS::is_convertible<void, int>::value))
	TT_DIFF_CASE(conv_void_void, (NS::is_convertible<void, void>::value))
	TT_DIFF_CASE(conv_derived_ptr, (NS::is_convertible<tt_diff_derived *, tt_diff_base *>::value))
	TT_DIFF_CASE(conv_base_ptr, (NS::is_convertible<tt_diff_base *, tt_diff_derived *>::value))
	TT_DIFF_CASE(conv_user_ctor, (NS::is_convertible<int, tt_diff_convertible>::value))
	TT_DIFF_CASE(conv_user_op, (NS::is_convertible<tt_diff_convert_source, int>::value))
	TT_DIFF_CASE(conv_nonconst_ref_false, (NS::is_convertible<int, int &>::value))
	TT_DIFF_CASE(conv_const_ref_true, (NS::is_convertible<int, const int &>::value))
	/* BUG-TT-008：抽象类作按值目标 → std 判假，旧实现是硬错误 */
	TT_DIFF_CASE(conv_int_abstract, (NS::is_convertible<int, tt_diff_abstract>::value))
	TT_DIFF_CASE(conv_abstract_int, (NS::is_convertible<tt_diff_abstract, int>::value))
	TT_DIFF_CASE(conv_abstract_ptr_void, (NS::is_convertible<tt_diff_abstract *, void *>::value))
	TT_DIFF_CASE(conv_int_abstract_ref, (NS::is_convertible<int, tt_diff_abstract &>::value))

	/* ── 构造 / 析构可用性 ── */
	TT_DIFF_CASE(ctor_int, (NS::is_constructible<int>::value))
	TT_DIFF_CASE(ctor_void, (NS::is_constructible<void>::value))
	TT_DIFF_CASE(ctor_int_int, (NS::is_constructible<int, int>::value))
	TT_DIFF_CASE(ctor_int_intptr, (NS::is_constructible<int, int *>::value))
	TT_DIFF_CASE(ctor_pod_pod, (NS::is_constructible<tt_diff_pod, tt_diff_pod>::value))
	TT_DIFF_CASE(ctor_pod_int, (NS::is_constructible<tt_diff_pod, int>::value))
	/* BUG-TT-010：抽象类构造类 trait 必须判假（旧 g++5.4/4.4.7 是硬错误） */
	TT_DIFF_CASE(ctor_abstract_int, (NS::is_constructible<tt_diff_abstract, int>::value))
	TT_DIFF_CASE(copy_ctor_abstract, (NS::is_copy_constructible<tt_diff_abstract>::value))
	TT_DIFF_CASE(default_ctor_abstract, (NS::is_default_constructible<tt_diff_abstract>::value))
	TT_DIFF_CASE(copy_ctor_pod, (NS::is_copy_constructible<tt_diff_pod>::value))
	TT_DIFF_CASE(default_ctor_pod, (NS::is_default_constructible<tt_diff_pod>::value))

	/* ── BUG-TT-005：1 元 trivial 构造的非类类型矩阵 ── */
	TT_DIFF_CASE(tc_int_int, (NS::is_trivially_constructible<int, int>::value))
	TT_DIFF_CASE(tc_int_double, (NS::is_trivially_constructible<int, double>::value))
	TT_DIFF_CASE(tc_int_intptr, (NS::is_trivially_constructible<int, int *>::value))
	TT_DIFF_CASE(tc_intptr_int, (NS::is_trivially_constructible<int *, int>::value))
	TT_DIFF_CASE(tc_intptr_charptr, (NS::is_trivially_constructible<int *, char *>::value))
	TT_DIFF_CASE(tc_intptr_intptr, (NS::is_trivially_constructible<int *, int *>::value))
	TT_DIFF_CASE(tc_void_int, (NS::is_trivially_constructible<void, int>::value))
	TT_DIFF_CASE(tc_intref_int, (NS::is_trivially_constructible<int &, int>::value))
	TT_DIFF_CASE(tc_int_intref, (NS::is_trivially_constructible<int, int &>::value))
	TT_DIFF_CASE(tc_constref_int, (NS::is_trivially_constructible<const int &, int>::value))
	TT_DIFF_CASE(tc_arr_int, (NS::is_trivially_constructible<tt_diff_arr3, int>::value))
	TT_DIFF_CASE(tc_fn_fn, (NS::is_trivially_constructible<tt_diff_fn0, tt_diff_fn0>::value))
	TT_DIFF_CASE(tc_enum_enum, (NS::is_trivially_constructible<tt_diff_enum, tt_diff_enum>::value))
	TT_DIFF_CASE(tc_enum_int, (NS::is_trivially_constructible<tt_diff_enum, int>::value))

	/* ── BUG-TT-004：数组析构（std 语义：已知界按元素递归、未知界为假）── */
	TT_DIFF_CASE(des_int, (NS::is_destructible<int>::value))
	TT_DIFF_CASE(des_void, (NS::is_destructible<void>::value))
	TT_DIFF_CASE(des_ref, (NS::is_destructible<int &>::value))
	TT_DIFF_CASE(des_arr3, (NS::is_destructible<tt_diff_arr3>::value))
	TT_DIFF_CASE(des_arr_unbound, (NS::is_destructible<tt_diff_arr_unbound>::value))
	TT_DIFF_CASE(des_arr2d, (NS::is_destructible<tt_diff_arr2d>::value))
	TT_DIFF_CASE(des_pod_arr, (NS::is_destructible<tt_diff_pod[2]>::value))
	TT_DIFF_CASE(des_priv_dtor_arr, (NS::is_destructible<tt_diff_priv_dtor[2]>::value))
	TT_DIFF_CASE(ndes_int, (NS::is_nothrow_destructible<int>::value))
	TT_DIFF_CASE(ndes_arr3, (NS::is_nothrow_destructible<tt_diff_arr3>::value))
	TT_DIFF_CASE(ndes_arr_unbound, (NS::is_nothrow_destructible<tt_diff_arr_unbound>::value))
	TT_DIFF_CASE(ndes_pod_arr, (NS::is_nothrow_destructible<tt_diff_pod[2]>::value))
	TT_DIFF_CASE(ndes_priv_dtor_arr, (NS::is_nothrow_destructible<tt_diff_priv_dtor[2]>::value))

	/* ── 赋值可用性（BUG-TT-003 的两个已知跨方言差异由测试 TU 的
	   已知差异清单核对，这里保留在表内，确保"差异没消失/没扩散"）── */
	TT_DIFF_CASE(assign_intref_int, (NS::is_assignable<int &, int>::value))
	TT_DIFF_CASE(assign_int_int, (NS::is_assignable<int, int>::value))
	TT_DIFF_CASE(assign_constref_int, (NS::is_assignable<const int &, int>::value))
	TT_DIFF_CASE(assign_intref_constref, (NS::is_assignable<int &, const int &>::value))
	TT_DIFF_CASE(assign_intref_double, (NS::is_assignable<int &, double>::value))
	TT_DIFF_CASE(assign_pod_ref, (NS::is_assignable<tt_diff_pod &, const tt_diff_pod &>::value))
	TT_DIFF_CASE(assign_const_member, (NS::is_assignable<tt_diff_const_member &, const tt_diff_const_member &>::value))
	TT_DIFF_CASE(copy_assign_ref_member, (NS::is_copy_assignable<tt_diff_ref_member>::value))
	TT_DIFF_CASE(copy_assign_pod, (NS::is_copy_assignable<tt_diff_pod>::value))

	/* ── make_signed / make_unsigned（BUG-TT-006 枚举在支持 __underlying_type
	   的环境真实验证；不支持时用例退化为 1，不制造假差异）── */
	TT_DIFF_CASE(ms_uint, (NS::is_same<NS::make_signed<unsigned int>::type, int>::value))
	TT_DIFF_CASE(ms_uchar, (NS::is_same<NS::make_signed<unsigned char>::type, signed char>::value))
	TT_DIFF_CASE(ms_char, (NS::is_same<NS::make_signed<char>::type, signed char>::value))
	TT_DIFF_CASE(ms_short, (NS::is_same<NS::make_signed<unsigned short>::type, short>::value))
	TT_DIFF_CASE(ms_long, (NS::is_same<NS::make_signed<unsigned long>::type, long>::value))
	TT_DIFF_CASE(mu_int, (NS::is_same<NS::make_unsigned<int>::type, unsigned int>::value))
	TT_DIFF_CASE(mu_schar, (NS::is_same<NS::make_unsigned<signed char>::type, unsigned char>::value))
	TT_DIFF_CASE(mu_long, (NS::is_same<NS::make_unsigned<long>::type, unsigned long>::value))
	TT_DIFF_CASE(ms_enum_signed, (tt_diff_make_signed_is_signed<tt_diff_enum>::value))
	TT_DIFF_CASE(ms_enum_width, (tt_diff_make_signed_width<tt_diff_enum>::value))
	TT_DIFF_CASE(ms_enum_const, (tt_diff_make_signed_cv_is_signed<tt_diff_enum>::value))

	/* ── BUG-TT-007：wchar_t 映射按宽度（32 位 → int/unsigned int；
	   16 位（-fshort-wchar / Windows）→ short/unsigned short）── */
	TT_DIFF_CASE(ms_wchar_signed, (NS::is_signed<NS::make_signed<wchar_t>::type>::value))
	/* 宽度而非具体类型身份：libstdc++ GCC 5.4 的 make_signed<wchar_t> 返回
	   wchar_t 自身、GCC 6.4+ 返回 int，均符合 C++14；16 位 wchar_t 的
	   short/unsigned short 映射由单元测试（-fshort-wchar 变体）固化。 */
	TT_DIFF_CASE(ms_wchar_width, (sizeof(NS::make_signed<wchar_t>::type) == sizeof(wchar_t)))
	TT_DIFF_CASE(mu_wchar_width, (sizeof(NS::make_unsigned<wchar_t>::type) == sizeof(wchar_t)))

	/* ── 对齐（alignment_of；void 的诚实失败由单元测试的负向探针覆盖）── */
	TT_DIFF_CASE(align_pod_ge1, (NS::alignment_of<tt_diff_pod>::value >= 1))
	TT_DIFF_CASE(align_double_ge1, (NS::alignment_of<double>::value >= 1))
};
#undef TT_DIFF_CASE

/* 名字/值两条数组合并成 {名字, 值} 数组，导出给 C++98 测试 TU 比对。 */
#define TT_DIFF_CAT_(a, b) a##b
#define TT_DIFF_CAT(a, b) TT_DIFF_CAT_(a, b)

extern "C" const tt_diff_case *TT_DIFF_CAT(TT_DIFF_ACC, _cases)(void)
{
	return tt_diff_cases;
}

extern "C" int TT_DIFF_CAT(TT_DIFF_ACC, _count)(void)
{
	return (int)(sizeof(tt_diff_cases) / sizeof(tt_diff_cases[0]));
}

#undef TT_DIFF_CAT
#undef TT_DIFF_CAT_
#undef NS
