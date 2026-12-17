// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// typeindex 跨 TU 契约的共享声明（不是 *_test.cpp，不单独注册为 CTest）。
//
// 契约 B1：内部链接类型 / 函数局部类型的跨 TU 身份由宿主 ABI 决定，本库必须
// 与宿主 std::type_info 判定完全一致（测试侧动态对拍，不硬编码平台期望）。
// 契约 B2：相等 type_index 的 hash_code 跨 TU 同值（数值本身不承诺）。
#ifndef CXX14_TESTS_TYPEINDEX_CROSS_TU_SHARED_HPP
#define CXX14_TESTS_TYPEINDEX_CROSS_TU_SHARED_HPP 1

#include <cstddef>
#include <typeinfo>

// 外部链接类型：两个 TU 定义必须一致（单一定义放在共享头里）。
struct cross_tu_shared_type
{
  int value;
};

// TU1/TU2 导出的查询函数
const std::type_info* cross_tu_hidden_type_tu1();
const std::type_info* cross_tu_local_class_type_tu2();
const std::type_info* cross_tu_shared_type_tu1();
const char* cross_tu_shared_type_name_tu1();
std::size_t cross_tu_shared_type_hash_tu1();
std::size_t cross_tu_shared_type_hash_tu2();
void namespace_helper_hidden_type();

#endif
