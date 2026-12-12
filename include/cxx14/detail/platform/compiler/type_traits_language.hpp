#ifndef CXX14_DETAIL_PLATFORM_COMPILER_TYPE_TRAITS_LANGUAGE_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_TYPE_TRAITS_LANGUAGE_HPP 1

// cxx14/detail/platform/compiler/type_traits_language.hpp —— 类型萃取的标准版本探测
//
// 政策例外（用户裁决 A1/A2/A3/A4/B5）：**只有** type_traits 的 platform 层允许
// 做语言**标准版本分支**（标准版本：C++98 / C++11 / C++14 …）；其它模块/层面继续
// 「纯 C++98、零语言标准分支」。本文件是仓库里唯一允许出现 `__cplusplus` /
// `_MSVC_LANG` 的库头（platform_guard R5 的 `tt_language` owner zone 精确到本路径）。
// 业务头只使用这里归一化出的 CXX14_TT_* 能力宏，不写标准版本守卫。
//
// 输出（全部 0/1 或声明修饰，始终定义）：
//   CXX14_TT_CXX11               当前标准版本是否为 C++11 或更高（0/1）
//   CXX14_TT_CXX11_EXPR_PROBE    该档是否使用 C++11 表达式探针（0/1；仅 A3
//                                析构族：无析构内建、但 decltype/noexcept 表达式
//                                SFINAE 可用的档位，即 GCC 4.7+ 的标准模式）
//   CXX14_TT_CXX11_CONSTEXPR     B5：C++11+ 展开 constexpr，C++98 展开为空
//
// 标准版本判定口径：
//   - MSVC 在未加 /Zc:__cplusplus 时 __cplusplus 恒为 199711L，故优先用
//     _MSVC_LANG（VS2015 Update 3+ 提供）；再按编译器族兜底：VS2015+ 没有
//     /std:c++98 档，语言模式恒为 C++14，按 C++11+ 处理；
//   - 其它编译器按 __cplusplus。
//
// 说明：本文件只做「标准版本事实」探测，不改变任何 C++98 档的语法与语义；C++98
// 档下三个宏分别展开为 0/0/空，type_traits 头的非守卫代码与改造前逐字相同。

#include <cxx14/detail/platform/compiler/version.hpp>

/* ── CXX14_TT_CXX11：当前标准版本是否 C++11+ ── */
#if defined(_MSVC_LANG)
# if _MSVC_LANG >= 201103L
#  define CXX14_TT_CXX11 1
# else
#  define CXX14_TT_CXX11 0
# endif
#elif CXX14_COMPILER_MSVC
/* VS2015+（_MSC_VER >= 1900）没有 /std:c++98：语言模式恒为 C++14 语义。 */
# define CXX14_TT_CXX11 1
#elif defined(__cplusplus) && __cplusplus >= 201103L
# define CXX14_TT_CXX11 1
#else
# define CXX14_TT_CXX11 0
#endif

/* ── CXX14_TT_CXX11_EXPR_PROBE：A3 析构族的 C++11 表达式探针选择 ──
 *
 * 析构族精度来源分档：Clang/MSVC 有 __is_destructible/__is_nothrow_destructible
 * 内建（CXX14_TT_DESTRUCTIBLE/_NOTHROW_DESTRUCTIBLE）→ 内建路径，不需要表达式
 * 探针；GCC 没有这两个关键字（实测 GCC 15 __has_builtin 诚实返回 0）→ 标准模式
 * 下用 `decltype/noexcept(declval<T&>().~T())` 表达式探针精确判定。
 *
 * 因此本宏表示「该档启用 C++11 表达式探针」：
 *   - GCC 4.7+ 的标准模式 = 1（4.4–4.6 的 C++0x 预览档表达式 SFINAE 不可靠，
 *     回退 C++98 近似并登记边界）；
 *   - Clang/MSVC = 0（有析构内建，内建优先；同时避免为不需要的档位引入
 *     MSVC `noexcept(...)` 运算符依赖）；
 *   - C++98 档 = 0（没有 decltype/noexcept）。 */
#if CXX14_TT_CXX11 && CXX14_COMPILER_GNU && !CXX14_COMPILER_CLANG \
    && CXX14_COMPILER_VERSION >= 4007
# define CXX14_TT_CXX11_EXPR_PROBE 1
#else
# define CXX14_TT_CXX11_EXPR_PROBE 0
#endif

/* ── CXX14_TT_CXX11_CONSTEXPR：B5 integral_constant 成员修饰 ──
 *
 * C++11+ 档展开为 constexpr（operator()/转换运算符进入常量表达式）；
 * C++98 档展开为空——C++98 没有 constexpr 关键字，宏不留任何 token，
 * integral_constant 的 C++98 语法/语义与改造前逐字相同。 */
#if CXX14_TT_CXX11
# define CXX14_TT_CXX11_CONSTEXPR constexpr
#else
# define CXX14_TT_CXX11_CONSTEXPR
#endif

/* ── CXX14_TT_COMMON_TYPE_ENUM_EXTRA_DIAG：common_type 的 GCC -Wextra 诊断窗 ──
 *
 * common_type 2 元实现用 `false ? declval<A>() : declval<B>()` 取条件表达式类型；
 * 当一操作数为枚举、另一为非枚举时，GCC（>= 4.6）在 -Wextra 下告警
 * "enumerated and non-enumerated type in conditional expression"，项目严格档
 * （-Werror）会让任意实例化 common_type<枚举, 算术> 的用户 TU 编译失败
 * （round2 BUG-TT-R2-001，GCC 16.2 实测 C++98/C++14 两档均复现；Clang/MSVC 无此告警）。
 * 该告警无独立 -W 开关（只能按 -Wextra 名抑制），且诊断 pragma 只对**定义处**
 * 生效（实例化点再开窗口无效）；故 type_traits.hpp 在定义该 typedef 处开一个最小
 * push/ignored/pop 窗口。GCC 4.4/4.5 不支持 diagnostic push/pop，且实测无该告警，
 * 故这些档宏为 0（不展开任何 pragma）。 */
#if CXX14_COMPILER_GNU && CXX14_COMPILER_GNU_AT_LEAST_4006
# define CXX14_TT_COMMON_TYPE_ENUM_EXTRA_DIAG 1
#else
# define CXX14_TT_COMMON_TYPE_ENUM_EXTRA_DIAG 0
#endif

#endif // CXX14_DETAIL_PLATFORM_COMPILER_TYPE_TRAITS_LANGUAGE_HPP
