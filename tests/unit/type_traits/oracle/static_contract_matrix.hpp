#ifndef CXX14_TESTS_TT_STATIC_CONTRACT_MATRIX_HPP
#define CXX14_TESTS_TT_STATIC_CONTRACT_MATRIX_HPP 1

/* ===========================================================================
 * type_traits · 编译期契约断言矩阵（默认后端配置；黑盒）
 *
 * 背景（task-132）：新测试体系 type_traits 变异杀伤率从旧 93.3% 降到 44.1%，
 * 根因是运行时 EXPECT_* 无法在编译期「抓住」元编程语义变异——旧测试的 268 条
 * CXX14_STATIC_ASSERT 大多丢失。本矩阵把关键 A 类契约重新固化为编译期断言：
 * 断言失败 = 测试 TU 编译失败 = 变异被杀死（先红后绿的机器化形式）。
 *
 * 期望值来源：C++14 [meta.unary]/[meta.rel] 条款 + C++14 std:: 实测（本机
 * g++ -std=c++14 参考程序逐项核对）；B 类边界按库内已登记口径（见 docs）。
 * 黑盒：本头被测试 TU 包含，只依赖公开聚合头（不 include detail）。
 *
 * 共享矩阵头放在 oracle/ 目录（路径白名单，自动登记辅助资产）。
 * =========================================================================== */

namespace tt_static_matrix
{

struct base { };
struct derived : base { };
struct derived2 : derived { };
struct unrelated { };
struct no_copy
{
	no_copy() { }
 private:
	no_copy(const no_copy &);
	no_copy &operator=(const no_copy &);
};
struct copyable
{
	copyable() { }
	copyable(const copyable &other) { (void)other; }
};
struct base_priv_copy
{
	base_priv_copy() { }
	virtual ~base_priv_copy() { }
 private:
	base_priv_copy(const base_priv_copy &);
};
struct derived_priv_copy : base_priv_copy { };
struct from_int_priv_copy
{
	from_int_priv_copy(int) { }
 private:
	from_int_priv_copy(const from_int_priv_copy &);
};
struct conv_to_base_lref
{
	operator base &() const;
};
struct priv_base
{
	priv_base() { }
 private:
	priv_base(const priv_base &);
};
struct conv_to_priv_base_lref
{
	operator priv_base &() const;
};
struct abstract
{
	virtual void f() = 0;
};
struct conv_to_abstract_lref
{
	operator abstract &() const;
};
union uni
{
	int i;
};
enum plain_enum
{
	pe_zero
};
typedef void fn0();
typedef int fn1(int);
typedef int (*fn1_ptr)(int);
typedef int (base::*mem_fn0)();
typedef int base::*mem_obj;
typedef int arr3[3];

} // namespace tt_static_matrix

using namespace tt_static_matrix;

/* ── extent / rank：多维数组边界（C++14 [meta.unary.prop]）──────────────── */
CXX14_STATIC_ASSERT((cxx14::extent<int[3]>::value == 3), tt_extent_1);
CXX14_STATIC_ASSERT((cxx14::extent<int[3], 0>::value == 3), tt_extent_2);
CXX14_STATIC_ASSERT((cxx14::extent<int[3][4], 0>::value == 3), tt_extent_3);
CXX14_STATIC_ASSERT((cxx14::extent<int[3][4], 1>::value == 4), tt_extent_4);
CXX14_STATIC_ASSERT((cxx14::extent<int[3][4], 2>::value == 0), tt_extent_5);
CXX14_STATIC_ASSERT((cxx14::extent<int[]>::value == 0), tt_extent_6);
CXX14_STATIC_ASSERT((cxx14::extent<int[][4], 0>::value == 0), tt_extent_7);
CXX14_STATIC_ASSERT((cxx14::extent<int[][4], 1>::value == 4), tt_extent_8);
CXX14_STATIC_ASSERT((cxx14::extent<int[][4], 2>::value == 0), tt_extent_9);
CXX14_STATIC_ASSERT((cxx14::extent<int>::value == 0), tt_extent_10);
CXX14_STATIC_ASSERT((cxx14::rank<int[3][4]>::value == 2), tt_rank_1);
CXX14_STATIC_ASSERT((cxx14::rank<int[]>::value == 1), tt_rank_2);
CXX14_STATIC_ASSERT((cxx14::rank<int>::value == 0), tt_rank_3);

/* ── is_function / is_object：形态判定（BUG-TT-001 回归）────────────────
 * 变异目标：is_function_size_probe 的 sizeof 尺寸比较翻转、is_object 的组合
 * 条件翻转都会破坏本矩阵。 */
CXX14_STATIC_ASSERT((!cxx14::is_function<int>::value), tt_isfn_1);
CXX14_STATIC_ASSERT((!cxx14::is_function<double>::value), tt_isfn_2);
CXX14_STATIC_ASSERT((!cxx14::is_function<void>::value), tt_isfn_3);
CXX14_STATIC_ASSERT((!cxx14::is_function<int &>::value), tt_isfn_4);
CXX14_STATIC_ASSERT((!cxx14::is_function<int[3]>::value), tt_isfn_5);
CXX14_STATIC_ASSERT((!cxx14::is_function<derived>::value), tt_isfn_6);
CXX14_STATIC_ASSERT((!cxx14::is_function<uni>::value), tt_isfn_7);
CXX14_STATIC_ASSERT((!cxx14::is_function<plain_enum>::value), tt_isfn_8);
CXX14_STATIC_ASSERT((!cxx14::is_function<fn1_ptr>::value), tt_isfn_9);
CXX14_STATIC_ASSERT((!cxx14::is_function<mem_fn0>::value), tt_isfn_10);
CXX14_STATIC_ASSERT((cxx14::is_function<fn0>::value), tt_isfn_11);
CXX14_STATIC_ASSERT((cxx14::is_function<fn1>::value), tt_isfn_12);
CXX14_STATIC_ASSERT((cxx14::is_object<int>::value), tt_isobj_1);
CXX14_STATIC_ASSERT((!cxx14::is_object<fn0>::value), tt_isobj_2);
CXX14_STATIC_ASSERT((!cxx14::is_object<int &>::value), tt_isobj_3);
CXX14_STATIC_ASSERT((cxx14::is_object<int[3]>::value), tt_isobj_4);

/* ── is_base_of：类/联合守卫 + cv 剥离（[meta.rel]）────────────────────── */
CXX14_STATIC_ASSERT((cxx14::is_base_of<base, derived>::value), tt_baseof_1);
CXX14_STATIC_ASSERT((cxx14::is_base_of<base, derived2>::value), tt_baseof_2);
CXX14_STATIC_ASSERT((cxx14::is_base_of<base, base>::value), tt_baseof_3);
CXX14_STATIC_ASSERT((!cxx14::is_base_of<derived, base>::value), tt_baseof_4);
CXX14_STATIC_ASSERT((!cxx14::is_base_of<base, unrelated>::value), tt_baseof_5);
CXX14_STATIC_ASSERT((!cxx14::is_base_of<int, int>::value), tt_baseof_6);
CXX14_STATIC_ASSERT((!cxx14::is_base_of<base, int>::value), tt_baseof_7);
CXX14_STATIC_ASSERT((!cxx14::is_base_of<int, base>::value), tt_baseof_8);
CXX14_STATIC_ASSERT((!cxx14::is_base_of<base, base *>::value), tt_baseof_9);
/* 非类 B / 类 D：is_class 前置守卫必须挡住探针，否则 void* 可接受 D* 会误真
 * （变异 038 把 is_class<B> && is_class<D> 的 && 翻成 || 后的捕杀点）。 */
CXX14_STATIC_ASSERT((!cxx14::is_base_of<void, derived>::value), tt_baseof_9b);
CXX14_STATIC_ASSERT((!cxx14::is_base_of<int, derived>::value), tt_baseof_9c);
CXX14_STATIC_ASSERT((!cxx14::is_base_of<base, void>::value), tt_baseof_9d);
CXX14_STATIC_ASSERT((cxx14::is_base_of<const base, derived>::value), tt_baseof_10);
CXX14_STATIC_ASSERT((cxx14::is_base_of<base, const derived>::value), tt_baseof_11);
CXX14_STATIC_ASSERT(
	(cxx14::is_base_of<const base, volatile derived>::value), tt_baseof_12);

/* ── is_convertible：非类目标探针 + 目标形态分派（[meta.rel]）──────────
 * 变异目标：is_convertible_probe 尺寸比较翻转、impl_0 的
 * is_function/is_array/抽象类分派组合翻转。 */
CXX14_STATIC_ASSERT((cxx14::is_convertible<int, long>::value), tt_conv_1);
CXX14_STATIC_ASSERT((cxx14::is_convertible<long, int>::value), tt_conv_2);
CXX14_STATIC_ASSERT((cxx14::is_convertible<int, double>::value), tt_conv_3);
CXX14_STATIC_ASSERT((cxx14::is_convertible<double, int>::value), tt_conv_4);
CXX14_STATIC_ASSERT((cxx14::is_convertible<int, int>::value), tt_conv_5);
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<derived *, base *>::value), tt_conv_6);
CXX14_STATIC_ASSERT((cxx14::is_convertible<int *, void *>::value), tt_conv_7);
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<int *, const int *>::value), tt_conv_8);
CXX14_STATIC_ASSERT((cxx14::is_convertible<int[3], int *>::value), tt_conv_9);
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<base *, derived *>::value), tt_conv_10);
CXX14_STATIC_ASSERT((!cxx14::is_convertible<void *, int *>::value), tt_conv_11);
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<const int *, int *>::value), tt_conv_12);
/* 目标为函数/数组类型：标准一律判假（目标形态分派，BUG-TT-008 回归）。 */
CXX14_STATIC_ASSERT((!cxx14::is_convertible<fn1_ptr, fn1>::value), tt_conv_13);
CXX14_STATIC_ASSERT((!cxx14::is_convertible<int *, int[3]>::value), tt_conv_14);

/* ── is_convertible：引用目标语义（prvalue 不能绑非 const 左值引用）──── */
CXX14_STATIC_ASSERT((!cxx14::is_convertible<int, int &>::value), tt_conv_ref_1);
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<int, volatile int &>::value), tt_conv_ref_2);
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<int, const int &>::value), tt_conv_ref_3);
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<int, const volatile int &>::value), tt_conv_ref_4);
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<int &, int &>::value), tt_conv_ref_5);
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<derived &, base &>::value), tt_conv_ref_6);
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<derived2 &, base &>::value), tt_conv_ref_7);
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<derived, base &>::value), tt_conv_ref_8);
/* 类源 → 非 const 左值引用：prvalue 探针 + 右值源类别分派。 */
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<conv_to_base_lref, base &>::value), tt_conv_ref_9);
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<conv_to_base_lref &, base &>::value), tt_conv_ref_10);
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<derived, const base &>::value), tt_conv_ref_11);
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<derived, derived &>::value), tt_conv_ref_12);
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<derived2, derived &>::value), tt_conv_ref_13);
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<int[3], int (&)[3]>::value), tt_conv_ref_14);
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<int[3], int *&>::value), tt_conv_ref_15);
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<int (&)[3], int (&)[3]>::value), tt_conv_ref_16);
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<fn1_ptr, fn1 &>::value), tt_conv_ref_17);
CXX14_STATIC_ASSERT((cxx14::is_convertible<fn1, fn1 &>::value), tt_conv_ref_18);
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<fn1 &, fn1 &>::value), tt_conv_ref_19);

/* ── is_convertible：类目标（仅内建精确路径；变异 034 会退化成探针近似）──
 * 无 __is_convertible 内建的旧编译器走探针近似（已知 B 类边界），期望值不同，
 * 由 oracle 双标准差分与 fallback 矩阵另行覆盖；这里按能力宏分档。 */
#if defined(CXX14_TT_IS_CONVERTIBLE)
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<no_copy &, no_copy>::value), tt_conv_cls_1);
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<no_copy, no_copy>::value), tt_conv_cls_2);
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<copyable &, copyable>::value), tt_conv_cls_3);
/* MSVC 平台偏差登记（D 类，win11 真机取证 2026-12-04）：
 * MSVC 19.51 的编译器内建 __is_convertible_to（以及 MSVC STL 的
 * std::is_convertible）对「转换构造函数 + 私有拷贝构造」目标
 * is_convertible<int, FromIntPrivCopy> 判 true；而 C++14 [meta.rel]/5 要求
 * false（返回语句的拷贝初始化需要可访问拷贝构造函数，C++14 的复制消除是
 * 可选优化、不改变语义）。GCC/Clang 的 __is_convertible 与标准一致。
 * 因此本断言按平台分档（GCC/Clang 保持标准严格值；MSVC 断言与 MSVC
 * std::is_convertible 同值——既登记平台偏差，又能在未来 MSVC 修复该内建
 * 时自动跟随，不写死非标准值）。取证与定性见
 * git 历史归档（fix-msvc-type-trait-matrix.md）。 */
#if defined(_MSC_VER)
#include <type_traits>
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<int, from_int_priv_copy>::value
	 == std::is_convertible<int, from_int_priv_copy>::value),
	tt_conv_cls_4_msvc_parity);
#else
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<int, from_int_priv_copy>::value), tt_conv_cls_4);
#endif
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<derived_priv_copy, base_priv_copy>::value),
	tt_conv_cls_5);
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<conv_to_priv_base_lref, priv_base>::value),
	tt_conv_cls_6);
#endif /* CXX14_TT_IS_CONVERTIBLE */

/* ── 构造/赋值族：拷贝构造边界（内建精确路径；无内建时为文档化近似）────── */
#if defined(CXX14_TT_CONSTRUCTIBLE)
CXX14_STATIC_ASSERT(
	(cxx14::is_copy_constructible<copyable>::value), tt_ctor_1);
CXX14_STATIC_ASSERT(
	(!cxx14::is_copy_constructible<no_copy>::value), tt_ctor_2);
CXX14_STATIC_ASSERT((cxx14::is_copy_constructible<int>::value), tt_ctor_3);
CXX14_STATIC_ASSERT(
	(cxx14::is_copy_constructible<no_copy &>::value), tt_ctor_4);
CXX14_STATIC_ASSERT(
	(cxx14::is_default_constructible<no_copy>::value), tt_ctor_5);
#endif /* CXX14_TT_CONSTRUCTIBLE */

#endif /* CXX14_TESTS_TT_STATIC_CONTRACT_MATRIX_HPP */
