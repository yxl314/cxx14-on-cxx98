#ifndef _CXX14_DETAIL_PLATFORM_COMPILER_TYPES_HPP
#define _CXX14_DETAIL_PLATFORM_COMPILER_TYPES_HPP 1

// ===========================================================================
// cxx14/detail/platform/compiler/types.hpp —— C++98 扩展类型设施（P6b 新增）
//
// 平台层差异优化方案 P6b：把「long long / 定宽整型等编译器扩展类型的方言」
// 收进 compiler 轴。业务头不再按 __GNUC__/__clang__ 自行分档，只消费本头给
// 出的归一化设施。
//
//   CXX14_LONG_LONG_DIAG_PUSH/POP  long long 的 -pedantic 告警抑制作用域
//                                  （GCC>=4.6 / Clang 有 diagnostic push；
//                                    GCC4.4 只有 __extension__，宏退化为空）
//   CXX14_DETAIL_LONG_LONG_PUSH/POP  历史兼容名（= 上两者，type_traits 使用）
//   cxx14::detail::platform::compiler::long_long / unsigned_long_long
//                                  带 __extension__ 抑制的 64 位有/无符号整型
//                                  （各后端按需 typedef 引用；P22/D5 收敛点）
//
// 本目录是 compiler 轴后端：允许读编译器原始宏/扩展拼写；业务头与 select/
// 不得模仿（P6a platform_guard 约束）。
// ===========================================================================

#include <cxx14/detail/platform/compiler/version.hpp>

/* BUG-TT-011a 回退档：GCC 4.4/4.5 不支持 #pragma GCC diagnostic 的
 * push/ignored "-Wlong-long"（实测 GCC 4.4.7：诊断名未知、告警照旧），
 * 但支持文件内**直接写**的 #pragma GCC system_header（_Pragma 形式在 4.4.7
 * 不生效，见 BUG-TT-011 根因）。该档只把本头当系统头；GCC 4.6+ 走下面的
 * 精确 push/ignored/pop 区段。 */
#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION < 4006
# pragma GCC system_header
#endif

/* long long 族的 -pedantic 告警抑制：与编译器/版本相关（三端 + honor 主机
 * GCC 13.3 实测）：
 *   - GCC 4.4.7：__extension__ 可抑制，但不支持 diagnostic push/pop；
 *   - GCC 13.3：__extension__ **不**抑制，必须 diagnostic ignored "-Wlong-long"；
 *   - Clang 22：告警名是 -Wc++11-long-long，需要 clang 专属 pragma。
 * 统一用「guarded pragma + __extension__」：GCC4.4 只靠 __extension__，
 * GCC4.6+/Clang 用 push/ignored/pop 把告警限定在 long long 表区段内。 */
#if CXX14_COMPILER_CLANG
# define CXX14_LONG_LONG_DIAG_PUSH                                            \
	_Pragma("clang diagnostic push")                                          \
		_Pragma("clang diagnostic ignored \"-Wc++11-long-long\"")
# define CXX14_LONG_LONG_DIAG_POP _Pragma("clang diagnostic pop")
#elif CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION >= 4006
# define CXX14_LONG_LONG_DIAG_PUSH                                            \
	_Pragma("GCC diagnostic push")                                            \
		_Pragma("GCC diagnostic ignored \"-Wlong-long\"")
# define CXX14_LONG_LONG_DIAG_POP _Pragma("GCC diagnostic pop")
#else
# define CXX14_LONG_LONG_DIAG_PUSH
# define CXX14_LONG_LONG_DIAG_POP
#endif

/* 历史兼容名（type_traits 与部分业务头使用）。 */
#define CXX14_DETAIL_LONG_LONG_PUSH CXX14_LONG_LONG_DIAG_PUSH
#define CXX14_DETAIL_LONG_LONG_POP CXX14_LONG_LONG_DIAG_POP

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace compiler
{

/* C++98 无 ISO long long 拼写；GCC/Clang 以扩展形式提供，MSVC 原生支持。
 * __extension__ 只在 GNU 族展开（MSVC 无该关键字）。 */
#if CXX14_COMPILER_MSVC
typedef long long long_long;
typedef unsigned long long unsigned_long_long;
#else
/* BUG-TT-011a：GCC ≤11.4 的 __extension__ 对 -pedantic 的 -Wlong-long
 * **不生效**（GCC 15/Clang 才生效），必须用 diagnostic push/ignored/pop
 * 包住表区段；GCC 4.4/4.5 无 diagnostic pragma，由上面的 system_header
 * 回退档覆盖。 */
CXX14_LONG_LONG_DIAG_PUSH
__extension__ typedef long long long_long;
__extension__ typedef unsigned long long unsigned_long_long;
CXX14_LONG_LONG_DIAG_POP
#endif

} // namespace compiler
} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // _CXX14_DETAIL_PLATFORM_COMPILER_TYPES_HPP
