#ifndef CXX14_SMART_PTR_SMART_PTR_HPP
#define CXX14_SMART_PTR_SMART_PTR_HPP 1

/* libstdc++ 词汇宏窗口：聚合头 include 前
 * 诸宏状态由本头 push，末尾经对称 end 头 pop 恢复（libc++/MSVC 宿主不再
 * 永久泄漏 __try/__glibcxx_* 等宏；GNU 宿主窗口内行为不变）。 */
#include <cxx14/smart_ptr/detail/cxx98_vocab_begin_include.hpp>

// detail/ext_shim.hpp 必须与 detail/ext_shim_end.hpp 成对使用。
// 若用户直接把 ext_shim.hpp 当独立头包含，shim 宏窗口不会恢复，
// 后续公开头可能以「expected unqualified-id」等难懂错误失败；这里给出明确诊断。
#if defined(CXX14_EXT_SHIM_ACTIVE)
# error "cxx14: 检测到 <cxx14/detail/platform/support/ext_shim.hpp> 未与 <cxx14/detail/platform/support/ext_shim_end.hpp> 成对使用；请只包含公开头或伞头 <cxx14/cxx14.hpp>（detail/ 为内部实现，不承诺兼容）。"
#endif

// cxx14/smart_ptr/smart_ptr.hpp —— 智能指针模块聚合头
//
// 依赖的基础模块（本聚合头一并引入，使用者只需包含本头或伞头
// <cxx14/cxx14.hpp>）：type_traits / move / variadic / atomic。
// 内部实现细节在 <cxx14/detail/> 下，属库内部实现，不承诺兼容，
// 消费者不要直接包含。
//
// 边界：unique_ptr/shared_ptr/weak_ptr 等为自研实现，移动一律 cxx14::tag
// （不伪造 T&&），引用计数走编译器原子内建/平台锁；make_shared/allocate_shared/
// make_unique 变参上限 0~8（9 元起负向用例固化）；不提供 shared_ptr 原子接口的
// 弱序形态，以及 auto_ptr / get_temporary_buffer / raw_storage_iterator /
// shared_ptr::unique()（负向用例固化）。

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/atomic/atomic.hpp>

#include "unique_ptr.hpp"
#include "shared_ptr.hpp"
#include "shared_ptr_atomic.hpp"


/* 恢复本聚合头 include 之前的 libstdc++ 词汇宏状态。 */
#include <cxx14/smart_ptr/detail/cxx98_vocab_end_include.hpp>
#endif // CXX14_SMART_PTR_SMART_PTR_HPP
