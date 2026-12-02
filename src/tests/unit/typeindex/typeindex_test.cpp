// ===========================================================================
// typeindex_test.cpp —— cxx14::type_index 自测（由 bitset_typeindex_test.cpp 拆分）
//
// 覆盖：构造、==/!=/</<=/>/>=、hash_code/name、hash<type_index>、容器键用法
// （cxx14::map / cxx14::set 以 type_index 为键）。C++14 下与 std::type_index 的
// 差分由 integration/bitset/bitset_typeindex_cxx14_diff_test.cpp 覆盖。
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/container/container.hpp>

#include <string>
#include <typeinfo>

TEST(Typeindex, basic)
{
  cxx14::type_index ti(typeid(int));
  cxx14::type_index ti2(typeid(int));
  cxx14::type_index td(typeid(double));

  EXPECT_TRUE(ti == ti2);
  EXPECT_TRUE(!(ti != ti2));
  EXPECT_TRUE(ti != td);
  EXPECT_EQ(ti.hash_code(), ti2.hash_code());
  EXPECT_TRUE(ti.hash_code() != td.hash_code());
  EXPECT_EQ(std::string(ti.name()), std::string(typeid(int).name()));
  EXPECT_EQ(std::string(td.name()), std::string(typeid(double).name()));

  // 严格弱序（std::map 键要求）
  EXPECT_TRUE(!(ti < ti2));
  EXPECT_TRUE(ti < td || td < ti);
  EXPECT_TRUE(ti <= ti2);
  EXPECT_TRUE(ti >= ti2);
  bool consistent = (ti < td) ? !(td < ti) : true;
  EXPECT_TRUE(consistent);

  // hash<type_index>
  cxx14::hash<cxx14::type_index> h;
  EXPECT_EQ(h(ti), ti.hash_code());
  EXPECT_EQ(h(ti), h(ti2));
  cxx14::hash<cxx14::type_index>::result_type r = h(td);
  (void)r;

  // 容器键用法
  cxx14::map<cxx14::type_index, int> m;
  m[ti] = 1;
  m[td] = 2;
  EXPECT_EQ(m.size(), std::size_t(2));
  EXPECT_EQ(m[ti], 1);
  EXPECT_EQ(m[td], 2);

  cxx14::set<cxx14::type_index> st;
  st.insert(ti);
  st.insert(ti2);
  st.insert(td);
  EXPECT_EQ(st.size(), std::size_t(2));

  // std::map 键用法（宿主 C++98 也有 std::type_info 排序，但用自定义比较器）
}
