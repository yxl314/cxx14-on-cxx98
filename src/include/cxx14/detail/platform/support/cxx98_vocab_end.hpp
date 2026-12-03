// ===========================================================================
// cxx14/detail/platform/support/cxx98_vocab_end.hpp —— libstdc++ 词汇宏窗口头（pop）
//
// 与 <.../cxx98_vocab_begin.hpp> 成对使用：恢复公开模块聚合头 include 之前的
// 宿主宏状态（未定义则恢复为未定义）。BUG-CXX14-003 修复（task-127）。
// 平台条件与 begin 头一致（仅非 libstdc++ 宿主启用窗口）。
//
// 故意**没有 include guard**：每个窗口都要执行一次配对 pop。
// ===========================================================================

#include <cxx14/detail/platform/compiler/compiler.hpp>
CXX14_SYSTEM_HEADER

#if CXX14_COMPILER_GNU || CXX14_COMPILER_CLANG || CXX14_COMPILER_MSVC
# if !defined(__GLIBCXX__)
// pop_macro 恢复变参宏会触发 -Wvariadic-macros（cpp 在 pop 处重新定义一次）；
// 与 ext_shim_end.hpp 同一手法就地屏蔽。
CXX14_DETAIL_DIAG_PUSH
CXX14_DETAIL_DIAG_IGNORE_VARIADIC
# pragma pop_macro("__try")
# pragma pop_macro("__catch")
# pragma pop_macro("__throw_exception_again")
# pragma pop_macro("__glibcxx_assert")
# pragma pop_macro("__glibcxx_class_requires")
# pragma pop_macro("__glibcxx_class_requires2")
# pragma pop_macro("__glibcxx_class_requires3")
# pragma pop_macro("__glibcxx_class_requires4")
# pragma pop_macro("__glibcxx_function_requires")
# pragma pop_macro("__glibcxx_requires_nonempty")
# pragma pop_macro("__glibcxx_requires_valid_range")
# pragma pop_macro("__glibcxx_requires_can_increment")
# pragma pop_macro("__glibcxx_requires_can_decrement")
# pragma pop_macro("__glibcxx_requires_can_increment_range")
# pragma pop_macro("__glibcxx_requires_can_decrement_range")
# pragma pop_macro("__glibcxx_requires_irreflexive")
# pragma pop_macro("__glibcxx_requires_irreflexive_pred")
# pragma pop_macro("__glibcxx_requires_subscript")
# pragma pop_macro("__glibcxx_requires_bool")
# pragma pop_macro("__glibcxx_requires_convertible")
# pragma pop_macro("__glibcxx_requires_null")
# pragma pop_macro("__glibcxx_requires_non_null")
# pragma pop_macro("__glibcxx_requires_allocator")
# pragma pop_macro("__glibcxx_requires_predicate")
# pragma pop_macro("__glibcxx_requires_ordering")
# pragma pop_macro("__glibcxx_requires_ordering_pred")
# pragma pop_macro("__glibcxx_requires_can_advance")
# pragma pop_macro("__glibcxx_requires_sequence")
CXX14_DETAIL_DIAG_POP
# endif /* !__GLIBCXX__ */
#endif
