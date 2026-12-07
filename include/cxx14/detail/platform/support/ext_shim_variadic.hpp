// ===========================================================================
// cxx14/detail/platform/support/ext_shim_variadic.hpp —— 变参宏兼容层（系统头，隔离 -pedantic 告警）
//
// 背景
//   GCC 6.4 的 bits/shared_ptr*.h 里保留着 __glibcxx_function_requires(...)
//   调用（libstdc++ 的「概念检查」，release 构建下展开为空）。实参里含逗号
//   （如 _ConvertibleConcept<_Tp1*, _Tp*>），所以只能用可变参数宏吃掉整个
//   实参列表。
//
// 为什么单独成文件
//   -std=c++98 -pedantic 会对变参宏**定义**本身告警（-Wvariadic-macros：
//   "anonymous variadic macros were introduced in C99"）。
//   GCC 4.6+ / Clang 可以用 #pragma GCC diagnostic push/ignored 在定义处
//   屏蔽；但 GCC 4.4（CentOS 6 自带）根本不支持 #pragma GCC diagnostic
//   （实测：ignored 被当作未知 pragma，告警照旧）。
//   GCC 与 Clang 都支持 #pragma GCC system_header：它把「本文件剩余内容」
//   当作系统头处理，系统头里的告警默认不报。本文件刻意不含任何 #include，
//   所以该标记不会外溢到其它头（含本文件的 ext_shim.hpp 自身不受影响）。
//
// 用法
//   由 <cxx14/detail/platform/support/ext_shim.hpp> 在 #pragma push_macro 之后包含；配套的
//   <cxx14/detail/platform/support/ext_shim_end.hpp> 用 pop_macro 还原宿主的定义。
//   **故意没有 include guard**：每个「拥有者」头都要重新 undef/定义一次
//   （与 ext_shim.hpp 的宏段一致），不能沿用首次包含留下的状态。
// ===========================================================================

#include <cxx14/detail/platform/compiler/compiler.hpp>

/* BUG-TT-011b：GCC 4.4/4.5 的 _Pragma("GCC system_header") 不生效（实测
 * GCC 4.4.7 仍报 -Wvariadic-macros），且 4.4 不支持 diagnostic push/ignored；
 * 只有文件内直接写的 #pragma GCC system_header 才能把本文件剩余内容当系统头。
 * GCC 4.6+/Clang/MSVC 继续走 CXX14_SYSTEM_HEADER。 */
#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION < 4006
# pragma GCC system_header
#else
CXX14_SYSTEM_HEADER
#endif

// GCC 的「概念检查」在标准库里是空宏；这里保持与 libstdc++ release 构建一致。
#undef __glibcxx_function_requires
# define __glibcxx_function_requires(...)
