// cxx14/detail/platform/support/ext_shim_variadic.hpp —— 变参宏兼容层（系统头，隔离 -pedantic 告警）
//
// GCC 6.4 的 bits/shared_ptr*.h 保留着 __glibcxx_function_requires(...) 调用
// （libstdc++ 的「概念检查」，release 构建下展开为空）；实参里含逗号，只能用
// 可变参数宏吃掉整个实参列表。
// -std=c++98 -pedantic 会对变参宏定义本身告警（-Wvariadic-macros）；GCC 4.4
// 不支持 #pragma GCC diagnostic，故用 #pragma GCC system_header 把本文件剩余
// 内容当系统头。本文件刻意零 #include，标记不会外溢。
// 用法：由 ext_shim.hpp 在 #pragma push_macro 之后包含，ext_shim_end.hpp 用
// pop_macro 还原宿主定义。**故意没有 include guard**：每个「拥有者」头都要
// 重新 undef/定义一次，不能沿用首次包含留下的状态。

#include <cxx14/detail/platform/compiler/compiler.hpp>

/* GCC 4.4/4.5 的 _Pragma("GCC system_header") 不生效，且 4.4 不支持 diagnostic
   push/ignored；只有文件内直接写的 #pragma GCC system_header 才能把本文件剩余
   内容当系统头。GCC 4.6+/Clang/MSVC 走 CXX14_SYSTEM_HEADER。 */
#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION < 4006
# pragma GCC system_header
#else
CXX14_SYSTEM_HEADER
#endif

// GCC 的「概念检查」在标准库里是空宏；这里保持与 libstdc++ release 构建一致。
#undef __glibcxx_function_requires
# define __glibcxx_function_requires(...)
