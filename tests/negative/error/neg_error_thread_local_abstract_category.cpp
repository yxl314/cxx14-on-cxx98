// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 [basic.start.static]/[class.abstract] 抽象类不可定义 `thread_local` 对象；宿主 std 同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。
//
// error · 1.1.8 属性审查（TLS，C++14 标准模式负向用例）
//
// 契约点：B6（error 公开 API 无 TLS 载体；C++14 用户可用 thread_local 承载可默认
// 构造/可析构的 error 对象，但 `cxx14::error_category` 是抽象类——GCC 6.4
// `<system_error>` 的 name()/message(int) 为纯虚，抽象性不因 thread_local 载体
// 放宽，也不得为 TLS 伪造可实例化/默认构造实现）。
// 语义：thread_local 定义抽象类对象必须编译失败；若未来给 error_category 补全
// 纯虚默认实现或提供可实例化载体，本 TU 会编译通过（COMPILED），从而暴露抽象
// 契约与 TLS 载体边界回归。只 include 公开聚合头；不引用 CXX14_DETAIL_* 或
// cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: abstract type|abstract class|cannot declare variable
#include <cxx14/error/error.hpp>

namespace {

void thread_local_abstract_category()
{
  thread_local cxx14::error_category category; // NEG-LINE: 抽象类型不可作为 thread_local 对象定义
  (void)category;
}

} // namespace

int main()
{
  thread_local_abstract_category();
  return 0;
}
