// -*- C++ -*-
// cxx14/detail/platform/support/callable_invoke.hpp —— 统一 0~8 元 callable 存储/调用框架（D1）
//
// 背景（《底层穿透与重复造轮子分析》D1）：future::_Bind_simple、thread::_
// State_impl、functional::bind 的 _Bind 都各自展开 0~8 元 callable 存储 +
// 实参解包 + 调用。本头把 **存储 + 构造 + 调用** 这一最小框架收敛成一份：
//
//   callable::_Bound_call<_Fn, _TL>
//       _TL 是「实参类型表」（typelist<_A0, typelist<_A1, ...> >，0~8 元）；
//       成员按 _Bind_store<_A_i> 规则存储 callable 与实参，构造后提供：
//         void _M_invoke()                 丢弃结果的 INVOKE 调用（thread 复用，
//                                          普通可调用体直接调用、成员指针走
//                                          _Invoke_discard→cxx14::invoke；异常不捕获）
//         template<_Result> _Result _M_invoke_result()
//                                          cxx14::invoke 分派并按 _Result 返回
//                                          （future 复用；_Result = void 时自然
//                                          丢弃，与 callable 返回值匹配）
//   callable::_Bound_result<_Fn, _TL>
//       同一 _TL 上的结果类型（result_of<decay<_Fn>(__decay_arg<A>...)>）；
//       future::_Bind_simple 继承它得到 result_type（旧代码逐字同公式）。
//   callable::_Make_bound(f, a0...a7)
//       thread 构造入口：decay 全部实参后构造 _Bound_call；reference_wrapper
//       原样存储，由 _Unwrap_arg 在调用时还原引用。
//
// 明确不合并：functional::bind 的 _Bind/_Bind_result 公开 API、占位符
// (_Placeholder)、子表达式 (is_bind_expression)、_bind_mu 分派属于 bind 语义，
// 继续留在 functional/bind.hpp（D1 建议原文：“不强行合并完整的 public bind API”）；
// bind 仅复用本头的 _Bind_store/_Unwrap_arg 底层原语。
//
// 异常安全：
//   * 构造：按成员声明顺序逐成员拷贝（callable 先于实参）；任一拷贝抛出时，
//     已构造成员按 RAII 逆序析构，无泄漏、无半初始化对象逃逸（标准成员构造语义）。
//   * 调用：本框架不捕获异�常——future 由 _Task_setter 捕获并写入共享状态，
//     thread 由线程例程捕获后 terminate（GCC 同语义），即“调用方决定异常策略”。
//
// 归属：detail/ 内部实现，只允许库头包含（check_layout L5）。

#ifndef CXX14_DETAIL_CALLABLE_INVOKE_HPP
#define CXX14_DETAIL_CALLABLE_INVOKE_HPP 1

#include <cxx14/detail/platform/support/callable_store.hpp>
#include <cxx14/functional/functional.hpp>

namespace cxx14
{
namespace detail
{
namespace callable
{

// 主模板不定义：未支持元数/未格式化 typelist 是编译期错误。
template <typename _Fn, typename _TL>
struct _Bound_call;

template <typename _Fn, typename _TL>
struct _Bound_result;

// ---------------------------------------------------------------------------
// _Bound_type：0~8 元 _Bound_call 类型计算（**唯一拼写**）
//
// thread 的 tag 构造（就地移动 move-only 可调用体）需要 _Bound_call<_Fn,
// typelist<decay<const _Ax &>::type ...> > 这个类型，_Make_bound 工厂也需要
// 同一类型。此前两处各自手写嵌套 typelist，cpd_guard 判为跨文件 actionable
// 克隆（thread.hpp <-> support/callable_invoke.hpp，109/110 tokens）。这里把
// 拼写收口成唯一实现：thread 侧只写 `_Bound_typeN<...>::type`，_Make_bound
// 侧复用同一元函数；类型/decay 语义逐字不变（_Fn 不 decay：tag 路径沿用调用
// 点已 decay 的可调用体类型）。
// ---------------------------------------------------------------------------

template <typename _Fn>
struct _Bound_type0
{
  typedef _Bound_call<_Fn, null_type> type;
};

template <typename _Fn, typename _A0>
struct _Bound_type1
{
  typedef _Bound_call<_Fn, typelist<typename decay<const _A0 &>::type, null_type > > type;
};

template <typename _Fn, typename _A0, typename _A1>
struct _Bound_type2
{
  typedef _Bound_call<_Fn, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, null_type > > > type;
};

template <typename _Fn, typename _A0, typename _A1, typename _A2>
struct _Bound_type3
{
  typedef _Bound_call<_Fn, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, typelist<typename decay<const _A2 &>::type, null_type > > > > type;
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
struct _Bound_type4
{
  typedef _Bound_call<_Fn, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, typelist<typename decay<const _A2 &>::type, typelist<typename decay<const _A3 &>::type, null_type > > > > > type;
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Bound_type5
{
  typedef _Bound_call<_Fn, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, typelist<typename decay<const _A2 &>::type, typelist<typename decay<const _A3 &>::type, typelist<typename decay<const _A4 &>::type, null_type > > > > > > type;
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Bound_type6
{
  typedef _Bound_call<_Fn, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, typelist<typename decay<const _A2 &>::type, typelist<typename decay<const _A3 &>::type, typelist<typename decay<const _A4 &>::type, typelist<typename decay<const _A5 &>::type, null_type > > > > > > > type;
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Bound_type7
{
  typedef _Bound_call<_Fn, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, typelist<typename decay<const _A2 &>::type, typelist<typename decay<const _A3 &>::type, typelist<typename decay<const _A4 &>::type, typelist<typename decay<const _A5 &>::type, typelist<typename decay<const _A6 &>::type, null_type > > > > > > > > type;
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Bound_type8
{
  typedef _Bound_call<_Fn, typelist<typename decay<const _A0 &>::type, typelist<typename decay<const _A1 &>::type, typelist<typename decay<const _A2 &>::type, typelist<typename decay<const _A3 &>::type, typelist<typename decay<const _A4 &>::type, typelist<typename decay<const _A5 &>::type, typelist<typename decay<const _A6 &>::type, typelist<typename decay<const _A7 &>::type, null_type > > > > > > > > > type;
};
// ---------------------------------------------------------------------------
// _Invoke_discard：thread 路径的“调用并丢弃结果”原语（A-R4-CONCURRENCY-001）
//
// cxx14::invoke 的返回类型由 _Weak_result_type_or_void 决定：没有 result_type
// 的非 void 类函数对象按 void 处理，于是 invoke 函数体里的 `return __f(...)`
// 在 void 返回函数中硬错（future/async 依赖弱结果类型，该边界保留）。
// thread 的语义只是 INVOKE 后丢弃结果，根本不需要结果类型：
//   * 普通可调用体（函数对象/函数指针/bind 结果/reference_wrapper）直接调用，
//     表达式语句自然丢弃返回值（与 mutex.hpp 的 _Invoke_helper 同先例）；
//   * 成员函数/成员数据指针（含智能指针/ref 对象形态）不能直接调用，走
//     cxx14::invoke 的 INVOKE 分派（其结果在语句上下文中同样被丢弃）。
// 分派只按 is_member_pointer 的偏特化完成（无表达式 SFINAE，老平台可编译）。
// 0~8 元与 _Bound_call 的调用元数一一对应。
// ---------------------------------------------------------------------------
template <typename _Fn, bool = is_member_pointer<_Fn>::value>
struct _Invoke_discard
{
  template <typename _F>
  static void
  _M_call (_F &__f) { __f (); }

  template <typename _F, typename _A0>
  static void
  _M_call (_F &__f, _A0 &__a0) { __f (__a0); }

  template <typename _F, typename _A0, typename _A1>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1) { __f (__a0, __a1); }

  template <typename _F, typename _A0, typename _A1, typename _A2>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2)
  { __f (__a0, __a1, __a2); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3)
  { __f (__a0, __a1, __a2, __a3); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4)
  { __f (__a0, __a1, __a2, __a3, __a4); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4, typename _A5>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
           _A5 &__a5)
  { __f (__a0, __a1, __a2, __a3, __a4, __a5); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4, typename _A5, typename _A6>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
           _A5 &__a5, _A6 &__a6)
  { __f (__a0, __a1, __a2, __a3, __a4, __a5, __a6); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4, typename _A5, typename _A6, typename _A7>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
           _A5 &__a5, _A6 &__a6, _A7 &__a7)
  { __f (__a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7); }

  // 8 元：call_once 的 8 实参上限（与 _Call8 对应；T5 去重后 mutex 复用本框架）。
  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4, typename _A5, typename _A6, typename _A7,
            typename _A8>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
           _A5 &__a5, _A6 &__a6, _A7 &__a7, _A8 &__a8)
  { __f (__a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }
};

template <typename _Fn>
struct _Invoke_discard<_Fn, true>
{
  template <typename _F>
  static void
  _M_call (_F &__f) { cxx14::invoke (__f); }

  template <typename _F, typename _A0>
  static void
  _M_call (_F &__f, _A0 &__a0) { cxx14::invoke (__f, __a0); }

  template <typename _F, typename _A0, typename _A1>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1) { cxx14::invoke (__f, __a0, __a1); }

  template <typename _F, typename _A0, typename _A1, typename _A2>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2)
  { cxx14::invoke (__f, __a0, __a1, __a2); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3)
  { cxx14::invoke (__f, __a0, __a1, __a2, __a3); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4)
  { cxx14::invoke (__f, __a0, __a1, __a2, __a3, __a4); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4, typename _A5>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
           _A5 &__a5)
  { cxx14::invoke (__f, __a0, __a1, __a2, __a3, __a4, __a5); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4, typename _A5, typename _A6>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
           _A5 &__a5, _A6 &__a6)
  { cxx14::invoke (__f, __a0, __a1, __a2, __a3, __a4, __a5, __a6); }

  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4, typename _A5, typename _A6, typename _A7>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
           _A5 &__a5, _A6 &__a6, _A7 &__a7)
  { cxx14::invoke (__f, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7); }

  // 8 元：同主模板。
  template <typename _F, typename _A0, typename _A1, typename _A2, typename _A3,
            typename _A4, typename _A5, typename _A6, typename _A7,
            typename _A8>
  static void
  _M_call (_F &__f, _A0 &__a0, _A1 &__a1, _A2 &__a2, _A3 &__a3, _A4 &__a4,
           _A5 &__a5, _A6 &__a6, _A7 &__a7, _A8 &__a8)
  { cxx14::invoke (__f, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7,
                   __a8); }
};

// 调用元数 = 0
template <typename _Fn>
struct _Bound_call<_Fn, null_type>
{
  // A-012：tag<T> 移动载体（move-only 可调用体），就地移动构造
  explicit
  _Bound_call (const cxx14::tag<_Fn> &__t)
      : _M_fn (_Bind_tag_init<_Fn>::_M_get (__t)) { }

  _Fn _M_fn;

  explicit
  _Bound_call (const _Fn &__f) : _M_fn (__f) { }

  // thread 路径：_Invoke_discard 调用并丢弃结果（普通可调用体直接调用、
  // 成员指针走 cxx14::invoke 分派）。
  // 与 future 路径 _M_invoke_result 同一分派语义：函数指针/函数对象/bind/ref/
  // 成员函数指针(PMF)/成员数据指针(PMD) 全部形态可用（A-THREAD-W2-001 能力缺陷修复）。
  void
  _M_invoke () { _Invoke_discard<_Fn>::_M_call (_M_fn); }

  // future 路径：cxx14::invoke 分派并返回 _Result（_Result = void 时丢弃）
  template <typename _Result>
  _Result
  _M_invoke_result ()
  { return cxx14::invoke (_M_fn); }
};
// 调用元数 = 1
template <typename _Fn, typename _A0>
struct _Bound_call<_Fn, typelist<_A0, null_type> >
{
  // A-012：tag<T> 移动载体（move-only 可调用体），就地移动构造
  explicit
  _Bound_call (const cxx14::tag<_Fn> &__t, typename _Bind_store<_A0>::param __a0)
      : _M_fn (_Bind_tag_init<_Fn>::_M_get (__t)), _M_a0 (_Bind_store<_A0>::_M_make (__a0)) { }

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;

  _Bound_call (const _Fn &__f, typename _Bind_store<_A0>::param __a0)
      : _M_fn (__f), _M_a0 (_Bind_store<_A0>::_M_make (__a0))
  {
  }

  // thread 路径：_Invoke_discard 调用并丢弃结果——PMF/PMD 等全形态
  void
  _M_invoke ()
  { _Invoke_discard<_Fn>::_M_call (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0)); }

  // future 路径：cxx14::invoke 分派并返回 _Result（_Result = void 时丢弃）
  template <typename _Result>
  _Result
  _M_invoke_result ()
  { return cxx14::invoke (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0)); }
};
// 调用元数 = 2
template <typename _Fn, typename _A0, typename _A1>
struct _Bound_call<_Fn, typelist<_A0, typelist<_A1, null_type> > >
{
  // A-012：tag<T> 移动载体（move-only 可调用体），就地移动构造
  explicit
  _Bound_call (const cxx14::tag<_Fn> &__t, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1)
      : _M_fn (_Bind_tag_init<_Fn>::_M_get (__t)), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)) { }

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;

  _Bound_call (const _Fn &__f, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1)
      : _M_fn (__f), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1))
  {
  }

  // thread 路径：_Invoke_discard 调用并丢弃结果——PMF/PMD 等全形态
  void
  _M_invoke ()
  { _Invoke_discard<_Fn>::_M_call (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1)); }

  // future 路径：cxx14::invoke 分派并返回 _Result（_Result = void 时丢弃）
  template <typename _Result>
  _Result
  _M_invoke_result ()
  { return cxx14::invoke (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1)); }
};
// 调用元数 = 3
template <typename _Fn, typename _A0, typename _A1, typename _A2>
struct _Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type> > > >
{
  // A-012：tag<T> 移动载体（move-only 可调用体），就地移动构造
  explicit
  _Bound_call (const cxx14::tag<_Fn> &__t, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2)
      : _M_fn (_Bind_tag_init<_Fn>::_M_get (__t)), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)) { }

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;
  typename _Bind_store<_A2>::type _M_a2;

  _Bound_call (const _Fn &__f, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2)
      : _M_fn (__f), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2))
  {
  }

  // thread 路径：_Invoke_discard 调用并丢弃结果——PMF/PMD 等全形态
  void
  _M_invoke ()
  { _Invoke_discard<_Fn>::_M_call (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2)); }

  // future 路径：cxx14::invoke 分派并返回 _Result（_Result = void 时丢弃）
  template <typename _Result>
  _Result
  _M_invoke_result ()
  { return cxx14::invoke (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2)); }
};
// 调用元数 = 4
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
struct _Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type> > > > >
{
  // A-012：tag<T> 移动载体（move-only 可调用体），就地移动构造
  explicit
  _Bound_call (const cxx14::tag<_Fn> &__t, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3)
      : _M_fn (_Bind_tag_init<_Fn>::_M_get (__t)), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3)) { }

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;
  typename _Bind_store<_A2>::type _M_a2;
  typename _Bind_store<_A3>::type _M_a3;

  _Bound_call (const _Fn &__f, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3)
      : _M_fn (__f), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3))
  {
  }

  // thread 路径：_Invoke_discard 调用并丢弃结果——PMF/PMD 等全形态
  void
  _M_invoke ()
  { _Invoke_discard<_Fn>::_M_call (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3)); }

  // future 路径：cxx14::invoke 分派并返回 _Result（_Result = void 时丢弃）
  template <typename _Result>
  _Result
  _M_invoke_result ()
  { return cxx14::invoke (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3)); }
};
// 调用元数 = 5
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type> > > > > >
{
  // A-012：tag<T> 移动载体（move-only 可调用体），就地移动构造
  explicit
  _Bound_call (const cxx14::tag<_Fn> &__t, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4)
      : _M_fn (_Bind_tag_init<_Fn>::_M_get (__t)), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3)), _M_a4 (_Bind_store<_A4>::_M_make (__a4)) { }

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;
  typename _Bind_store<_A2>::type _M_a2;
  typename _Bind_store<_A3>::type _M_a3;
  typename _Bind_store<_A4>::type _M_a4;

  _Bound_call (const _Fn &__f, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4)
      : _M_fn (__f), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3)), _M_a4 (_Bind_store<_A4>::_M_make (__a4))
  {
  }

  // thread 路径：_Invoke_discard 调用并丢弃结果——PMF/PMD 等全形态
  void
  _M_invoke ()
  { _Invoke_discard<_Fn>::_M_call (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get (_M_a4)); }

  // future 路径：cxx14::invoke 分派并返回 _Result（_Result = void 时丢弃）
  template <typename _Result>
  _Result
  _M_invoke_result ()
  { return cxx14::invoke (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get (_M_a4)); }
};
// 调用元数 = 6
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type> > > > > > >
{
  // A-012：tag<T> 移动载体（move-only 可调用体），就地移动构造
  explicit
  _Bound_call (const cxx14::tag<_Fn> &__t, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4, typename _Bind_store<_A5>::param __a5)
      : _M_fn (_Bind_tag_init<_Fn>::_M_get (__t)), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3)), _M_a4 (_Bind_store<_A4>::_M_make (__a4)), _M_a5 (_Bind_store<_A5>::_M_make (__a5)) { }

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;
  typename _Bind_store<_A2>::type _M_a2;
  typename _Bind_store<_A3>::type _M_a3;
  typename _Bind_store<_A4>::type _M_a4;
  typename _Bind_store<_A5>::type _M_a5;

  _Bound_call (const _Fn &__f, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4, typename _Bind_store<_A5>::param __a5)
      : _M_fn (__f), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3)), _M_a4 (_Bind_store<_A4>::_M_make (__a4)), _M_a5 (_Bind_store<_A5>::_M_make (__a5))
  {
  }

  // thread 路径：_Invoke_discard 调用并丢弃结果——PMF/PMD 等全形态
  void
  _M_invoke ()
  { _Invoke_discard<_Fn>::_M_call (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get (_M_a4), _Unwrap_arg<typename _Bind_store<_A5>::type>::_M_get (_M_a5)); }

  // future 路径：cxx14::invoke 分派并返回 _Result（_Result = void 时丢弃）
  template <typename _Result>
  _Result
  _M_invoke_result ()
  { return cxx14::invoke (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get (_M_a4), _Unwrap_arg<typename _Bind_store<_A5>::type>::_M_get (_M_a5)); }
};
// 调用元数 = 7
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type> > > > > > > >
{
  // A-012：tag<T> 移动载体（move-only 可调用体），就地移动构造
  explicit
  _Bound_call (const cxx14::tag<_Fn> &__t, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4, typename _Bind_store<_A5>::param __a5, typename _Bind_store<_A6>::param __a6)
      : _M_fn (_Bind_tag_init<_Fn>::_M_get (__t)), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3)), _M_a4 (_Bind_store<_A4>::_M_make (__a4)), _M_a5 (_Bind_store<_A5>::_M_make (__a5)), _M_a6 (_Bind_store<_A6>::_M_make (__a6)) { }

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;
  typename _Bind_store<_A2>::type _M_a2;
  typename _Bind_store<_A3>::type _M_a3;
  typename _Bind_store<_A4>::type _M_a4;
  typename _Bind_store<_A5>::type _M_a5;
  typename _Bind_store<_A6>::type _M_a6;

  _Bound_call (const _Fn &__f, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4, typename _Bind_store<_A5>::param __a5, typename _Bind_store<_A6>::param __a6)
      : _M_fn (__f), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3)), _M_a4 (_Bind_store<_A4>::_M_make (__a4)), _M_a5 (_Bind_store<_A5>::_M_make (__a5)), _M_a6 (_Bind_store<_A6>::_M_make (__a6))
  {
  }

  // thread 路径：_Invoke_discard 调用并丢弃结果——PMF/PMD 等全形态
  void
  _M_invoke ()
  { _Invoke_discard<_Fn>::_M_call (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get (_M_a4), _Unwrap_arg<typename _Bind_store<_A5>::type>::_M_get (_M_a5), _Unwrap_arg<typename _Bind_store<_A6>::type>::_M_get (_M_a6)); }

  // future 路径：cxx14::invoke 分派并返回 _Result（_Result = void 时丢弃）
  template <typename _Result>
  _Result
  _M_invoke_result ()
  { return cxx14::invoke (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get (_M_a4), _Unwrap_arg<typename _Bind_store<_A5>::type>::_M_get (_M_a5), _Unwrap_arg<typename _Bind_store<_A6>::type>::_M_get (_M_a6)); }
};
// 调用元数 = 8
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type> > > > > > > > >
{
  // A-012：tag<T> 移动载体（move-only 可调用体），就地移动构造
  explicit
  _Bound_call (const cxx14::tag<_Fn> &__t, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4, typename _Bind_store<_A5>::param __a5, typename _Bind_store<_A6>::param __a6, typename _Bind_store<_A7>::param __a7)
      : _M_fn (_Bind_tag_init<_Fn>::_M_get (__t)), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3)), _M_a4 (_Bind_store<_A4>::_M_make (__a4)), _M_a5 (_Bind_store<_A5>::_M_make (__a5)), _M_a6 (_Bind_store<_A6>::_M_make (__a6)), _M_a7 (_Bind_store<_A7>::_M_make (__a7)) { }

  _Fn _M_fn;
  typename _Bind_store<_A0>::type _M_a0;
  typename _Bind_store<_A1>::type _M_a1;
  typename _Bind_store<_A2>::type _M_a2;
  typename _Bind_store<_A3>::type _M_a3;
  typename _Bind_store<_A4>::type _M_a4;
  typename _Bind_store<_A5>::type _M_a5;
  typename _Bind_store<_A6>::type _M_a6;
  typename _Bind_store<_A7>::type _M_a7;

  _Bound_call (const _Fn &__f, typename _Bind_store<_A0>::param __a0, typename _Bind_store<_A1>::param __a1, typename _Bind_store<_A2>::param __a2, typename _Bind_store<_A3>::param __a3, typename _Bind_store<_A4>::param __a4, typename _Bind_store<_A5>::param __a5, typename _Bind_store<_A6>::param __a6, typename _Bind_store<_A7>::param __a7)
      : _M_fn (__f), _M_a0 (_Bind_store<_A0>::_M_make (__a0)), _M_a1 (_Bind_store<_A1>::_M_make (__a1)), _M_a2 (_Bind_store<_A2>::_M_make (__a2)), _M_a3 (_Bind_store<_A3>::_M_make (__a3)), _M_a4 (_Bind_store<_A4>::_M_make (__a4)), _M_a5 (_Bind_store<_A5>::_M_make (__a5)), _M_a6 (_Bind_store<_A6>::_M_make (__a6)), _M_a7 (_Bind_store<_A7>::_M_make (__a7))
  {
  }

  // thread 路径：_Invoke_discard 调用并丢弃结果——PMF/PMD 等全形态
  void
  _M_invoke ()
  { _Invoke_discard<_Fn>::_M_call (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get (_M_a4), _Unwrap_arg<typename _Bind_store<_A5>::type>::_M_get (_M_a5), _Unwrap_arg<typename _Bind_store<_A6>::type>::_M_get (_M_a6), _Unwrap_arg<typename _Bind_store<_A7>::type>::_M_get (_M_a7)); }

  // future 路径：cxx14::invoke 分派并返回 _Result（_Result = void 时丢弃）
  template <typename _Result>
  _Result
  _M_invoke_result ()
  { return cxx14::invoke (_M_fn, _Unwrap_arg<typename _Bind_store<_A0>::type>::_M_get (_M_a0), _Unwrap_arg<typename _Bind_store<_A1>::type>::_M_get (_M_a1), _Unwrap_arg<typename _Bind_store<_A2>::type>::_M_get (_M_a2), _Unwrap_arg<typename _Bind_store<_A3>::type>::_M_get (_M_a3), _Unwrap_arg<typename _Bind_store<_A4>::type>::_M_get (_M_a4), _Unwrap_arg<typename _Bind_store<_A5>::type>::_M_get (_M_a5), _Unwrap_arg<typename _Bind_store<_A6>::type>::_M_get (_M_a6), _Unwrap_arg<typename _Bind_store<_A7>::type>::_M_get (_M_a7)); }
};

// ---------------------------------------------------------------------------
// _Bound_result：0~8 元结果类型（result_of<decay<Fn>(decay<A>...)>）
//
// D1 前 future::_Bind_simple 每个元数各写一份同一公式；现集中在 _Bound_result，
// future::_Bind_simple 继承后得到 result_type（公式/边界与旧实现逐字相同：
// 非弱结果类型（无 result_type 的函数对象）仍然没有 type，async 的
// __async_result_of 门禁维持一致行为）。
// ---------------------------------------------------------------------------
// 调用元数 = 0
template <typename _Fn>
struct _Bound_result<_Fn, null_type>
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type()>::type result_type;
};
// 调用元数 = 1
template <typename _Fn, typename _A0>
struct _Bound_result<_Fn, typelist<_A0, null_type> >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type)>::type result_type;
};
// 调用元数 = 2
template <typename _Fn, typename _A0, typename _A1>
struct _Bound_result<_Fn, typelist<_A0, typelist<_A1, null_type> > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type)>::type result_type;
};
// 调用元数 = 3
template <typename _Fn, typename _A0, typename _A1, typename _A2>
struct _Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type> > > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type)>::type result_type;
};
// 调用元数 = 4
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
struct _Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type> > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type)>::type result_type;
};
// 调用元数 = 5
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type> > > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type)>::type result_type;
};
// 调用元数 = 6
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type> > > > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type, typename __decay_arg<_A5>::type)>::type result_type;
};
// 调用元数 = 7
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type> > > > > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type, typename __decay_arg<_A5>::type, typename __decay_arg<_A6>::type)>::type result_type;
};
// 调用元数 = 8
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type> > > > > > > > >
{
  typedef typename ::cxx14::detail::functional::result_of<typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type, typename __decay_arg<_A5>::type, typename __decay_arg<_A6>::type, typename __decay_arg<_A7>::type)>::type result_type;
};

// ---------------------------------------------------------------------------
// _Make_bound：thread 构造入口（0~8 元）
//
// 与 std::thread / GCC _S_make_state 同口径：callable 与实参全部 decay 拷贝，
// reference_wrapper 保留并在调用时由 _Unwrap_arg 还原引用。返回 _Bound_call，
// 由 thread 的通用 _State_impl 持有。
// ---------------------------------------------------------------------------
// 调用元数 = 0
template <typename _Fn>
typename _Bound_type0<typename decay<_Fn>::type>::type
_Make_bound (const _Fn &__f)
{
  typedef typename _Bound_type0<typename decay<_Fn>::type>::type _Tp;
  return _Tp (__f);
}
// 调用元数 = 1
template <typename _Fn, typename _A0>
typename _Bound_type1< typename decay<_Fn>::type, _A0 >::type
_Make_bound (const _Fn &__f, const _A0 &__a0)
{
  typedef typename _Bound_type1< typename decay<_Fn>::type, _A0 >::type _Tp;
  return _Tp (__f, __a0);
}
// 调用元数 = 2
template <typename _Fn, typename _A0, typename _A1>
typename _Bound_type2< typename decay<_Fn>::type, _A0, _A1 >::type
_Make_bound (const _Fn &__f, const _A0 &__a0, const _A1 &__a1)
{
  typedef typename _Bound_type2< typename decay<_Fn>::type, _A0, _A1 >::type _Tp;
  return _Tp (__f, __a0, __a1);
}
// 调用元数 = 3
template <typename _Fn, typename _A0, typename _A1, typename _A2>
typename _Bound_type3< typename decay<_Fn>::type, _A0, _A1, _A2 >::type
_Make_bound (const _Fn &__f, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2)
{
  typedef typename _Bound_type3< typename decay<_Fn>::type, _A0, _A1, _A2 >::type _Tp;
  return _Tp (__f, __a0, __a1, __a2);
}
// 调用元数 = 4
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
typename _Bound_type4< typename decay<_Fn>::type, _A0, _A1, _A2, _A3 >::type
_Make_bound (const _Fn &__f, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)
{
  typedef typename _Bound_type4< typename decay<_Fn>::type, _A0, _A1, _A2, _A3 >::type _Tp;
  return _Tp (__f, __a0, __a1, __a2, __a3);
}
// 调用元数 = 5
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
typename _Bound_type5< typename decay<_Fn>::type, _A0, _A1, _A2, _A3, _A4 >::type
_Make_bound (const _Fn &__f, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4)
{
  typedef typename _Bound_type5< typename decay<_Fn>::type, _A0, _A1, _A2, _A3, _A4 >::type _Tp;
  return _Tp (__f, __a0, __a1, __a2, __a3, __a4);
}
// 调用元数 = 6
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
typename _Bound_type6< typename decay<_Fn>::type, _A0, _A1, _A2, _A3, _A4, _A5 >::type
_Make_bound (const _Fn &__f, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
{
  typedef typename _Bound_type6< typename decay<_Fn>::type, _A0, _A1, _A2, _A3, _A4, _A5 >::type _Tp;
  return _Tp (__f, __a0, __a1, __a2, __a3, __a4, __a5);
}
// 调用元数 = 7
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
typename _Bound_type7< typename decay<_Fn>::type, _A0, _A1, _A2, _A3, _A4, _A5, _A6 >::type
_Make_bound (const _Fn &__f, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
{
  typedef typename _Bound_type7< typename decay<_Fn>::type, _A0, _A1, _A2, _A3, _A4, _A5, _A6 >::type _Tp;
  return _Tp (__f, __a0, __a1, __a2, __a3, __a4, __a5, __a6);
}
// 调用元数 = 8
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
typename _Bound_type8< typename decay<_Fn>::type, _A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7 >::type
_Make_bound (const _Fn &__f, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7)
{
  typedef typename _Bound_type8< typename decay<_Fn>::type, _A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7 >::type _Tp;
  return _Tp (__f, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

} // namespace callable
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_CALLABLE_INVOKE_HPP
