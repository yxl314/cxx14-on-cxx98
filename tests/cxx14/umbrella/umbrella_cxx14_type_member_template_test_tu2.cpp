// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// umbrella/version · 1.1.10 类型 / 成员 / 模板属性（C++14 辅助 TU）
//
// 本 TU 仅承载显式实例化定义（explicit instantiation definition），由
// tests/CMakeLists.txt 按 `<stem>_*.cpp` 自动链接进主测试目标，不单独注册
// CTest。主 TU 以 `extern template` 声明同一批实例化，两 TU 混链验证：
//   * 伞头聚合下代表性公开类模板的默认模板实参（array/pair/tuple/duration/
//     shared_ptr/unique_ptr/function/bitset 的默认参数族）在跨 TU 实例化时
//     归一到同一组弱符号定义（无重复强符号、无未定义引用）；
//   * `template struct/class` 标签与头内声明一致（struct 模板用 `struct`，
//     class 模板用 `class`，避免 -Wmismatched-tags）。
//
// 契约行：docs/test-contract/cxx14.md §1 #27（1.1.10 umbrella/version 类型/成员/
// 模板属性）；只 include 公开聚合头，不引用实现细节名（铁面测试规范 R14）。

#include <cxx14/cxx14.hpp>

template struct cxx14::array<int, 3>;
template class cxx14::bitset<65>;
template struct cxx14::pair<int, long>;
template class cxx14::tuple<int, char>;
template struct cxx14::chrono::duration<int>;
template class cxx14::shared_ptr<int>;
template class cxx14::unique_ptr<int>;
template class cxx14::function<int(int)>;
