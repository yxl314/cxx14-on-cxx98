// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cxx14/detail/container/adaptor_ctor_pass.hpp —— 适配器分配器扩展构造的
// SFINAE 默认实参载体（`queue` / `stack` / `priority_queue` 共用，1.1.9 新增）。
//
// 背景：C++14 [queue.defn]/[stack.defn]/[priority.queue] 的分配器扩展构造用
// 函数模板默认实参 `template<typename _Alloc, typename _Requires = _Uses<_Alloc>>`
// 约束（GCC 6.4 `bits/stl_queue.h:154/159/163/167/171`、`bits/stl_stack.h:152/157/161/165`）；
// C++98 不允许函数模板默认实参，本库改用函数参数默认实参做 SFINAE。
// 旧形态 `typename enable_if<...>::type * = 0` 的形参类型是 `void*`，会把多余
// 实参 `0`/`nullptr`/任意空指针常量吸收进调用（如 `queue<int, AllocDeque> q(a, 0)`、
// `queue(d, a, 0)`、`priority_queue(cmp, cont, a, 0)`），比 C++14 / GCC 6.4 宽松
// （1.1.9 声明审查发现，P0）。改为空类类型默认实参后，合法调用由
// `__adaptor_ctor_pass()` 填充；越权的 `0`/指针/整数不能转换为空类，该候选被拒。
// 同因同治：`detail/container/pair.hpp` 的 `__pair_ctor_pass`、
// `include/cxx14/tuple/tuple.hpp` 的 `__tuple_ctor_pass`、
// `include/cxx14/error/system_error.hpp` 的 `__error_ctor_pass`。
//
// 本头不导出任何公开 API，只被 queue.hpp / stack.hpp / priority_queue.hpp 包含。
#ifndef CXX14_CONTAINER_ADAPTOR_CTOR_PASS_HPP
#define CXX14_CONTAINER_ADAPTOR_CTOR_PASS_HPP 1

namespace cxx14
{
namespace detail
{
namespace container
{

/** @brief 适配器分配器扩展构造的 SFINAE 默认实参载体（空类，仅用于约束）。 */
struct __adaptor_ctor_pass
{
  __adaptor_ctor_pass() { }
};

} // namespace container
} // namespace detail
} // namespace cxx14

#endif // CXX14_CONTAINER_ADAPTOR_CTOR_PASS_HPP
