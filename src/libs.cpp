// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/version.hpp>
#include <cxx14/functional/functional.hpp>

// 本库唯一实现 TU：header-only 库的两个链接期锚点——
// 1) 全库版本标识 cxx14_module_version()（旧名 smart_ptr_module_version()
//    为 1.x 历史兼容转发，两者返回同一字符串）；
// 2) cxx14::placeholders::_1.._29 的外部链接定义（标准 [func.support]/
//    引用要求的对象定义，此前声明在 functional 头中，使用 placeholders 的
//    下游必须链接本库目标）。

namespace cxx14
{

const char *
cxx14_module_version()
{
  return "cxx14 " CXX14_VERSION_STRING
         " (pure C++98, ported from GCC 6.4 libstdc++)";
}

// 1.x 历史名（见 version.hpp 注释）：恒转发，返回同一字符串。
const char *
smart_ptr_module_version()
{
  return cxx14_module_version();
}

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

}

}
