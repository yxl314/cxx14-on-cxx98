// cxx14/detail/platform/support/cxx98_vocab_begin.hpp —— libstdc++ 词汇宏窗口头（push）
//
// <cxx98_vocab.hpp> 提供 libstdc++ 词汇宏（__try/__catch/__throw_exception_again/
// __glibcxx_* 断言与概念检查宏）。这些宏在 libstdc++ 宿主上由宿主永久提供；在
// libc++/MSVC 宿主上原本不存在，直接定义会永久泄漏到调用方 TU（违反宏卫生契约：
// include 前后用户宏环境必须一致）。
//
// 修法：公开模块聚合头包含子头前调用本头 push 整套词汇宏，聚合头末尾经对称头
// <.../cxx98_vocab_end.hpp> pop 恢复。
// 平台条件：窗口只在非 libstdc++ 宿主（libc++/MSVC）启用。libstdc++ 宿主
// （__GLIBCXX__）上这些宏由宿主自身定义/重定义，pop 会错误删除宿主后续需要的定义，
// 故不启用窗口；此路径无泄漏、无语义变化。
// 故意没有 include guard：每个「聚合头窗口」都要执行一次配对 push/pop
// （同一手法见 ext_shim_end.hpp / debug_pedassert.hpp）。

#include <cxx14/detail/platform/compiler/compiler.hpp>
CXX14_SYSTEM_HEADER

#if CXX14_COMPILER_GNU || CXX14_COMPILER_CLANG || CXX14_COMPILER_MSVC
/* libstdc++ 宿主不启用窗口（宿主自身会在标准头里定义/重定义这些宏；
 * 若 pop 会删掉宿主后续需要的定义，见头注释「平台条件」）。 */
# if !defined(__GLIBCXX__)
# pragma push_macro("__try")
# pragma push_macro("__catch")
# pragma push_macro("__throw_exception_again")
# pragma push_macro("__glibcxx_assert")
# pragma push_macro("__glibcxx_class_requires")
# pragma push_macro("__glibcxx_class_requires2")
# pragma push_macro("__glibcxx_class_requires3")
# pragma push_macro("__glibcxx_class_requires4")
# pragma push_macro("__glibcxx_function_requires")
# pragma push_macro("__glibcxx_requires_nonempty")
# pragma push_macro("__glibcxx_requires_valid_range")
# pragma push_macro("__glibcxx_requires_can_increment")
# pragma push_macro("__glibcxx_requires_can_decrement")
# pragma push_macro("__glibcxx_requires_can_increment_range")
# pragma push_macro("__glibcxx_requires_can_decrement_range")
# pragma push_macro("__glibcxx_requires_irreflexive")
# pragma push_macro("__glibcxx_requires_irreflexive_pred")
# pragma push_macro("__glibcxx_requires_subscript")
# pragma push_macro("__glibcxx_requires_bool")
# pragma push_macro("__glibcxx_requires_convertible")
# pragma push_macro("__glibcxx_requires_null")
# pragma push_macro("__glibcxx_requires_non_null")
# pragma push_macro("__glibcxx_requires_allocator")
# pragma push_macro("__glibcxx_requires_predicate")
# pragma push_macro("__glibcxx_requires_ordering")
# pragma push_macro("__glibcxx_requires_ordering_pred")
# pragma push_macro("__glibcxx_requires_can_advance")
# pragma push_macro("__glibcxx_requires_sequence")
# endif /* !__GLIBCXX__ */
#endif
