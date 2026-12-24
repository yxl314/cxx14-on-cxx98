// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 [except.handle]/[syserr] `rethrow_exception` 为 `[[noreturn]]` 但非 `noexcept`；GCC 6.4 `bits/exception_ptr.h:67` 同形；反命题必败。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。
//
// error · 1.1.8 属性审查（标准属性，C++14 标准模式负向用例）
//
// 契约点：#12 `cxx14::rethrow_exception(exception_ptr)` 是 [[noreturn]]，但**不是**
// noexcept：GCC 6.4 基准 `bits/exception_ptr.h:67` 仅标
// `__attribute__((__noreturn__))` 而无 noexcept，C++14 [exception.ptr.overview]
// 同样只承诺 [[noreturn]]。[[noreturn]] 与 noexcept 正交：不得因 noreturn 误加
// noexcept 而改变异常规范（调用方的 noexcept 推断/静态检查会静默变化）。
// 反命题 static_assert(noexcept(rethrow_exception(exception_ptr()))) 必须失败；
// 若未来给 rethrow_exception 误加 noexcept，该断言会成立并编译通过（COMPILED），
// 从而暴露异常规范回归。只 include 公开聚合头；不引用 CXX14_DETAIL_* 或
// cxx14::detail::（测试纯度 R14）。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/error/error.hpp>

static_assert(noexcept(cxx14::rethrow_exception(cxx14::exception_ptr())), // NEG-LINE: rethrow_exception 为 [[noreturn]] 非 noexcept，本断言必失败
              "rethrow_exception must remain [[noreturn]] without noexcept (GCC 6.4 bits/exception_ptr.h:67)");
