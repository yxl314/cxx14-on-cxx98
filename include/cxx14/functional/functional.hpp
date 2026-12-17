// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cxx14/functional/functional.hpp —— 函数对象模块聚合头（GCC 6.4 C++14 分支改造）。
//
// 函数对象模块的唯一公共聚合入口：伞头 <cxx14/cxx14.hpp> 经本头引入函数对象全家、
// 适配器与 <functional> 公开设施（C++98 词汇替换矩阵见 docs/cxx14差分-02-STL.md）。
// 聚合内容（按 GCC 头文件顺序）：
//   function_objects.hpp/invoke.hpp/reference_wrapper.hpp/mem_fn.hpp/bind.hpp/function.hpp
#ifndef CXX14_FUNCTIONAL_FUNCTIONAL_HPP
#define CXX14_FUNCTIONAL_FUNCTIONAL_HPP 1


#include <cxx14/functional/function_objects.hpp>
#include <cxx14/functional/result_of.hpp>
#include <cxx14/functional/invoke.hpp>
#include <cxx14/functional/reference_wrapper.hpp>
#include <cxx14/functional/mem_fn.hpp>
#include <cxx14/functional/bind.hpp>
#include <cxx14/functional/function.hpp>

// 公开面：`cxx14::result_of<F(Args...)>` 是 C++14 的公开标准名（不再是内部契约）。
// 按 TR1 弱结果类型口径实现（C++98 无 decltype）：函数对象取 F::result_type；函数/成员
// 函数指针由类型本身推导；成员数据指针给 _Res&；reference_wrapper<T> 委托底层 T；
// 无 result_type 的对象没有 ::type（SFINAE 干净失败）。
// B 类边界（docs/test-contract/functional.md #53）：实参类型不参与推导；C++98 无 alias
// template，不提供 result_of_t（写 typename cxx14::result_of<...>::type）；纯 C++98 的
// `result_of<F(int)>` 按函数类型书写，引用/const 可调用体经 remove_reference 处理。
namespace cxx14
{

using detail::functional::result_of;

// owner 内部契约（非 std 公共 API；跨模块只允许经本聚合头使用）：future/async 需要
// C++98 版 result_of 与 weak-result 检测，这里显式公开为 functional_contract::*，
// 避免消费方直接引用 detail::functional::*；using-declaration 绑定同一实体。
namespace functional_contract
{

using detail::functional::result_of;
using detail::functional::_Weak_has;

} // namespace functional_contract
} // namespace cxx14

#endif // CXX14_FUNCTIONAL_FUNCTIONAL_HPP
