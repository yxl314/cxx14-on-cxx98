// tuple 模块冒烟：聚合头自足性 + 公开名字可达性（Phase 1 重写第一步）。
#include <cxx14/tuple/tuple.hpp>

#include <gtest/gtest.h>

#include <cstddef>

TEST(TupleSmoke, AggregationHeaderWorks)
{
  cxx14::tuple<> t0;
  cxx14::tuple<int, double> t2(1, 2.5);
  EXPECT_EQ(1, cxx14::get<0>(t2));
  EXPECT_EQ(2.5, cxx14::get<1>(t2));
  EXPECT_TRUE((cxx14::tuple_size<cxx14::tuple<int, double> >::value == 2));
  (void)t0;
}
