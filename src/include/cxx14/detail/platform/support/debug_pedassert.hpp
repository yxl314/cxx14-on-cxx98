// ===========================================================================
// cxx14/detail/platform/support/debug_pedassert.hpp —— CXX14_DEBUG_PEDASSERT 唯一定义（P22 / D12）
//
// libstdc++ 的 __glibcxx_assert / _GLIBCXX_DEBUG_PEDASSERT 在本移植里统一由
// CXX14_DEBUG_PEDASSERT 表达；release 语义下就是空操作（GCC release 构建同）。
// P22 前该宏有两份文本（ext_shim.hpp 的定义 + unique_ptr.hpp 的 #ifndef
// fallback），本头是唯一定义点：
//   * unique_ptr.hpp 独立包含时直接 include 本头；
//   * ext_shim.hpp 在自己的宏窗口内先 #undef 再 include 本头（强制窗口内空宏，
//     窗口结束由 ext_shim_end.hpp 的 pop_macro 恢复原状）。
//
// 故意**没有 include guard**：ext_shim 窗口可能在同一 TU 内多次激活
// （ext_shim_end.hpp 会 #undef 一批宏，故 ext_shim.hpp 可再次进入），
// 每次都需要重新给出定义；本头只是宏负载（同一手法见 ext_shim_end.hpp）。
// ===========================================================================

#ifndef CXX14_DEBUG_PEDASSERT
# define CXX14_DEBUG_PEDASSERT(COND) ((void)0)
#endif
