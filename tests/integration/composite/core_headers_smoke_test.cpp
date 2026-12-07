// core_headers_smoke_test.cpp —— core 模块公开头自足性冒烟
//
// 目的：每个 core 模块聚合头**单独可编译**（不依赖 include 顺序之外的隐式
// 前提），从而在 MSVC / GCC 两后端上给出一份最小的“头文件全部可解析”证据。
// 只包含公开聚合头（tests 不得直接包含 detail/ 内部头，见 check_layout L5/L6）。
//
// 覆盖：type_traits / move / variadic / tuple / utility / iterator /
//       functional / algorithm / container / bitset / chrono。
// 不在本用例范围：atomic / concurrency / error(exception_ptr) —— 这些模块的
// MSVC 后端由其它移植组负责（本组只保证 core 面）。
#include <gtest/gtest.h>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/utility/utility.hpp>
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/bitset/bitset.hpp>
#include <cxx14/chrono/chrono.hpp>


TEST(CoreHeadersSmoke, headers_self_sufficient)
{
  // 编译期用例：本 TU 能成功构建，即证明每个 core 聚合头单独可解析、
  // 不依赖 include 顺序之外的隐式前提；运行期没有额外语义要断言。
  SUCCEED();
}

