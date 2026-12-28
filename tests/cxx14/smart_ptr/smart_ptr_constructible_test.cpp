// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <memory>
#include <type_traits>

namespace
{

struct base_obj
{
};

struct derived_obj : base_obj
{
};

struct unrelated_obj
{
};

using cxx14_uptr = cxx14::unique_ptr<int>;
using std_uptr = std::unique_ptr<int>;
using cxx14_sptr = cxx14::shared_ptr<int>;
using std_sptr = std::shared_ptr<int>;
using cxx14_wptr = cxx14::weak_ptr<int>;
using std_wptr = std::weak_ptr<int>;

template <typename A, typename B>
bool same_result(bool a, bool b)
{
  return a == b;
}

}

TEST(SmartPtrCxx14Constructible, RawPointerConstructionMatchesStd)
{
  EXPECT_TRUE((same_result<cxx14_uptr, std_uptr>(
      cxx14::is_constructible<cxx14_uptr, int*>::value,
      std::is_constructible<std_uptr, int*>::value)));
  EXPECT_TRUE((same_result<cxx14_uptr, std_uptr>(
      cxx14::is_convertible<int*, cxx14_uptr>::value,
      std::is_convertible<int*, std_uptr>::value)));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_uptr, int*>::value == true));
  EXPECT_TRUE((cxx14::is_convertible<int*, cxx14_uptr>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_uptr, const int*>::value
               == std::is_constructible<std_uptr, const int*>::value));

  EXPECT_TRUE((cxx14::is_constructible<cxx14_sptr, int*>::value
               == std::is_constructible<std_sptr, int*>::value));
  EXPECT_TRUE((cxx14::is_convertible<int*, cxx14_sptr>::value
               == std::is_convertible<int*, std_sptr>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sptr, int*>::value == true));
  EXPECT_TRUE((cxx14::is_convertible<int*, cxx14_sptr>::value == false));

  EXPECT_TRUE((cxx14::is_constructible<cxx14::unique_ptr<int[]>, int*>::value
               == std::is_constructible<std::unique_ptr<int[]>, int*>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sptr, std::nullptr_t>::value
               == std::is_constructible<std_sptr, std::nullptr_t>::value));
}

TEST(SmartPtrCxx14Constructible, WeakPointerConstructionMatchesStd)
{
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sptr, cxx14_wptr>::value
               == std::is_constructible<std_sptr, std_wptr>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_wptr, cxx14_sptr>::value
               == std::is_convertible<std_wptr, std_sptr>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sptr, cxx14_wptr>::value == true));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_wptr, cxx14_sptr>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wptr, cxx14_sptr>::value
               == std::is_constructible<std_wptr, std_sptr>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wptr, cxx14_sptr>::value == true));
}

TEST(SmartPtrCxx14Constructible, DowncastConversionsAreConstrainedAndMatchStd)
{
  using cxx14_sb = cxx14::shared_ptr<base_obj>;
  using cxx14_sd = cxx14::shared_ptr<derived_obj>;
  using cxx14_wb = cxx14::weak_ptr<base_obj>;
  using cxx14_wd = cxx14::weak_ptr<derived_obj>;
  using std_sb = std::shared_ptr<base_obj>;
  using std_sd = std::shared_ptr<derived_obj>;
  using std_wb = std::weak_ptr<base_obj>;
  using std_wd = std::weak_ptr<derived_obj>;

  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_sb>::value
               == std::is_constructible<std_sd, std_sb>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_sb>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14::tag<cxx14_sb> >::value
               == std::is_constructible<std_sd, std_sb&&>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_sb, cxx14_sd>::value
               == std::is_convertible<std_sb, std_sd>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_sb, cxx14_sd>::value == false));

  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14_wb>::value
               == std::is_constructible<std_wd, std_wb>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14_wb>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14::tag<cxx14_wb> >::value
               == std::is_constructible<std_wd, std_wb&&>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_wb, cxx14_wd>::value
               == std::is_convertible<std_wb, std_wd>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_wb, cxx14_wd>::value == false));

  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14_sb>::value
               == std::is_constructible<std_wd, std_sb>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14_sb>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14::tag<cxx14_sb> >::value
               == std::is_constructible<std_wd, const std_sb&>::value));

  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_wb>::value
               == std::is_constructible<std_sd, std_wb>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_wb>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14::tag<cxx14_wb> >::value
               == std::is_constructible<std_sd, const std_wb&>::value));
}

TEST(SmartPtrCxx14Constructible, UpcastAndQualificationConversionsMatchStd)
{
  using cxx14_sb = cxx14::shared_ptr<base_obj>;
  using cxx14_sd = cxx14::shared_ptr<derived_obj>;
  using cxx14_scb = cxx14::shared_ptr<const base_obj>;
  using cxx14_csd = cxx14::shared_ptr<const derived_obj>;
  using cxx14_sv = cxx14::shared_ptr<void>;
  using cxx14_wb = cxx14::weak_ptr<base_obj>;
  using cxx14_wd = cxx14::weak_ptr<derived_obj>;
  using cxx14_wcv = cxx14::weak_ptr<const base_obj>;
  using cxx14_wv = cxx14::weak_ptr<void>;
  using std_sb = std::shared_ptr<base_obj>;
  using std_sd = std::shared_ptr<derived_obj>;
  using std_scb = std::shared_ptr<const base_obj>;
  using std_csd = std::shared_ptr<const derived_obj>;
  using std_sv = std::shared_ptr<void>;
  using std_wb = std::weak_ptr<base_obj>;
  using std_wd = std::weak_ptr<derived_obj>;
  using std_wcv = std::weak_ptr<const base_obj>;
  using std_wv = std::weak_ptr<void>;

  EXPECT_TRUE((cxx14::is_constructible<cxx14_sb, cxx14_sd>::value
               == std::is_constructible<std_sb, std_sd>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sb, cxx14_sd>::value == true));
  EXPECT_TRUE((cxx14::is_constructible<cxx14::shared_ptr<const base_obj>,
                                       cxx14_csd>::value
               == std::is_constructible<std::shared_ptr<const base_obj>,
                                        std_csd>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_sd, cxx14_sb>::value
               == std::is_convertible<std_sd, std_sb>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_sd, cxx14_sb>::value == true));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sb, cxx14::tag<cxx14_sd> >::value
               == std::is_constructible<std_sb, std_sd&&>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wb, cxx14_wd>::value
               == std::is_constructible<std_wb, std_wd>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wb, cxx14_wd>::value == true));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_wd, cxx14_wb>::value
               == std::is_convertible<std_wd, std_wb>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_wd, cxx14_wb>::value == true));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wb, cxx14::tag<cxx14_wd> >::value
               == std::is_constructible<std_wb, std_wd&&>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wb, cxx14_sd>::value
               == std::is_constructible<std_wb, std_sd>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wb, cxx14_sd>::value == true));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wb, cxx14::tag<cxx14_sd> >::value
               == std::is_constructible<std_wb, const std_sd&>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_sd, cxx14_wb>::value
               == std::is_convertible<std_sd, std_wb>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_sd, cxx14_wb>::value == true));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sb, cxx14_wd>::value
               == std::is_constructible<std_sb, std_wd>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sb, cxx14_wd>::value == true));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_wd, cxx14_sb>::value
               == std::is_convertible<std_wd, std_sb>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_wd, cxx14_sb>::value == false));

  EXPECT_TRUE((cxx14::is_constructible<cxx14_sb, cxx14_sb>::value
               == std::is_constructible<std_sb, std_sb>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wb, cxx14_wb>::value
               == std::is_constructible<std_wb, std_wb>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wb, cxx14_sb>::value
               == std::is_constructible<std_wb, std_sb>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sb, cxx14_wb>::value
               == std::is_constructible<std_sb, std_wb>::value));

  EXPECT_TRUE((cxx14::is_constructible<cxx14_scb, cxx14_sd>::value
               == std::is_constructible<std_scb, std_sd>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_scb, cxx14_sd>::value == true));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_scb, cxx14::tag<cxx14_sd> >::value
               == std::is_constructible<std_scb, std_sd&&>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_scb>::value
               == std::is_constructible<std_sd, std_scb>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_scb>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14::tag<cxx14_scb> >::value
               == std::is_constructible<std_sd, std_scb&&>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wcv, cxx14_sd>::value
               == std::is_constructible<std_wcv, std_sd>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wcv, cxx14_sd>::value == true));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14_sb>::value
               == std::is_constructible<std_wd, std_sb>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14::tag<cxx14_scb> >::value
               == std::is_constructible<std_wd, const std_scb&>::value));

  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_sv>::value
               == std::is_constructible<std_sd, std_sv>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_sv>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sv, cxx14_sd>::value
               == std::is_constructible<std_sv, std_sd>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sv, cxx14_sd>::value == true));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14_sv>::value
               == std::is_constructible<std_wd, std_sv>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wd, cxx14_sv>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wv, cxx14_sd>::value
               == std::is_constructible<std_wv, std_sd>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_wv, cxx14_sd>::value == true));

  using cxx14_su = cxx14::shared_ptr<unrelated_obj>;
  using std_su = std::shared_ptr<unrelated_obj>;
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_su>::value
               == std::is_constructible<std_sd, std_su>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_sd, cxx14_su>::value == false));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_su, cxx14_sd>::value
               == std::is_constructible<std_su, std_sd>::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14_su, cxx14_sd>::value == false));
  EXPECT_TRUE((cxx14::is_convertible<cxx14_sb, cxx14_su>::value
               == std::is_convertible<std_sb, std_su>::value));
}

TEST(SmartPtrCxx14Constructible, DowncastAssignmentFollowsGcc64Reference)
{
  using cxx14_sb = cxx14::shared_ptr<base_obj>;
  using cxx14_sd = cxx14::shared_ptr<derived_obj>;
  using cxx14_wb = cxx14::weak_ptr<base_obj>;
  using cxx14_wd = cxx14::weak_ptr<derived_obj>;
  using std_sb = std::shared_ptr<base_obj>;
  using std_sd = std::shared_ptr<derived_obj>;
  using std_wb = std::weak_ptr<base_obj>;
  using std_wd = std::weak_ptr<derived_obj>;

  EXPECT_TRUE((cxx14::is_assignable<cxx14_sb&, cxx14_sd&>::value
               == std::is_assignable<std_sb&, std_sd&>::value));
  EXPECT_TRUE((cxx14::is_assignable<cxx14_sb&, cxx14_sd&>::value == true));
  EXPECT_TRUE((cxx14::is_assignable<cxx14_wb&, cxx14_wd&>::value
               == std::is_assignable<std_wb&, std_wd&>::value));
  EXPECT_TRUE((cxx14::is_assignable<cxx14_wb&, cxx14_wd&>::value == true));
  EXPECT_TRUE((cxx14::is_assignable<cxx14_sd&, cxx14_sb&>::value == true));
  EXPECT_TRUE((cxx14::is_assignable<cxx14_wd&, cxx14_wb&>::value == true));
  EXPECT_TRUE((cxx14::is_assignable<cxx14_wd&, cxx14_sb&>::value == true));
}

TEST(SmartPtrCxx14Constructible, DefaultAndCopyConstructibleMatchesStd)
{
  EXPECT_TRUE((cxx14::is_default_constructible<cxx14_uptr>::value
               == std::is_default_constructible<std_uptr>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<cxx14_sptr>::value
               == std::is_default_constructible<std_sptr>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<cxx14_wptr>::value
               == std::is_default_constructible<std_wptr>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14_uptr>::value
               == std::is_copy_constructible<std_uptr>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14_sptr>::value
               == std::is_copy_constructible<std_sptr>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14_wptr>::value
               == std::is_copy_constructible<std_wptr>::value));
}
