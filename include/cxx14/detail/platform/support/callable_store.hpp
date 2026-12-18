// -*- C++ -*-
// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cxx14/detail/platform/support/callable_store.hpp —— callable 存储/实参解包原语
//
// 本头把 future 的 _Bind_store/_Unwrap_arg、thread 的 _State_impl 存储、
// functional::bind 的绑定实参存储共用的**存储/解包原语**收敛成唯一一份，
// 供 detail/callable_invoke.hpp 的 0~8 元调用框架与 functional/bind.hpp 的
// reference_wrapper 解包路径复用。公开 `bind` 的占位符/子表达式机制
// （_Bind/_Bind_result/_bind_mu）有自己的语义，不属于本头的“最小公共原语”，
// 继续保留在 functional/bind.hpp。
//
// 归属：detail/ 内部实现，只允许库头包含。
//
// 异常安全：本头只定义纯类型映射与两个 trivial 取值函数，不抛异常；构造/拷贝
// 的异常安全由使用方按成员顺序构造（标准 RAII）保证。

#ifndef CXX14_DETAIL_CALLABLE_STORE_HPP
#define CXX14_DETAIL_CALLABLE_STORE_HPP 1

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>

namespace cxx14
{

// reference_wrapper 由 functional/reference_wrapper.hpp（functional 聚合头）定义。
// 本头是更底层的存储原语，只前置声明它：detail 细头不允许直接包含 functional
// 的细分头；同时避免 bind.hpp -> callable_store.hpp -> functional.hpp ->
// bind.hpp 的循环包含。_Unwrap_arg/_Bind_store 的成员函数体只在实例化时用
// get()/构造，届时调用方（future/thread/bind）已包含 functional 聚合头，类型完整。
template <typename _Tp>
class reference_wrapper;

namespace detail
{

// C++98 tag 载体的结果类型归一：tag<X> 视为 X（GCC 的 decay<X&&> == X）；
// future 的 async/packaged_task 结果类型计算使用。
template <typename _Tp>
struct __decay_arg
{
  typedef typename decay<_Tp>::type type;
};

template <typename _Tp>
struct __decay_arg<tag<_Tp> >
{
  typedef _Tp type;
};

namespace callable
{

// _Unwrap_arg：调用实参解包（GCC __bind_simple / invoke 的 reference 语义）
//
//   * reference_wrapper<T> → T&（std::ref/cref 的绑定实参在调用时还原引用）
//   * 其它                  → 原样 T&
// 唯一一份：future/thread 的存储调用、functional::bind 的 _bind_mu 都走这里。
template <typename _Tp>
struct _Unwrap_arg
{
  static _Tp &
  _M_get (_Tp &__t)
  {
    return __t;
  }
};

template <typename _Tp>
struct _Unwrap_arg<reference_wrapper<_Tp> >
{
  static _Tp &
  _M_get (reference_wrapper<_Tp> &__t)
  {
    return __t.get ();
  }
};

// _Bind_stored：callable 的存储类型（按值 decay 拷贝，GCC __bind_simple 同口径）
template <typename _Tp>
struct _Bind_stored
{
  typedef typename decay<_Tp>::type type;
};

// _Bind_store：绑定实参存储规则（future::_Bind_simple / thread 复用）
//
//   * 左值引用 _Tp& → reference_wrapper<_Tp>（保持引用语义；std::bind、
//     std::async、std::thread 对 std::ref 的同口径）
//   * 其余         → decay<_Tp>::type 的按值拷贝
// `param` 是构造形参类型（避免 C++98 的 const T& & 病态引用；左值引用特化
// 用 _Tp& 以便调用方传非常量左值）。
template <typename _Tp>
struct _Bind_store
{
  // 用 decay<const _Tp&>：与 decay<_Tp> 对普通类型等价，但保留“const 元素
  // 数组”中的 const（例如 const char[6] -> const char*）；按 decay<_Tp> 会得到
  // char*，无法从 const 数组构造。
  typedef typename decay<const _Tp &>::type type;
  typedef const _Tp &param;

  static type
  _M_make (const _Tp &__t)
  {
    return type (__t);
  }
};

template <typename _Tp>
struct _Bind_store<_Tp &>
{
  typedef reference_wrapper<_Tp> type;
  typedef _Tp &param;

  static type
  _M_make (_Tp &__t)
  {
    return type (__t);
  }
};

// move-only 可调用体的 tag 载体。
// cxx14::move(x) 产生 tag<T>（或 rvalue<T> 载体）。有 T(const tag<T>&) 移动
// 构造函数时（cxx14 移动协议）由该构造就地移动；否则回退到 T 的拷贝构造
//（仅拷贝对象 → 拷贝，符合 std::thread 的 MoveConstructible 要求）。
// 旧编译器（GCC 4.4.7 / Clang 3.4.2）没有内建 is_constructible，近似探针
// 只看隐式转换、不识别 explicit tag 构造，会把可移动可调用体误判为不可
// tag 构造而回退拷贝（GCC 4.4.7 上直接报私有 copy 硬错误）。这里改用
// move.hpp 的公开协议探针 has_tag_ctor（表达式 SFINAE；GCC 4.4.7/GCC 5.4
// 均可识别 explicit 公有 tag 构造）。has_tag_ctor 在 GCC 4.4.7 上对私有
// tag 构造仍可能硬错误（访问检查折叠差异），此为本轮已知 B 类边界。
template <typename _Tp, bool = ::cxx14::move_detail::has_tag_ctor<_Tp>::value>
struct _Bind_tag_init
{
  static const tag<_Tp> &
  _M_get (const tag<_Tp> &__t)
  {
    return __t;
  }
};

template <typename _Tp>
struct _Bind_tag_init<_Tp, false>
{
  static const _Tp &
  _M_get (const tag<_Tp> &__t)
  {
    return __t.get ();
  }
};

template <typename _Tp>
struct _Bind_store<tag<_Tp> >
{
  typedef _Tp type;
  typedef const tag<_Tp> &param;

  static type
  _M_make (const tag<_Tp> &__t)
  {
    return type (_Bind_tag_init<_Tp>::_M_get (__t));
  }
};

template <typename _Tp>
struct _Bind_store<rvalue<_Tp> >
{
  typedef _Tp type;
  typedef const rvalue<_Tp> &param;

  static type
  _M_make (const rvalue<_Tp> &__t)
  {
    return type (_Bind_tag_init<_Tp>::_M_get (static_cast<const tag<_Tp> &> (__t)));
  }
};

} // namespace callable
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_CALLABLE_STORE_HPP
