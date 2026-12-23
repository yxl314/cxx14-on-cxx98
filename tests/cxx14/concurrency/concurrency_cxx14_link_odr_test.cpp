// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// [C++14 链接/ODR 对拍] concurrency · 1.1.9 声明与链接审查（task-219）：
//   1. P0：枚举模拟类型（cv_status/future_errc/launch/future_status）的值初始化
//      口径 —— 本地 GCC 6.4 `enum class`（future:65-71/127-131/164-169、
//      condition_variable:62）值初始化/默认初始化得到 0，而不是首枚举值
//      （future_errc=1、launch=1）。C++98 用 struct + 未命名 enum 模拟 scoped
//      enum 时曾把默认实参写成 `= future_already_retrieved`/`= async`，导致
//      `future_errc()`/`launch()` 返回 1，与 GCC 6.4/标准值初始化不一致。
//      1.1.9 改为零值默认构造 + 只收 `_enum` 的带值构造（无默认实参）。
//   2. P0：detail::concurrency::execute_native_thread_routine 原为 `static`
//      （内部链接），被 inline 的 thread::_M_start_thread 取地址，违反
//      C++14 [basic.def.odr]/6；1.1.9 改为 `inline`（弱符号、跨 TU 同一实体）。
//      跨 TU 启动/join 的可观察行为由本文件 + 同目录 * _tu2.cpp 一起链接运行
//      验证（ODR 合规性另以 `nm` 符号表佐证，见 docs/验证/1.1.9/concurrency.md）。
//   3. B 类边界：thread::id 的 `operator==`/`operator<` 是 hidden friend（与
//      GCC 6.4 thread:90-107 同形），只能经表达式/ADL 找到；限定名
//      `cxx14::operator==` 不可见由负向用例锁定。`operator!=/<=/>/>=` 为
//      命名空间作用域 inline 函数（GCC 6.4 由 ==/< 派生，本库显式 inline）。
//   4. B 类边界：enum 模拟类型带值构造只收 `_enum`，`int` 不隐式转换（负向
//      neg_launch_implicit_int.cpp 锁定）；`cv_status` 可隐式转 `_enum`（契约
//      #13）。默认初始化（`T t;`）在真实 `enum class` 下为未初始化，本库模拟
//      载体恒为 0（B 类边界，登记于报告 §5）。
//
// 参考：本地 GCC 6.4 源码为唯一基准；宿主 ::std 仅作标准强制可观察语义
// （值初始化 0、枚举数值/位运算结果）的补充对照。
// 编译标准：-std=c++14（源文件级旗标，tests/CMakeLists.txt）；只经公开聚合头。
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <condition_variable>
#include <cstddef>
#include <future>
#include <thread>
#include <type_traits>

namespace cxx14_test_concurrency_link
{
// 同目录辅助 TU（concurrency_cxx14_link_odr_test_tu2.cpp）提供：
cxx14::thread::id thread_id_from_other_tu();
unsigned int hardware_concurrency_from_other_tu();
} // namespace cxx14_test_concurrency_link

// ---------------------------------------------------------------------------
// 1. 枚举载体：值初始化 0、枚举数值、launch 位运算（GCC 6.4 基线）
// ---------------------------------------------------------------------------
// CONTRACT: concurrency:13
// CONTRACT: concurrency:20
// CONTRACT: concurrency:21
// CONTRACT: concurrency:22
TEST(ConcurrencyLinkOdr, EnumValueInitAndCarrierValuesMatchGcc64)
{
  // 值初始化 / 列表初始化 / 默认初始化（本库模拟载体）均得到 0。
  EXPECT_EQ(0, static_cast<int>(cxx14::future_errc()));
  EXPECT_EQ(0, static_cast<int>(cxx14::future_errc{}));
  EXPECT_EQ(0, static_cast<int>(cxx14::launch()));
  EXPECT_EQ(0, static_cast<int>(cxx14::launch{}));
  EXPECT_EQ(0, static_cast<int>(cxx14::cv_status()));
  EXPECT_EQ(0, static_cast<int>(cxx14::cv_status{}));
  EXPECT_EQ(0, static_cast<int>(cxx14::future_status()));
  EXPECT_EQ(0, static_cast<int>(cxx14::future_status{}));

  // 唯一可移植可观察语义补充对照：宿主 std 的值初始化同样为 0（非枚举数值 oracle）。
  EXPECT_EQ(0, static_cast<int>(::std::future_errc()));
  EXPECT_EQ(0, static_cast<int>(::std::launch()));
  EXPECT_EQ(0, static_cast<int>(::std::cv_status()));
  EXPECT_EQ(0, static_cast<int>(::std::future_status()));

  // 枚举数值锁 GCC 6.4：future:65-71 / 127-131 / 164-169 / cv:62。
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

  // launch 位运算（GCC 6.4 future:133-162）：~ 为 int 按位取反。
  EXPECT_EQ(3, static_cast<int>(cxx14::launch::async | cxx14::launch::deferred));
  EXPECT_EQ(1, static_cast<int>(cxx14::launch::async & cxx14::launch::any));
  EXPECT_EQ(3, static_cast<int>(cxx14::launch::async ^ cxx14::launch::deferred));
  EXPECT_EQ(-2, static_cast<int>(~cxx14::launch(cxx14::launch::async)));
  EXPECT_EQ(-3, static_cast<int>(~cxx14::launch(cxx14::launch::deferred)));
  EXPECT_EQ(-4, static_cast<int>(~cxx14::launch(cxx14::launch::any)));

  // 默认构造的 future_errc 值 0 不命中任何具名错误码，仍可构成 error_code。
  EXPECT_EQ(0, cxx14::make_error_code(cxx14::future_errc()).value());
  EXPECT_EQ(4, cxx14::make_error_code(cxx14::future_errc::broken_promise).value());
}

// ---------------------------------------------------------------------------
// 2. thread::id 公开比较（hidden friend 经表达式/ADL 可见）与 hash
// ---------------------------------------------------------------------------
// CONTRACT: concurrency:2
TEST(ConcurrencyLinkOdr, ThreadIdPublicComparisonsAndHash)
{
  const cxx14::thread::id default_id;
  cxx14::thread::id captured;
  cxx14::thread thr([&captured]() { captured = cxx14::this_thread::get_id(); });
  const cxx14::thread::id main_id = cxx14::this_thread::get_id();
  thr.join();

  const cxx14::thread::id captured_copy = captured;
  const cxx14::thread::id default_copy;

  // 六个比较运算符均为公开表达式可用（独立对象避免同操作数恒真断言）。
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

// ---------------------------------------------------------------------------
// 3. 跨 TU 线程启动/join 链接与 ODR 可观察行为（2-TU）
// ---------------------------------------------------------------------------
// CONTRACT: concurrency:1
TEST(ConcurrencyLinkOdr, ThreadStartFromBothTusJoinAndReturnRealIds)
{
  const cxx14::thread::id default_id;
  const cxx14::thread::id main_id = cxx14::this_thread::get_id();

  // TU2 内联 thread 启动（同样例化 thread::_M_start_thread + 线程例程）。
  const cxx14::thread::id other_tu_id =
      cxx14_test_concurrency_link::thread_id_from_other_tu();
  EXPECT_TRUE(other_tu_id != default_id);
  EXPECT_TRUE(other_tu_id != main_id);

  // 本 TU 内联 thread 启动。
  cxx14::thread::id local_id;
  cxx14::thread thr([&local_id]() { local_id = cxx14::this_thread::get_id(); });
  thr.join();
  EXPECT_TRUE(local_id != default_id);
  EXPECT_TRUE(local_id != main_id);

  // 两 TU 的 hardware_concurrency 走同一 detail 实现，结果一致（非负提示值）。
  EXPECT_EQ(cxx14::thread::hardware_concurrency(),
            cxx14_test_concurrency_link::hardware_concurrency_from_other_tu());
}
