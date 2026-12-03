// ===========================================================================
// typeindex_hash_cxx14_diff_test.cpp —— C++14 编译模式下的 type_index hash_code
// 单一定义回归（BUG-TYPEINDEX-002）。
//
// 背景：GCC 6.4 原文的 hash_code() 在 __cplusplus >= 201103L 时委托宿主
// std::type_info::hash_code()，C++98 时走 name() 字节哈希。同一 inline 成员
// 两套定义 ⇒ 混合标准 TU 链接进同一程序时 ODR 违规（同一类型两个 hash 值，
// 跨 TU unordered_map 键查找静默失败，-O1+ 现形）。修复为与 __cplusplus
// 无关的单一定义（name() 字节哈希）。
//
// 本 TU 由 CMake 按路径含 `_cxx14_diff` 以 C++14 编译（C++98 门禁不编译）；
// 它把“C++14 模式也必须走 name() 字节哈希”固定下来：
//   - 修前（C++14 走宿主 hash_code）第一条断言必失败；
//   - 修后与同目录 typeindex_test.cpp（C++98 模式）锚定同一份定义。
//
// 编译运行（开发机 C++14）：
//   g++ -std=c++14 -O2 -Wall -Wextra -pedantic -I <repo>/src/include
//       src/tests/unit/typeindex/typeindex_hash_cxx14_diff_test.cpp
//       -o /tmp/ti_hash_diff && /tmp/ti_hash_diff
// ===========================================================================
#include <gtest/gtest.h>

#if __cplusplus < 201402L
# error "本差分 TU 需 -std=c++14 或更高（CMake 按路径含 _cxx14_diff 设 CXX_STANDARD 14）"
#endif

#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/container/container.hpp>

#include <cstring>
#include <typeindex>
#include <typeinfo>

namespace
{
struct HashDiffA
{
  int x;
};

struct HashDiffB
{
};
}

// 单一定义锚点：C++14 模式下 hash_code() 仍必须是 name() 字节哈希
// （与 C++98 模式逐位相同，跨标准 ODR 一致）。
TEST(TypeindexHashDiff, singleDefinition)
{
  typedef cxx14::type_index ti_t;
  const ti_t tis[3] = {ti_t(typeid(int)), ti_t(typeid(HashDiffA)),
                       ti_t(typeid(HashDiffB))};

  for (int i = 0; i < 3; ++i)
    {
      const char* name = tis[i].name();
      const std::size_t len = std::strlen(name);
      EXPECT_EQ(tis[i].hash_code(),
                cxx14::container::_Hash_impl::hash(name, len))
          << "hash_code() 走回宿主 std::type_info::hash_code() 即 ODR 违规回归";
      EXPECT_EQ(cxx14::hash<ti_t>()(tis[i]), tis[i].hash_code());
    }
}

// 与宿主 std::type_index 的可观察语义对照（不比较 hash 数值本身——算法不同，
// 只比较：等值关系、hash 的一致性/稳定性、hash<type_index> 契约）。
TEST(TypeindexHashDiff, behaviorVsStd)
{
  std::type_index s1(typeid(int)), s2(typeid(int)), s3(typeid(double));
  cxx14::type_index c1(typeid(int)), c2(typeid(int)), c3(typeid(double));

  EXPECT_EQ(s1 == s2, c1 == c2);
  EXPECT_EQ(s1 != s3, c1 != c3);
  EXPECT_EQ(s1 < s3, c1 < c3);
  EXPECT_EQ(s1.hash_code() == s2.hash_code(), c1.hash_code() == c2.hash_code());
  EXPECT_EQ(s1.hash_code() != s3.hash_code(), c1.hash_code() != c3.hash_code());
  EXPECT_STREQ(s1.name(), c1.name());

  std::hash<std::type_index> sh;
  cxx14::hash<cxx14::type_index> ch;
  EXPECT_EQ(sh(s1) == s1.hash_code(), ch(c1) == c1.hash_code());
  EXPECT_EQ(sh(s1) == sh(s2), ch(c1) == ch(c2));
}

// BUG-TYPEINDEX-001 在 C++14 模式的回归：type_index 作 unordered 键时
// swap()/operator= 必须可编译并保持语义（与 C++98 模式同一触发面）。
TEST(TypeindexHashDiff, unorderedKeySwapInCxx14Mode)
{
  typedef cxx14::unordered_map<cxx14::type_index, int> map_t;
  map_t a;
  a[cxx14::type_index(typeid(int))] = 1;
  map_t b;
  b[cxx14::type_index(typeid(double))] = 2;

  a.swap(b);
  EXPECT_EQ(a.size(), std::size_t(1));
  EXPECT_EQ(b.size(), std::size_t(1));
  EXPECT_EQ(a.count(cxx14::type_index(typeid(double))), std::size_t(1));

  map_t c;
  c = b;
  EXPECT_EQ(c.size(), std::size_t(1));
  EXPECT_EQ(c[cxx14::type_index(typeid(int))], 1);

  cxx14::swap(a, c);
  EXPECT_EQ(a.size(), std::size_t(1));
  EXPECT_EQ(c.size(), std::size_t(1));

  typedef cxx14::unordered_set<cxx14::type_index> set_t;
  set_t s1, s2;
  s1.insert(cxx14::type_index(typeid(int)));
  s2.insert(cxx14::type_index(typeid(double)));
  s1.swap(s2);
  EXPECT_EQ(s1.count(cxx14::type_index(typeid(double))), std::size_t(1));
}
