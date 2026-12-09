#ifndef CXX14_TYPE_TRAITS_HPP
#define CXX14_TYPE_TRAITS_HPP 1

/**
 * @file type_traits.hpp
 * @brief 纯 C++98 类型萃取模块：判定（is_*）、变换（remove_* / add_*）、
 *        编译期常量与静态断言。
 *
 * 本模块是智能指针等后续模块的基础设施。判定口径来自三份规范文档：
 *   - docs/cxx14兼容说明.md（P1–P6 原则、§3 语言特性映射、§7.13 对齐设施）；
 *   - docs/cxx14差分-01-类型萃取.md（120 条目的接口清单）；
 *   - docs/cxx14模拟-01-类型萃取.md（A/B/C/D 逐组判定）。
 *
 * 合规对照（本轮 2026-12 按文档清理后的状态）：
 *
 *   A 类（可模拟，必须有；语义等价或仅语言层边界）：
 *     - 类别判定 30 项：is_void/is_integral/is_floating_point/is_array/is_pointer/
 *       is_lvalue_reference/is_rvalue_reference/is_reference/is_enum/is_union/
 *       is_class/is_function/is_member_pointer/is_member_object_pointer/
 *       is_member_function_pointer/is_fundamental/is_arithmetic/is_scalar/
 *       is_object/is_compound/is_const/is_volatile/is_signed/is_unsigned/
 *       is_same/is_base_of/is_convertible/is_empty/is_polymorphic/is_abstract；
 *     - 变换：remove_const/volatile/cv、add_const/volatile/cv、remove_reference、
 *       add_lvalue_reference、add_rvalue_reference（**C++98 无右值引用：与
 *       add_lvalue_reference 同值，见该 trait 注释**）、remove_pointer/
 *       add_pointer、make_signed/make_unsigned、remove_extent/remove_all_extents、
 *       decay、conditional、enable_if；
 *     - 常量：integral_constant、true_type/false_type、rank、extent、
 *       declval、alignment_of、aligned_storage；
 *     - 数组版 swap：由 move 模块 cxx14::swap（move/move.hpp）提供，同 namespace
 *       复用；type_traits 不重复定义（P2 复用优先，重复定义会重定义冲突）。
 *
 *   B 类（有边界，必须有；依赖编译器内建 `__is_*`/`__alignof__`/
 *   `__underlying_type`，无内建时降级为近似并**可能误判**）：
 *     - 可构造/可赋值/可析构 8 项：is_default/copy/move_constructible、
 *       is_constructible、is_assignable、is_copy/move_assignable、
 *       is_destructible；
 *     - trivial 族：is_trivial、is_trivially_copyable、is_standard_layout、
 *       is_trivially_{default,copy,move}_constructible、is_trivially_constructible、
 *       is_trivially_assignable、is_trivially_{copy,move}_assignable、
 *       is_trivially_destructible；
 *     - nothrow 族 8 项：is_nothrow_{default,copy,move}_constructible、
 *       is_nothrow_constructible、is_nothrow_assignable、
 *       is_nothrow_{copy,move}_assignable、is_nothrow_destructible；
 *     - is_polymorphic、is_abstract、has_virtual_destructor；
 *     - alignment_of/aligned_storage/aligned_union（`__alignof__` +
 *       `__attribute__((aligned(N)))`；对齐桶 1/2/4/8/16/32/64/128/256；aligned_*
 *       元数上限 8）；
 *     - common_type（1~8 元定长，0 元形态不可表达；无公共类型时硬错误）；
 *     - underlying_type（依赖 `__underlying_type`；无该内建的老编译器**不提供
 *       type**——诚实失败，不伪造 int）。
 *     每个 B 项的边界写在该 trait 前的注释里；无内建编译器的近似方向以假阴性
 *     为主（宁可不判定，不返回误导性 true）。
 *
 *   C 类（不可诚实模拟，**不提供**；原近似实现已删除，负向测试固化）：
 *     - 23 个 `_t` 别名模板（C++98 无 alias template；等价写法 typename X<T>::type
 *       存在，但不是同一接口）；
 *     - is_null_pointer（C++98 无 nullptr_t，恒 false 属误导）；
 *     - is_final（C++98 无 final 语义，无法判定）；
 *     - 编译期求值型 trait（constexpr 语义）：本头的 integral_constant 用
 *       static const / 枚举给编译期常量，但**不承诺** C++14 constexpr 求值语义。
 *
 *   D 类（C++11/14 之后废弃/移除，P6 一律不提供；本模块从未提供，负向固化）：
 *     - is_pod（C++20 废弃）、is_literal_type（C++17 废弃/C++20 移除）、
 *       result_of（C++17 废弃/C++20 移除）、has_trivial_* 族（C++17 废弃）。
 *     内部实现使用内建 __is_pod/__has_trivial_* 做 B 类近似（内建不是公开接口名，
 *     不在 D 类禁令内）；公开面不出现这些名字。
 *
 * 编译器内建依赖（B 类精度来源，探测见文件前部 CXX14_TT_*）：
 *   - 经典集（GCC 4.4+ / Clang）：__is_class/__is_union/__is_enum/__is_pod/
 *     __is_empty/__is_polymorphic/__is_abstract/__has_virtual_destructor/
 *     __has_trivial_* / __has_nothrow_*；
 *   - 现代集（GCC 5+ / Clang）：__is_trivial/__is_standard_layout/
 *     __is_trivially_copyable/__is_constructible/__is_trivially_constructible/
 *     __is_assignable/__is_trivially_assignable/__underlying_type；
 *   - Clang 另有 __is_destructible/__is_nothrow_destructible/
 *     __is_trivially_destructible/__is_nothrow_constructible/__is_nothrow_assignable
 *     （GCC 15 也有后两者）。
 *   - GCC 4.4–4.9 无 __has_builtin：按版本分档假定现代集；GCC 4.4.7 实测只用
 *     经典集 + 纯 C++98 近似（B 类可编译、可用，误差见各 trait 注释）。
 *
 * 其它编译器设施（**非**标准 C++98 手段，仅在标准 C++98 无法表达处使用）：
 *   __alignof__ / __attribute__((aligned(N))) / __typeof__ / __extension__ /
 *   long long 告警抑制 pragma；均属 GCC/Clang 扩展，三端实测零告警。
 *
 * 编译器后端：以上设施统一经 <cxx14/detail/platform/compiler/compiler.hpp> 的
 * CXX14_ALIGNOF / CXX14_ALIGNAS / CXX14_TYPEOF / CXX14_EXTENSION 宏表达。
 * MSVC 19.51（/std:c++14）走 __alignof / __declspec(align) / decltype / 空
 * 展开；B 类内建按 _MSC_VER 整体启用（实测经典集与现代集齐备）。
 *
 * C++98 固有边界（各 trait 处另有说明）：
 *   - is_base_of 已改为**访问无关**（纯 C++98 重载消歧，A-R5-TT-001）：私有/
 *     保护/歧义/虚基均判真且不再硬错误；is_convertible 对私有/歧义基类的
 *     假阳性近似属 B 类边界（见 is_convertible 注释）；
 *   - is_base_of 对不完整 Derived 返回假（标准要求 D 完整，属前置条件）；
 *     is_empty/is_polymorphic 等要求 T 完整；
 *   - is_convertible 的目标类型 To 必须完整或为 void；
 *   - is_function/is_object 等对函数类型**不设形参个数上限**（形态无关判定：
 *     函数指针不是对象指针）；cv/ref 限定函数类型（abominable）用 0~16 元
 *     签名形态匹配兜底老编译器。ref 限定类型是 C++11 独占语法，C++98 交付
 *     口径下只能经成员函数指针 pointee 取得。
 *   - is_assignable/is_copy_assignable 的 C++14 "隐式赋值 deleted" 语义依赖
 *     C++11 的 deleted 函数概念：C++98 语言模式下含 const/引用成员的类判真
 *     （C++98 语义合法），与 C++14 std 的假值存在**语言范围差异**
 *     （BUG-TT-003，由差分测试"已知差异"清单与 README 固化）。
 *   - GCC 档的 `-std=c++98` 下 0 元 `__is_trivially_constructible` 不可靠
 *     （A-R5-TT-003）：GCC 5–9 会实例化隐式默认构造、对不可默认构造的类**硬
 *     错误**；GCC 10–13 不再硬错误但把 const/引用成员类判真（std=0）。GCC 档
 *     统一改走 `__is_trivial` 的安全保守判定（平台层 CXX14_TT_TRIVIALLY_
 *     CONSTRUCTIBLE_0ARG_UNSAFE），代价是「隐式平凡默认构造 + 用户自定义拷贝
 *     赋值」类会假阴性（B 类近似，登记于该 trait 注释）。
 *   - is_default_constructible 在 GCC 4.8+ 档改用「`new X` 默认初始化 +
 *     析构可达」探针（A-R5-TT-010，平台层 CXX14_TT_DEFAULT_CONSTRUCT_PROBE；
 *     GCC 10+ 再与 `__is_constructible` 取交）：GCC 的该内建在 `-std=c++98`
 *     档按值初始化口径判真（`struct A { const int a; };`），与 std C++14 语义
 *     不符。探针档实测与 std 一致（B 边界见该 trait 注释）；GCC 4.4–4.7 与
 *     Clang 档保留旧近似（4.4.7 的访问检查不参与替换失败，探针会硬错误）。
 *
 * 头文件自足：只依赖 <cstddef>，namespace cxx14。
 * 历史说明：旧注释提到的 docs/cxx14差分-01-类型萃取.md 已随文档体系重构删除，
 * 现行依据见上方三份文档。
 */

#include <cstddef>

/* 编译器设施统一封装（__alignof__ / __attribute__ / __extension__ / __typeof__
 * 的跨后端写法；MSVC 走 __alignof / __declspec / decltype）。 */
#include <cxx14/detail/platform/platform.hpp>

/* 平台层 P6b：编译器内建 trait 探测（原本文件内联的 __GNUC__/__clang__/
 * __has_builtin 分档）整体搬入 <cxx14/detail/platform/compiler/type_traits_probe.hpp>，
 * 本头只消费归一化实现选择宏 CXX14_TT_*（能力事实由平台后端探测）。 */
#include <cxx14/detail/platform/platform.hpp>

/* P22（D12）：CXX14_DETAIL_PP_CAT 的唯一来源是 detail/variadic_pp.hpp
 * （该头自 P6b 起已 include compiler.hpp，不再是零 include 头）；本头不再
 * 复制一份拼接宏。 */
#include <cxx14/type_traits/detail/variadic_pp_include.hpp>

namespace cxx14
{

/* ────────────────────────────── 编译期常量 ────────────────────────────── */

/* 编译期整型常量载体。value 是静态常量成员（C++98 的 in-class 初始化只允许
   整型/枚举，故本模块只服务 T = bool / size_t / int 这类整型场景）。 */
template <typename T, T V>
struct integral_constant
{
	static const T value = V;
	typedef T value_type;
	typedef integral_constant<T, V> type;

	operator value_type() const
	{
		return value;
	}

	/* C++14 起 integral_constant 可调用：operator() 返回 value（GCC 6.4 在
	   __cplusplus > 201103L 时提供，这里等价补上）。 */
	value_type operator()() const
	{
		return value;
	}
};

/* 类外定义（BUG-TT-014）：`static const` 成员被 odr-use 时（绑定
   `const T&` 形参、取地址、按引用捕获等）链接器需要符号；C++98 的类内
   初始化不隐含定义。-O0 / ASan/UBSan 构建不做常量折叠，缺定义会让用户代码
   直接链接失败（-O2 常量折叠会掩盖问题）。 */
template <typename T, T V>
const T integral_constant<T, V>::value;

/* std::true_type / std::false_type 就是 integral_constant<bool, true/false>
 * 本身（类型身份一致），不是派生类。 */
typedef integral_constant<bool, true> true_type;
typedef integral_constant<bool, false> false_type;

/* 前向声明：文件前部（add_lvalue_reference / is_function / is_convertible 等
   附近的细节探针）需要这些判定，但它们的定义为避免循环依赖放在文件后部；
   类模板体内的使用是依赖名，实例化发生在整份头解析完成之后，前向声明足够。 */
template <typename T>
struct is_void;

template <typename T>
struct is_reference;

template <typename T>
struct is_member_pointer;

template <typename T>
struct is_class;

template <typename T>
struct is_union;

template <typename T>
struct is_abstract;

template <typename T>
struct is_enum;

template <typename B, typename D>
struct is_base_of;

namespace detail
{
/* T* 能否构成：void、引用类型、cv/ref 限定函数类型不能构成指针。 */
template <typename T>
struct is_pointer_formable
{
	template <typename U>
	static char test(U *);

	template <typename U>
	static char (&test(...))[2];

	/* 旧 g++（如 5.4 / 4.4.7）在 -O0 下对 `static const bool` 成员做 ODR 使用时
	 * 需要类外定义；这里用 enum 常量避免未定义引用（a375b1b 修复，六机预验证）。 */
	enum { value = ((sizeof(test<T>(0)) == 1) ? 1 : 0) };
};

/* cv/ref 限定函数类型（C++11 术语 abominable function）的签名形态匹配。
   形态无关判定「T* 能否构成」在多数编译器可用，但个别老编译器在模板实参
   替换阶段接受对 cv 限定函数类型取指针（实测 GCC 4.4.7 会忽略 cv 而成功），
   MSVC 对这类类型也可能是硬错误而非 SFINAE；故签名形态匹配作**主判定**
   （0~16 元），形态无关判定只作 >16 元 / ref 限定形态的兜底。
   C++98 交付口径下 abominable function 只能经成员函数指针的 pointee 取得，
   0~16 元覆盖实际可拼写范围（ref 限定是 C++11 独占语法）。 */
template <typename T>
struct is_cv_function_probe : false_type
{
};

/* 0~16 元 × const / volatile / const volatile。 */
template <typename R>
struct is_cv_function_probe<R() const> : true_type
{
};

template <typename R, typename A1>
struct is_cv_function_probe<R(A1) const> : true_type
{
};
template <typename R, typename A1, typename A2>
struct is_cv_function_probe<R(A1, A2) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3>
struct is_cv_function_probe<R(A1, A2, A3) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_cv_function_probe<R(A1, A2, A3, A4) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16) const> : true_type
{
};

template <typename R>
struct is_cv_function_probe<R() volatile> : true_type
{
};

template <typename R, typename A1>
struct is_cv_function_probe<R(A1) volatile> : true_type
{
};
template <typename R, typename A1, typename A2>
struct is_cv_function_probe<R(A1, A2) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3>
struct is_cv_function_probe<R(A1, A2, A3) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_cv_function_probe<R(A1, A2, A3, A4) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16) volatile> : true_type
{
};

template <typename R>
struct is_cv_function_probe<R() const volatile> : true_type
{
};

template <typename R, typename A1>
struct is_cv_function_probe<R(A1) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2>
struct is_cv_function_probe<R(A1, A2) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3>
struct is_cv_function_probe<R(A1, A2, A3) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_cv_function_probe<R(A1, A2, A3, A4) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16) const volatile> : true_type
{
};

/* 纯省略号 + 混合省略号（C 风格 varargs）的 cv 限定版本。 */
template <typename R>
struct is_cv_function_probe<R(...) const> : true_type
{
};

template <typename R>
struct is_cv_function_probe<R(...) volatile> : true_type
{
};

template <typename R>
struct is_cv_function_probe<R(...) const volatile> : true_type
{
};

template <typename R, typename A1>
struct is_cv_function_probe<R(A1, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2>
struct is_cv_function_probe<R(A1, A2, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3>
struct is_cv_function_probe<R(A1, A2, A3, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_cv_function_probe<R(A1, A2, A3, A4, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, ...) const> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16, ...) const> : true_type
{
};

template <typename R, typename A1>
struct is_cv_function_probe<R(A1, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2>
struct is_cv_function_probe<R(A1, A2, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3>
struct is_cv_function_probe<R(A1, A2, A3, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_cv_function_probe<R(A1, A2, A3, A4, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, ...) volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16, ...) volatile> : true_type
{
};

template <typename R, typename A1>
struct is_cv_function_probe<R(A1, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2>
struct is_cv_function_probe<R(A1, A2, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3>
struct is_cv_function_probe<R(A1, A2, A3, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_cv_function_probe<R(A1, A2, A3, A4, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, ...) const volatile> : true_type
{
};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16, ...) const volatile> : true_type
{
};

/* 不可引用函数类型（C++11 术语 abominable function）：cv 限定或 ref 限定的
   函数类型。标准语义：这类类型不能加引用/取指针，变换类 trait 返回自身
   （add_lvalue_reference / add_pointer；C++14 std 同语义）。旧实现按 0~8 元
   签名逐条偏特化枚举，>8 元漏判（BUG-TT-001），这里形态匹配扩到 0~16 元并
   辅以形态无关兜底。 */
template <typename T, bool = is_cv_function_probe<T>::value>
struct is_abominable_function_dispatch
	: integral_constant<bool, !is_pointer_formable<T>::value
	                && !is_void<T>::value && !is_reference<T>::value>
{
};

template <typename T>
struct is_abominable_function_dispatch<T, true> : true_type
{
};

template <typename T>
struct is_abominable_function : is_abominable_function_dispatch<T>
{
};

/* 指针类型 P 的右值能否隐式转（带 cv 的）void*：对象指针总可以（含
   const/volatile 指向对象，走限定转换到对应 cv 的 void*），函数指针一律
   不可以。用于 is_function 的"函数指针不是对象指针"判定（不依赖内建 trait）。
   注意必须同时提供四种 cv void* 形参：`const int*` 不能转 `void*`（会丢
   const），但可转 `const void*`。 */
template <typename P>
struct pointer_converts_to_voidp
{
	static char test(void *);

	static char test(const void *);

	static char test(volatile void *);

	static char test(const volatile void *);

	static char (&test(...))[2];

	static const bool value = sizeof(test(*static_cast<P *>(0))) == 1;
};

/* 抽象类判定（按值构造/转换场景先分派，避免对抽象类直接实例化按值探针
   造成硬错误，BUG-TT-008/BUG-TT-010）。先 is_class 分派，绝不对非类类型
   实例化 is_abstract（is_abstract 要求完整类类型）。 */
template <typename T, bool = is_class<T>::value>
struct is_abstract_class_impl : false_type
{
};

template <typename T>
struct is_abstract_class_impl<T, true>
	: integral_constant<bool, is_abstract<T>::value>
{
};

template <typename T>
struct is_abstract_class : is_abstract_class_impl<T>
{
};
} // namespace detail

/* ────────────────────── C++17 逻辑 trait：不提供（合规删除）──────────────────────
 *
 * std::conjunction / disjunction / negation / bool_constant 均为 **C++17** 接口，
 * 不在本库「C++11 计入 C++14、C++17 及以后排除」的目标范围内，故不提供：
 *   - 原实现按 C++98 定长 5 元模拟且**不短路实例化**（C++17 要求短路），语义上
 *     也无法诚实对齐；提供即误导（P3 诚实原则）；
 *   - 负向测试 neg_type_traits_conjunction.cpp / neg_type_traits_disjunction.cpp
 *     / neg_type_traits_negation.cpp 固化「不提供」。
 * （`bool_constant` 已按此口径删除；全库统一使用 `integral_constant<bool, B>`。）
 */

/* ────────────────────────────── 条件选择 ────────────────────────────── */

/* 条件启用：仅当 B 为真时提供 type，否则空类（配合 SFINAE 使用）。
   实现唯一来源：detail::minimal（低层模块共用，避免重复实现）。 */
template <bool B, typename T = void>
struct enable_if : detail::minimal::enable_if<B, T>
{
};

/* 二选一类型。 */
template <bool B, typename T, typename F>
struct conditional : detail::minimal::conditional<B, T, F>
{
};

/* ────────────────────────────── 类型判定 ────────────────────────────── */

/* 注意（BUG-TT-002）：不能直接继承 detail::minimal::is_same 等——低层模块的
   bool_constant 是独立类型，与公开 integral_constant<bool, V> 不同一。C++14
   [meta.unary]/[meta.rel] 要求这些 trait 派生自 integral_constant<bool, …>，
   且 ::type 必须恰为 true_type/false_type 本身；故用 value 包一层。 */
template <typename T, typename U>
struct is_same : integral_constant<bool, detail::minimal::is_same<T, U>::value>
{
};

/* 注意：引用类型自身的顶层 const 不归 is_const（引用本身不能被 cv 限定）。 */
template <typename T>
struct is_const : integral_constant<bool, detail::minimal::is_const<T>::value>
{
};

template <typename T>
struct is_volatile : integral_constant<bool, detail::minimal::is_volatile<T>::value>
{
};

/* ────────────────────────────── cv 变换 ────────────────────────────── */

template <typename T>
struct remove_const : detail::minimal::remove_const<T>
{
};

template <typename T>
struct remove_volatile : detail::minimal::remove_volatile<T>
{
};

/* 先剥 volatile 再剥 const，两种顺序等价。 */
template <typename T>
struct remove_cv : detail::minimal::remove_cv<T>
{
};

/* ────────────────────────────── 引用变换 ────────────────────────────── */

template <typename T>
struct remove_reference
{
	typedef T type;
};

template <typename T>
struct remove_reference<T &>
{
	typedef T type;
};

#if CXX14_LANG_VERSION >= 201103L
/* C++11+：右值引用形态（C++98 语法无法拼写，只在 C++11+ 编译时可见）。 */
template <typename T>
struct remove_reference<T &&>
{
	typedef T type;
};
#endif

/* add_lvalue_reference：C++98 没有引用折叠，且 void 不可引用。
   引用类型原样返回（`int &` -> `int &`），void 及其 cv 形态按标准返回自身。
   函数类型可以加引用（`int()` -> `int (&)()`），与标准一致。
   cv/ref 限定函数类型（abominable function）不可引用：标准要求返回自身，
   直接写 `T &` 会成为硬错误，故用 is_abominable_function 分派。 */
namespace detail
{
template <typename T, bool = is_abominable_function<T>::value>
struct add_lvalue_reference_impl
{
	typedef T &type;
};

template <typename T>
struct add_lvalue_reference_impl<T, true>
{
	typedef T type;
};
} // namespace detail

template <typename T>
struct add_lvalue_reference : detail::add_lvalue_reference_impl<T>
{
};

template <typename T>
struct add_lvalue_reference<T &>
{
	typedef T &type;
};

template <>
struct add_lvalue_reference<void>
{
	typedef void type;
};

template <>
struct add_lvalue_reference<const void>
{
	typedef const void type;
};

template <>
struct add_lvalue_reference<volatile void>
{
	typedef volatile void type;
};

template <>
struct add_lvalue_reference<const volatile void>
{
	typedef const volatile void type;
};

/* add_rvalue_reference（A 项，**C++98 语言边界**：无右值引用类型可用）
 *
 * C++11 语义：T 非引用/非 void/非不可引用函数时给出 `T&&`，否则返回 T。
 * C++98 类型空间里不存在右值引用，`T&&` 无法拼写；本库的“右值”用 move 模块的
 * 载体 cxx14::tag<T> 表达（docs/cxx14兼容说明.md §4.2）。类型层面唯一可表达的
 * “引用”形态是左值引用，故本 trait 与 add_lvalue_reference 同值（引用折叠到
 * 唯一可用形态）：
 *   - add_rvalue_reference<int>::type      == int &（C++11 为 int &&）
 *   - add_rvalue_reference<int &>::type    == int &（引用折叠等价）
 *   - add_rvalue_reference<void>::type     == void
 *   - 不可引用函数类型（cv 限定函数）返回自身
 * 使用效果一致：消费端“按引用接收 + 移动契约”由 tag<T> 重载承担；类型拼写
 * 不同是 C++98 语言的硬边界，文档化、不假装 `T&&`。 */
#if CXX14_LANG_VERSION >= 201103L
/* C++11+ 语义：T 非引用/非 void/非不可引用函数 → `T&&`；引用折叠：
   `T&` → `T&`、`T&&` → `T&&`；不可引用函数类型（abominable）返回自身。 */
namespace detail
{
template <typename T, bool = is_abominable_function<T>::value>
struct add_rvalue_reference_impl
{
	typedef T &&type;
};

template <typename T>
struct add_rvalue_reference_impl<T, true>
{
	typedef T type;
};
} // namespace detail

template <typename T>
struct add_rvalue_reference : detail::add_rvalue_reference_impl<T>
{
};

template <typename T>
struct add_rvalue_reference<T &>
{
	typedef T &type;
};

template <typename T>
struct add_rvalue_reference<T &&>
{
	typedef T &&type;
};

template <>
struct add_rvalue_reference<void>
{
	typedef void type;
};

template <>
struct add_rvalue_reference<const void>
{
	typedef const void type;
};

template <>
struct add_rvalue_reference<volatile void>
{
	typedef volatile void type;
};

template <>
struct add_rvalue_reference<const volatile void>
{
	typedef const volatile void type;
};
#else
/* C++98 边界：无右值引用类型可用，退化为 add_lvalue_reference（文档化）。 */
template <typename T>
struct add_rvalue_reference : add_lvalue_reference<T>
{
};
#endif

/* ────────────────────────────── 指针变换 ────────────────────────────── */

template <typename T>
struct remove_pointer
{
	typedef T type;
};

/* 标准语义：`int *const` 的 remove_pointer 仍是 `int`，故指针自身的 cv
   四种形态都要单独剥（否则顶层 cv 会落进主模板，结果原样返回）。 */
template <typename T>
struct remove_pointer<T *>
{
	typedef T type;
};

template <typename T>
struct remove_pointer<T *const>
{
	typedef T type;
};

template <typename T>
struct remove_pointer<T *volatile>
{
	typedef T type;
};

template <typename T>
struct remove_pointer<T *const volatile>
{
	typedef T type;
};

/* add_pointer：先剥引用再加星（void -> void*，函数类型 -> 函数指针）。
   cv/ref 限定函数类型不可取指针（标准要求返回自身），用
   is_abominable_function 分派避免硬错误。 */
namespace detail
{
template <typename T, bool = is_abominable_function<T>::value>
struct add_pointer_impl
{
	typedef typename remove_reference<T>::type *type;
};

template <typename T>
struct add_pointer_impl<T, true>
{
	typedef T type;
};
} // namespace detail

template <typename T>
struct add_pointer : detail::add_pointer_impl<T>
{
};

/* ────────────────────────────── 复合类型判定 ────────────────────────────── */

namespace detail
{
template <typename T>
struct is_pointer_impl : false_type
{
};

template <typename T>
struct is_pointer_impl<T *> : true_type
{
};
} // namespace detail

/* 先剥顶层 cv 再判：is_pointer<int *const> 为真（标准要求）。 */
template <typename T>
struct is_pointer
	: integral_constant<bool, detail::is_pointer_impl<typename remove_cv<T>::type>::value>
{
};

template <typename T>
struct is_reference : false_type
{
};

template <typename T>
struct is_reference<T &> : true_type
{
};

template <typename T>
struct is_array : false_type
{
};

template <typename T>
struct is_array<T[]> : true_type
{
};

template <typename T, ::std::size_t N>
struct is_array<T[N]> : true_type
{
};

/* is_void：剥 cv 后与 void 比较即可，不需要专门的内建。 */
template <typename T>
struct is_void
	: integral_constant<bool, is_same<typename remove_cv<T>::type, void>::value>
{
};

/* ────────────────────── 基础类别判定 ──────────────────────
 *
 * 判定表逐类型全特化：C++98 没有内建 trait，也没有 std::is_* 可用。
 * 公开层先剥 cv（std::is_integral<const int> 为真）。
 *
 * 覆盖范围（C++98 语言 + GNU/Clang 扩展）：
 *   - 标准 C++98 整型：bool、char、signed char、unsigned char、wchar_t、
 *     short、unsigned short、int、unsigned int、long、unsigned long；
 *   - 扩展整型 long long / unsigned long long：GCC/Clang 在 -std=c++98
 *     -pedantic 下对这两个类型名告警，用 guarded diagnostic pragma +
 *     __extension__ 分档压住（编译器设施，见文件头部宏注释）；
 *   - char16_t / char32_t 是 C++11 类型，C++98 编译模式下不存在，不纳入。 */
namespace detail
{
template <typename T>
struct is_integral_impl : false_type
{
};

template <>
struct is_integral_impl<bool> : true_type
{
};

template <>
struct is_integral_impl<char> : true_type
{
};

template <>
struct is_integral_impl<signed char> : true_type
{
};

template <>
struct is_integral_impl<unsigned char> : true_type
{
};

template <>
struct is_integral_impl<wchar_t> : true_type
{
};

template <>
struct is_integral_impl<short> : true_type
{
};

template <>
struct is_integral_impl<unsigned short> : true_type
{
};

template <>
struct is_integral_impl<int> : true_type
{
};

template <>
struct is_integral_impl<unsigned int> : true_type
{
};

template <>
struct is_integral_impl<long> : true_type
{
};

template <>
struct is_integral_impl<unsigned long> : true_type
{
};

/* BUG-TT-012 修复：long long 拼写不再直接出现在本头。
 *
 * 根因：GCC 5.x 的 `-Wlong-long`（-pedantic 下的 C++98 扩展告警）**不受
 * `#pragma GCC diagnostic ignored "-Wlong-long"` 抑制**（GCC 5.4 实测：pragma
 * 被静默忽略；GCC 11+/Clang 正常），而本头原先用
 * `CXX14_DETAIL_LONG_LONG_PUSH CXX14_EXTENSION template <> struct
 * is_integral_impl<long long>` 的写法：`__extension__` 只作用于 `template`
 * 声明而**不覆盖模板实参里的 long long 记号**，故 GCC 5.4 上每个 long long
 * 拼写各报 1 条告警（共 11 条，见 task-40 报告）。
 *
 * 修法：统一下沉平台层已归一化的 64 位整型别名
 * `platform::compiler::long_long` / `unsigned_long_long`（其自身 typedef
 * 处在 platform/compiler/types.hpp 的 `__extension__` + 版本分档 pragma 抑制
 * 区段内，GCC 4.4.7/5.4/11/15、Clang、MSVC 实测零告警）。类型同一性不变
 * （别名即 long long），特化选择/`is_same` 语义与直接拼写完全一致；同时不再
 * 需要本头的 pragma push/pop 区段（平台层已收口）。
 *
 * 不采用「全局 -Wno-long-long / 关闭 -pedantic」：那会掩盖业务代码里的真实
 * 扩展用法，违背零容忍门禁；也不采用 `#pragma GCC system_header`（GCC 4.4
 * 回退档已有，但会把整个模块降级为系统头而失去告警）。 */
template <>
struct is_integral_impl<platform::compiler::long_long> : true_type
{
};

template <>
struct is_integral_impl<platform::compiler::unsigned_long_long> : true_type
{
};

#if CXX14_LANG_VERSION >= 201103L
/* task-76（v8.3.1，A1 消费方言）：C++11 起 char16_t / char32_t 是独立的
 * 无符号整型类型（[basic.fundamental]），std::is_integral / is_unsigned /
 * is_arithmetic 对二者为 true、is_signed 为 false。C++98 模式（默认交付口径）
 * 不进入本分支：这两个类型在 C++98 语言中不存在，行为逐字不变。
 * is_signed<char16_t>/is_signed<char32_t> 由 is_signed_impl 缺省 false_type
 * 推导（无需单列）；is_unsigned 随之由 is_integral && !is_signed 得到 true。 */
template <>
struct is_integral_impl<char16_t> : true_type
{
};

template <>
struct is_integral_impl<char32_t> : true_type
{
};
#endif
} // namespace detail

template <typename T>
struct is_integral
	: integral_constant<bool, 
		  detail::is_integral_impl<typename remove_cv<T>::type>::value>
{
};

namespace detail
{
template <typename T>
struct is_floating_point_impl : false_type
{
};

template <>
struct is_floating_point_impl<float> : true_type
{
};

template <>
struct is_floating_point_impl<double> : true_type
{
};

template <>
struct is_floating_point_impl<long double> : true_type
{
};
} // namespace detail

template <typename T>
struct is_floating_point
	: integral_constant<bool, 
		  detail::is_floating_point_impl<typename remove_cv<T>::type>::value>
{
};

template <typename T>
struct is_arithmetic
	: integral_constant<bool, is_integral<T>::value || is_floating_point<T>::value>
{
};

template <typename T>
struct is_fundamental
	: integral_constant<bool, is_arithmetic<T>::value || is_void<T>::value>
{
};

/* ────────────────────── 有符号 / 无符号判定 ──────────────────────
 *
 * std 语义：is_signed<T> 为真当且仅当 T 是算术类型且 T(-1) < T(0)——因此
 * **浮点类型也判有符号**（is_signed<float> 为真、is_unsigned<float> 为假）。
 * C++98 没有内建的有符号性判定，整型按表逐项给出；char / wchar_t 的有符号性
 * 由实现定义，用常量表达式 ((char)-1 < 0) / ((wchar_t)-1 < 0) 在编译期取当前
 * 实现的事实（与 std 行为一致，不写死平台假设）。
 * bool 是无符号整型（::std::is_unsigned<bool> 为真）。 */
namespace detail
{
template <typename T>
struct is_signed_impl : false_type
{
};

template <>
struct is_signed_impl<signed char> : true_type
{
};

template <>
struct is_signed_impl<short> : true_type
{
};

template <>
struct is_signed_impl<int> : true_type
{
};

template <>
struct is_signed_impl<long> : true_type
{
};

template <>
struct is_signed_impl<platform::compiler::long_long> : true_type
{
};

template <>
struct is_signed_impl<char> : integral_constant<bool, ((char)-1 < 0)>
{
};

template <>
struct is_signed_impl<wchar_t> : integral_constant<bool, ((wchar_t)-1 < 0)>
{
};
} // namespace detail

template <typename T>
struct is_signed
	: integral_constant<bool, is_floating_point<T>::value
	                || detail::is_signed_impl<
	                       typename remove_cv<T>::type>::value>
{
};

template <typename T>
struct is_unsigned
	: integral_constant<bool, is_integral<T>::value && !is_signed<T>::value>
{
};

/* ────────────────────── 左值 / 右值引用 ──────────────────────
 *
 * C++98 只有左值引用，因此 is_rvalue_reference 恒 false——这是语言范围的
 * 等价判定（C++98 类型空间里不存在右值引用类型），文档记为“语言范围等价”。 */
template <typename T>
struct is_lvalue_reference : is_reference<T>
{
};

template <typename T>
struct is_rvalue_reference : false_type
{
};

#if CXX14_LANG_VERSION >= 201103L
/* C++11+：右值引用形态（C++98 类型空间没有该形态，故只在此守卫内出现）。 */
template <typename T>
struct is_reference<T &&> : true_type
{
};

template <typename T>
struct is_lvalue_reference<T &&> : false_type
{
};

template <typename T>
struct is_rvalue_reference<T &&> : true_type
{
};
#endif

/* ────────────────────────────── 数组变换 ────────────────────────────── */

template <typename T>
struct remove_extent
{
	typedef T type;
};

template <typename T, ::std::size_t N>
struct remove_extent<T[N]>
{
	typedef T type;
};

template <typename T>
struct remove_extent<T[]>
{
	typedef T type;
};

/* remove_all_extents：沿数组维度递归到底。 */
template <typename T>
struct remove_all_extents
{
	typedef T type;
};

template <typename T, ::std::size_t N>
struct remove_all_extents<T[N]>
{
	typedef typename remove_all_extents<T>::type type;
};

template <typename T>
struct remove_all_extents<T[]>
{
	typedef typename remove_all_extents<T>::type type;
};

/* extent<T, Dim>：第 Dim 维的长度；非数组、维度越界、无界数组均为 0。 */
template <typename T, unsigned Dim = 0>
struct extent : integral_constant< ::std::size_t, 0>
{
};

template <typename T, ::std::size_t N, unsigned Dim>
struct extent<T[N], Dim>
	: integral_constant< ::std::size_t,
	                    Dim == 0 ? N : extent<T, Dim - 1>::value>
{
};

/* 无界数组：第 0 维未知，取 0；更高维继续剥一层向内取
   （例如 extent<int[][4], 1> == 4；旧实现一律给 0，是 bug）。 */
template <typename T, unsigned Dim>
struct extent<T[], Dim>
	: integral_constant< ::std::size_t,
	                    Dim == 0 ? 0 : extent<T, Dim - 1>::value>
{
};

/* ────────────────────── rank（数组维数）────────────────────── */
template <typename T>
struct rank : integral_constant< ::std::size_t, 0>
{
};

template <typename T, ::std::size_t N>
struct rank<T[N]> : integral_constant< ::std::size_t, 1 + rank<T>::value>
{
};

template <typename T>
struct rank<T[]> : integral_constant< ::std::size_t, 1 + rank<T>::value>
{
};

/* ────────────────────────────── is_function ──────────────────────────────
 *
 * 判据（与 C++14 std 语义等价，**不枚举签名形态**，因此没有形参个数上限）：
 *   1) 引用、void、成员指针不是函数类型；
 *   2) 能构成 T* 的类型：T* 是对象指针（可隐式转 void*）→ 非函数；
 *      T* 是函数指针（不可隐式转 void*）→ 函数；
 *   3) 不能构成 T* 的类型（C++98 类型空间里只剩 cv/ref 限定函数类型）→ 函数。
 *
 * 旧实现对 0~8 元签名 + 省略号逐个偏特化匹配（BUG-TT-001：>8 元判假）。
 * 新实现分两步：
 *   1) cv/ref 限定函数类型走签名形态匹配（0~16 元 × 3 cv × 省略号形态，
 *      老编译器对"对 cv 限定函数类型取指针"不是 SFINAE，不能只靠 T* 判定）；
 *   2) 其余类型利用 C++98 同样成立的事实「函数指针不是对象指针，不能隐式转
 *      void*」做形态无关判定，任意元数一次判对。
 * 实测 GCC 4.4.7 / 5.4 / 11.4 / 14 / 15、Clang 3.4 / 14 / 18 / 22 与 std
 * 一致（含 abominable function）。
 *
 * 不依赖任何内建 trait，全部目标编译器走同一条路径。 */
namespace detail
{
#if defined(CXX14_TT_FUNCTION_SIZE_PROBE)
/* MSVC：函数指针→void* 是编译器隐式扩展（见 type_traits_probe.hpp
   CXX14_TT_FUNCTION_SIZE_PROBE），指针转 void* 探针在 MSVC 上无法区分
   对象指针/函数指针（cl 19.51 实测四个 cv void* 重载全部可行 → C2668）。
   改用 sizeof 探针：sizeof 只对完整对象类型合法；C++98 类型空间里
   “不可 sizeof 且非 void/引用/数组/类/联合/枚举”的类型只剩函数类型
   （含 cv 限定/省略号等全部形态，无人为形参个数上限）。实测 cl 19.51 与
   std::is_function 在 24 个代表类型（对象/函数/引用/数组/不完整类/抽象类/
   联合/枚举/cv 函数）上完全一致。 */
template <typename T>
struct is_function_size_probe
{
	template <typename U>
	static char test(char (*)[sizeof(U)]);

	template <typename U>
	static char (&test(...))[2];

	static const bool value = sizeof(test<T>(0)) == 1;
};

template <typename T>
struct is_function_dispatch
	: integral_constant<bool,
	    !is_void<T>::value && !is_reference<T>::value
	        && !is_array<T>::value && !is_function_size_probe<T>::value
	        && !__is_class(T) && !__is_union(T) && !__is_enum(T)>
{
};
#else
/* 形态无关判定：能构成 T* 时看它是否是对象指针（函数指针不能转 void*）；
   不能构成 T* 的类型（C++98 类型空间里只剩 cv/ref 限定函数类型）→ 函数。 */
template <typename T, bool = is_pointer_formable<T>::value>
struct is_function_dispatch
	: integral_constant<bool, !pointer_converts_to_voidp<T *>::value>
{
};

template <typename T>
struct is_function_dispatch<T, false> : true_type
{
};
#endif

/* 先走签名形态匹配（cv 限定函数类型），再落形态无关判定：GCC 4.4.7 的
   `U*` 替换对 cv 限定函数类型会忽略 cv 而成功（无法区分），MSVC 可能是
   硬错误而非 SFINAE，所以这类形态不能直接交给 T* 判定。 */
template <typename T, bool = is_cv_function_probe<T>::value>
struct is_function_shape_dispatch : is_function_dispatch<T>
{
};

template <typename T>
struct is_function_shape_dispatch<T, true> : true_type
{
};
} // namespace detail

template <typename T>
struct is_function
	: integral_constant<bool, !is_reference<T>::value && !is_void<T>::value
	                && !is_member_pointer<T>::value
	                && detail::is_function_shape_dispatch<T>::value>
{
};

/* ────────────────────── 成员指针 / 对象类型 ────────────────────── */

namespace detail
{
template <typename T>
struct is_member_pointer_impl : false_type
{
};

template <typename M, typename C>
struct is_member_pointer_impl<M C::*> : true_type
{
};

template <typename T>
struct is_member_function_pointer_impl : false_type
{
};

/* M C::* 中 M 为函数类型时即成员函数指针；M 为对象类型时即成员对象指针。 */
template <typename M, typename C>
struct is_member_function_pointer_impl<M C::*>
	: integral_constant<bool, is_function<M>::value>
{
};
} // namespace detail

template <typename T>
struct is_member_pointer
	: integral_constant<bool, 
		  detail::is_member_pointer_impl<typename remove_cv<T>::type>::value>
{
};

template <typename T>
struct is_member_function_pointer
	: integral_constant<bool, detail::is_member_function_pointer_impl<
		  typename remove_cv<T>::type>::value>
{
};

template <typename T>
struct is_member_object_pointer
	: integral_constant<bool, is_member_pointer<T>::value
					&& !is_member_function_pointer<T>::value>
{
};

/* is_object：非函数、非引用、非 void（数组/类/联合/标量都算对象类型）。
   C++98 没有 nullptr_t，无需特别排除。 */
template <typename T>
struct is_object
	: integral_constant<bool, !is_function<T>::value && !is_reference<T>::value
					&& !is_void<T>::value>
{
};

/* ────────────────────── cv 变换（add_*）──────────────────────
 *
 * 函数类型的 cv 限定无意义（标准 add_const 对函数类型返回 T 本身）。直接写
 * `const T` 在 Clang 上会触发 -Wignored-qualifiers（-Werror 下失败），故先按
 * is_function 分派。引用类型加 cv 会被语言忽略（const T& 仍是 T&），无需特判。 */
namespace detail
{
template <typename T, bool = is_function<T>::value>
struct add_const_impl
{
	typedef const T type;
};

template <typename T>
struct add_const_impl<T, true>
{
	typedef T type;
};

template <typename T, bool = is_function<T>::value>
struct add_volatile_impl
{
	typedef volatile T type;
};

template <typename T>
struct add_volatile_impl<T, true>
{
	typedef T type;
};
} // namespace detail

template <typename T>
struct add_const : detail::add_const_impl<T>
{
};

template <typename T>
struct add_volatile : detail::add_volatile_impl<T>
{
};

template <typename T>
struct add_cv
{
	typedef typename add_const<typename add_volatile<T>::type>::type type;
};

/* ────────────────────── make_signed / make_unsigned ──────────────────────
 *
 * 只覆盖整型表：
 *   - 枚举：C++98 没有标准手段取底层类型，仅当编译器提供 __underlying_type
 *     内建（CXX14_TT_UNDERLYING_TYPE，GCC 4.6+/Clang）时按底层类型映射；
 *     无该内建时维持"无 type"的诚实失败（文档记录）；
 *   - bool 是标准明确排除的类型（make_signed<bool> 无 type）；
 *   - long long 族按扩展类型纳入（guarded pragma + __extension__ 压 -pedantic）；
 *   - wchar_t 映射为 int / unsigned int（与 libstdc++ __make_signed(wchar_t)
     的实测行为一致：x86_64 上 wchar_t 有符号、aarch64 上无符号，std 两端都
     返回 int / unsigned int；按 is_signed<wchar_t> 映射会在 x86_64 上错给
     wchar_t，是 bug）；
 *   - 公开层保留 cv（::std::make_signed<const int>::type 为 const int）。 */
namespace detail
{
template <typename T>
struct make_signed_impl
{
};

template <>
struct make_signed_impl<char>
{
	typedef signed char type;
};

template <>
struct make_signed_impl<signed char>
{
	typedef signed char type;
};

template <>
struct make_signed_impl<unsigned char>
{
	typedef signed char type;
};

template <>
struct make_signed_impl<short>
{
	typedef short type;
};

template <>
struct make_signed_impl<unsigned short>
{
	typedef short type;
};

template <>
struct make_signed_impl<int>
{
	typedef int type;
};

template <>
struct make_signed_impl<unsigned int>
{
	typedef int type;
};

template <>
struct make_signed_impl<long>
{
	typedef long type;
};

template <>
struct make_signed_impl<unsigned long>
{
	typedef long type;
};

template <>
struct make_signed_impl<platform::compiler::long_long>
{
	typedef platform::compiler::long_long type;
};

template <>
struct make_signed_impl<platform::compiler::unsigned_long_long>
{
	typedef platform::compiler::long_long type;
};

/* wchar_t 按**宽度**映射到同宽带符号类型（BUG-TT-007）：4 字节实现
   （Linux/macOS 等 LP64 平台）→ int；2 字节实现（Windows/MSVC/MinGW、
   -fshort-wchar）→ short。libstdc++ 的 __make_signed(wchar_t) 在 Linux
   两端恒为 int（wchar_t 32 位），4 字节分支与之对齐；16 位分支对齐
   MSVC/MinGW 的 std::make_signed<wchar_t>（short）。旧实现硬编码 int，
   在 16 位 wchar_t 上是 4 字节错误结果。 */
template <>
struct make_signed_impl<wchar_t>
{
	typedef conditional<(sizeof(wchar_t) >= sizeof(int)), int, short>::type
		type;
};

template <typename T>
struct make_unsigned_impl
{
};

template <>
struct make_unsigned_impl<char>
{
	typedef unsigned char type;
};

template <>
struct make_unsigned_impl<signed char>
{
	typedef unsigned char type;
};

template <>
struct make_unsigned_impl<unsigned char>
{
	typedef unsigned char type;
};

template <>
struct make_unsigned_impl<short>
{
	typedef unsigned short type;
};

template <>
struct make_unsigned_impl<unsigned short>
{
	typedef unsigned short type;
};

template <>
struct make_unsigned_impl<int>
{
	typedef unsigned int type;
};

template <>
struct make_unsigned_impl<unsigned int>
{
	typedef unsigned int type;
};

template <>
struct make_unsigned_impl<long>
{
	typedef unsigned long type;
};

template <>
struct make_unsigned_impl<unsigned long>
{
	typedef unsigned long type;
};

template <>
struct make_unsigned_impl<platform::compiler::long_long>
{
	typedef platform::compiler::unsigned_long_long type;
};

template <>
struct make_unsigned_impl<platform::compiler::unsigned_long_long>
{
	typedef platform::compiler::unsigned_long_long type;
};

template <>
struct make_unsigned_impl<wchar_t>
{
	/* 与 make_signed<wchar_t> 同理（BUG-TT-007）：4 字节 → unsigned int，
	   2 字节 → unsigned short。 */
	typedef conditional<(sizeof(wchar_t) >= sizeof(int)), unsigned int,
	                    unsigned short>::type type;
};

/* 枚举支持（BUG-TT-006）：C++14 std 的 make_signed/make_unsigned 接受枚举，
   按底层类型映射（GCC 6.4 libstdc++：__make_signed(__underlying_type(T))）。
   C++98 没有标准手段取底层类型；仅当平台层探测到 __underlying_type 内建
   （CXX14_TT_UNDERLYING_TYPE）时支持，否则 make_signed<Enum>::type 仍是
   "无 type"的诚实失败（文档记录）。注意必须先按 is_enum 分派再碰
   make_*_impl：枚举在 impl 主模板里没有 type，直接实例化 ::type 是硬错误。 */
template <typename T, bool = is_enum<T>::value>
struct make_signed_dispatch : make_signed_impl<T>
{
};

#if defined(CXX14_TT_UNDERLYING_TYPE)
template <typename T>
struct make_signed_dispatch<T, true> : make_signed_impl<__underlying_type(T)>
{
};
#endif

template <typename T, bool = is_enum<T>::value>
struct make_unsigned_dispatch : make_unsigned_impl<T>
{
};

#if defined(CXX14_TT_UNDERLYING_TYPE)
template <typename T>
struct make_unsigned_dispatch<T, true>
	: make_unsigned_impl<__underlying_type(T)>
{
};
#endif
} // namespace detail

template <typename T>
struct make_signed : detail::make_signed_dispatch<T>
{
};

/* cv 形态：在基础类型结果上原样恢复 cv（标准语义）。 */
template <typename T>
struct make_signed<const T>
{
	typedef typename make_signed<T>::type const type;
};

template <typename T>
struct make_signed<volatile T>
{
	typedef typename make_signed<T>::type volatile type;
};

template <typename T>
struct make_signed<const volatile T>
{
	typedef typename make_signed<T>::type const volatile type;
};

template <typename T>
struct make_unsigned : detail::make_unsigned_dispatch<T>
{
};

template <typename T>
struct make_unsigned<const T>
{
	typedef typename make_unsigned<T>::type const type;
};

template <typename T>
struct make_unsigned<volatile T>
{
	typedef typename make_unsigned<T>::type volatile type;
};

template <typename T>
struct make_unsigned<const volatile T>
{
	typedef typename make_unsigned<T>::type const volatile type;
};

/* ────────────────────── decay ──────────────────────
 *
 * 规则（[meta.trans.other]）：
 *   1) 先 remove_reference；
 *   2) 数组类型 → 去掉最外层维度后加指针（int[3] -> int*，
 *      int[3][4] -> int(*)[4]，const int[3] -> const int*）；
 *   3) 函数类型 → 函数指针；
 *   4) 其它 → remove_cv。 */
namespace detail
{
/* decay 分派：数组 -> 元素指针；函数 -> 加指针（cv 限定函数类型返回自身，
   由 add_pointer 分派）；其它 -> 去 cv。
   注意不能用 conditional 一次性写出三个分支——conditional 的类型实参不是
   惰性的，对 cv 限定函数类型会构造非法的"指向 cv 函数的指针"而硬错误。 */
template <typename T, bool = is_array<typename remove_reference<T>::type>::value,
          bool = is_function<typename remove_reference<T>::type>::value>
struct decay_impl
{
	typedef typename remove_cv<typename remove_reference<T>::type>::type type;
};

template <typename T>
struct decay_impl<T, true, false>
{
	typedef typename remove_extent<typename remove_reference<T>::type>::type
		*type;
};

template <typename T>
struct decay_impl<T, false, true>
{
	typedef typename add_pointer<typename remove_reference<T>::type>::type type;
};
} // namespace detail

template <typename T>
struct decay : detail::decay_impl<T>
{
};

/* ────────────────────────────── declval ────────────────────────────── */

namespace detail
{
/* declval 的返回形态：
   - 普通类型 T -> T &（C++98 没有右值引用，统一给左值引用，**这是近似**）；
   - 引用类型 T -> 剥引用后再加 &（`declval<const T &>()` 这种调用点形态很常见，
     直接 `T &` 会形成"引用的引用"硬错误）；
   - void 及其 cv 形态 -> void（`void &` 非法，标准里 declval<void>() 也是 void）。 */
template <typename T>
struct declval_result
{
	typedef typename remove_reference<T>::type &type;
};

template <>
struct declval_result<void>
{
	typedef void type;
};

template <>
struct declval_result<const void>
{
	typedef void type;
};

template <>
struct declval_result<volatile void>
{
	typedef void type;
};

template <>
struct declval_result<const volatile void>
{
	typedef void type;
};
} // namespace detail

/* 只声明不定义：declval 只能在 sizeof / 模板实参等**未求值**场景使用。
   C++98 里 `declval<T>()` 给的是左值引用（C++11 declval 是 xvalue）；该差异
   会影响"目标是引用"的判定，is_convertible 已对"非 const 左值引用目标"在
   内部改用"按值返回制造 prvalue"的探针修正（见 is_convertible 注释）。 */
/* C++11 的 std::declval 声明为 noexcept；本库在 C++11+ 模式补 noexcept，
   C++98 模式用 throw() 等价，保证 `noexcept(cxx14::declval<T>())` 为 true
   （消费方在 noexcept 传播链里依赖该性质；缺失会导致误判 false）。 */
#if CXX14_LANG_VERSION >= 201103L
template <typename T>
typename detail::declval_result<T>::type declval() noexcept;
#else
template <typename T>
typename detail::declval_result<T>::type declval() throw();
#endif

/* ────────────────────── common_type（B 项：1~8 元定长）──────────────────────
 *
 * C++14 的 common_type 是变参模板；C++98 用「哨兵 + 定长偏特化」模拟 1~8 元
 * （与 docs/cxx14兼容说明.md §5.4「变参接口统一 0~8 元」一致；超过 8 元 →
 * 编译失败 = 诚实失败；0 元形态只用于 SFINAE，C++98 无法表达，文档记边界）。
 *
 * 2 元语义与 std 一致：对 decay 后的两个类型求条件表达式
 *     false ? declval<A>() : declval<B>()
 * 的公共类型；两边都是 void 时结果为 void（[meta.trans.other]）。
 * C++98 没有 decltype，这里用 __typeof__（GNU/Clang 编译器设施，非标准
 * C++98 手段；三端实测零告警）。
 *
 * 边界（B 类）：
 *   - 无公共类型时，std 的 common_type 没有 type 成员（可用于 SFINAE），
 *     本实现在实例化 ::type 时是硬错误；
 *   - 元数上限 8；0 元形态不可表达（common_type<> 落到未定义的主模板）。
 */
namespace detail
{
/* 哨兵类型：表示尾随实参未使用。用户不应显式使用。 */
struct none
{
};
template <typename A, typename B, bool = is_void<A>::value && is_void<B>::value>
struct common_type2_impl
{
	// 与 std 定义一致：条件表达式结果再 decay。C++98 的 declval<A>() 返回
	// A&（左值），条件表达式因此是左值——MSVC 的 CXX14_TYPEOF=decltype 会给出
	// 「T&」（如 int*&），而 GNU __typeof__ 给出 T；统一 decay 后两端一致，
	// 否则 common_type<int*,int*>::type 在 MSVC 上是 int*&，unique_ptr 的
	// std::less<common_type<...>> 比较会因参数类型不匹配而编译失败。
	typedef typename decay<CXX14_TYPEOF(false ? declval<A>() : declval<B>())>::type type;
};

/* 两边（decay 后）都是 void：结果是 void。 */
template <typename A, typename B>
struct common_type2_impl<A, B, true>
{
	typedef void type;
};

template <typename A, typename B>
struct common_type2
	: common_type2_impl<typename decay<A>::type, typename decay<B>::type>
{
};
} // namespace detail

template <typename T1 = detail::none, typename T2 = detail::none,
          typename T3 = detail::none, typename T4 = detail::none,
          typename T5 = detail::none, typename T6 = detail::none,
          typename T7 = detail::none, typename T8 = detail::none>
struct common_type
	: detail::common_type2<
		  typename common_type<T1, T2, T3, T4, T5, T6, T7>::type, T8>
{
};

/* 1~7 元：左结合递归（1 元 = decay<T1>）。 */
template <typename T1>
struct common_type<T1, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: decay<T1>
{
};

template <typename T1, typename T2>
struct common_type<T1, T2, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::common_type2<T1, T2>
{
};

template <typename T1, typename T2, typename T3>
struct common_type<T1, T2, T3, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::common_type2<typename common_type<T1, T2>::type, T3>
{
};

template <typename T1, typename T2, typename T3, typename T4>
struct common_type<T1, T2, T3, T4, detail::none, detail::none, detail::none, detail::none>
	: detail::common_type2<typename common_type<T1, T2, T3>::type, T4>
{
};

template <typename T1, typename T2, typename T3, typename T4, typename T5>
struct common_type<T1, T2, T3, T4, T5, detail::none, detail::none, detail::none>
	: detail::common_type2<typename common_type<T1, T2, T3, T4>::type, T5>
{
};

template <typename T1, typename T2, typename T3, typename T4, typename T5, typename T6>
struct common_type<T1, T2, T3, T4, T5, T6, detail::none, detail::none>
	: detail::common_type2<typename common_type<T1, T2, T3, T4, T5>::type, T6>
{
};

template <typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7>
struct common_type<T1, T2, T3, T4, T5, T6, T7, detail::none>
	: detail::common_type2<typename common_type<T1, T2, T3, T4, T5, T6>::type, T7>
{
};

/* 0 元形态不可表达（std 仅供 SFINAE）：common_type<> 落到全哨兵特化，
   只声明不定义（诚实失败）。 */
template <>
struct common_type<detail::none, detail::none, detail::none, detail::none,
                   detail::none, detail::none, detail::none, detail::none>;

/* ────────────────────────────── is_convertible ────────────────────────────── */

/* ── 构造/转换/赋值近似的共享部件（六机预验证 N1/N2 修复）──
 * constructible1_expr_id：__typeof__ 表达式 SFINAE 的载体。
 * copy_construct_probe：目标类是否可拷贝构造。
 *   - CXX14_TT_CONSTRUCT_EXPR_SFINAE（GCC 5.x）：__typeof__ 表达式 SFINAE，
 *     私有拷贝构造/抽象类型均为替换失败（实测 g++ 5.4），精确；
 *   - 其它编译器（GCC 4.4.7 / 未知）：乐观判真 —— C++98 无法安全判定拷贝
 *     构造可访问性，保守判假会连带禁掉 pair/容器的元素构造与赋值
 *     （centos6 实测大量 TU 编译失败），故取假阳性优先；B 类近似已登记。
 * constructible1_same_source<To, From>：From 退化后是否就是 To 或 To 的
 *   派生类（即“按值传参/按值转换需要 To 的拷贝构造”的形态）。
 * constructible_ref_probe<From, To>：From 能否隐式转换到 const To&（用引用
 *   绑定代替按值形参，避免目标拷贝构造不可访问时的硬错误）。
 * 说明：这些 helper 前移到 is_convertible 之前，供 is_convertible 的类目标
 * 分派与后面的 constructible1_approx/assign_impl 近似共用。 */
template <typename T>
struct constructible1_expr_id
{
	typedef T type;
};

template <typename T>
struct copy_construct_probe
#if defined(CXX14_TT_CONSTRUCT_EXPR_SFINAE)
{
	template <typename T2>
	static char test(typename constructible1_expr_id<
	                     __typeof__(T2(*(const T2 *)0))>::type *);

	template <typename T2>
	static char (&test(...))[2];

	/* 旧 g++ -O0 下 gtest EXPECT_EQ 以 const& 绑定 ::value → ODR 使用 → 需类外
	 * 定义；用 enum 常量避免未定义引用（同 is_pointer_formable 修复，08fb4e7）。 */
	enum { value = ((sizeof(test<T>(0)) == 1) ? 1 : 0) };
};
#else
	: true_type
{
};
#endif

/* 访问无关的“基类关系”判定（A-R4-TRAITS-001 修复）。
 *
 * 为什么不能直接用库内 is_base_of：其实现是 C++98 指针转换探针
 * （`static_cast<D *>(0)` → `B *` 形参），而**访问/歧义检查不参与 SFINAE**，
 * 私有/保护/歧义基类在 GCC 4.4–12 上是**硬编译错误**（见 is_base_of 注释
 * 的“已知局限”）。而 constructible1_same_source 需要的只是“是否同型/派生
 * 的**关系**”（决定走拷贝构造探针还是引用探针），与可访问性无关；这里改用
 * 编译器经典集内建 `__is_base_of`（GCC 4.4+/Clang/MSVC 均提供，访问无关，
 * 对私有/保护/歧义基类一律判真），把 is_convertible/is_constructible 的
 * 类目标路径从“硬错误”降级为“假阳性优先”的可判定近似（契约 §2.2/§7 #10）。
 * 无经典集内建的未知编译器回退库内 is_base_of 探针（残余硬错误边界，
 * 文档登记）。 */
#if defined(CXX14_TT_CLASSIC)
template <typename B, typename D,
          bool = is_class<B>::value && is_class<D>::value>
struct is_base_of_access_agnostic : false_type
{
};

template <typename B, typename D>
struct is_base_of_access_agnostic<B, D, true>
	: integral_constant<bool,
	    __is_base_of(typename remove_cv<B>::type,
	                 typename remove_cv<D>::type)>
{
};
#else
template <typename B, typename D>
struct is_base_of_access_agnostic
	: is_base_of<typename remove_cv<B>::type,
	             typename remove_cv<D>::type>
{
};
#endif

template <typename T, typename A1>
struct constructible1_same_source
	: integral_constant<bool,
	    is_same<typename remove_cv<
	                typename remove_reference<A1>::type>::type,
	            typename remove_cv<T>::type>::value
	        || (is_class<typename remove_cv<
	                 typename remove_reference<A1>::type>::type>::value
	            && is_class<typename remove_cv<T>::type>::value
	            && is_base_of_access_agnostic<
	                   typename remove_cv<T>::type,
	                   typename remove_cv<
	                       typename remove_reference<A1>::type>::type>::value)>
{
};

template <typename From, typename To>
struct constructible_ref_probe
{
	static char test(const To &);

	static char (&test(...))[2];

	/* enum 常量：避免旧 g++ -O0 下 gtest const& 绑定 ::value 的 ODR 未定义引用。 */
	enum { value = ((sizeof(test(declval<From>())) == 1) ? 1 : 0) };
};

namespace detail
{
/* 尺寸探针：To 形参可接受 declval<From>() 时返回 char（尺寸 1），
   否则落到省略号版本（尺寸 2）。这就是 C++98 下判断"是否能隐式转换"的
   标准技巧，不依赖任何内建 trait。 */
template <typename From, typename To>
struct is_convertible_probe
{
	static char test(To);
	static char (&test(...))[2];

	static const bool value = sizeof(test(declval<From>())) == 1;
};

/* 目标为“非 const 左值引用”（含 volatile）时，C++11 的
   declval<From>() 是 xvalue/prvalue：它不能绑定到非 const 左值引用，只有
   “用户定义转换运算符返回左值引用”等少数合法路径。本库旧的左值 declval
   近似在该场景判得过宽（P70 差分暴露：int -> int&、int -> volatile int&、
   Derived -> Base& 等）。修正方式：这类目标改用“右值源探针”。

   C++98 没有右值引用，用“只声明不定义、按值返回 From”的函数制造 prvalue
   表达式（C++98 的 rvalue），再交给 To 形参做引用绑定判定。判定分派：
     0 = 源是非类/非联合且非函数（标量、指针、成员指针、数组）：非 const
         左值引用目标一律不可绑定，直接假（数组临时量不能绑定数组左值引用）；
     1 = 源是类/联合且非抽象：用按值返回制造 prvalue，走引用绑定探针；
     2 = 源是抽象类：不能作函数返回类型，回退旧左值探针（C++98 语言手段
         无法表达抽象类的 prvalue，属无法消除的近似，不引入假阴性）；
     3 = 源是函数类型（C++98 函数表达式恒为左值），或 C++11+ 编译时的右值
         引用源（C++98 库目标范围外）：回退旧左值探针，保持原近似、不新增
         假阴性。
   仅在编译器提供经典集内建（CXX14_TT_CLASSIC：GCC 4.4+/Clang/MSVC）时
   启用；无内建的老编译器保持旧左值探针（近似保留，不会假阴性）。 */
/* rvalue 只能绑定到“const 且非 volatile”的左值引用（const T&）；
   volatile 限定（含 const volatile）左值引用不能绑定临时量。故目标为
   const T&（T 无 volatile）时旧左值探针与 std 一致，其它引用目标走右值源。 */
template <typename T>
struct is_const_nonvolatile
	: integral_constant<bool, is_const<T>::value && !is_volatile<T>::value>
{
};

template <typename From, typename To>
struct is_convertible_needs_rvalue_probe
	: integral_constant<bool,
	    is_lvalue_reference<To>::value
	    && !is_const_nonvolatile<
	           typename remove_reference<To>::type>::value
	    && !is_lvalue_reference<From>::value>
{
};

/* T 是按值返回制造出来的 prvalue 静态类型（非引用源即 From 本身）。 */
template <typename T, typename To>
struct is_convertible_prvalue_probe
{
	/* 只声明不定义：仅在 sizeof 未求值场景使用。 */
	static T make_rvalue();

	static char test(To);
	static char (&test(...))[2];

	static const bool value = sizeof(test(make_rvalue())) == 1;
};

#if defined(CXX14_TT_CLASSIC)
/* 右值源类别（0/1/2/3 见 is_convertible_rvalue_dispatch 注释）。C++98 里
   不存在“引用但非左值引用”的类型；C++11+ 编译该头时可能遇到右值引用源，
   它在 C++98 库目标范围外，保持旧左值探针（不新增假阴性，近似维持）。 */
template <typename From, bool = is_reference<From>::value>
struct is_convertible_rvalue_category_ref : integral_constant<int, 3>
{
};

template <typename From>
struct is_convertible_rvalue_category_ref<From, false>
	: integral_constant<int,
	    is_array<From>::value
	        ? 0
	        : (is_function<From>::value
	               ? 3
	               : ((__is_class(From) || __is_union(From))
	                      ? (__is_abstract(From) ? 2 : 1)
	                      : 0))>
{
};

template <typename From>
struct is_convertible_rvalue_category
	: is_convertible_rvalue_category_ref<From>
{
};

/* 分派取值：
   0 = 非类/非联合且非函数（标量、指针、成员指针、数组）：直接假；
   1 = 类/联合且非抽象：按值返回制造 prvalue 后走引用绑定探针；
   2 = 抽象类：不能按值返回，回退旧左值探针（剩余近似，只可能假阳性）；
   3 = 函数类型 / C++11 右值引用源：回退旧左值探针（C++98 函数表达式恒为
       左值，与 std 对函数引用目标的结果一致；右值引用源属 C++11 语言范围外，
       保持旧近似，不新增假阴性）。 */
template <typename From, typename To,
          int = is_convertible_rvalue_category<From>::value>
struct is_convertible_rvalue_dispatch;

template <typename From, typename To>
struct is_convertible_rvalue_dispatch<From, To, 0> : false_type
{
};

template <typename From, typename To>
struct is_convertible_rvalue_dispatch<From, To, 1>
	: integral_constant<bool, is_convertible_prvalue_probe<From, To>::value>
{
};

template <typename From, typename To>
struct is_convertible_rvalue_dispatch<From, To, 2>
	: integral_constant<bool, is_convertible_probe<From, To>::value>
{
};

template <typename From, typename To>
struct is_convertible_rvalue_dispatch<From, To, 3>
	: integral_constant<bool, is_convertible_probe<From, To>::value>
{
};
#endif

template <typename From, typename To,
          bool = is_convertible_needs_rvalue_probe<From, To>::value>
struct is_convertible_probe_select : is_convertible_probe<From, To>
{
};

#if defined(CXX14_TT_CLASSIC)
template <typename From, typename To>
struct is_convertible_probe_select<From, To, true>
	: is_convertible_rvalue_dispatch<From, To>
{
};
#endif

/* 按"源/目标是否为（可 cv）void"分派：
   0 = 普通情形，走探针；
   1 = 源为 void、目标非 void：不存在从 void 表达式到非 void 的转换，假；
   2 = 目标为 void、源非 void：没有"转换为 void"的隐式转换，假；
   3 = 两边都是 void（可带 cv）：真（std::is_convertible<void, void> 为真）。

   不能省掉 void 的直接原因：`char test(void)` / `char test(To)`（To 为 void）
   这种形参表达式本身就是硬错误，探针无法成形。 */
template <typename From, typename To,
          int = (is_void<From>::value ? 1 : 0) + (is_void<To>::value ? 2 : 0)>
struct is_convertible_impl;

/* 目标形态分派（BUG-TT-008）：目标为函数/数组类型时标准判假；目标为抽象类
   （按值）时抽象类不能作按值形参、std 判假。旧实现把这两种目标直接交给
   探针实例化：`static char test(Abstract)` 是硬错误（实测 g++15/g++5.4），
   函数/数组目标虽靠 && 求值短路为假、探针仍会被实例化。先分派再进探针。 */
template <typename From, typename To,
          bool = is_function<To>::value || is_array<To>::value
                 || is_abstract_class<To>::value>
struct is_convertible_impl_0 : false_type
{
};

/* 类/联合目标的转换探针（N1 修复）：按值形参 `test(To)` 在“From 是 To
   同型/派生”时需要 To 的拷贝构造，其不可访问在 GCC 4.4.7/5.4 上是硬错误
   （如 pair 的隐式转换 SFINAE 会实例化 is_convertible<const NonCopy&,NonCopy>）。
   分派：
     - 源为同型/派生 → copy_construct_probe（拷贝构造判定，GCC5 精确、
       老编译器乐观真）；
     - 源不同型 → 引用绑定探针（转换到 const To&，不触碰 To 的拷贝构造；
       语义与“隐式转换到 To”等价，排除 explicit 转换构造函数）。
   非类目标仍走原按值探针（标量/指针/引用转换与访问无关）。 */
template <typename From, typename To,
          bool = is_class<To>::value || is_union<To>::value>
struct is_convertible_class_impl : is_convertible_probe_select<From, To>
{
};

template <typename From, typename To,
          bool = constructible1_same_source<To, From>::value>
struct is_convertible_class_same_source_impl
	: constructible_ref_probe<From, typename remove_cv<To>::type>
{
};

template <typename From, typename To>
struct is_convertible_class_same_source_impl<From, To, true>
	: copy_construct_probe<typename remove_cv<To>::type>
{
};

template <typename From, typename To>
struct is_convertible_class_impl<From, To, true>
	: is_convertible_class_same_source_impl<From, To>
{
};

template <typename From, typename To>
struct is_convertible_impl_0<From, To, false>
	: is_convertible_class_impl<From, To>
{
};

template <typename From, typename To>
struct is_convertible_impl<From, To, 0> : is_convertible_impl_0<From, To>
{
};

template <typename From, typename To>
struct is_convertible_impl<From, To, 1> : false_type
{
};

template <typename From, typename To>
struct is_convertible_impl<From, To, 2> : false_type
{
};

template <typename From, typename To>
struct is_convertible_impl<From, To, 3> : true_type
{
};
} // namespace detail

/* owner 内部契约：common_type/is_constructible 的尾随占位类型需跨模块共用
 * （chrono 的 common_type 偏特化要匹配 type_traits 自动补齐的 none）。
 * 以 cxx14::none 显式公开为内部契约；实体仍是 detail::none，ABI/语义不变。 */
using detail::none;

/* is_convertible<From, To>：From 能否隐式转换为 To。
 *
 * 实现：尺寸探针 + declval。判定的是"以 To 形参调用 test 是否可行"，
 * 因而覆盖隐式转换序列（算术转换、派生到基类指针、用户定义转换、数组/函数
 * 到指针退化）。
 *
 * 引用目标语义（P70 起的修正）：
 *   - 目标为“非 const 左值引用”（含 volatile）时，按 C++11 declval 的
 *     xvalue/prvalue 语义判定：标量/指针/数组/函数源无法绑定 → 假；类源用
 *     “按值返回制造 prvalue”的探针判定（保留 `operator T&` 等合法路径，如
 *     is_convertible<ConvertibleToBase, Base &> 仍为真）；抽象类源因无法
 *     按值返回而回退旧左值探针（剩余近似，只可能假阳性，不产生假阴性）；
 *   - 目标为 const T&（T 非 volatile）时 rvalue 可绑定，仍走左值探针，
 *     结果与 std 一致；const volatile T& 目标不能绑定 rvalue，同样走右值源。
 *
 * 精度分档（task-106 起）：
 *   - **有 is_convertible 内建**（GCC 13+/Clang：`__is_convertible`；MSVC：
 *     内部内建 `__is_convertible_to`）→ 直接用内建，**访问检查参与判定**，
 *     语义与 std::is_convertible 一致（私有拷贝构造等返回假）。这是本头
 *     首选路径，宏见 detail/platform/compiler/type_traits_probe.hpp 的
 *     CXX14_TT_IS_CONVERTIBLE；同时 GCC/Clang 在 C++11+ 语言模式下内建结果
 *     与 std 完全一致。
 *   - **无内建**（GCC 4.4–12、老 Clang）→ 下方 C++98 探针近似路径。
 *
 * 近似路径的已知局限（仅无内建编译器；C++98 固有，无法用标准手段完全对齐）：
 *   - 抽象类源 -> 非 const 左值引用目标的判定仍可能偏宽（见上）；
 *   - declval 在非引用目标场景仍返回左值引用（C++98 无右值引用）；
 *   - 目标为函数/数组类型时按标准一律判假（否则形参调整会把
 *     `int (*)()` -> `int ()` 这类错误判真），已显式屏蔽；
 *   - 访问检查不参与 SFINAE：直接实例化“目标为类类型、源为其同型/派生左值”
 *     的 is_convertible 在 GCC 4.4.7/5.4 上曾是**硬错误**；N1 修复把库内
 *     构造/赋值近似改走同型分派后不再命中，仅剩 C++98 探针的保守近似；
 *     To 必须完整类型（按值传参需要完整类型）；
 *   - 目标为不可引用函数的 cv 形态不在 C++98 表达范围内。
 *
 * 内建路径在 **-std=c++98 语言模式**下仍有一处 C++98 语言边界（无法在库内
 * 修复，已在 task-106 报告登记）：派生类的隐式拷贝构造因其基类拷贝构造
 * 不可访问而“使用即 ill-formed”，但 C++98 没有 deleted 函数，GCC/Clang 的
 * __is_convertible/__is_constructible 内建不做“隐式定义体”的合法性判定，
 * 故 `is_convertible<Der&, Der>` / `is_copy_constructible<Der>` 在 C++98
 * 模式返回真（C++11+ 模式内建返回假，与 std 一致）。 */
/* 目标形态分档（A-R4-TRAITS-001 修复）：
 *   - **有 `__is_convertible` 内建**（GCC 13+/Clang 的 `__is_convertible`；
 *     MSVC 的 `__is_convertible_to`，宏 CXX14_TT_IS_CONVERTIBLE）→ **所有**
 *     目标形态（类值、类引用、类指针、cv 限定与引用包装）一律走内建：访问/
 *     歧义检查参与判定，语义与 std::is_convertible 逐值一致（本机
 *     g++15.2/clang++22 的 15 项私有/歧义/保护/虚基矩阵 + 边界形态全对拍）。
 *   - **无内建**（GCC 4.4–12、老 Clang）→ C++98 尺寸探针近似，但先做
 *     “访问风险”预分类：私有/保护/歧义基类到基类的**引用/指针**转换在
 *     C++98 探针里是**硬编译错误**（访问/歧义检查不参与 SFINAE，g++ 4.4/
 *     4.8/5/7/9 实测），风险形态**不实例化**探针，直接假阳性优先判真
 *     （契约 §2.2/§7 #10 的保守近似：std 判 false 的私有/歧义/保护基类
 *     转换在旧编译器上判 true，但**绝不硬错误**）。
 *
 * 近似路径的已知局限（仅无内建编译器；C++98 固有，无法用标准手段完全对齐）：
 *   - 抽象类源 -> 非 const 左值引用目标的判定仍可能偏宽（见上）；
 *   - declval 在非引用目标场景仍返回左值引用（C++98 无右值引用）；
 *   - 目标为函数/数组类型时按标准一律判假（否则形参调整会把
 *     `int (*)()` -> `int ()` 这类错误判真），已显式屏蔽；
 *   - 访问检查不参与 SFINAE：私有**转换构造/转换运算符**（非基类关系）仍可能
 *     硬错误，C++98 无法探测（残余边界，文档登记）；
 *     To 必须完整类型（按值传参需要完整类型）；
 *   - 目标为不可引用函数的 cv 形态不在 C++98 表达范围内。
 *
 * 内建路径在 **-std=c++98 语言模式**下仍有一处 C++98 语言边界（无法在库内
 * 修复，已在 task-106 报告登记）：派生类的隐式拷贝构造因其基类拷贝构造
 * 不可访问而“使用即 ill-formed”，但 C++98 没有 deleted 函数，GCC/Clang 的
 * __is_convertible/__is_constructible 内建不做“隐式定义体”的合法性判定，
 * 故 `is_convertible<Der&, Der>` / `is_copy_constructible<Der>` 在 C++98
 * 模式返回真（C++11+ 模式内建返回假，与 std 一致）。 */
namespace detail
{
#if defined(CXX14_TT_IS_CONVERTIBLE)
/* 有内建：所有目标形态（值/引用/指针、cv 限定、引用包装）一律走内建。 */
template <typename From, typename To>
struct is_convertible_builtin_select
	/* 必须经 integral_constant 中转：is_convertible_impl 只是 value 载体，
	   直接继承会让 is_convertible<T,U>::type 消失（C++11 契约要求
	   integral_constant::type；type_traits 模块测试 unary_test.cpp 当场抓到）。 */
	: integral_constant<bool, CXX14_TT_IS_CONVERTIBLE(From, To)>
{
};
#else
/* 无内建：访问风险预分类（细节见公共 is_convertible 注释）。
   形态编号：0 = 无风险；1 = 类引用目标；2 = 类指针目标。 */
template <typename From, typename To>
struct is_convertible_access_risk_shape
{
	typedef typename remove_cv<
	    typename remove_reference<From>::type>::type from_object;
	typedef typename remove_cv<
	    typename remove_reference<To>::type>::type to_object;
	typedef typename remove_cv<
	    typename remove_pointer<from_object>::type>::type from_core;
	typedef typename remove_cv<
	    typename remove_pointer<to_object>::type>::type to_core;

	enum
	{
		/* 目标为“类引用”（T& / const T& / volatile T& / const volatile T&）
		   且源对象为类类型：派生→基类的引用绑定可能触发访问硬错误。 */
		ref_class = is_reference<To>::value && is_class<to_object>::value
		            && is_class<from_object>::value,
		/* 目标为“指向类的指针”（T* / const T* / T* const / T* const& 等，
		   含顶层 cv 与引用包装）且源为“类指针”：派生类指针→基类指针。 */
		ptr_class = is_pointer<to_object>::value && is_class<to_core>::value
		            && is_pointer<from_object>::value
		            && is_class<from_core>::value,
		value = ref_class ? 1 : (ptr_class ? 2 : 0)
	};
};

#if defined(CXX14_TT_CLASSIC)
template <typename From, typename To,
          int = is_convertible_access_risk_shape<From, To>::value>
struct is_convertible_access_risk : false_type
{
};

/* 类引用目标：源（去引用/cv 后）为类且与被引用类存在基类关系 → 风险。
   __is_base_of 访问无关：公开单继承时判真正确，私有/保护/歧义基类时为
   假阳性（契约 §2.2/§7 #10 登记的保守近似）。非 const 左值引用目标由
   “右值源”探针安全处理（is_convertible_needs_rvalue_probe），保持原精确
   路径，避免把已正确的值改成假阳性。 */
template <typename From, typename To>
struct is_convertible_access_risk<From, To, 1>
	: integral_constant<bool,
	    !is_convertible_needs_rvalue_probe<From, To>::value
	    && __is_base_of(
	           typename remove_cv<
	               typename remove_reference<To>::type>::type,
	           typename remove_cv<
	               typename remove_reference<From>::type>::type)>
{
};

/* 类指针目标：源/目标被指类存在基类关系 → 风险（同上，假阳性优先）。 */
template <typename From, typename To>
struct is_convertible_access_risk<From, To, 2>
	: integral_constant<bool,
	    !is_convertible_needs_rvalue_probe<From, To>::value
	    && __is_base_of(
	           typename remove_cv<
	               typename remove_pointer<
	                   typename remove_cv<
	                       typename remove_reference<To>::type>::type>::type>::type,
	           typename remove_cv<
	               typename remove_pointer<
	                   typename remove_cv<
	                       typename remove_reference<From>::type>::type>::type>::type)>
{
};
#else
/* 无经典集内建（未知编译器）：无法做访问无关的基类关系预判，保留旧探针
   （残余硬错误边界，文档登记）。 */
template <typename From, typename To>
struct is_convertible_access_risk : false_type
{
};
#endif

template <typename From, typename To,
          bool = is_convertible_access_risk<From, To>::value>
struct is_convertible_builtin_select
	: integral_constant<bool, is_convertible_impl<From, To>::value>
{
};

/* 访问风险形态：宽判真（假阳性优先），不实例化转换探针 → 绝不硬错误。 */
template <typename From, typename To>
struct is_convertible_builtin_select<From, To, true> : true_type
{
};
#endif
} // namespace detail

template <typename From, typename To>
struct is_convertible : detail::is_convertible_builtin_select<From, To>
{
};

/* ────────────────────── is_class / is_union（A 项：类别判定）──────────────────────
 *
 * 语义：std::is_class（**排除 union**）/ std::is_union（只判联合）。
 *
 * 精度分档：
 *   - 有经典集内建（GCC 4.4+ / Clang，CXX14_TT_CLASSIC）：用 __is_class /
 *     __is_union，**精确**（含 cv 剥离、完整/不完整类类型、union 区分）；
 *   - 无内建的编译器：is_class 回退成员数据指针探针（`int U::*` 对类与联合都
 *     合法），is_union **恒 false 近似**（C++98 标准手段无法区分类与联合）——
 *     即无内建时 `is_class<union>` 可能误判真、`is_union<union>` 误判假，
 *     回退前端不可用时文档记录为已知近似（P4：不假装精确）。
 */
namespace detail
{
#if defined(CXX14_TT_CLASSIC)
template <typename T>
struct is_class_impl : integral_constant<bool, __is_class(T)>
{
};

template <typename T>
struct is_union_impl : integral_constant<bool, __is_union(T)>
{
};
#else
/* 成员数据指针重载技巧：
   - 若 U 是类（或联合）类型，`int U::*` 是合法类型，第一个重载可行，
     返回 char（尺寸 1）；
   - 否则 `int U::*` 在模板实参替换阶段失败（SFINAE），落到省略号重载，
     返回 char(&)[2]（尺寸 2）。 */
template <typename U>
char is_class_probe(int U::*);

template <typename U>
char (&is_class_probe(...))[2];

template <typename T>
struct is_class_impl : integral_constant<bool, sizeof(is_class_probe<T>(0)) == 1>
{
};

/* 无 __is_union 内建：恒 false（近似，误判风险见上）。 */
template <typename T>
struct is_union_impl : false_type
{
};
#endif
} // namespace detail

/* 先剥 cv：标准 ::std::is_class<const C> / is_union<const U> 与去 cv 同值。 */
template <typename T>
struct is_class : detail::is_class_impl<typename remove_cv<T>::type>
{
};

template <typename T>
struct is_union : detail::is_union_impl<typename remove_cv<T>::type>
{
};

/* ────────────────────── is_enum / is_scalar / is_compound ──────────────────────
 *
 * is_enum 精度分档：
 *   - 有 __is_enum 内建（CXX14_TT_CLASSIC，GCC 4.4+/Clang）：精确判定；
 *   - 无内建：C++98 **排除法近似**——在 C++98 类型空间里去掉 void、算术、指针、
 *     引用、数组、函数、成员指针、类/联合之后，剩下的只可能是枚举（实现私有的
 *     扩展类型可能被误判为枚举）；回退路径里 is_class 探针对 union 判真，故
 *     union 不会被误判成枚举。 */
namespace detail
{
#if defined(CXX14_TT_CLASSIC)
template <typename T>
struct is_enum_impl : integral_constant<bool, __is_enum(T)>
{
};
#else
template <typename T>
struct is_enum_impl
	: integral_constant<bool, !is_void<T>::value && !is_arithmetic<T>::value
					&& !is_pointer<T>::value && !is_reference<T>::value
					&& !is_array<T>::value && !is_function<T>::value
					&& !is_member_pointer<T>::value && !is_class<T>::value>
{
};
#endif
} // namespace detail

template <typename T>
struct is_enum : detail::is_enum_impl<typename remove_cv<T>::type>
{
};

/* is_scalar：算术、枚举、指针、成员指针（C++98 无 nullptr_t）。 */
template <typename T>
struct is_scalar
	: integral_constant<bool, is_arithmetic<T>::value || is_enum<T>::value
					|| is_pointer<T>::value || is_member_pointer<T>::value>
{
};

/* is_compound：非基本类型且非 void（::std::is_compound<void> 为假）。 */
template <typename T>
struct is_compound
	: integral_constant<bool, !is_fundamental<T>::value && !is_void<T>::value>
{
};

/* ────────────────────────────── is_base_of ────────────────────────────── */

namespace detail
{
/* 访问无关的「是基类」判定（A-R5-TT-001 修复）。
 *
 * 旧实现是 C++98 指针转换尺寸探针（`test(B *)` 接收 `static_cast<D *>(0)`）：
 * D* → B* 的派生到基类指针转换在**私有/保护基类**上触发访问检查、在**歧义
 * 基类**上触发歧义检查，而访问/歧义诊断不参与模板替换失败 —— GCC 4.4–15
 * 实测均为硬编译错误（`error: 'Base' is an inaccessible base of 'DPriv'` /
 * `ambiguous base`），但 [meta.rel] 要求 is_base_of 对这些形态返回 true。
 *
 * 现改用「双重转换函数 + 重载消歧」的可移植判定（Rani Sharoni 1993 的
 * is_base_and_derived 思路，**不依赖任何编译器内建**）：
 *   - Host 同时声明 operator B const volatile *() const 与
 *     operator D const volatile *()（只声明、不定义）；
 *   - `test(Host(), 0)` 有两个候选：
 *       (1) 模板 `test(D const volatile *, T)`：首实参只需一次用户定义转换
 *           Host→D cv*（operator D cv*()），第二实参 0 精确匹配；
 *       (2) 非模板 `test(B const volatile *, int)`：B 是 D 的基类时，首实参
 *           可经 operator D cv*() 再走 D*→B* 标准转换（或 operator B cv*()
 *           直接转换），第二实参 int 也精确匹配。
 *   - B 是 D 的基类时，两候选的首实参用户定义转换序列按 [over.ics.rank] 的
 *     「最短子序列」规则比较：候选 (1) 的转换是候选 (2) 的真子序列（少一次
 *     派生到基类标准转换）→ 候选 (1) 胜出，判真；B 不是 D 的基类时，候选 (2)
 *     首实参不可转换、非模板候选无模板实参 → 只剩模板候选与省略号兜底，
 *     落到省略号 → 判假。
 *   - 关键性质：候选比较只用到 Host 的转换函数与 D*（不真正完成 D*→B* 的
 *     基类转换），因此**访问/歧义检查不参与诊断**；私有/保护/歧义/虚基一律
 *     判真且零硬错误。该技巧对不完整 D 也返回假（原实现同样返回假，无回归）。
 * 实测档位：GCC 4.9.4 / 5.4 / 6.5 / 8.5 / 9.5 / 15.2 与 Clang 22 的
 * `-std=c++98`，7 种基类形态 + cv/同型/非类/指针/联合全格与 std C++14 一致。 */
template <typename B, typename D>
struct is_base_relation_probe
{
	struct Host
	{
		operator B const volatile *() const;
		operator D const volatile *();
	};

	template <typename T>
	static char test(D const volatile *, T);

	static char (&test(B const volatile *, int))[2];

	enum
	{
		value = ((sizeof(test(Host(), 0)) == 1) ? 1 : 0)
	};
};

/* 先用 is_class 把非类类型挡掉：Host 的双转换函数对非类 B/D 不可声明
   （`operator int const volatile *` 非法），必须分派为假；
   同型（含 cv 差异）由 is_same 单独判真（[meta.rel]：同一非联合类为真，
   且对不完整同型也成立）。B/D 已在下层剥 cv。 */
template <typename B, typename D,
          bool = is_class<B>::value && is_class<D>::value>
struct is_base_of_impl : false_type
{
};

template <typename B, typename D>
struct is_base_of_impl<B, D, true>
	: integral_constant<bool,
	    is_base_relation_probe<B, D>::value || is_same<B, D>::value>
{
};

/* 标准 is_base_of 忽略 cv：`is_base_of<const B, const D>` 与 <B, D> 同值。
   先剥 cv 再进判定，否则 cv 限定会拼出非法转换函数形态。 */
template <typename B, typename D>
struct is_base_of_cv : is_base_of_impl<typename remove_cv<B>::type,
                                       typename remove_cv<D>::type>
{
};
} // namespace detail

/* is_base_of<B, D>：B 是否为 D 的基类（B == D 时为真，cv 限定忽略）。
 *
 * 访问无关：私有/保护/歧义基类以及虚基均判真（[meta.rel] 要求），不再硬错误
 * （A-R5-TT-001 修复；实现为纯 C++98 重载消歧，不用编译器内建）。
 *
 * 已知局限（如实登记）：
 *   - 对不完整 D：无法完成基类关系判定，返回**假**（标准要求 D 完整，属前置
 *     条件；旧实现同样返回假，无回归）；
 *   - B == D 且两者为非类类型时按标准判假（如 is_base_of<int, int>）；
 *   - B 或 D 非类类型（含引用/数组/void/联合）一律判假（is_class 前置过滤），
 *     与 std 一致。 */
template <typename B, typename D>
struct is_base_of
	: integral_constant<bool, detail::is_base_of_cv<B, D>::value>
{
};

/* ────────────────────── is_empty（A 项：属性判定）──────────────────────
 *
 * 精度分档：
 *   - 有 __is_empty 内建（CXX14_TT_CLASSIC）：精确判定（空类、空基类派生类、
 *     cv 剥离；union 按标准判假）；
 *   - 无内建：回退「是类类型且 sizeof(T) == 1」的**近似**——只有 char 成员的类
 *     也会判真（假阳性），文档化（P4：不隐藏误判风险）。
 */
namespace detail
{
#if defined(CXX14_TT_CLASSIC)
template <typename T>
struct is_empty_impl : integral_constant<bool, __is_empty(T)>
{
};
#else
template <typename T, bool = is_class<T>::value>
struct is_empty_impl : false_type
{
};

template <typename T>
struct is_empty_impl<T, true> : integral_constant<bool, sizeof(T) == 1>
{
};
#endif
} // namespace detail

template <typename T>
struct is_empty : detail::is_empty_impl<typename remove_cv<T>::type>
{
};

/* ──────── is_polymorphic / is_abstract / has_virtual_destructor（B 项）────────
 *
 * 语义：类是否多态（含虚函数）/ 是否抽象类 / 是否有虚析构函数。
 *
 * 精度分档：
 *   - 三者都需要内建（__is_polymorphic / __is_abstract /
 *     __has_virtual_destructor），GCC 4.4+ 与 Clang 均提供
 *     （CXX14_TT_CLASSIC）→ **精确**；
 *   - 无内建的编译器：**恒 false 近似**（假阴性——多态/抽象/虚析构类会被判
 *     false；不会返回误导性 true）。C++98 标准模板技巧无法探测虚函数表。
 *   - 要求 T 为**完整类型**（标准要求；不完整类是硬错误），cv 先剥离。
 */
namespace detail
{
#if defined(CXX14_TT_CLASSIC)
template <typename T>
struct is_polymorphic_impl : integral_constant<bool, __is_polymorphic(T)>
{
};

template <typename T>
struct is_abstract_impl : integral_constant<bool, __is_abstract(T)>
{
};

template <typename T>
struct has_virtual_destructor_impl : integral_constant<bool, __has_virtual_destructor(T)>
{
};
#else
template <typename T>
struct is_polymorphic_impl : false_type
{
};

template <typename T>
struct is_abstract_impl : false_type
{
};

template <typename T>
struct has_virtual_destructor_impl : false_type
{
};
#endif
} // namespace detail

template <typename T>
struct is_polymorphic : detail::is_polymorphic_impl<typename remove_cv<T>::type>
{
};

template <typename T>
struct is_abstract : detail::is_abstract_impl<typename remove_cv<T>::type>
{
};

template <typename T>
struct has_virtual_destructor
	: detail::has_virtual_destructor_impl<typename remove_cv<T>::type>
{
};

/* ═══════════════════════════════════════════════════════════════════════════
 * B 类：构造 / 赋值 / 析构可用性、trivial / nothrow 家族、underlying_type
 *
 * 规范依据：docs/cxx14模拟-01-类型萃取.md §2——「B 有边界」= 必须提供同名接口，
 * 但依赖编译器内建；无内建时只能近似且可能误判，边界逐项写在各 trait 注释里
 * （不隐藏）。**B 不是 A 的“精确等价物”**。
 *
 * 精度分档（CXX14_TT_* 见文件前部探测）：
 *   - CXX14_TT_CONSTRUCTIBLE / _TRIVIALLY_CONSTRUCTIBLE / _ASSIGNABLE /
 *     _TRIVIALLY_ASSIGNABLE：__is_constructible 等（GCC 5+、Clang）→ 精确；
 *   - GCC 4.4–4.9 没有这些内建、也没有表达式 SFINAE：按保守子集近似，误差
 *     方向以「假阴性」为主——宁可不判定，也不返回误导性 true；
 *   - CXX14_TT_NOTHROW_CONSTRUCTIBLE：__is_nothrow_constructible /
 *     __is_nothrow_assignable（Clang、GCC 11+）；否则用经典 __has_nothrow_*
 *     覆盖默认/拷贝构造成员（0/1 元），泛化形态近似；
 *     **语义边界（实测）**：现代内建在 `-std=c++98` 模式下按 **C++98 异常规格**
 *     判定——隐式默认构造/析构没有 `throw()` 规格，故 `is_nothrow_default_
 *     constructible<V>`（V 有虚析构、仅隐式构造）——现代内建判 false；而经典
 *     `__has_nothrow_constructor` 判 true（更接近 C++14 的“隐式构造默认
 *     noexcept”语义）。两种结果都属 B 类近似，测试按 CXX14_TT_* 分档断言；
 *     用户若需 C++14 语义的 nothrow 判定，应显式写 `throw()` 规格或改用
 *     move 模块的 move_traits 定制点。
 *   - CXX14_TT_DESTRUCTIBLE / _NOTHROW_DESTRUCTIBLE / _TRIVIALLY_DESTRUCTIBLE：
 *     __is_destructible 族（Clang）；GCC 无该组内建，析构族退化为保守近似
 *     （非 void/函数即真；类类型仅平凡析构判真——非平凡但可析构的类会误判
 *     false）。
 *
 * C++98 的「移动即拷贝」约定：C++98 没有右值引用/移动构造，任何“移动”操作都
 * 退化为拷贝（docs/cxx14兼容说明.md §4.5）。因此本组全部 *_move_* trait 定义为
 * 对应 *_copy_* trait 的同值（类型层面不存在“移动构造”），逐项注释注明。
 * ═══════════════════════════════════════════════════════════════════════════ */

namespace detail
{
/* ── 公共小工具 ── */

/* 可形成引用的类型：void 与函数类型（含 cv 限定函数类型）不可引用。 */
template <typename T>
struct is_referenceable
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value>
{
};

/* copy_arg<T>：std::is_copy_constructible 里的 `const T&`。
   C++98 没有引用折叠，T 本身是引用时不能拼 `const T&`（引用的引用非法），
   按 C++11 折叠规则取 T 本身（const 对引用无意义）。 */
template <typename T, bool = is_reference<T>::value>
struct copy_arg
{
	typedef const T &type;
};

template <typename T>
struct copy_arg<T, true>
{
	typedef T type;
};

/* copy_arg_safe<T>：对不可引用类型（void/函数）给出 void 占位，供模式匹配用。 */
template <typename T, bool = is_referenceable<T>::value>
struct copy_arg_safe
{
	typedef void type;
};

template <typename T>
struct copy_arg_safe<T, true>
{
	typedef typename copy_arg<T>::type type;
};

/* lref_arg<T>：is_assignable 左操作数的 `T&`，引用 T 时按折叠规则取 T 本身。 */
template <typename T, bool = is_reference<T>::value>
struct lref_arg
{
	typedef T &type;
};

template <typename T>
struct lref_arg<T, true>
{
	typedef T type;
};

/* ── 近似原语（无对应内建时使用；误差方向以假阴性为主）── */

#if !defined(CXX14_TT_CONSTRUCTIBLE)
/* 可默认构造（无 __is_constructible 时）：
   标量/枚举/指针/成员指针 → 真；类/联合 → POD 或平凡默认构造；其余 → 假。
   假阴性：用户提供普通（非平凡）默认构造的非 POD 类、带虚函数的类、数组。 */
template <typename T, bool = is_class<T>::value || is_union<T>::value>
struct default_constructible_approx_impl
	: integral_constant<bool, is_scalar<T>::value>
{
};

template <typename T>
struct default_constructible_approx_impl<T, true>
#if defined(CXX14_TT_CLASSIC)
	: integral_constant<bool, __is_pod(T) || __has_trivial_constructor(T)>
#else
	: false_type
#endif
{
};

/* 抽象类不能按值默认构造（std 判假）。旧近似交给 __has_trivial_constructor
   仍可能对"平凡默认构造的抽象类"误判真；这里统一先分派为假。 */
template <typename T, bool = is_abstract_class<T>::value>
struct default_constructible_approx : default_constructible_approx_impl<T>
{
};

template <typename T>
struct default_constructible_approx<T, true> : false_type
{
};

/* 可由 1 个实参构造（无 __is_constructible 时）。
   假阴性：explicit 构造函数（转换不允许而直接初始化允许）。
   抽象类/void/函数/数组先分派为假（BUG-TT-010）：抽象类不能按值构造，
   旧实现把抽象类直接交给按值探针是硬错误（g++ 5.4/4.4.7 实测）；
   void/函数/数组同样不能作按值构造目标。

   N1 修复（六机预验证：GCC 4.4.7/5.4 构建硬错误）：C++98 的按值探针
   `is_convertible<A1, T>::test(T)` 在“源退化后就是 T（或 T 的派生类）”的
   拷贝/基类按值构造场景需要 T 的拷贝构造；其不可访问在 GCC 4.4.7/5.4 上
   是**硬错误**而非替换失败（`is_copy_constructible<pair<NonCopy,int>>`
   实测）。分派规则：
     - 目标非类/联合：is_convertible（标量/指针/引用转换与访问无关）；
     - 目标类/联合：
         * 源不同型 → is_convertible（转换构造函数场景，不触碰目标拷贝构造）；
         * 源同型/派生 → 拷贝构造判定（copy_construct_probe）：
             - CXX14_TT_CONSTRUCT_EXPR_SFINAE（GCC 5.x）：__typeof__ 表达式
               SFINAE 精确判定（私有拷贝构造 = 替换失败，不硬错误）；
             - 其它无内建编译器（GCC 4.4.7 / Clang / 未知）：乐观判真
               （C++98 无法判定访问性；保守判假会破坏 pair/容器构造，
               错误方向改为假阳性，已在报告登记为 B 类近似）。 */
template <typename T, typename A1,
          bool = constructible1_same_source<T, A1>::value>
struct constructible1_class_approx
	: constructible_ref_probe<A1, typename remove_cv<T>::type>
{
};

template <typename T, typename A1>
struct constructible1_class_approx<T, A1, true>
	: copy_construct_probe<typename remove_cv<T>::type>
{
};

template <typename T, typename A1,
          bool = is_class<T>::value || is_union<T>::value>
struct constructible1_target_approx : constructible1_class_approx<T, A1>
{
};

/* 非类目标：直接 is_convertible。 */
template <typename T, typename A1>
struct constructible1_target_approx<T, A1, false>
	: integral_constant<bool, is_convertible<A1, T>::value>
{
};

template <typename T, typename A1,
          bool = is_void<T>::value || is_function<T>::value
                 || is_array<T>::value || is_abstract_class<T>::value>
struct constructible1_approx : false_type
{
};

template <typename T, typename A1>
struct constructible1_approx<T, A1, false>
	: constructible1_target_approx<T, A1>
{
};
#endif /* !CXX14_TT_CONSTRUCTIBLE */

/* 平凡默认构造（trivial default ctor）。
 *
 * 精度分档：
 *   - 有 __is_trivially_constructible 且 0 元内建安全（CXX14_TT_TRIVIALLY_
 *     CONSTRUCTIBLE 且非 _0ARG_UNSAFE 档，即 Clang / MSVC）：内建精确判定；
 *   - 有内建但 0 元内建**不可靠**（CXX14_TT_TRIVIALLY_CONSTRUCTIBLE_0ARG_
 *     UNSAFE 档，即 GCC 5+ 的 -std=c++98；见平台层宏注释）：
 *     该内建判断 0 元时会实例化 T 的隐式默认构造函数 —— GCC 5–9 遇到引用
 *     成员 / const 非类成员 / 不可默认构造的基类或成员 / 私有默认构造等
 *     C++98 语义非法的隐式构造时是**硬编译错误**而非判假；GCC 10–13 不再
 *     硬错误但把 const/引用成员类判真（std C++14 真值均为 0）（A-R5-TT-003）。
 *     GCC 档对类/联合改用 __is_trivial 的安全保守判定（实测与内建在成功
 *     路径上的取值一致，且对不可默认构造的类安全返回假）；非类类型（标量/
 *     枚举/指针/引用/void/函数/数组）仍走内建（对非类安全）。
 *     已知保守代价（B 类近似，如实登记）：「隐式平凡默认构造 + 用户自定义
 *     拷贝赋值」的类会假阴性（__is_trivial 为假）；GCC 14+ 的内建对引用/
 *     const 成员原本已判假，安全分派在其上只改变该假阴性一项。
 *   - 经典集（GCC 4.4–4.9）：__has_trivial_constructor（假阳性优先，不会硬错误）。
 *   另一条**既有** B 类近似偏差（非本修复引入，不硬错误）：Clang 的
 *   `-std=c++98` 档 0 元内建对「含 const 非类成员」的类返回真（C++98 值初始化
 *   口径），而 std C++14 为假；Clang 档无安全探针可用（访问检查会在替换期
 *   硬错误），保持内建值并在此登记。 */
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE) \
	&& !defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE)
template <typename T>
struct trivial_default_ctor_impl : integral_constant<bool, __is_trivially_constructible(T)>
{
};
#elif defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
/* 0 元内建不安全的档位：类/联合用 __is_trivial 安全判定；非类仍用内建。 */
template <typename T,
          bool = is_class<T>::value || is_union<T>::value>
struct trivial_default_ctor_unsafe_impl
	: integral_constant<bool, __is_trivially_constructible(T)>
{
};

template <typename T>
struct trivial_default_ctor_unsafe_impl<T, true>
#if defined(CXX14_TT_TRIVIAL)
	: integral_constant<bool, __is_trivial(T)>
#else
	: false_type
#endif
{
};

template <typename T>
struct trivial_default_ctor_impl : trivial_default_ctor_unsafe_impl<T>
{
};
#elif defined(CXX14_TT_CLASSIC)
template <typename T>
struct trivial_default_ctor_impl : integral_constant<bool, __has_trivial_constructor(T)>
{
};
#else
template <typename T>
struct trivial_default_ctor_impl : false_type
{
};
#endif

/* 平凡拷贝构造。 */
template <typename T, bool = is_referenceable<T>::value>
struct trivial_copy_ctor_impl : false_type
{
};

#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
template <typename T>
struct trivial_copy_ctor_impl<T, true>
	: integral_constant<bool, __is_trivially_constructible(
		  T, typename copy_arg<T>::type)>
{
};
#elif defined(CXX14_TT_CLASSIC)
template <typename T>
struct trivial_copy_ctor_impl<T, true> : integral_constant<bool, __has_trivial_copy(T)>
{
};
#endif

/* 平凡拷贝赋值。 */
template <typename T, bool = is_referenceable<T>::value>
struct trivial_copy_assign_impl : false_type
{
};

#if defined(CXX14_TT_TRIVIALLY_ASSIGNABLE)
template <typename T>
struct trivial_copy_assign_impl<T, true>
	: integral_constant<bool, __is_trivially_assignable(
		  typename lref_arg<T>::type, typename copy_arg<T>::type)>
{
};
#elif defined(CXX14_TT_CLASSIC)
template <typename T>
struct trivial_copy_assign_impl<T, true>
	: integral_constant<bool, __has_trivial_assign(T)>
{
};
#endif

/* 平凡析构。 */
#if defined(CXX14_TT_TRIVIALLY_DESTRUCTIBLE)
template <typename T>
struct trivial_dtor_impl : integral_constant<bool, __is_trivially_destructible(T)>
{
};
#elif defined(CXX14_TT_CLASSIC)
template <typename T>
struct trivial_dtor_impl : integral_constant<bool, __has_trivial_destructor(T)>
{
};
#else
template <typename T>
struct trivial_dtor_impl : false_type
{
};
#endif

/* 不抛默认构造。 */
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
template <typename T>
struct nothrow_default_ctor_impl : integral_constant<bool, __is_nothrow_constructible(T)>
{
};
#elif defined(CXX14_TT_CLASSIC)
template <typename T>
struct nothrow_default_ctor_impl
	: integral_constant<bool, __has_nothrow_constructor(T)>
{
};
#else
template <typename T>
struct nothrow_default_ctor_impl : false_type
{
};
#endif

/* 不抛拷贝构造。 */
template <typename T, bool = is_referenceable<T>::value>
struct nothrow_copy_ctor_impl : false_type
{
};

#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
template <typename T>
struct nothrow_copy_ctor_impl<T, true>
	: integral_constant<bool, __is_nothrow_constructible(
		  T, typename copy_arg<T>::type)>
{
};
#elif defined(CXX14_TT_CLASSIC)
template <typename T>
struct nothrow_copy_ctor_impl<T, true> : integral_constant<bool, __has_nothrow_copy(T)>
{
};
#endif

/* 不抛拷贝赋值。 */
template <typename T, bool = is_referenceable<T>::value>
struct nothrow_copy_assign_impl : false_type
{
};

#if defined(CXX14_TT_NOTHROW_ASSIGNABLE)
template <typename T>
struct nothrow_copy_assign_impl<T, true>
	: integral_constant<bool, __is_nothrow_assignable(
		  typename lref_arg<T>::type, typename copy_arg<T>::type)>
{
};
#elif defined(CXX14_TT_CLASSIC)
template <typename T>
struct nothrow_copy_assign_impl<T, true>
	: integral_constant<bool, __has_nothrow_assign(T)>
{
};
#endif

/* 不抛析构（近似：非类类型恒真；类类型仅平凡析构判真——GCC 无
   __has_nothrow_destructor，非平凡但 noexcept 的析构会误判 false）。 */
#if CXX14_LANG_VERSION >= 201103L
# if CXX14_COMPILER_MSVC
/* MSVC：析构表达式探针的 `declval<T&>().~T()` 在 MSVC 解析为 C2059（模板
   依赖伪析构调用），改用编译器内建（VS2022 实测可用）。 */
template <typename T>
struct nothrow_dtor_impl_base : integral_constant<bool, !!__is_nothrow_destructible(T)>
{
};
# else
/* C++11+：用析构表达式探针（GCC 15 无 __is_nothrow_destructible 内建）。
   非类/联合类型：非 void/函数 → 恒 true（数组由外层 array 分派按元素递归）。 */
template <typename T, bool = is_class<T>::value || is_union<T>::value>
struct nothrow_dtor_probe_base
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value>
{
};

template <typename T, typename = void>
struct nothrow_dtor_class_probe : false_type
{
};

template <typename T>
struct nothrow_dtor_class_probe<T, decltype(declval<T &>().~T())>
	: integral_constant<bool, noexcept(declval<T &>().~T())>
{
};

template <typename T>
struct nothrow_dtor_probe_base<T, true> : nothrow_dtor_class_probe<T>
{
};

template <typename T>
struct nothrow_dtor_impl_base : nothrow_dtor_probe_base<T>
{
};
# endif /* CXX14_COMPILER_MSVC */
#elif defined(CXX14_TT_NOTHROW_DESTRUCTIBLE)
template <typename T>
struct nothrow_dtor_impl_base : integral_constant<bool, __is_nothrow_destructible(T)>
{
};
#elif defined(CXX14_TT_CLASSIC)
template <typename T>
struct nothrow_dtor_impl_base
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value
	                && (!(is_class<T>::value || is_union<T>::value)
	                    || __has_trivial_destructor(T))>
{
};
#else
template <typename T>
struct nothrow_dtor_impl_base
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value
	                && !(is_class<T>::value || is_union<T>::value)>
{
};
#endif

/* 可析构（保守近似：非类类型恒真；类类型仅平凡析构判真——protected/private
   析构不会误判 true，但非平凡公共析构类会误判 false）。 */
#if CXX14_LANG_VERSION >= 201103L
# if CXX14_COMPILER_MSVC
/* MSVC：同 nothrow 分支，改用内建。 */
template <typename T>
struct destructible_impl_base : integral_constant<bool, !!__is_destructible(T)>
{
};
# else
/* C++11+：析构表达式 SFINAE 探针；私有/受保护析构 → 探针替换失败 → false。 */
template <typename T, bool = is_class<T>::value || is_union<T>::value>
struct destructible_probe_base
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value>
{
};

template <typename T, typename = void>
struct destructible_class_probe : false_type
{
};

template <typename T>
struct destructible_class_probe<T, decltype(declval<T &>().~T())> : true_type
{
};

template <typename T>
struct destructible_probe_base<T, true> : destructible_class_probe<T>
{
};

template <typename T>
struct destructible_impl_base : destructible_probe_base<T>
{
};
# endif /* CXX14_COMPILER_MSVC */
#elif defined(CXX14_TT_DESTRUCTIBLE)
template <typename T>
struct destructible_impl_base : integral_constant<bool, __is_destructible(T)>
{
};
#elif defined(CXX14_TT_CLASSIC)
template <typename T>
struct destructible_impl_base
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value
	                && (!(is_class<T>::value || is_union<T>::value)
	                    || __has_trivial_destructor(T))>
{
};
#else
template <typename T>
struct destructible_impl_base
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value
	                && !(is_class<T>::value || is_union<T>::value)>
{
};
#endif

/* 数组（BUG-TT-004）：C++14 std 对数组的析构语义按元素递归——
   已知界数组可析构 ⇔ 元素可析构；未知界数组（int[]）是不完整类型 → 假。
   旧实现把数组当"非类类型恒真"：is_destructible<int[]> / <PrivDtor[2]> 都
   错真（全 GCC 平台；Clang 的 __is_destructible 路径本身正确，但仍统一走
   数组分派，数组语义与实现选择无关）。 */
template <typename T, bool = is_array<T>::value>
struct destructible_array_impl : destructible_impl_base<T>
{
};

template <typename T, ::std::size_t N>
struct destructible_array_impl<T[N], true> : destructible_array_impl<T>
{
};

template <typename T>
struct destructible_array_impl<T[], true> : false_type
{
};

template <typename T>
struct destructible_impl : destructible_array_impl<T>
{
};

/* is_nothrow_destructible 的数组分派：同 is_destructible（BUG-TT-004）。
   元素析构是否 noexcept 由 nothrow_dtor_impl_base 的既有内建/近似决定。 */
template <typename T, bool = is_array<T>::value>
struct nothrow_dtor_array_impl : nothrow_dtor_impl_base<T>
{
};

template <typename T, ::std::size_t N>
struct nothrow_dtor_array_impl<T[N], true> : nothrow_dtor_array_impl<T>
{
};

template <typename T>
struct nothrow_dtor_array_impl<T[], true> : false_type
{
};

template <typename T>
struct nothrow_dtor_impl : nothrow_dtor_array_impl<T>
{
};

#if !defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
/* 1 元平凡构造的近似（无内建时）：只认拷贝形态 `const T&`/`T&`。 */
template <typename T, typename A1>
struct trivial_construct1_approx
	: integral_constant<bool, is_same<A1, typename copy_arg_safe<T>::type>::value
	                && trivial_copy_ctor_impl<T>::value>
{
};
#endif /* !CXX14_TT_TRIVIALLY_CONSTRUCTIBLE */

#if !defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
/* 1 元不抛构造的近似（无内建时）：只认拷贝形态 `const T&`/`T&`。 */
template <typename T, typename A1>
struct nothrow_construct1_approx
	: integral_constant<bool, is_same<A1, typename copy_arg_safe<T>::type>::value
	                && nothrow_copy_ctor_impl<T>::value>
{
};
#endif /* !CXX14_TT_NOTHROW_CONSTRUCTIBLE */

/* 可赋值：有 __is_assignable 时用内建；无内建时为"左操作数须为左值引用、
   referent 非 const、右操作数可隐式转换为 referent"的近似。

   **BUG-TT-003（C++98 语言边界，确认无法在 C++98 下完全消除）**：
   C++14 std 的 is_assignable 对"含 const 成员/引用成员的类"判假，依据是
   C++11 起隐式拷贝赋值运算符被**定义为 deleted**。C++98 没有 deleted 函数：
   隐式拷贝赋值运算符是"已声明、其定义在 odr-use 时才 ill-formed"，因此在
   未求值表达式 `declval<T&>() = declval<const T&>()` 里该表达式**合法**
   （C++98 语言语义），SFINAE 判真；要观测其 ill-formed 必须实例化定义，而
   那是 SFINAE 之外的硬错误（实测直接求值赋值语句才报 "can't use default
   assignment operator"）。实测 GCC 4.4.7 / 5.4 / 11.4 / 15、Clang 3.4 /
   14 / 18 / 22 上：C++98 模式的 __typeof__ 表达式 SFINAE 探针与内建
   __is_assignable 均返回 true——这是语言范围差异，不是实现可修的缺陷。
   因此：保留内建优先（本头若以 C++14 模式编译则语义精确）；C++98 交付口径
   下该差异由 README「已知差异」、本注释与
   tests/integration/type_traits/type_traits_cxx14_diff_test 的"已记录跨方言
   差异"清单（C++98 侧期望 true / C++14 std 参考 false）共同固化。
   无内建近似另有两处既有边界：类类型自定义 operator= 可接受不可转换类型的
   场景（假阴性）；右操作数按左值 declval 近似（C++98 无右值引用）。 */
#if defined(CXX14_TT_ASSIGNABLE)
template <typename T, typename U>
struct assign_impl : integral_constant<bool, __is_assignable(T, U)>
{
};
#else
/* 赋值可用性近似（无 __is_assignable 内建时）。
   原公式 `!is_const<referent> && is_convertible<U, referent>` 有两个问题
   （六机预验证 N1/N2 修复）：
     1) `&&` 不短路模板实例化：referent 为 const 时仍会实例化转换探针；
     2) 同型/派生赋值 → is_convertible 的按值探针需要 referent 的拷贝构造，
        其不可访问在 GCC 4.4.7/5.4 上是**硬错误**（本修复的直接触发点）。
   分派（先在 const referent 处分派、再按 referent 类别）：
     - referent 为 const → 恒假，不实例化转换探针；
     - referent 为类/联合：
         * GCC 5.x（CXX14_TT_CONSTRUCT_EXPR_SFINAE）：用赋值表达式
           `declval<T&>() = declval<U>()` 的 __typeof__ SFINAE 精确判定
           （私有/被约束禁用的 operator= 是替换失败，g++ 5.4 实测不硬错误）；
           抽象类无法以对象形态赋值，回退到 is_convertible 分派；
         * 其它编译器：同型/派生源乐观判真（避免把 pair 等容器判不可赋值
           造成假阴性；私有赋值的一元查询为假阳性，属 B 类近似）；不同型源
           保守判假（避免 pair<const K,V>& 这类“转换可构造但赋值被禁”的
           假阳性）；
     - referent 非类：is_convertible（标量/指针/引用转换与访问无关）。 */
/* 赋值表达式的源表达式类型：U 通常写成 `const T&` / `T&`，先剥引用再取
   带 cv 的对象 lvalue（`*(const T*)0`），不能直接 `*(U*)0`（指向引用的指针
   非法，会把所有类目标误判为不可赋值——实测 g++ 5.4）。 */
template <typename U>
struct assign_probe_source
{
	typedef typename remove_reference<U>::type type;
};

template <typename T, typename U>
struct assign_probe
#if defined(CXX14_TT_CONSTRUCT_EXPR_SFINAE)
{
	template <typename T2, typename U2>
	static char test(typename constructible1_expr_id<
	                     __typeof__(*(T2 *)0
	                                = *(typename assign_probe_source<U2>::type *)0)>::type *);

	template <typename T2, typename U2>
	static char (&test(...))[2];

	/* enum 常量：避免旧 g++ -O0 下 gtest const& 绑定 ::value 的 ODR 未定义引用。 */
	enum { value = ((sizeof(test<T, U>(0)) == 1) ? 1 : 0) };
};
#else
	: false_type
{
};
#endif

/* 类/联合 referent 的赋值近似：源同型/派生 → 拷贝赋值形态。 */
template <typename R, typename U,
          bool = is_class<R>::value || is_union<R>::value,
          bool = constructible1_same_source<R, U>::value>
struct assign_class_approx
	: constructible_ref_probe<U, typename remove_cv<R>::type>
{
};

template <typename R, typename U>
struct assign_class_approx<R, U, false, true>
#if defined(CXX14_TT_CONSTRUCT_EXPR_SFINAE)
	: assign_probe<R, U>
#else
	: true_type /* 乐观判真：见上方说明（B 类近似） */
#endif
{
};

#if defined(CXX14_TT_CONSTRUCT_EXPR_SFINAE)
/* 精确路径：类 referent 一律用赋值表达式探针（非类回退 is_convertible）。 */
template <typename R, typename U,
          bool = is_class<R>::value || is_union<R>::value>
struct assign_referent_approx
	: integral_constant<bool, is_convertible<U, R>::value>
{
};

template <typename R, typename U>
struct assign_referent_approx<R, U, true>
	: assign_probe<R, U>
{
};
#else
/* 非精确路径：见上。 */
template <typename R, typename U,
          bool = is_class<R>::value || is_union<R>::value>
struct assign_referent_approx
	: integral_constant<bool, is_convertible<U, R>::value>
{
};

template <typename R, typename U>
struct assign_referent_approx<R, U, true>
	: assign_class_approx<R, U>
{
};
#endif

template <typename R, typename U, bool = is_const<R>::value>
struct assign_referent_const : false_type
{
};

template <typename R, typename U>
struct assign_referent_const<R, U, false> : assign_referent_approx<R, U>
{
};

template <typename T, typename U, bool = is_reference<T>::value>
struct assign_impl : false_type
{
};

template <typename T, typename U>
struct assign_impl<T, U, true>
	: assign_referent_const<typename remove_reference<T>::type, U>
{
};
#endif

/* 平凡赋值 / 不抛赋值（无内建时恒 false：保守假阴性，不返回误导性 true）。 */
#if defined(CXX14_TT_TRIVIALLY_ASSIGNABLE)
template <typename T, typename U>
struct trivial_assign_impl : integral_constant<bool, __is_trivially_assignable(T, U)>
{
};
#else
template <typename T, typename U>
struct trivial_assign_impl : false_type
{
};
#endif

#if defined(CXX14_TT_NOTHROW_ASSIGNABLE)
template <typename T, typename U>
struct nothrow_assign_impl : integral_constant<bool, __is_nothrow_assignable(T, U)>
{
};
#else
template <typename T, typename U>
struct nothrow_assign_impl : false_type
{
};
#endif

/* ── trivial / 标准布局（无内建时保守近似）── */

#if defined(CXX14_TT_TRIVIAL)
template <typename T>
struct trivial_impl : integral_constant<bool, __is_trivial(T)>
{
};
#elif defined(CXX14_TT_CLASSIC)
/* 近似：POD ⇒ trivial（充分不必要；非 POD 的 trivial 类会误判 false）。 */
template <typename T>
struct trivial_impl : integral_constant<bool, __is_pod(T)>
{
};
#else
template <typename T>
struct trivial_impl : false_type
{
};
#endif

#if defined(CXX14_TT_TRIVIALLY_COPYABLE)
template <typename T>
struct trivially_copyable_impl : integral_constant<bool, __is_trivially_copyable(T)>
{
};
#elif defined(CXX14_TT_CLASSIC)
/* 近似：平凡拷贝构造 + 平凡拷贝赋值 + 平凡析构（C++98 无移动操作）。
   对 C++11 的“trivially copyable 但默认构造非平凡”类会误判 false。 */
template <typename T>
struct trivially_copyable_impl
	: integral_constant<bool, __has_trivial_copy(T) && __has_trivial_assign(T)
	                && __has_trivial_destructor(T)>
{
};
#else
template <typename T>
struct trivially_copyable_impl : false_type
{
};
#endif

#if defined(CXX14_TT_STANDARD_LAYOUT)
template <typename T>
struct standard_layout_impl : integral_constant<bool, __is_standard_layout(T)>
{
};
#elif defined(CXX14_TT_CLASSIC)
/* 近似：POD ⇒ standard-layout（充分不必要；非 POD 的 standard-layout 类会
   误判 false，例如用户提供了构造函数的普通布局类）。 */
template <typename T>
struct standard_layout_impl : integral_constant<bool, __is_pod(T)>
{
};
#else
template <typename T>
struct standard_layout_impl : false_type
{
};
#endif

/* ── 0~8 元定长分派原语 ── */

/* A-R5-TT-010：is_default_constructible 的 C++98「默认初始化」探针。
 *
 * 背景：GCC 的 `__is_constructible(T)` 内建在 `-std=c++98` 档按**值初始化**
 * 口径判定 —— `struct A { const int a; };` 判真；而 std C++14 的
 * is_default_constructible 语义是「变量定义 `T t;`（默认初始化）良构」→ 假，
 * C++98 语言本身也拒绝 `A x;`（uninitialized const member）。g++ 15.2 与
 * g++ 5.4 实测内建与 std 在该形态上不一致，故 GCC 档改用本探针
 * （平台层能力宏 CXX14_TT_DEFAULT_CONSTRUCT_PROBE）；Clang/MSVC 保持内建
 * （Clang 的 C++98 档对私有构造在替换期做访问检查会硬错误，探针不可用；
 * MSVC 恒为 C++14 语义，内建正确）。
 *
 * 探针组成（全部只在 sizeof 的不求值上下文使用，无运行期开销）：
 *   - construct_probe：`new X` 表示**默认初始化**（`new X()` 是值初始化、
 *     口径偏松，不可用）；良构时数组边界合法 → 返回 char（1 字节）；
 *   - dtor_probe：变量定义还要求析构可达（私有析构类判假）；
 *     `static_cast<X *>(0)->~X()` 对标量/类类型都合法（标量走伪析构调用）；
 *   - **两个探针的兜底重载都必须是模板**：调用形式是显式模板实参
 *     `construct_probe<X>(0)`，非模板重载不参与该调用，替换失败后若没有
 *     可行候选就退化为硬错误（g++ 15.2 实测）。
 *   - 先剥顶层 cv（`new const int` 非良构，而 std::is_default_constructible
 *     <const int> 为真）；数组按元素递归（int[3] 真、int[] 假、多维递归）；
 *     void/函数/引用类型由探针自然判假。
 *
 * 启用档位（平台层 CXX14_TT_DEFAULT_CONSTRUCT_PROBE）：
 *   - GCC 4.8+：访问检查参与替换失败（4.8.5 / 4.9.4 / 5.4 / 9.1.1 / 16.2
 *     `-std=c++98` 实测），启用探针；GCC 10+ 再与 __is_constructible 取交
 *     （见下方 construct_impl_0_dispatch）；
 *   - GCC 4.4.7：探针对私有默认构造/私有析构在替换期是**硬错误**（实机
 *     实测），不启用，保留旧近似；
 *   - Clang（3.4/3.8/22/23 实测）：私有构造同样会在替换期硬错误，不启用，
 *     保持内建/旧近似；MSVC 恒 C++14 语义，保持内建。
 *
 * 已知 B 边界（如实登记，不硬修）：
 *   - 隐式默认构造因**基类/成员不可默认构造**而非法时（如派生自仅带参构造
 *     基类的类、含私有构造成员的类），`sizeof(new X)` 在**不求值**上下文不
 *     报诊断 → 假阳性（GCC 4.8.5 / 5.4 / 16.2 实测）；
 *   - Clang 的 C++98 档保持内建：const 非类成员类的 C++98 值初始化口径假阳性
 *     仍在（clang 23 实测 1，std 0），属既有 B 类近似；
 *   - GCC 4.4–4.7 档保留旧近似：const/引用成员类假阳性仍在（B 类）。
 * 实测回归格见 tests/unit/type_traits/default_construct_test.cpp；GCC 探针档
 * 与 std C++14 逐格一致（除上述 B 边界）。 */

/* 定界数组探针：`sizeof(T)` 对不定界数组（int[]）非法 → 替换失败 → 假。 */
template <typename T>
struct is_bounded_array_probe
{
	template <typename U>
	static char test(char (*)[sizeof(U)]);

	template <typename U>
	static char (&test(...))[2];

	enum
	{
		value = ((sizeof(test<T>(0)) == 1) ? 1 : 0)
	};
};

template <typename T, bool = is_array<T>::value>
struct default_construct_probe_dispatch;

/* 主体：默认初始化 + 析构可达双探针。 */
template <typename T>
struct default_construct_probe
{
	typedef typename remove_cv<T>::type subject;

	template <typename U>
	static char construct_probe(int (*)[sizeof(new U)]);

	template <typename U>
	static char (&construct_probe(...))[2];

	template <typename U>
	static char dtor_probe(int (*)[sizeof((static_cast<U *>(0)->~U(), 0))]);

	template <typename U>
	static char (&dtor_probe(...))[2];

	enum
	{
		construct_ok = ((sizeof(construct_probe<subject>(0)) == 1) ? 1 : 0),
		dtor_ok = ((sizeof(dtor_probe<subject>(0)) == 1) ? 1 : 0),
		value = ((construct_ok && dtor_ok) ? 1 : 0)
	};
};

template <typename T>
struct default_construct_probe_dispatch<T, false> : default_construct_probe<T>
{
};

/* 数组：仅定界数组按元素递归；不定界数组恒假（std 口径）。 */
template <typename T, bool = is_bounded_array_probe<T>::value>
struct default_construct_array_dispatch : false_type
{
};

template <typename T>
struct default_construct_array_dispatch<T, true>
	: default_construct_probe_dispatch<typename remove_extent<T>::type>
{
};

template <typename T>
struct default_construct_probe_dispatch<T, true>
	: default_construct_array_dispatch<T>
{
};

template <typename T>
struct construct_impl_0_dispatch
#if defined(CXX14_TT_DEFAULT_CONSTRUCT_PROBE) \
	&& defined(CXX14_TT_CONSTRUCTIBLE)
	/* 同时有内建的档（GCC 10+）：内建在 C++98 档按值初始化口径**偏松**，
	   探针在「基类/成员不可默认构造」形态**偏松**（见 probe 注释的 B 边界）；
	   两者取交：任一判假即假，既修掉 const/引用成员的假阳性，又不把
	   「成员/基类不可默认构造」类重新判真。 */
	: integral_constant<bool,
	    __is_constructible(T) && default_construct_probe_dispatch<T>::value>
#elif defined(CXX14_TT_DEFAULT_CONSTRUCT_PROBE)
	: integral_constant<bool, default_construct_probe_dispatch<T>::value>
#elif defined(CXX14_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T)>
#else
	: default_constructible_approx<T>
#endif
{
};

template <typename T>
struct construct_impl_0 : construct_impl_0_dispatch<T>
{
};

template <typename T, typename A1>
struct construct_impl_1
#if defined(CXX14_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1)>
#else
	: constructible1_approx<T, A1>
#endif
{
};

template <typename T, typename A1, typename A2>
struct construct_impl_2
#if defined(CXX14_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3>
struct construct_impl_3
#if defined(CXX14_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct construct_impl_4
#if defined(CXX14_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct construct_impl_5
#if defined(CXX14_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4, A5)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct construct_impl_6
#if defined(CXX14_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4, A5, A6)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct construct_impl_7
#if defined(CXX14_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4, A5, A6, A7)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct construct_impl_8
#if defined(CXX14_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4, A5, A6, A7, A8)>
#else
	: false_type
#endif
{
};

template <typename T>
struct trivial_construct_impl_0
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE) \
	&& !defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE)
	: integral_constant<bool, __is_trivially_constructible(T)>
#else
	: trivial_default_ctor_impl<T>
#endif
{
};

/* 1 元平凡构造的非类/联合路径（BUG-TT-005）：GCC 5.x 的
   __is_trivially_constructible(T, A1) 对非类类型忽略实参、一律返回 1
   （实测 g++ 5.4：<void,int> / <int&,int> / <int[3],int> / <void(*)(),void(*)()>
   全为 1，C++14 std 均为 0）。非类类型的"可构造 ⇒ 平凡"（标量/枚举/指针/
   成员指针/引用的单参构造是一次平凡转换或引用绑定），故用构造可用性
   construct_impl_1 判定；void/函数/数组恒不可构造。类/联合继续用内建
   （g++ 5.4 对类类型实测正确）。 */
template <typename T, typename A1,
          bool = is_void<T>::value || is_function<T>::value
                 || is_array<T>::value>
struct trivial_construct_impl_1_nonclass : false_type
{
};

/* A-R5-TT-002：非类目标的「可构造 ⇒ 平凡」只有转换序列是**标准转换**时才
   成立。实参退化（去引用/去 cv）后是类/联合类型 ⇒ 构造标量目标必须经用户
   定义转换函数（如 `operator int()`），调用的是非平凡操作 ——
   std::is_trivially_constructible<int, HasOp> 为假，旧实现漏判该形态返回 1
   （假阳性）。union 源在无经典集内建的编译器上 is_union 恒假近似，但此时
   is_class 回退探针把 union 也判为类 → 仍被 is_class 拦住，不会漏判。 */
template <typename A1>
struct trivial_construct_1_standard_source
{
	typedef typename remove_cv<
	    typename remove_reference<A1>::type>::type source_type;

	enum
	{
		value = ((!is_class<source_type>::value
		          && !is_union<source_type>::value)
		             ? 1
		             : 0)
	};
};

template <typename T, typename A1>
struct trivial_construct_impl_1_nonclass<T, A1, false>
	: integral_constant<bool,
	    construct_impl_1<T, A1>::value
	        && trivial_construct_1_standard_source<A1>::value>
{
};

template <typename T, typename A1,
          bool = is_class<T>::value || is_union<T>::value>
struct trivial_construct_impl_1_dispatch
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1)>
#else
	: trivial_construct1_approx<T, A1>
#endif
{
};

/* 非类/联合路径与是否有 __is_trivially_constructible 内建无关：没有内建时
   旧近似（trivial_construct1_approx）只认拷贝形态，对非类类型恒假；这里让
   非类类型统一走"可构造即平凡"（对 GCC 4.4.7 也修正了一批假阴性）。 */
template <typename T, typename A1>
struct trivial_construct_impl_1_dispatch<T, A1, false>
	: trivial_construct_impl_1_nonclass<T, A1>
{
};

template <typename T, typename A1>
struct trivial_construct_impl_1 : trivial_construct_impl_1_dispatch<T, A1>
{
};

template <typename T, typename A1, typename A2>
struct trivial_construct_impl_2
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3>
struct trivial_construct_impl_3
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct trivial_construct_impl_4
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct trivial_construct_impl_5
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4, A5)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct trivial_construct_impl_6
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4, A5, A6)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct trivial_construct_impl_7
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4, A5, A6, A7)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct trivial_construct_impl_8
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4, A5, A6, A7, A8)>
#else
	: false_type
#endif
{
};

template <typename T>
struct nothrow_construct_impl_0
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T)>
#else
	: nothrow_default_ctor_impl<T>
#endif
{
};

template <typename T, typename A1>
struct nothrow_construct_impl_1
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1)>
#else
	: nothrow_construct1_approx<T, A1>
#endif
{
};

template <typename T, typename A1, typename A2>
struct nothrow_construct_impl_2
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3>
struct nothrow_construct_impl_3
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct nothrow_construct_impl_4
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct nothrow_construct_impl_5
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4, A5)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct nothrow_construct_impl_6
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4, A5, A6)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct nothrow_construct_impl_7
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4, A5, A6, A7)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct nothrow_construct_impl_8
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4, A5, A6, A7, A8)>
#else
	: false_type
#endif
{
};

/* 拷贝构造 / 拷贝赋值（复用 1 元分派原语；引用折叠见 copy_arg/lref_arg）。 */
template <typename T, bool = is_referenceable<T>::value>
struct copy_construct_impl : false_type
{
};

template <typename T>
struct copy_construct_impl<T, true>
	: construct_impl_1<T, typename copy_arg<T>::type>
{
};

template <typename T, bool = is_referenceable<T>::value>
struct copy_assign_impl : false_type
{
};

template <typename T>
struct copy_assign_impl<T, true>
	: assign_impl<typename lref_arg<T>::type, typename copy_arg<T>::type>
{
};

} // namespace detail

/* ────────────────────── 构造 / 赋值 / 析构可用性公开名 ────────────────────── */

template <typename T, typename A1 = detail::none, typename A2 = detail::none, typename A3 = detail::none, typename A4 = detail::none, typename A5 = detail::none, typename A6 = detail::none, typename A7 = detail::none, typename A8 = detail::none> struct is_constructible
	: detail::construct_impl_8<T, A1, A2, A3, A4, A5, A6, A7, A8>
{
};


template <typename T>
struct is_constructible<T, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_0<T>
{
};

template <typename T, typename A1>
struct is_constructible<T, A1, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_1<T, A1>
{
};

template <typename T, typename A1, typename A2>
struct is_constructible<T, A1, A2, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_2<T, A1, A2>
{
};

template <typename T, typename A1, typename A2, typename A3>
struct is_constructible<T, A1, A2, A3, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_3<T, A1, A2, A3>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct is_constructible<T, A1, A2, A3, A4, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_4<T, A1, A2, A3, A4>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_constructible<T, A1, A2, A3, A4, A5, detail::none, detail::none, detail::none>
	: detail::construct_impl_5<T, A1, A2, A3, A4, A5>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_constructible<T, A1, A2, A3, A4, A5, A6, detail::none, detail::none>
	: detail::construct_impl_6<T, A1, A2, A3, A4, A5, A6>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_constructible<T, A1, A2, A3, A4, A5, A6, A7, detail::none>
	: detail::construct_impl_7<T, A1, A2, A3, A4, A5, A6, A7>
{
};


/* is_default_constructible（B）：std 定义为 is_constructible<T>。
   精度同 is_constructible：有内建精确；无内建时假阴性见
   default_constructible_approx。 */
template <typename T>
struct is_default_constructible : is_constructible<T>
{
};

/* is_copy_constructible（B）：非可引用类型（void/函数）恒假；
   其余为 is_constructible<T, const T&>（引用 T 按折叠取 T 本身）。
   有 __is_constructible 时精确；无内建时为 is_convertible 近似（显式拷贝
   构造函数会假阴性；private 拷贝构造是硬错误——继承 is_convertible 的边界）。 */
template <typename T>
struct is_copy_constructible : detail::copy_construct_impl<T>
{
};

/* is_move_constructible（B，**C++98 的“移动即拷贝”约定**）：C++98 没有移动
   构造，移动操作退化为拷贝，故与 is_copy_constructible 同值（文档化差异）。 */
template <typename T>
struct is_move_constructible : is_copy_constructible<T>
{
};

/* is_assignable<T, U>（B）：T 为左操作数类型（std 语义，通常写引用形态）。
   有 __is_assignable 时用内建；无内建时近似为“T 是左值引用 + referent 非 const +
   U 可隐式转换为 referent”（假阴性：类类型自定义赋值运算符）。
   C++98 语言边界（BUG-TT-003）：含 const/引用成员的类按 C++98 语义判真、
   C++14 std 判假（C++11 的 deleted 隐式赋值在 C++98 中不可表达），详见
   detail::assign_impl 的说明。 */
template <typename T, typename U>
struct is_assignable : detail::assign_impl<T, U>
{
};

/* is_copy_assignable（B）：等价 is_assignable<T&, const T&>（引用折叠）。
   无内建时近似，见 assign_impl；含 const/引用成员的类受 BUG-TT-003 的
   C++98 语言边界影响（C++98 语义判真、C++14 std 判假）。 */
template <typename T>
struct is_copy_assignable : detail::copy_assign_impl<T>
{
};

/* is_move_assignable（B，移动即拷贝）：与 is_copy_assignable 同值。 */
template <typename T>
struct is_move_assignable : is_copy_assignable<T>
{
};

/* is_destructible（B）：void/函数类型恒假，引用/标量为真；**数组按元素递归**
   （已知界数组 ⇔ 元素可析构，未知界 int[] 为假——BUG-TT-004）；类类型有内建
   （Clang）时精确，GCC 无该内建时保守近似（仅平凡析构判真，非平凡公共析构类
   会误判 false——假阴性，文档化）。 */
template <typename T>
struct is_destructible : detail::destructible_impl<T>
{
};

/* ── trivially 族（B）── */

/* is_trivially_constructible<T, A...>（0~8 元）：有
   __is_trivially_constructible 时精确；无内建时只认 0 元（平凡默认构造）与
   1 元拷贝形态（`const T&`/`T&`），其余恒假（保守假阴性）。 */
template <typename T, typename A1 = detail::none, typename A2 = detail::none, typename A3 = detail::none, typename A4 = detail::none, typename A5 = detail::none, typename A6 = detail::none, typename A7 = detail::none, typename A8 = detail::none> struct is_trivially_constructible
	: detail::trivial_construct_impl_8<T, A1, A2, A3, A4, A5, A6, A7, A8>
{
};


template <typename T>
struct is_trivially_constructible<T, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::trivial_construct_impl_0<T>
{
};

template <typename T, typename A1>
struct is_trivially_constructible<T, A1, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::trivial_construct_impl_1<T, A1>
{
};

template <typename T, typename A1, typename A2>
struct is_trivially_constructible<T, A1, A2, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::trivial_construct_impl_2<T, A1, A2>
{
};

template <typename T, typename A1, typename A2, typename A3>
struct is_trivially_constructible<T, A1, A2, A3, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::trivial_construct_impl_3<T, A1, A2, A3>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct is_trivially_constructible<T, A1, A2, A3, A4, detail::none, detail::none, detail::none, detail::none>
	: detail::trivial_construct_impl_4<T, A1, A2, A3, A4>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_trivially_constructible<T, A1, A2, A3, A4, A5, detail::none, detail::none, detail::none>
	: detail::trivial_construct_impl_5<T, A1, A2, A3, A4, A5>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_trivially_constructible<T, A1, A2, A3, A4, A5, A6, detail::none, detail::none>
	: detail::trivial_construct_impl_6<T, A1, A2, A3, A4, A5, A6>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_trivially_constructible<T, A1, A2, A3, A4, A5, A6, A7, detail::none>
	: detail::trivial_construct_impl_7<T, A1, A2, A3, A4, A5, A6, A7>
{
};


/* is_trivially_default_constructible（B）= is_trivially_constructible<T>。 */
template <typename T>
struct is_trivially_default_constructible : is_trivially_constructible<T>
{
};

/* is_trivially_copy_constructible（B）：见 trivial_copy_ctor_impl 的近似边界。 */
template <typename T>
struct is_trivially_copy_constructible : detail::trivial_copy_ctor_impl<T>
{
};

/* is_trivially_move_constructible（B，移动即拷贝）：与
   is_trivially_copy_constructible 同值。 */
template <typename T>
struct is_trivially_move_constructible : is_trivially_copy_constructible<T>
{
};

/* is_trivially_assignable<T, U>（B）：有 __is_trivially_assignable 时精确；
   无内建时恒假（保守假阴性）。 */
template <typename T, typename U>
struct is_trivially_assignable : detail::trivial_assign_impl<T, U>
{
};

/* is_trivially_copy_assignable（B）= is_trivially_assignable<T&, const T&>
   （引用折叠）；无内建时用 __has_trivial_assign 近似。 */
template <typename T>
struct is_trivially_copy_assignable : detail::trivial_copy_assign_impl<T>
{
};

/* is_trivially_move_assignable（B，移动即拷贝）：与
   is_trivially_copy_assignable 同值。 */
template <typename T>
struct is_trivially_move_assignable : is_trivially_copy_assignable<T>
{
};

/* is_trivially_destructible（B）：见 trivial_dtor_impl 的近似边界。 */
template <typename T>
struct is_trivially_destructible : detail::trivial_dtor_impl<T>
{
};

/* is_trivial（B，C++11 定义 = 平凡默认构造 + 平凡拷贝/析构等）：有 __is_trivial
   精确；无内建时用 POD 近似（假阴性：非 POD 的 trivial 类）。
   注：C++11 的 is_trivial 是接口（非废弃名），D 类 has_trivial_* 不提供。 */
template <typename T>
struct is_trivial : detail::trivial_impl<T>
{
};

/* is_trivially_copyable（B，C++11 语义）：有 __is_trivially_copyable 精确；
   无内建时用“平凡拷贝构造 + 平凡拷贝赋值 + 平凡析构”近似。 */
template <typename T>
struct is_trivially_copyable : detail::trivially_copyable_impl<T>
{
};

/* is_standard_layout（B）：有 __is_standard_layout 精确；无内建时用 POD 近似
   （假阴性：非 POD 的 standard-layout 类）。 */
template <typename T>
struct is_standard_layout : detail::standard_layout_impl<T>
{
};

/* ────────────────────── nothrow 族（B）────────────────────── */

/* is_nothrow_constructible<T, A...>（0~8 元）：有
   __is_nothrow_constructible 时精确；否则用经典 __has_nothrow_* 覆盖 0 元与
   1 元拷贝形态，其余恒假（保守假阴性）。 */
template <typename T, typename A1 = detail::none, typename A2 = detail::none, typename A3 = detail::none, typename A4 = detail::none, typename A5 = detail::none, typename A6 = detail::none, typename A7 = detail::none, typename A8 = detail::none> struct is_nothrow_constructible
	: detail::nothrow_construct_impl_8<T, A1, A2, A3, A4, A5, A6, A7, A8>
{
};


template <typename T>
struct is_nothrow_constructible<T, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::nothrow_construct_impl_0<T>
{
};

template <typename T, typename A1>
struct is_nothrow_constructible<T, A1, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::nothrow_construct_impl_1<T, A1>
{
};

template <typename T, typename A1, typename A2>
struct is_nothrow_constructible<T, A1, A2, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::nothrow_construct_impl_2<T, A1, A2>
{
};

template <typename T, typename A1, typename A2, typename A3>
struct is_nothrow_constructible<T, A1, A2, A3, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::nothrow_construct_impl_3<T, A1, A2, A3>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct is_nothrow_constructible<T, A1, A2, A3, A4, detail::none, detail::none, detail::none, detail::none>
	: detail::nothrow_construct_impl_4<T, A1, A2, A3, A4>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_nothrow_constructible<T, A1, A2, A3, A4, A5, detail::none, detail::none, detail::none>
	: detail::nothrow_construct_impl_5<T, A1, A2, A3, A4, A5>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_nothrow_constructible<T, A1, A2, A3, A4, A5, A6, detail::none, detail::none>
	: detail::nothrow_construct_impl_6<T, A1, A2, A3, A4, A5, A6>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_nothrow_constructible<T, A1, A2, A3, A4, A5, A6, A7, detail::none>
	: detail::nothrow_construct_impl_7<T, A1, A2, A3, A4, A5, A6, A7>
{
};


/* is_nothrow_default_constructible（B）= is_nothrow_constructible<T>。 */
template <typename T>
struct is_nothrow_default_constructible : is_nothrow_constructible<T>
{
};

/* is_nothrow_copy_constructible（B）：见 nothrow_copy_ctor_impl 的近似边界。 */
template <typename T>
struct is_nothrow_copy_constructible : detail::nothrow_copy_ctor_impl<T>
{
};

/* is_nothrow_move_constructible（B）：C++98 无移动构造，「移动即拷贝」；
   C++11+ 消费方（本头也可被 -std=c++11/14 编译）必须用 T&& 形式判定，
   否则 move-only 类型（如 std::unique_ptr）会被误判为 false。 */
#if CXX14_LANG_VERSION >= 201103L
template <typename T>
struct is_nothrow_move_constructible : is_nothrow_constructible<T, T &&>
{
};
#else
template <typename T>
struct is_nothrow_move_constructible : is_nothrow_copy_constructible<T>
{
};
#endif

/* is_nothrow_assignable<T, U>（B）：有 __is_nothrow_assignable 时精确；
   无内建时恒假（保守假阴性）。 */
template <typename T, typename U>
struct is_nothrow_assignable : detail::nothrow_assign_impl<T, U>
{
};

/* is_nothrow_copy_assignable（B）：无内建时用 __has_nothrow_assign 近似。 */
template <typename T>
struct is_nothrow_copy_assignable : detail::nothrow_copy_assign_impl<T>
{
};

/* is_nothrow_move_assignable（B）：C++98 无移动赋值，「移动即拷贝」；
   C++11+ 消费方用 T&& 形式判定（move-only 类型不能误判）。 */
#if CXX14_LANG_VERSION >= 201103L
template <typename T>
struct is_nothrow_move_assignable : is_nothrow_assignable<T &, T &&>
{
};
#else
template <typename T>
struct is_nothrow_move_assignable : is_nothrow_copy_assignable<T>
{
};
#endif

/* is_nothrow_destructible（B）：见 nothrow_dtor_impl 的近似边界。 */
template <typename T>
struct is_nothrow_destructible : detail::nothrow_dtor_impl<T>
{
};

/* ─────────────────── underlying_type（B：依赖 __underlying_type）───────────────────
 *
 * std 语义：underlying_type<T>::type 是枚举 T 的底层整型；T 非枚举时无 type。
 * 精度：
 *   - 有 __underlying_type 内建（GCC 4.6+/Clang，
 *     CXX14_TT_UNDERLYING_TYPE）：精确；
 *   - 无内建（GCC 4.4）：**不提供 type**——C++98 标准手段无法取得枚举底层
 *     类型，伪造成 int 会误导（P3 诚实原则）；实例化 ::type 是编译错误 =
 *     诚实失败。负向测试 neg_type_traits_underlying_type.cpp 分别覆盖
 *     “非枚举必须失败”。
 */
#if defined(CXX14_TT_UNDERLYING_TYPE)
template <typename T>
struct underlying_type
{
	typedef __underlying_type(T) type;
};
#else
template <typename T>
struct underlying_type
{
};
#endif

/* ────────────────────── 对齐设施 ──────────────────────
 *
 * C++98 没有标准对齐设施。本组实现依赖三个编译器设施（GCC/Clang 扩展，
 * 非标准 C++98 手段；三端 GCC 4.4.7 / GCC 15.2 / Clang 22 实测零告警）：
 *   - __alignof__(T)：alignof 表达式；
 *   - __attribute__((aligned(N)))：给存储类型强制对齐；
 *   - 默认对齐取 __alignof__(long double)（实现的最严格标量对齐；与 GCC 6.4
 *     的默认（最大标量对齐）在常见平台一致，文档记为可配置差异）。
 *
 * 标准语义要求：alignment_of<T> 的 T 是完整对象类型（void/函数/不完整类型
 * 为硬错误，与 std 一致）；aligned_storage 的 Len > 0；aligned_union 的类型
 * 实参须为完整对象类型。
 */

template <typename T>
struct alignment_of : integral_constant< ::std::size_t, CXX14_ALIGNOF(T)>
{
};

/* void 及其 cv 形态（BUG-TT-009）：C++14 std 里 alignment_of<void> 是硬错误
   （libstdc++ 直接对 void 应用 alignof，实测 GCC 15/Clang 22 均报错）。旧实现
   经 __alignof__(void) 返回 1 并触发 -Wpointer-arith/-Wpedantic 告警；这里显式
   特化为"无 value"：实例化本身可完成、读取 ::value 时编译期报错（与
   underlying_type 无 type 的诚实失败口径一致），且不再对 void 展开
   CXX14_ALIGNOF（i386 的 ABI 探针结构体也无法容纳 void 成员）。 */
template <>
struct alignment_of<void>
{
};

template <>
struct alignment_of<const void>
{
};

template <>
struct alignment_of<volatile void>
{
};

template <>
struct alignment_of<const volatile void>
{
};

namespace detail
{
/* 构造“大小 >= Len、对齐为 Align”的 POD 存储。
   GCC 4.4.7 不接受依赖模板参数的 __attribute__((aligned(Align)))（"要求的对齐
   边界不是常量"），故按对齐档位做偏特化，每个特化用字面量对齐：
   支持 1/2/4/8/16/32/64/128/256（覆盖所有常见对象类型的对齐）；其它 Align
   值落入只声明不定义的主模板，实例化 ::type 时是编译错误（文档记录边界）。
   __attribute__((aligned(N))) 是编译器设施（GNU/Clang 扩展），非标准 C++98。 */
template < ::std::size_t Len, ::std::size_t Align>
struct aligned_storage_impl;

#define CXX14_DETAIL_ALIGNED_STORAGE_SPEC(ALIGN)                              \
template < ::std::size_t Len>                                                    \
struct aligned_storage_impl<Len, ALIGN>                                       \
{                                                                             \
	/* 标准要求 Len > 0；用负数组尺寸在编译期拒绝，报错落在本头内。 */          \
	typedef char _cxx14_size_check[(Len > 0) ? 1 : -1];                        \
	union type                                                                 \
	{                                                                          \
		unsigned char data[Len];                                               \
		struct CXX14_ALIGNAS(ALIGN) aligner                         \
		{                                                                      \
			char _cxx14_pad;                                                   \
		} helper;                                                              \
	};                                                                         \
};

CXX14_DETAIL_ALIGNED_STORAGE_SPEC(1)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(2)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(4)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(8)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(16)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(32)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(64)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(128)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(256)

#undef CXX14_DETAIL_ALIGNED_STORAGE_SPEC

template < ::std::size_t A, ::std::size_t B>
struct max_size : integral_constant< ::std::size_t, (A > B ? A : B)>
{
};
} // namespace detail

template < ::std::size_t Len, ::std::size_t Align = CXX14_ALIGNOF(long double)>
struct aligned_storage : detail::aligned_storage_impl<Len, Align>
{
};

/* ────────────────────── aligned_union（B 项：1~8 元定长）──────────────────────
 *
 * C++11 起为变参模板；C++98 用「哨兵 + 定长」模拟 1~8 元（与全库 0~8 变参上限
 * 一致；超过 8 元编译失败 = 诚实失败）。std 语义：
 *   size_value      = max(Len, sizeof(Ts)...)
 *   alignment_value = max(alignof(Ts)...)
 *   type            = 大小/对齐足够的 POD 存储（aligned_storage 的 1/2/4/8/16/
 *                     32/64/128/256 对齐桶限制同样适用）。
 * 尾随未使用实参（none 哨兵）按 0 计入 max，不影响结果；T1..T8 必须是完整
 * 对象类型（sizeof/alignof 对不完整类型是硬错误，与 std 一致）。
 * 0 元形态按标准要求至少 1 个类型：aligned_union<Len> 无 type（诚实失败）。
 */
namespace detail
{
template <typename T>
struct union_size_of : integral_constant< ::std::size_t, sizeof(T)>
{
};

template <>
struct union_size_of<none> : integral_constant< ::std::size_t, 0>
{
};

template <typename T>
struct union_align_of : integral_constant< ::std::size_t, CXX14_ALIGNOF(T)>
{
};

template <>
struct union_align_of<none> : integral_constant< ::std::size_t, 0>
{
};

/* 8 元 max 链（尾随 none 为 0，不改变 max 结果）。 */
template < ::std::size_t A, ::std::size_t B, ::std::size_t C, ::std::size_t D,
          ::std::size_t E, ::std::size_t F, ::std::size_t G, ::std::size_t H>
struct max8
	: integral_constant<
		  ::std::size_t,
		  max_size<
			  max_size<
				  max_size<
					  max_size<max_size<max_size<max_size<A, B>::value, C>::value,
					           D>::value,
				           E>::value,
				  F>::value,
			  G>::value,
		  H>::value>
{
};
} // namespace detail

template < ::std::size_t Len, typename T1 = detail::none,
          typename T2 = detail::none, typename T3 = detail::none,
          typename T4 = detail::none, typename T5 = detail::none,
          typename T6 = detail::none, typename T7 = detail::none,
          typename T8 = detail::none>
struct aligned_union
{
	static const ::std::size_t size_value =
		detail::max_size<
			detail::max8<Len, detail::union_size_of<T1>::value,
			             detail::union_size_of<T2>::value,
			             detail::union_size_of<T3>::value,
			             detail::union_size_of<T4>::value,
			             detail::union_size_of<T5>::value,
			             detail::union_size_of<T6>::value,
			             detail::union_size_of<T7>::value>::value,
			detail::union_size_of<T8>::value>::value;
	static const ::std::size_t alignment_value =
		detail::max8<detail::union_align_of<T1>::value,
		             detail::union_align_of<T2>::value,
		             detail::union_align_of<T3>::value,
		             detail::union_align_of<T4>::value,
		             detail::union_align_of<T5>::value,
		             detail::union_align_of<T6>::value,
		             detail::union_align_of<T7>::value,
		             detail::union_align_of<T8>::value>::value;
	typedef typename aligned_storage<size_value, alignment_value>::type type;
};

/* 0 元形态（std 要求至少 1 个类型）：只声明不定义，实例化 ::type 是诚实失败。 */
template < ::std::size_t Len>
struct aligned_union<Len, detail::none, detail::none, detail::none,
                     detail::none, detail::none, detail::none, detail::none,
                     detail::none>;

/* ────────────────────── C / D 类：不提供（合规清理，2026-12）──────────────────────
 *
 * 依据 docs/cxx14模拟-01-类型萃取.md §3–§4：
 *
 * C 类（不可诚实模拟，**不提供**；本轮删除原近似实现）：
 *   - 23 个 `_t` 别名模板：C++98 无 alias template（代表负向：
 *     neg_type_traits_decay_t.cpp / _enable_if_t / _remove_cv_t 等）；
 *   - is_null_pointer：C++98 无 nullptr_t，恒 false 属误导（原实现已删；
 *     neg_type_traits_is_null_pointer.cpp）；
 *   - is_final：C++98 无 final 语义，无法判定（原恒 false 近似已删；
 *     neg_type_traits_is_final.cpp）；
 *   - 编译期求值型 trait（constexpr 语义）：C++98 只有运行时一致；本头的
 *     integral_constant 用 static const / 枚举给编译期常量，但**不承诺**
 *     constexpr 求值语义（例如不能保证在常量表达式上下文中与 C++14 等价）。
 *
 * D 类（C++11/14 之后被废弃/移除，P6 不模拟；本模块从未提供）：
 *   - is_pod（C++20 废弃）、is_literal_type（C++17 废弃/C++20 移除）、
 *     result_of（C++17 废弃/C++20 移除）、has_trivial_* 族（C++17 废弃）
 *     —— 负向测试 neg_type_traits_is_pod.cpp / _is_literal_type.cpp /
 *     _result_of.cpp / _has_trivial_*.cpp 固化「不提供」。
 * 说明：内部实现仍使用编译器内建 __is_pod 做 B 类近似（内建不是公开接口名，
 * 不在 D 类禁令内）；公开面不出现 is_pod。
 */

} // namespace cxx14

/* ──────────────────────── 编译期静态断言 ────────────────────────
 *
 * 用法：CXX14_STATIC_ASSERT((cond), tag);
 *   - cond 为 false 时：detail::static_assertion<false> 是不完整类型，
 *     取 ::type 触发编译错误；
 *   - cond 为 true 时：定义 typedef，并加 __attribute__((unused)) 压住
 *     -Wunused-local-typedefs（函数作用域内使用也不告警）；
 *   - 用数组尺寸 1 而非负尺寸，避免 -Wvla / 负数组尺寸诊断噪声；
 *   - tag 是标识符片段，与 __LINE__ 拼接以避免同一作用域重名；
 *   - cond 含逗号（模板实参）时用括号包一层，例如
 *     CXX14_STATIC_ASSERT((is_same<int, int>::value), tag);
 */
#if CXX14_COMPILER_GNU || CXX14_COMPILER_CLANG || CXX14_COMPILER_MSVC
#define CXX14_DETAIL_UNUSED CXX14_ATTRIBUTE_UNUSED
#else
#define CXX14_DETAIL_UNUSED
#endif

namespace cxx14
{
namespace detail
{
template <bool B>
struct static_assertion;

template <>
struct static_assertion<true>
{
	typedef char type;
};
} // namespace detail
} // namespace cxx14

#define CXX14_STATIC_ASSERT(cond, tag)                                       \
	typedef ::cxx14::detail::static_assertion<(bool)(cond)>::type           \
		CXX14_DETAIL_PP_CAT(tag, CXX14_DETAIL_PP_CAT(_, __LINE__))          \
			CXX14_DETAIL_UNUSED

// 依赖上下文版本：条件依赖模板参数（类模板内部）时，类型名是依赖名，
// C++98 要求加 typename。非依赖上下文请用 CXX14_STATIC_ASSERT。
#define CXX14_STATIC_ASSERT_DEPENDENT(cond, tag)                             \
	typedef typename ::cxx14::detail::static_assertion<(bool)(cond)>::type  \
		CXX14_DETAIL_PP_CAT(tag, CXX14_DETAIL_PP_CAT(_, __LINE__))          \
			CXX14_DETAIL_UNUSED

// ---------------------------------------------------------------------------
// 内部宏清理（F7）：只清「仅在本头内展开」的宏；CXX14_DETAIL_UNUSED /
// CXX14_STATIC_ASSERT* 会被其它模块头在展开点使用，保留。
// CXX14_DETAIL_PP_CAT 由 detail/variadic_pp.hpp 提供（P22/D12），在本头不再定义。
// 其余跨头内部宏统一收敛到 CXX14_DETAIL_ 前缀（见 cxx14.hpp 的宏纪律说明）。
// ---------------------------------------------------------------------------
#undef CXX14_DETAIL_ALIGNED_STORAGE_SPEC
/* 本头已不再需要 CXX14_DETAIL_LONG_LONG_PUSH/POP（long long 拼写全部下沉到
 * platform::compiler 别名，BUG-TT-012）；平台层的宏仍保留给其它业务头。 */

#endif // CXX14_TYPE_TRAITS_HPP
