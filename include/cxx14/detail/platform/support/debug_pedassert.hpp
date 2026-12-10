// cxx14/detail/platform/support/debug_pedassert.hpp —— CXX14_DEBUG_PEDASSERT 唯一定义
//
// libstdc++ 的 __glibcxx_assert / _GLIBCXX_DEBUG_PEDASSERT 统一由 CXX14_DEBUG_PEDASSERT
// 表达；release 语义下就是空操作（GCC release 构建同）。本头是唯一定义点：
//   * unique_ptr.hpp 独立包含时直接 include 本头；
//   * ext_shim.hpp 在宏窗口内先 #undef 再 include（强制窗口内空宏，窗口结束由
//     ext_shim_end.hpp 的 pop_macro 恢复原状）。
// 故意没有 include guard：ext_shim 窗口可能在同一 TU 内多次激活，每次都需要重新
// 给出定义；本头只是宏负载（同一手法见 ext_shim_end.hpp）。

#ifndef CXX14_DEBUG_PEDASSERT
# define CXX14_DEBUG_PEDASSERT(COND) ((void)0)
#endif
