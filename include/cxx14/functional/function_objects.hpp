// ===========================================================================
// cxx14/functional/function_objects.hpp —— 函数对象（GCC 6.4 C++14 分支改造）
//
// 来源：third_party/gcc-6.4/include/c++/6/bits/stl_function.h（1130 行），
// 取 __cplusplus == 201402L 实际编译到的分支。
//
// 与容器支撑层的合并：容器模块早已把 bits/stl_function.h 改造成
// cxx14/detail/container/functional.hpp（C++98 版，容器内部依赖
// detail::container::* 名字）。为避免同一组函数对象两份实现，本文件作为
// 函数对象模块的公共入口：
//   1. 引入容器支撑层（全部普通算术/比较/逻辑/位运算函数对象）；
//   2. 在 detail::container 上补齐 C++14 的透明函数对象（<void> 特化）：
//      比较与逻辑运算返回 bool，C++98 无 decltype 无法推导异构算术/位运算
//      返回类型，故算术/位运算透明特化跳过（文档化，见 docs/cxx14差分-02-STL.md）；
//   3. 在 cxx14 顶层提供 less 主模板与 less<void>（容器支撑层不导出 less，
//      因为 smart_ptr 兼容层历史占用该名字；本模块为独立包含函数对象时的
//      公共实现，与 smart_ptr 兼容层的合并计划见 docs/cxx14差分-02-STL.md §7）。
//
// C++17 移除项（negators / pointer_to_* / mem_fun* / binders / unary_function /
// binary_function）不实现（任务口径：C++14 分支保留的才移植）。
// ===========================================================================
#ifndef CXX14_FUNCTIONAL_FUNCTION_OBJECTS_HPP
#define CXX14_FUNCTIONAL_FUNCTION_OBJECTS_HPP 1

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/container/container.hpp>

namespace cxx14
{

namespace detail
{
namespace container
{

// GCC bits/stl_function.h 第 88-110 行 __is_transparent（C++14 分支）。
struct __is_transparent;  // undefined

template <>
struct greater<void>
{
  typedef __is_transparent is_transparent;

  template <typename _Tp, typename _Up>
  bool
  operator()(const _Tp& __t, const _Up& __u) const
  {
    return __t > __u;
  }
};

template <>
struct equal_to<void>
{
  typedef __is_transparent is_transparent;

  template <typename _Tp, typename _Up>
  bool
  operator()(const _Tp& __t, const _Up& __u) const
  {
    return __t == __u;
  }
};

template <>
struct not_equal_to<void>
{
  typedef __is_transparent is_transparent;

  template <typename _Tp, typename _Up>
  bool
  operator()(const _Tp& __t, const _Up& __u) const
  {
    return __t != __u;
  }
};

template <>
struct less_equal<void>
{
  typedef __is_transparent is_transparent;

  template <typename _Tp, typename _Up>
  bool
  operator()(const _Tp& __t, const _Up& __u) const
  {
    return __t <= __u;
  }
};

template <>
struct greater_equal<void>
{
  typedef __is_transparent is_transparent;

  template <typename _Tp, typename _Up>
  bool
  operator()(const _Tp& __t, const _Up& __u) const
  {
    return __t >= __u;
  }
};

template <>
struct logical_and<void>
{
  typedef __is_transparent is_transparent;

  template <typename _Tp, typename _Up>
  bool
  operator()(const _Tp& __t, const _Up& __u) const
  {
    return __t && __u;
  }
};

template <>
struct logical_or<void>
{
  typedef __is_transparent is_transparent;

  template <typename _Tp, typename _Up>
  bool
  operator()(const _Tp& __t, const _Up& __u) const
  {
    return __t || __u;
  }
};

template <>
struct logical_not<void>
{
  typedef __is_transparent is_transparent;

  template <typename _Tp>
  bool
  operator()(const _Tp& __t) const
  {
    return !__t;
  }
};

} // namespace container
} // namespace detail

// ---------------------------------------------------------------------------
// cxx14::less：GCC bits/stl_function.h 第 250-260 行主模板逐段改造。
// 独立包含功能对象模块时由本文件提供；与 smart_ptr 兼容层 ext_shim.hpp 的
// 同名定义合并由伞头集成者执行（merke 计划见 docs/cxx14差分-02-STL.md §7）。
// ---------------------------------------------------------------------------
// C++14 透明比较器契约（docs/test-contract/functional.md #2）：主模板带
// `= void` 默认实参，使 `cxx14::less<>` 在 C++98/11/14 下都合法；空模板
// 实参选择下面的 less<void> 特化（透明语义），非空实参仍走同质比较。
template <typename _Tp = void>
struct less
{
  typedef _Tp first_argument_type;
  typedef _Tp second_argument_type;
  typedef bool result_type;

  bool
  operator()(const _Tp& __x, const _Tp& __y) const
  {
    return __x < __y;
  }
};

// C++14 透明比较（less<void>）：返回 bool（C++98 无 decltype）。
template <>
struct less<void>
{
  typedef detail::container::__is_transparent is_transparent;

  template <typename _Tp, typename _Up>
  bool
  operator()(const _Tp& __t, const _Up& __u) const
  {
    return __t < __u;
  }
};

} // namespace cxx14

#endif // CXX14_FUNCTIONAL_FUNCTION_OBJECTS_HPP
