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
// 1.1.10（A-CONTAINER-1.1.10-004，F2 收口）：默认构造改私有、仅对
// `queue`/`stack`/`priority_queue` 友元开放（同 `__error_ctor_pass` 模式）：
// 1.1.9 默认构造 public 时 `{}` 空花括号可值初始化该空类，使 9 种越权形态
// （`queue(alloc, {})`、`queue(seq, alloc, {})`、`queue(copy, alloc, {})`、
// `stack` 3 种、`priority_queue(cmp, cont, alloc, {})`、
// `priority_queue(pq, alloc, {})`）仍被接受（C++14 / GCC 6.4 全拒）。私有默认
// 构造后这些形态均被拒（§3 负向 `neg_cxx14_adapter_empty_brace_pass_argument.cpp`）；
// 合法调用仍由省略实参或完整合法实参完成。拷贝构造保持公开：AppleClang 严格
// C++98 要求按值传递默认实参的临时量具有可访问拷贝构造
// （`-Wbind-to-temporary-copy`）；公开拷贝构造不开放 `{}` 越权（仍受私有默认
// 构造约束）。
//
// 本头不导出任何公开 API，只被 queue.hpp / stack.hpp / priority_queue.hpp 包含。
#ifndef CXX14_CONTAINER_ADAPTOR_CTOR_PASS_HPP
#define CXX14_CONTAINER_ADAPTOR_CTOR_PASS_HPP 1

namespace cxx14
{

// 前向声明（适配器定义在各自公开头；默认模板实参在那些定义处给出，此处不重复）。
template<typename _Tp, typename _Sequence>
class queue;
template<typename _Tp, typename _Sequence>
class stack;
template<typename _Tp, typename _Sequence, typename _Compare>
class priority_queue;

namespace detail
{
namespace container
{

/** @brief 适配器分配器扩展构造的 SFINAE 默认实参载体（空类，仅用于约束）。 */
struct __adaptor_ctor_pass
{
  __adaptor_ctor_pass(const __adaptor_ctor_pass &) { }

 private:
  __adaptor_ctor_pass() { }
  template<typename _Tp, typename _Sequence>
  friend class ::cxx14::queue;
  template<typename _Tp, typename _Sequence>
  friend class ::cxx14::stack;
  template<typename _Tp, typename _Sequence, typename _Compare>
  friend class ::cxx14::priority_queue;
};

} // namespace container
} // namespace detail
} // namespace cxx14

#endif // CXX14_CONTAINER_ADAPTOR_CTOR_PASS_HPP
