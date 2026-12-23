// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono_cxx14_link_odr_test 的跨 TU 辅助 TU（链接进同目标，不单独注册）。
// 1.1.9 task-225 声明与链接审查 2-TU 测试：在辅助 TU 内取 ratio 静态常量
// （ratio::num/den、ratio_add/multiply/divide/subtract 的 num/den）与时钟
// is_steady 的地址、调用头内 inline 的 now()/to_time_t/from_time_t/
// duration_cast/time_point_cast；主测试 TU 同时做相同操作并比较地址与结果，
// 共同例化类外定义与 inline 模板，验证 -O0 多 TU 链接无缺失/重复强符号且
// 指向同一实体。只经公开聚合头 <cxx14/chrono/chrono.hpp>。
#include <cxx14/chrono/chrono.hpp>

namespace cxx14_test_chrono_link
{

namespace
{

typedef cxx14::ratio<1, 2> r_half;
typedef cxx14::ratio_add<cxx14::ratio<1, 3>, cxx14::ratio<1, 6> > r_add;
typedef cxx14::ratio_multiply<cxx14::ratio<2, 3>, cxx14::ratio<3, 4> > r_mul;
typedef cxx14::ratio_divide<cxx14::ratio<1, 2>, cxx14::ratio<3, 4> > r_div;
typedef cxx14::ratio_subtract<cxx14::ratio<1, 2>, cxx14::ratio<1, 3> > r_sub;

} // namespace

const cxx14::intmax_t*
ratio_num_address_from_other_tu()
{
  return &r_half::num;
}

const cxx14::intmax_t*
ratio_den_address_from_other_tu()
{
  return &r_half::den;
}

const cxx14::intmax_t*
ratio_add_num_address_from_other_tu()
{
  return &r_add::num;
}

const cxx14::intmax_t*
ratio_multiply_den_address_from_other_tu()
{
  return &r_mul::den;
}

const cxx14::intmax_t*
ratio_divide_num_address_from_other_tu()
{
  return &r_div::num;
}

const cxx14::intmax_t*
ratio_subtract_den_address_from_other_tu()
{
  return &r_sub::den;
}

const bool*
system_is_steady_address_from_other_tu()
{
  return &cxx14::chrono::system_clock::is_steady;
}

const bool*
steady_is_steady_address_from_other_tu()
{
  return &cxx14::chrono::steady_clock::is_steady;
}

cxx14::chrono::system_clock::time_point
system_now_from_other_tu()
{
  return cxx14::chrono::system_clock::now();
}

cxx14::chrono::steady_clock::time_point
steady_now_from_other_tu()
{
  return cxx14::chrono::steady_clock::now();
}

long long
system_roundtrip_time_from_other_tu(long long seconds)
{
  return static_cast<long long>(
      cxx14::chrono::system_clock::to_time_t(
          cxx14::chrono::system_clock::from_time_t(seconds)));
}

cxx14::chrono::nanoseconds
duration_cast_from_other_tu(cxx14::chrono::seconds s)
{
  return cxx14::chrono::duration_cast<cxx14::chrono::nanoseconds>(s);
}

cxx14::chrono::time_point<cxx14::chrono::system_clock, cxx14::chrono::milliseconds>
time_point_cast_from_other_tu(cxx14::chrono::seconds s)
{
  typedef cxx14::chrono::time_point<cxx14::chrono::system_clock,
                                    cxx14::chrono::seconds> tp_seconds;
  return cxx14::chrono::time_point_cast<cxx14::chrono::milliseconds>(
      tp_seconds(s));
}

} // namespace cxx14_test_chrono_link
