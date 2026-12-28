// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <condition_variable>
#include <cstddef>
#include <future>
#include <thread>
#include <type_traits>

namespace cxx14_test_concurrency_link
{
cxx14::thread::id thread_id_from_other_tu();
unsigned int hardware_concurrency_from_other_tu();
}

TEST(ConcurrencyLinkOdr, EnumValueInitAndCarrierValuesMatchGcc64)
{
  EXPECT_EQ(0, static_cast<int>(cxx14::future_errc()));
  EXPECT_EQ(0, static_cast<int>(cxx14::future_errc{}));
  EXPECT_EQ(0, static_cast<int>(cxx14::launch()));
  EXPECT_EQ(0, static_cast<int>(cxx14::launch{}));
  EXPECT_EQ(0, static_cast<int>(cxx14::cv_status()));
  EXPECT_EQ(0, static_cast<int>(cxx14::cv_status{}));
  EXPECT_EQ(0, static_cast<int>(cxx14::future_status()));
  EXPECT_EQ(0, static_cast<int>(cxx14::future_status{}));

  EXPECT_EQ(0, static_cast<int>(::std::future_errc()));
  EXPECT_EQ(0, static_cast<int>(::std::launch()));
  EXPECT_EQ(0, static_cast<int>(::std::cv_status()));
  EXPECT_EQ(0, static_cast<int>(::std::future_status()));

  EXPECT_EQ(1, static_cast<int>(cxx14::future_errc::future_already_retrieved));
  EXPECT_EQ(2, static_cast<int>(cxx14::future_errc::promise_already_satisfied));
  EXPECT_EQ(3, static_cast<int>(cxx14::future_errc::no_state));
  EXPECT_EQ(4, static_cast<int>(cxx14::future_errc::broken_promise));
  EXPECT_EQ(1, static_cast<int>(cxx14::launch::async));
  EXPECT_EQ(2, static_cast<int>(cxx14::launch::deferred));
  EXPECT_EQ(3, static_cast<int>(cxx14::launch::any));
  EXPECT_EQ(0, static_cast<int>(cxx14::future_status::ready));
  EXPECT_EQ(1, static_cast<int>(cxx14::future_status::timeout));
  EXPECT_EQ(2, static_cast<int>(cxx14::future_status::deferred));
  EXPECT_EQ(0, static_cast<int>(cxx14::cv_status::no_timeout));
  EXPECT_EQ(1, static_cast<int>(cxx14::cv_status::timeout));

  EXPECT_EQ(3, static_cast<int>(cxx14::launch::async | cxx14::launch::deferred));
  EXPECT_EQ(1, static_cast<int>(cxx14::launch::async & cxx14::launch::any));
  EXPECT_EQ(3, static_cast<int>(cxx14::launch::async ^ cxx14::launch::deferred));
  EXPECT_EQ(-2, static_cast<int>(~cxx14::launch(cxx14::launch::async)));
  EXPECT_EQ(-3, static_cast<int>(~cxx14::launch(cxx14::launch::deferred)));
  EXPECT_EQ(-4, static_cast<int>(~cxx14::launch(cxx14::launch::any)));

  EXPECT_EQ(0, cxx14::make_error_code(cxx14::future_errc()).value());
  EXPECT_EQ(4, cxx14::make_error_code(cxx14::future_errc::broken_promise).value());
}

TEST(ConcurrencyLinkOdr, ThreadIdPublicComparisonsAndHash)
{
  const cxx14::thread::id default_id;
  cxx14::thread::id captured;
  cxx14::thread thr([&captured]() { captured = cxx14::this_thread::get_id(); });
  const cxx14::thread::id main_id = cxx14::this_thread::get_id();
  thr.join();

  const cxx14::thread::id captured_copy = captured;
  const cxx14::thread::id default_copy;

  EXPECT_TRUE(captured == captured_copy);
  EXPECT_FALSE(captured == default_id);
  EXPECT_TRUE(captured != default_id);
  EXPECT_TRUE(captured != main_id);
  EXPECT_TRUE((captured < main_id) || (main_id < captured));
  EXPECT_TRUE(captured <= captured_copy);
  EXPECT_TRUE(captured >= captured_copy);
  EXPECT_FALSE(captured_copy < captured);
  EXPECT_FALSE(captured_copy > captured);
  EXPECT_TRUE(default_id == default_copy);
  EXPECT_FALSE(default_id != default_copy);
  EXPECT_TRUE(default_id <= default_copy);
  EXPECT_TRUE(default_id >= default_copy);

  cxx14::hash<cxx14::thread::id> hasher;
  EXPECT_EQ(hasher(captured), hasher(captured_copy));
  EXPECT_EQ(hasher(default_id), hasher(default_copy));
}

TEST(ConcurrencyLinkOdr, ThreadStartFromBothTusJoinAndReturnRealIds)
{
  const cxx14::thread::id default_id;
  const cxx14::thread::id main_id = cxx14::this_thread::get_id();

  const cxx14::thread::id other_tu_id =
      cxx14_test_concurrency_link::thread_id_from_other_tu();
  EXPECT_TRUE(other_tu_id != default_id);
  EXPECT_TRUE(other_tu_id != main_id);

  cxx14::thread::id local_id;
  cxx14::thread thr([&local_id]() { local_id = cxx14::this_thread::get_id(); });
  thr.join();
  EXPECT_TRUE(local_id != default_id);
  EXPECT_TRUE(local_id != main_id);

  EXPECT_EQ(cxx14::thread::hardware_concurrency(),
            cxx14_test_concurrency_link::hardware_concurrency_from_other_tu());
}
