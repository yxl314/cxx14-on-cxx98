// ===========================================================================
// umbrella_test.cpp —— 伞头 <cxx14/cxx14.hpp> 的公开面覆盖（task-27）
//
// 18 公开模块口径把 cxx14.hpp（伞头）列为一个映射项；本文件是伞头专属的
// 最小 CTest 目标（只 include 伞头），保证“每个公开模块至少一个 CTest 目标”
// 对伞头也成立，并跨模块冒烟关键公开类型。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <typeinfo>

TEST(Cxx14Umbrella, smart_ptr_and_memory)
{
  cxx14::shared_ptr<int> __sp(new int(7));
  EXPECT_TRUE(__sp.get() != 0);
  EXPECT_EQ(*__sp, 7);
  EXPECT_EQ(__sp.use_count(), 1L);

  cxx14::unique_ptr<int> __up(new int(8));
  EXPECT_EQ(*__up, 8);
}

TEST(Cxx14Umbrella, containers)
{
  cxx14::vector<int> __v;
  __v.push_back(1);
  __v.push_back(2);
  EXPECT_EQ(__v.size(), static_cast<std::size_t>(2));
  EXPECT_EQ(__v[1], 2);

  cxx14::array<int, 2> __a = {{3, 4}};
  EXPECT_EQ(__a[0], 3);
  EXPECT_EQ(__a[1], 4);

  cxx14::map<int, int> __m;
  __m[1] = 5;
  EXPECT_EQ(__m[1], 5);
}

TEST(Cxx14Umbrella, utility_modules)
{
  cxx14::atomic<int> __a;
  __a.store(9);
  EXPECT_EQ(__a.load(), 9);

  cxx14::bitset<8> __b;
  __b.set(2);
  EXPECT_EQ(__b.count(), static_cast<std::size_t>(1));

  cxx14::tuple<int, int> __t(1, 2);
  EXPECT_EQ(cxx14::get<0>(__t), 1);
  EXPECT_EQ(cxx14::get<1>(__t), 2);

  cxx14::type_index __ti(typeid(int));
  EXPECT_TRUE(__ti == cxx14::type_index(typeid(int)));

  cxx14::chrono::milliseconds __ms(2);
  EXPECT_EQ(__ms.count(), 2);
}

TEST(Cxx14Umbrella, move_and_error_visible)
{
  // 伞头暴露公共模块聚合头；这些名字存在即可（行为由各模块自己的测试覆盖）。
  cxx14::error_code __ec;
  EXPECT_EQ(__ec.value(), 0);
}
