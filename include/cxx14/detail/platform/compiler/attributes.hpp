#ifndef CXX14_DETAIL_PLATFORM_COMPILER_ATTRIBUTES_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_ATTRIBUTES_HPP 1

// cxx14/detail/platform/compiler/attributes.hpp —— 声明/类型属性与语法扩展
//
// GNU 属性语法在 MSVC 上的等价物集中在本文件（GNU 无等价的属性在 MSVC 展开为空；
// __typeof__ → decltype、_Pragma → __pragma）。
//
// 位置约定（每个宏只有一种合法位置，调用点按此摆放）：CXX14_ALIGNAS(n) 放
// struct/class/union 关键字之后、名字之前；CXX14_ALIGNED_TYPE(T, n) 是
// 「typedef 定义里的类型说明」；CXX14_NORETURN / CXX14_FORCE_INLINE
// 是声明说明符前缀；CXX14_PURE / CXX14_ATTRIBUTE_UNUSED /
// CXX14_ATTRIBUTE_MAY_ALIAS 是声明尾部；CXX14_ALIGNOF 是表达式、
// CXX14_TYPEOF 是类型/表达式推导；CXX14_SYSTEM_HEADER 独占文件顶部一行。
// 只保留有消费点的设施（死宏由 platform_guard R8 拦截）。
//
// 业务头纪律：不允许新增裸 __attribute__ / __declspec / _MSC_VER；一律使用本文件
// 的 CXX14_* 宏。本目录是 compiler 轴后端：允许 GNU/MSVC 属性拼写与编译器原始宏。

#include <cxx14/detail/platform/detect.hpp>

/* ---------------------------------------------------------------------------
 * 1. 声明/类型属性
 * ------------------------------------------------------------------------- */
#if CXX14_COMPILER_MSVC

# define CXX14_ALIGNAS(n) __declspec(align(n))
# define CXX14_ALIGNOF(T) __alignof(T)
# define CXX14_NORETURN __declspec(noreturn)
# define CXX14_FORCE_INLINE __forceinline
# define CXX14_ATTRIBUTE_UNUSED
# define CXX14_ATTRIBUTE_MAY_ALIAS
# define CXX14_PURE

#else /* GNU / Clang（以及其它支持 GNU 属性语法的后端） */

# define CXX14_ALIGNAS(n) __attribute__((aligned(n)))

/* C++98 无 alignof，GNU/Clang 的 `__alignof__` 在 **C++98 模式**返回
 * “首选对齐”（preferred alignment）：i386 SysV 上 double / long long 等 8
 * 字节标量的首选对齐是 8，而 C++11 alignof / ABI 布局对齐是 4（-m32 下
 * cxx14::alignment_of<double>=8 vs std=4）。用“char 前缀 + T 成员”的探针结构体
 * 反推 ABI 布局对齐：成员偏移 == alignof(T)，结构体自身对齐 == max(1, alignof(T))
 * == alignof(T)。该式由编译器实际布局决定，-malign-double、显式 aligned 属性、
 * i386 Windows ABI（double 对齐 8）等目标差异自动正确；同一表达式在 GCC/Clang
 * 各版本上均为常量表达式。
 * 仅在 32 位 x86（__i386__）启用；64 位目标 `__alignof__` 与 alignof 一致，
 * 保持原展开不变（最小影响面）。MSVC 分支的 __alignof(T) 已返回 ABI 对齐。 */
#if defined(__i386__)
namespace cxx14
{
namespace detail
{
namespace platform
{
namespace compiler
{
template <typename T>
struct alignof_abi
{
	struct probe
	{
		char __cxx14_alignof_pad;
		T __cxx14_alignof_value;
	};
	enum { value = __alignof__(probe) };
};
} // namespace compiler
} // namespace platform
} // namespace detail
} // namespace cxx14

/* 枚举常量显式转无符号整型：避免在条件表达式里与 sizeof 的 size_t 混用时
 * 触发 -Wextra“enumerated and non-enumerated type in conditional expression”
 * （atomic.hpp 的 _S_alignment 直接用 CXX14_ALIGNOF 参与三元条件）。 */
# define CXX14_ALIGNOF(T)                                                     \
	(static_cast<unsigned long>(                                          \
		::cxx14::detail::platform::compiler::alignof_abi<T>::value))
#else
# define CXX14_ALIGNOF(T) __alignof__(T)
#endif

# define CXX14_NORETURN __attribute__((noreturn))
# define CXX14_FORCE_INLINE inline __attribute__((always_inline))
# define CXX14_ATTRIBUTE_UNUSED __attribute__((unused))
# define CXX14_ATTRIBUTE_MAY_ALIAS __attribute__((__may_alias__))
# define CXX14_PURE __attribute__((pure))

#endif

/* 「带对齐承诺的类型」：typedef 定义位置使用，例如
 *     typedef CXX14_ALIGNED_TYPE(T, sizeof(T)) _Aligned;
 * 让该类型的指针携带 >= n 的对齐信息。用途：__atomic_* 内建的
 * -Watomic-alignment 依据**指针实参的类型对齐**判定，经 `T*` 形参转发
 * 会丢掉存储对象的 aligned 属性（ILP32 上 8 字节原子存储已是 8 对齐的
 * 事实无法表达）；用本宏在转发点重新声明该承诺。GNU/Clang 支持 typedef
 * 上的 aligned 属性；MSVC 无该告警、也不需要（32 位 x86 的 long long
 * 本就 8 对齐），展开为原类型。 */
#if CXX14_COMPILER_MSVC
# define CXX14_ALIGNED_TYPE(T, n) T
#else
# define CXX14_ALIGNED_TYPE(T, n) T __attribute__((aligned(n)))
#endif

/* ---------------------------------------------------------------------------
 * 1b. MSVC /W4 实例化点告警窗口（归一化，非 MSVC 展开为空）
 * ------------------------------------------------------------------------- */
/* MSVC /W4 会对「库头里定义的模板」产生一批**实例化点/异常规范**专有
 * 告警（C4702 不可达代码、C4244 同型转换、C4121 联合体成员对齐、
 * C4290 忽略异常规范）；这些站点在 GCC/Clang 下无对应告警，且多为
 * MSVC 的模板实例化产物而非库代码缺陷。业务头按「库头不产生 MSVC
 * 告警」边界，在头文件作用域内 push + 定点 disable + pop（非 MSVC
 * 展开为空，不引入平台分支）。 */
#if CXX14_COMPILER_MSVC
# define CXX14_DIAGNOSTIC_PUSH_MSVC() __pragma(warning(push))
# define CXX14_DIAGNOSTIC_POP_MSVC() __pragma(warning(pop))
# define CXX14_DIAGNOSTIC_IGNORE_MSVC(n) __pragma(warning(disable : n))
#else
# define CXX14_DIAGNOSTIC_PUSH_MSVC()
# define CXX14_DIAGNOSTIC_POP_MSVC()
# define CXX14_DIAGNOSTIC_IGNORE_MSVC(n)
#endif

/* ---------------------------------------------------------------------------
 * 2. 类型推导
 * ------------------------------------------------------------------------- */
/* typeof：C++98 无标准写法；GNU 用 __typeof__，MSVC 走 C++11 decltype
 * （MSVC 的 C++14 模式 /std:c++14 一定可用）。表达式/类型实参均可。 */
#if CXX14_COMPILER_MSVC
# define CXX14_TYPEOF(x) decltype(x)
#else
# define CXX14_TYPEOF(x) __typeof__(x)
#endif

/* ---------------------------------------------------------------------------
 * 3. system_header 封装
 * ------------------------------------------------------------------------- */
/* 把本文件剩余内容当系统头处理（只抑制告警，不改语义）。
 * GCC/Clang 支持 "#pragma GCC system_header"；MSVC 无等价物，退化为空。
 * 用法：文件顶部独占一行写 CXX14_SYSTEM_HEADER（宏展开为 pragma 算子）。 */
#if CXX14_COMPILER_MSVC
# define CXX14_SYSTEM_HEADER
#else
# define CXX14_SYSTEM_HEADER _Pragma("GCC system_header")
#endif

#endif // CXX14_DETAIL_PLATFORM_COMPILER_ATTRIBUTES_HPP
