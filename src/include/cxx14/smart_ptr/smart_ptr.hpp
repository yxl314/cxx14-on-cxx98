#ifndef _CXX14_SMART_PTR_SMART_PTR_HPP
#define _CXX14_SMART_PTR_SMART_PTR_HPP 1

/* BUG-CXX14-003 修复（task-127）：libstdc++ 词汇宏窗口。聚合头 include 前
 * 诸宏状态由本头 push，末尾经对称 end 头 pop 恢复（libc++/MSVC 宿主不再
 * 永久泄漏 __try/__glibcxx_* 等宏；GNU 宿主窗口内行为不变）。 */
#include <cxx14/smart_ptr/detail/cxx98_vocab_begin_include.hpp>

// F8 防护：detail/ext_shim.hpp 必须与 detail/ext_shim_end.hpp 成对使用。
// 若用户直接把 ext_shim.hpp 当独立头包含，宏 nullptr→0 / final 会处于激活状态，
// 后续公开头会以「expected unqualified-id」等难懂错误失败；这里给出明确诊断。
#if defined(CXX14_EXT_SHIM_ACTIVE)
# error "cxx14: 检测到 <cxx14/detail/platform/support/ext_shim.hpp> 未与 <cxx14/detail/platform/support/ext_shim_end.hpp> 成对使用；请只包含公开头或伞头 <cxx14/cxx14.hpp>（detail/ 为内部实现，不承诺兼容）。"
#endif

// ===========================================================================
// cxx14/smart_ptr/smart_ptr.hpp —— 智能指针模块聚合头
//
// 智能指针本体由 GCC 6.4 libstdc++ 源码逐条改造为纯 C++98：
//   unique_ptr.hpp         unique_ptr / default_delete / make_unique
//   shared_ptr_base.hpp    _Sp_counted_base 控制块、__shared_count、__shared_ptr
//   shared_ptr.hpp         shared_ptr / weak_ptr / make_shared / allocate_shared
//   shared_ptr_atomic.hpp  shared_ptr 原子自由函数
//
// 依赖的基础模块（本聚合头一并引入，使用者只需包含本头或伞头
// <cxx14/cxx14.hpp>）：
//   <cxx14/type_traits/type_traits.hpp>   类型萃取
//   <cxx14/move/move.hpp>                 移动语义（tag / rvalue / move）
//   <cxx14/variadic/variadic.hpp>         可变参数模拟（typelist + construct）
//   <cxx14/atomic/atomic.hpp>             原子与锁
// 内部实现细节（ext_shim / pre47_compat / tuple 等）在 <cxx14/detail/> 下，
// 属库内部实现，不承诺兼容，消费者不要直接包含。
//
// 原始 C++14 源码与生成脚本保留在 third_party/gcc-6.4/reference/，仅作溯源。
//
// ---------------------------------------------------------------------------
// 域合规摘要（依据 docs/cxx14差分-03-智能指针.md / docs/cxx14模拟-03-智能指针.md）
//
//   A 等价：allocator_traits / pointer_traits / uses_allocator / allocator_arg /
//           static|dynamic|const_pointer_cast / get_deleter /
//           uninitialized_copy_n / owner_less / hash+less 特化 / swap。
//   B 边界：unique_ptr/shared_ptr/weak_ptr/bad_weak_ptr/enable_shared_from_this
//           为自研实现，移动一律 cxx14::tag（不伪造 T&&），引用计数走编译器
//           原子内建/平台锁；make_shared/allocate_shared/make_unique 变参上限
//           0~8（9 元起负向用例固化）。
//   C 类不提供：shared_ptr 原子接口的弱序形态（memory_order 形参 / *_explicit /
//           volatile 重载，见 shared_ptr_atomic.hpp）。
//   D 类不提供（负向用例固化）：auto_ptr、get_temporary_buffer /
//           return_temporary_buffer、raw_storage_iterator、shared_ptr::unique()。
//           例外（不新增、不承诺）：allocator<void> 与 allocator::address /
//           construct / destroy / max_size 属 C++98 ::std::allocator 天然形态，
//           本库复用 C++98 标准库，不视为「模拟废弃接口」。
// ---------------------------------------------------------------------------
// ===========================================================================

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/atomic/atomic.hpp>

#include "unique_ptr.hpp"
#include "shared_ptr.hpp"
#include "shared_ptr_atomic.hpp"


/* BUG-CXX14-003：恢复本聚合头 include 之前的 libstdc++ 词汇宏状态。 */
#include <cxx14/smart_ptr/detail/cxx98_vocab_end_include.hpp>
#endif // _CXX14_SMART_PTR_SMART_PTR_HPP
