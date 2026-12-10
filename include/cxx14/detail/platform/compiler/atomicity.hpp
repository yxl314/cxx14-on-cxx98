// -*- C++ -*-
// cxx14/detail/platform/compiler/atomicity.hpp —— 原子字兼容名 + 唯一 dispatch
//
// 本头是**唯一**的 libstdc++ 兼容层：只保留兼容名 `_Atomic_word`（全局名字空间，
// GCC bits/atomic_word.h 口径；单元测试/ABI 布局按全局名引用）与 dispatch 函数。
// dispatch 不自写 __sync_*/msvc_atomic，直接调用 atomic/atomic.hpp 的
// atomic_ops<selected_backend<T>, T> 单一后端；T1 单序政策下 atomic_ops 固定
// seq_cst。__atomic_* token 包装（load/store/compare_exchange/thread_fence）也在
// 本头；ext_shim 只在「无编译器内建 / FORCE_LOCK」时 using 到 cxx14 顶层。
//
// 注意：本头是平台支撑层，为 _Atomic_word 布局被 ABI 头（itanium.hpp）引入；
// 它承担 dispatch 唯一实现，因此 include 业务层 <cxx14/atomic/atomic.hpp>
// （该头在平台层无反向依赖，不会成环）。

#ifndef CXX14_DETAIL_CONCURRENCY_ATOMICITY_HPP
#define CXX14_DETAIL_CONCURRENCY_ATOMICITY_HPP 1

#include <cxx14/atomic/atomic.hpp>

// Low-level type for atomic operations（GCC: bits/atomic_word.h）
// libstdc++ 兼容名位于全局名字空间（测试与 ABI 布局按此拼写引用）。
typedef int _Atomic_word;

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace compiler
{

// 便于 detail 层/薄转发层按「namespace compiler::_Atomic_word」引用同一类型。
using ::_Atomic_word;

// dispatch 唯一实现：全部经 atomic_ops<backend,T>（seq_cst 单序）。
// 非 dispatch 的 libstdc++ 兼容名（std_interop 用例按全局名引用）同样是
// 薄函数，不再自带 __sync_* 实现。
inline _Atomic_word
__exchange_and_add(_Atomic_word *__mem, int __val)
{
	return ::cxx14::detail::atomic_ops<
	    ::cxx14::detail::selected_backend<_Atomic_word>::value,
	    _Atomic_word>::fetch_add(__mem, static_cast<_Atomic_word>(__val));
}

inline void
__atomic_add(_Atomic_word *__mem, int __val)
{
	(void)::cxx14::detail::atomic_ops<
	    ::cxx14::detail::selected_backend<_Atomic_word>::value,
	    _Atomic_word>::fetch_add(__mem, static_cast<_Atomic_word>(__val));
}

inline _Atomic_word
__exchange_and_add_dispatch(_Atomic_word *__mem, int __val)
{
	return ::cxx14::detail::atomic_ops<
	    ::cxx14::detail::selected_backend<_Atomic_word>::value,
	    _Atomic_word>::fetch_add(__mem, static_cast<_Atomic_word>(__val));
}

inline void
__atomic_add_dispatch(_Atomic_word *__mem, int __val)
{
	(void)::cxx14::detail::atomic_ops<
	    ::cxx14::detail::selected_backend<_Atomic_word>::value,
	    _Atomic_word>::fetch_add(__mem, static_cast<_Atomic_word>(__val));
}

// 编译器 __atomic_* 内建名的 C++98 等价包装（GCC 6.4 smart_ptr 源码 token）。
// T1 单序政策：已删除 memory_order 类型，但保留 int __order 形参并忽略——
// 调用点 token（__ATOMIC_ACQ_REL 等）无需改写；所有操作语义固定 seq_cst。
inline void
__atomic_thread_fence(int __order)
{
	(void)__order;
	CXX14_COMPILER_MEMORY_BARRIER();
}

// 统一走 atomic_ops<selected_backend>：atomicity.hpp 自身已包含 atomic.hpp，
// 不再依赖 atomic.hpp 内部 shim 的拼写/包含顺序。内建与无内建路径同一实现。
template <typename _Tp>
inline _Tp
__atomic_load_n(const _Tp *__p, int __order)
{
	(void)__order;
	return ::cxx14::detail::atomic_ops<
	    ::cxx14::detail::selected_backend<_Tp>::value,
	    _Tp>::load(__p);
}

template <typename _Tp>
inline void
__atomic_store_n(_Tp *__p, _Tp __v, int __order)
{
	(void)__order;
	::cxx14::detail::atomic_ops<
	    ::cxx14::detail::selected_backend<_Tp>::value,
	    _Tp>::store(__p, __v);
}

template <typename _Tp>
inline bool
__atomic_compare_exchange_n(_Tp *__p, _Tp *__expected, _Tp __desired,
                            bool __is_weak, int __succ, int __fail)
{
	// __is_weak：GCC 的 weak 版允许伪失败，本实现不主动制造伪失败（合法）。
	(void)__is_weak;
	(void)__succ;
	(void)__fail;
	return ::cxx14::detail::atomic_ops<
	    ::cxx14::detail::selected_backend<_Tp>::value,
	    _Tp>::compare_exchange(__p, *__expected, __desired);
}

} // namespace compiler
} // namespace platform
} // namespace detail
} // namespace cxx14

// 全局薄转发（libstdc++ 兼容名；concurrency gthread 用例等按全局拼写直接调用）。
// 实现在上方的单一 dispatch；此处仅保留名字。
inline _Atomic_word
__exchange_and_add(_Atomic_word *__mem, int __val)
{
	return ::cxx14::detail::platform::compiler::__exchange_and_add(__mem, __val);
}

inline void
__atomic_add(_Atomic_word *__mem, int __val)
{
	::cxx14::detail::platform::compiler::__atomic_add(__mem, __val);
}

inline _Atomic_word
__exchange_and_add_dispatch(_Atomic_word *__mem, int __val)
{
	return ::cxx14::detail::platform::compiler::__exchange_and_add_dispatch(
	    __mem, __val);
}

inline void
__atomic_add_dispatch(_Atomic_word *__mem, int __val)
{
	::cxx14::detail::platform::compiler::__atomic_add_dispatch(__mem, __val);
}

#endif // CXX14_DETAIL_CONCURRENCY_ATOMICITY_HPP
