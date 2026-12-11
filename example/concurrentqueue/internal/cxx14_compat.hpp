#ifndef MOODYCAMEL_CXX14_COMPAT_HPP
#define MOODYCAMEL_CXX14_COMPAT_HPP

// ===========================================================================
// internal/cxx14_compat.hpp —— ConcurrentQueue 内部 std -> cxx14 适配层
//
// 口径（用户裁决）：
//   * 消费方仍按 CQ 原本标准（C++11/14）编译；只有队列**内部**使用的、本仓
//     cxx14 覆盖的设施替换为 cxx14（18 模块），同一设施不得 std/cxx14 混用。
//   * 移动语义走本仓 tag/rvalue 模型（公开定制点 cxx14::move_traits<T>），
//     **不使用 std::move/std::forward**；无法用 tag 模型表达的转发点按需改写
//     （降级为拷贝或删掉完美转发，见各调用点注释）。
//   * 本仓没有的设施（malloc/free、std::bad_alloc、std::numeric_limits 等）用宿主
//     std 补齐，报告逐项列明。B13 合并后 cstdint/cstddef 已由本仓公开头提供，CQ
//     已迁移（PORTING §14）；`max_align_t` 因对齐阈值语义保留宿主单点（B 类例外，
//     PORTING §14.5）。
//
// 本头只做“语义适配”，不引入第二套同步/移动机制：所有原语最终落到
// <cxx14/cxx14.hpp> 的公开面（atomic/move/concurrency/chrono/type_traits/...）。
// ===========================================================================

#include <cxx14/cxx14.hpp>

namespace moodycamel
{
namespace details
{
namespace portstd
{

// ---------------------------------------------------------------------------
// 1) 移动语义：cxx14 tag/rvalue 模型（无 std::move/std::forward）
// ---------------------------------------------------------------------------
// 队列是**泛型容器**，元素类型由消费方定义，不能要求用户类型实现 cxx14 的
// tag 构造。故元素搬运按三档分派，tag 模型永远优先：
//   1) T 参与 cxx14 移动模型（有 tag 移动构造）→ move_traits<T>::steal_from，
//      真正窃取（本库契约：tag 构造成员不抛）；
//   2) T 不可拷贝、但可移动（C++11 move-only 类型）→ 语言层右值转换
//      `static_cast<T&&>(src)` 构造/赋值。这是 C++11 **语言机制**（右值引用），
//      不是 std 库设施；cxx14 tag 模型对这类类型不可表达（库缺口，报告 C 类）。
//   3) 其余（可拷贝类型）→ 拷贝。
// 判定只用本仓 type_traits；A4 修复后（C++11+ 档）is_move_constructible 已按 std
// 定义精确，本头仍显式用 is_constructible<T,T&&>/is_assignable<T&,T&&> 表达语言层
// 移动（与 C++11+ 档语义一致，同时保持 C++98 档合同透明）。
template <typename T>
struct move_eligible
{ // 1) tag 模型参与
	enum { tag_aware = (::cxx14::move_traits<T>::nothrow_move != 0) };
	// A4 修复后 cxx14::is_move_constructible 在 C++11+ 档已精确（C++98 档仍为
	// “移动即拷贝”）；这里用 is_constructible<T, T&&> / is_assignable<T&,T&&>
	// 显式判定“语言层移动可用”（与库修复档语义一致）。CQ 是泛型容器：元素类型只要可移动就必须移动
	// （测试断言 moved 标志），tag 模型对未 opt-in 的类型不可表达，故此处按
	// 语言层右值转换落地（C++11 语言机制，非 std 库设施）。
	enum { lang_move = (::cxx14::is_constructible<T, T&&>::value != 0) };
	enum { lang_move_assign = (::cxx14::is_assignable<T&, T&&>::value != 0) };
};

// 构造（栈/原地）
template <typename T, bool TagAware, bool LangMove>
struct construct_impl
{
	static void apply(T* dst, T& src) { ::new (static_cast<void*>(dst)) T(src); }
};
template <typename T>
struct construct_impl<T, true, false>
{
	static void apply(T* dst, T& src) { ::cxx14::move_traits<T>::steal_from(dst, src); }
};
template <typename T>
struct construct_impl<T, true, true>
{
	static void apply(T* dst, T& src) { ::cxx14::move_traits<T>::steal_from(dst, src); }
};
template <typename T>
struct construct_impl<T, false, true>
{
	static void apply(T* dst, T& src) { ::new (static_cast<void*>(dst)) T(static_cast<T&&>(src)); }
};

template <typename T>
inline void move_construct(T* dst, T& src)
{
	construct_impl<T, move_eligible<T>::tag_aware != 0,
	               move_eligible<T>::lang_move != 0>::apply(dst, src);
}

// 构造入口：构造意图由实参形态携带 —— cxx14::tag<T> 表示“移动”，其它（const T&/
// 可转换 U）表示“拷贝”。避免为每一种意图复制整段入队函数体。
template <typename T, typename U>
inline void construct(T* dst, const U& element)
{
	::new (static_cast<void*>(dst)) T(element);
}

template <typename T>
inline void construct(T* dst, const ::cxx14::tag<T>& element)
{
	move_construct(dst, element.get());
}

// 元素移动构造“是否不抛”：
//   * tag 移动契约保证 tag 构造成员不抛（nothrow_move）；
//   * 语言层移动按 is_nothrow_move_constructible；
//   * 拷贝按拷贝构造。
template <typename T>
struct move_ctor_nothrow
{
	enum
	{
		value = move_eligible<T>::tag_aware
		            ? 1
		            : (move_eligible<T>::lang_move
		                   ? (::cxx14::is_nothrow_move_constructible<T>::value != 0)
		                   : (::cxx14::is_nothrow_copy_constructible<T>::value != 0))
	};
};

// 构造意图的 noexcept 判定：tag 形态按移动分派，否则按拷贝构造。
template <typename T, typename U>
struct ctor_nothrow
{
	typedef typename ::cxx14::remove_cv<
		typename ::cxx14::remove_reference<U>::type>::type raw_u;
	enum
	{
		value = (::cxx14::is_tag<raw_u>::value
		             ? (move_ctor_nothrow<T>::value != 0)
		             : (::cxx14::is_nothrow_copy_constructible<T>::value != 0))
	};
};

// 覆盖赋值（dequeue 把槽位元素交给消费方 U&）：语义等同 C++11
// `dst = std::move(src)` 之后 src 立即被析构（见各调用点的 Guard/析构）。
//   * 同型 tag-aware 类：cxx14::swap（tag 三交换）；
//   * 同型 move-only 类：语言层右值转换赋值；
//   * 同型可拷贝类：cxx14::swap（三拷贝；等价于移动赋值对可拷贝类型的可观察结果）；
//   * 标量/指针/异构 U：直接赋值。
template <typename T, bool Class, bool TagAware, bool LangMove>
struct assign_impl
{ // 非 tag 且有语言层移动：语言层右值赋值
	static void apply(T& dst, T& src) { dst = static_cast<T&&>(src); }
};

template <typename T, bool TagAware>
struct assign_impl<T, true, TagAware, false>
{ // 类/联合、无移动赋值：cxx14 三拷贝交换
	static void apply(T& dst, T& src) { ::cxx14::swap(dst, src); }
};

template <typename T, bool LangMove>
struct assign_impl<T, false, false, LangMove>
{ // 标量/指针：直接赋值（移动等价拷贝）
	static void apply(T& dst, T& src) { dst = src; }
};

template <typename T>
inline void move_assign(T& dst, T& src)
{
	assign_impl<T,
	            (::cxx14::is_class<T>::value || ::cxx14::is_union<T>::value),
	            (move_eligible<T>::tag_aware != 0),
	            (move_eligible<T>::lang_move_assign != 0)>::apply(dst, src);
}

// 异构目标（迭代器代理/back_insert_iterator 等）：若 U& 可接受 T&&，按移动意图
// 转发（代理的 operator=(T&&) 会走 push_back(T&&) / 移动构造），否则转换拷贝。
template <typename U, typename T, bool Move>
struct assign_hetero
{
	static void apply(U& dst, T& src) { dst = src; }
};

template <typename U, typename T>
struct assign_hetero<U, T, true>
{
	static void apply(U& dst, T& src) { dst = static_cast<T&&>(src); }
};

template <typename U, typename T>
inline void move_assign(U& dst, T& src)
{
	assign_hetero<U, T, (::cxx14::is_assignable<U&, T&&>::value != 0)>::apply(dst, src);
}

// move_assign 的 noexcept 判定：tag-aware 按契约不抛；move-only 按移动赋值判定；
// 其余走 cxx14::swap（可能抛）保守取 false，让 CQ 走带 Guard 的异常安全路径。
template <typename T, bool = (::cxx14::is_class<T>::value || ::cxx14::is_union<T>::value)>
struct move_assign_nothrow
{
	enum
	{
		value = move_eligible<T>::tag_aware
		            ? 1
		            : (move_eligible<T>::lang_move
		                   ? (::cxx14::is_nothrow_move_assignable<T>::value != 0)
		                   : 0)
	};
};

template <typename T>
struct move_assign_nothrow<T, false>
{
	enum { value = ::cxx14::is_nothrow_copy_assignable<T>::value != 0 };
};

// 通用 swap（替换 std::swap）：类/联合走 cxx14::swap，标量/指针走三拷贝。
template <typename T, bool = (::cxx14::is_class<T>::value || ::cxx14::is_union<T>::value)>
struct swap_dispatch
{
	static void apply(T& a, T& b) { ::cxx14::swap(a, b); }
};

template <typename T>
struct swap_dispatch<T, false>
{
	static void apply(T& a, T& b)
	{
		T tmp(a);
		a = b;
		b = tmp;
	}
};

template <typename T>
inline void swap(T& a, T& b)
{
	if (::cxx14::addressof(a) != ::cxx14::addressof(b))
	{
		swap_dispatch<T>::apply(a, b);
	}
}

// ---------------------------------------------------------------------------
// 2) 原子：cxx14 atomic 是单一 seq_cst 政策（无 memory_order 形参、无弱序族）
// ---------------------------------------------------------------------------
// 迁移规则（机械可查）：
//   x.load(std::memory_order_*)                      -> x.load()
//   x.store(v, std::memory_order_*)                  -> x.store(v)
//   x.exchange(v, std::memory_order_*)               -> x.exchange(v)
//   x.fetch_add/sub/and/or/xor(v, std::memory_order_*) -> x.fetch_*(v)
//   x.compare_exchange_{weak,strong}(e, d, o1, o2)   -> x.compare_exchange_{weak,strong}(e, d)
// 语义方向：所有原子操作提升为 seq_cst（更强，不破坏正确性；性能差异见报告）。
//
// fence：本仓 atomic 公开面不提供 std::atomic_thread_fence/atomic_signal_fence，
// 但通过公开的 atomic 契约入口 `cxx14::atomic_contract::atomic_ref_fence_acq_rel()`
// 提供同后端 seq_cst RMW 全栅栏（<cxx14/atomic/atomic.hpp> 的稳定契约面）。
// 它比 acquire/release 栅栏更强；signal_fence（纯编译屏障）因此升级为运行时
// 全屏障 —— 自旋等待循环略慢，语义安全。
inline void fence()
{
	::cxx14::atomic_contract::atomic_ref_fence_acq_rel();
}

// ---------------------------------------------------------------------------
// 3) 线程/互斥：cxx14 concurrency（mutex/lock_guard/thread::id/hash）
// ---------------------------------------------------------------------------
// CQ 在 x86/thread_local 档不使用 std::thread::id（用 thread_local 地址 trick）；
// 非 x86 档由各头就地改为数值 id，故这里只做类型别名，便于核对。
typedef ::cxx14::mutex mutex;
typedef ::cxx14::lock_guard< ::cxx14::mutex > lock_guard;

} // namespace portstd
} // namespace details
} // namespace moodycamel

#endif // MOODYCAMEL_CXX14_COMPAT_HPP
