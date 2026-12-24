// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cstdint · 1.1.9 声明/链接审查（宏命名空间化边界，C++14 标准模式负向用例）
//
// 契约点：docs/test-contract/cxx14.md #18（`INT32_C` 等 `*_C` 常量构造宏与
// MIN/MAX 宏是 C 标准宏，只能进入全局命名空间，不是 `cxx14` 命名空间实体；
// 1.1.9 登记见报告 B-15）。公开头只做 `#include <stdint.h>` 转发宏，**不**提供
// `cxx14::INT32_C` 函数/包装/别名。若某次改动把 `*_C` 宏包装成命名空间内的
// 库实体（例如新增 `cxx14::INT32_C` 兼容函数或对象式宏），本 TU 会编译通过
// （COMPILED），从而暴露「把宿主宏伪装成库公开 API」的声明面越界。
// 语义：`cxx14::INT32_C(1)` 展开为 `cxx14::123456` 或 `cxx14::(1)` 等命名空间
// 限定后的非法记号序列（宏在预处理期展开，命名空间限定不作用于宏名），正确
// 实现下必编译失败（与 cstddef 的 `neg_cstddef_offsetof_not_namespaced.cpp`
// 同形先例）。
// 说明：只 include `<cxx14/cstdint.hpp>`；不引用 CXX14_DETAIL_* 或
// cxx14::detail::。
// 1.1.11 N1 依据：C++14 [cstdint.syn] / C99 7.18.2：INT32_C 等为预处理期宏，不是命名
// 空间实体；宏名不受 `cxx14::` 限定，展开后为非法记号序列。std:: 对拍：
// std::INT32_C(1) 同样报 expected unqualified-id（g++/clang++ -std=c++14）。
// NEG-STD: c++14
// NEG-EXPECT: expected unqualified-id
#include <cxx14/cstdint.hpp>

int bad_constant = cxx14::INT32_C(1); // NEG-LINE: INT32_C 是全局宏，不得以 cxx14::INT32_C 形式调用
