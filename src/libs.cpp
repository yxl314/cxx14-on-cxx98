// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 库实现 TU（库主体为 header-only；本 TU 提供两个必要的链接期实体）：
//   1. cxx14::smart_ptr_module_version()：版本标识，让下游确认链接到的实现版本；
//   2. cxx14::placeholders::_1.._29：标准 [func.bind.place] / GCC 6.4 要求的外部
//      链接常量对象，头文件只做 `extern const` 声明，定义集中在唯一 TU。
// 因为占位符定义在此，使用 cxx14::placeholders 的下游需要链接本库目标
// （cxx14::cxx14 / cxx14::smart_ptr / cxx14::functional 等均链接到它）。
//
// 版本串的唯一事实源是 include/cxx14/version.hpp 的 CXX14_VERSION_STRING；
// 这里只做字面量拼接（编译期完成，无运行期分配、不引入 C++98 之外特性），
// 保证「包版本 / 编译期版本宏 / 运行期函数」三者永不漂移。
#include <cxx14/version.hpp>
#include <cxx14/functional/functional.hpp>

namespace cxx14
{

const char *
smart_ptr_module_version()
{
  return "cxx14::smart_ptr " CXX14_VERSION_STRING
         " (pure C++98, ported from GCC 6.4 libstdc++)";
}

// 标准 [func.bind.place] / GCC 6.4 functional:687-696：占位符定义为外部链接的
// 常量对象。头文件 bind.hpp 已给出 extern const 声明，这里给出唯一强定义。
namespace placeholders
{

const _Placeholder<1> _1 = _Placeholder<1>();
const _Placeholder<2> _2 = _Placeholder<2>();
const _Placeholder<3> _3 = _Placeholder<3>();
const _Placeholder<4> _4 = _Placeholder<4>();
const _Placeholder<5> _5 = _Placeholder<5>();
const _Placeholder<6> _6 = _Placeholder<6>();
const _Placeholder<7> _7 = _Placeholder<7>();
const _Placeholder<8> _8 = _Placeholder<8>();
const _Placeholder<9> _9 = _Placeholder<9>();
const _Placeholder<10> _10 = _Placeholder<10>();
const _Placeholder<11> _11 = _Placeholder<11>();
const _Placeholder<12> _12 = _Placeholder<12>();
const _Placeholder<13> _13 = _Placeholder<13>();
const _Placeholder<14> _14 = _Placeholder<14>();
const _Placeholder<15> _15 = _Placeholder<15>();
const _Placeholder<16> _16 = _Placeholder<16>();
const _Placeholder<17> _17 = _Placeholder<17>();
const _Placeholder<18> _18 = _Placeholder<18>();
const _Placeholder<19> _19 = _Placeholder<19>();
const _Placeholder<20> _20 = _Placeholder<20>();
const _Placeholder<21> _21 = _Placeholder<21>();
const _Placeholder<22> _22 = _Placeholder<22>();
const _Placeholder<23> _23 = _Placeholder<23>();
const _Placeholder<24> _24 = _Placeholder<24>();
const _Placeholder<25> _25 = _Placeholder<25>();
const _Placeholder<26> _26 = _Placeholder<26>();
const _Placeholder<27> _27 = _Placeholder<27>();
const _Placeholder<28> _28 = _Placeholder<28>();
const _Placeholder<29> _29 = _Placeholder<29>();

} // namespace placeholders

} // namespace cxx14
