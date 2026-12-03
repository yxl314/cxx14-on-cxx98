// ===========================================================================
// cxx14/detail/platform/support/ext_shim_end.hpp —— 与 <cxx14/detail/platform/support/ext_shim.hpp> 成对使用：恢复宏状态
//
// ext_shim.hpp 会 push + 临时定义/改写一批宏（nullptr、final、_GLIBCXX_*、
// __glibcxx_assert 等），本头把它们 pop 回 include 之前的定义（未定义则恢复
// 为未定义）。push/pop 对 GNU/Clang/MSVC 三族编译器成对生效（MSVC 的 14 + 1
// 个宏恢复见 FD-CXX14-02）。公开头文件在“拥有” shim 时于末尾 include 本头，因此
// #include 我们的库头之后，下游 TU 的宏状态完全不受影响。
//
// 故意没有 include guard：每次拥有者包含都要成对执行一次 push/pop。
// ===========================================================================
// 本文件只做宏恢复（#pragma pop_macro），其中恢复宿主变参宏（如
// __glibcxx_assert）时会触发 -Wvariadic-macros。GCC 9.1 的该告警由
// cpp（预处理器）在 pop_macro 处发出，**不受 #pragma GCC diagnostic 控制**
// （所以下面的 CXX14_DETAIL_DIAG_* 在 g++-9 上对这类告警无效）；GCC 4.4 不报此
// 告警、宏退化为空操作。把本文件整体标记为系统头即可定点屏蔽这些恢复
// 动作产生的告警，又不会影响其它头（Clang 同样接受该 pragma）。
#include <cxx14/detail/platform/compiler/compiler.hpp>
CXX14_SYSTEM_HEADER

#ifdef CXX14_EXT_SHIM_ACTIVE
# undef CXX14_EXT_SHIM_ACTIVE
/* FD-CXX14-02 修复：恢复路径扩到 MSVC（其 push/pop 与 GNU/Clang 同一套
 * #pragma push_macro/pop_macro；window 内定义与修复前逐字一致，仅补恢复）。 */
#if CXX14_COMPILER_GNU || CXX14_COMPILER_CLANG || CXX14_COMPILER_MSVC
// pop_macro 恢复宿主变参宏（如 __glibcxx_assert）时，cpp 会「重新定义」它，
// -std=c++98 -pedantic 下触发 -Wvariadic-macros；这里就地屏蔽（GCC 4.4
// 上该告警本来就不出现在 pop 处，宏退化为空操作）。
CXX14_DETAIL_DIAG_PUSH
CXX14_DETAIL_DIAG_IGNORE_VARIADIC
# pragma pop_macro("CXX14_GTHREADS")
# pragma pop_macro("__throw_exception_again")
# pragma pop_macro("__catch")
# pragma pop_macro("__try")
# pragma pop_macro("__glibcxx_function_requires")
# pragma pop_macro("__glibcxx_assert")
# pragma pop_macro("CXX14_DEBUG_PEDASSERT")
# pragma pop_macro("CXX14_SYNCHRONIZATION_HAPPENS_AFTER")
# pragma pop_macro("CXX14_SYNCHRONIZATION_HAPPENS_BEFORE")
# pragma pop_macro("CXX14_THROW_OR_ABORT")
# pragma pop_macro("CXX14_END_NAMESPACE_VERSION")
# pragma pop_macro("CXX14_BEGIN_NAMESPACE_VERSION")
# pragma pop_macro("final")
# pragma pop_macro("nullptr")
CXX14_DETAIL_DIAG_POP
#endif
#endif // CXX14_EXT_SHIM_ACTIVE
