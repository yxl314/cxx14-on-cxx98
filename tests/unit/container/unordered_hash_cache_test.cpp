// ===========================================================================
// unordered_hash_cache_test.cpp —— D-001：unordered_map/unordered_multimap
// 缓存用户 hash code（与 unordered_set/multiset 及 GCC 6.4 基线一致）
//
// 缺陷（v8.0.0）：map/multimap 的 `_Hashtable_traits` 第一参数
// （__cache_hash_code）被硬编码为 false，而 set/multiset 为 true：
//   * 建表时同一元素重复计算用户 hash（map 27 次 vs set 10 次）；
//   * rehash 期间再次调用用户 hash —— 用户 hash 抛异常时穿过 `throw()` 的
//     桶下标计算 -> std::terminate；rehash 被打断后桶/链不一致。
//
// 修复后（缓存 hash code，与 std C++14 / GCC 6.4 默认 __cache_default 一致）：
//   * 建表 hash 调用次数 == 元素数；
//   * rehash 不调用用户 hash（用户 hash 处于“抛异常”状态也不受影响）；
//   * insert 时用户 hash 抛异常可正常传播（可 catch），容器保持可用。
//
// 黑盒：只 include <cxx14/container/container.hpp>，不触 detail/。
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstddef>
#include <stdexcept>

namespace
{

long g_hash_calls = 0;
bool g_throw_armed = false;

struct CountingHash
{
  std::size_t
  operator()(int __x) const
  {
    ++g_hash_calls;
    if (g_throw_armed)
      throw std::runtime_error("user hash throws");
    return static_cast<std::size_t>(__x) * 2654435761u;
  }
};

struct Eq
{
  bool
  operator()(int __a, int __b) const
  { return __a == __b; }
};

typedef cxx14::unordered_map<int, int, CountingHash, Eq> UMap;
typedef cxx14::unordered_multimap<int, int, CountingHash, Eq> UMMap;
typedef cxx14::unordered_set<int, CountingHash, Eq> USet;
typedef cxx14::unordered_multiset<int, CountingHash, Eq> UMSet;

void
fill_map(UMap &__m)
{
  for (int __i = 0; __i < 10; ++__i)
    __m.insert(cxx14::pair<const int, int>(__i, __i * 10));
}

void
fill_multimap(UMMap &__m)
{
  for (int __i = 0; __i < 10; ++__i)
    __m.insert(cxx14::pair<const int, int>(__i, __i * 10));
}

void
fill_set(USet &__s)
{
  for (int __i = 0; __i < 10; ++__i)
    __s.insert(__i);
}

void
fill_multiset(UMSet &__s)
{
  for (int __i = 0; __i < 10; ++__i)
    __s.insert(__i);
}

} // namespace

// 建表：每个元素恰好算一次用户 hash（与 set 侧策略一致）。
TEST(UnorderedHashCache, MapBuildHashesOncePerElement)
{
  g_hash_calls = 0;
  UMap __m;
  fill_map(__m);
  EXPECT_EQ(10L, g_hash_calls);
  EXPECT_EQ(std::size_t(10), __m.size());
}

TEST(UnorderedHashCache, MultiMapBuildHashesOncePerElement)
{
  g_hash_calls = 0;
  UMMap __m;
  fill_multimap(__m);
  EXPECT_EQ(10L, g_hash_calls);
  EXPECT_EQ(std::size_t(10), __m.size());
}

// set 侧是既有基线：同样 = 元素数（防止 map/multimap 修复后策略漂移）。
TEST(UnorderedHashCache, SetBuildHashesOncePerElement)
{
  g_hash_calls = 0;
  USet __s;
  fill_set(__s);
  EXPECT_EQ(10L, g_hash_calls);

  g_hash_calls = 0;
  UMSet __ms;
  fill_multiset(__ms);
  EXPECT_EQ(10L, g_hash_calls);
}

// rehash 只搬运节点，不重新计算用户 hash。
TEST(UnorderedHashCache, RehashDoesNotCallUserHash)
{
  UMap __m;
  fill_map(__m);
  g_hash_calls = 0;
  __m.rehash(200);
  EXPECT_EQ(0L, g_hash_calls);
  EXPECT_EQ(std::size_t(10), __m.size());
  EXPECT_EQ(20, __m.find(2)->second);

  UMMap __mm;
  fill_multimap(__mm);
  g_hash_calls = 0;
  __mm.rehash(200);
  EXPECT_EQ(0L, g_hash_calls);

  USet __s;
  fill_set(__s);
  g_hash_calls = 0;
  __s.rehash(200);
  EXPECT_EQ(0L, g_hash_calls);
}

// rehash 不触碰用户 hash -> 用户 hash 抛异常也不会影响 rehash（不 terminate）。
TEST(UnorderedHashCache, RehashSurvivesThrowingHash)
{
  UMap __m;
  fill_map(__m);
  g_throw_armed = true;
  EXPECT_NO_THROW(__m.rehash(400));
  g_throw_armed = false;
  EXPECT_EQ(std::size_t(10), __m.size());
  EXPECT_EQ(30, __m.find(3)->second);
}

// insert 路径：用户 hash 抛异常必须正常传播（可 catch），且容器保持可用。
TEST(UnorderedHashCache, ThrowingHashOnInsertPropagatesAndContainerUsable)
{
  UMap __m;
  fill_map(__m);
  g_throw_armed = true;
  EXPECT_THROW(__m.insert(cxx14::pair<const int, int>(9999, 1)),
	       std::runtime_error);
  g_throw_armed = false;
  EXPECT_EQ(std::size_t(10), __m.size());
  EXPECT_EQ(__m.end(), __m.find(9999));

  __m.insert(cxx14::pair<const int, int>(777, 7));
  EXPECT_EQ(std::size_t(11), __m.size());
  ASSERT_NE(__m.end(), __m.find(777));
  EXPECT_EQ(7, __m.find(777)->second);
}

TEST(UnorderedHashCache, ThrowingHashOnMultiMapInsertPropagatesAndContainerUsable)
{
  UMMap __m;
  fill_multimap(__m);
  g_throw_armed = true;
  EXPECT_THROW(__m.insert(cxx14::pair<const int, int>(9999, 1)),
	       std::runtime_error);
  g_throw_armed = false;
  EXPECT_EQ(std::size_t(10), __m.size());

  __m.insert(cxx14::pair<const int, int>(777, 7));
  EXPECT_EQ(std::size_t(11), __m.size());
  EXPECT_EQ(std::size_t(1), __m.count(777));
}

// 缓存 hash code 不改变可观察的查找/插入/erase 语义（回归锚点）。
TEST(UnorderedHashCache, MapRoundTripWithCustomHash)
{
  UMap __m;
  fill_map(__m);
  for (int __i = 0; __i < 10; ++__i)
    EXPECT_EQ(__i * 10, __m[__i]);
  EXPECT_EQ(std::size_t(1), __m.erase(4));
  EXPECT_EQ(std::size_t(9), __m.size());
  EXPECT_EQ(__m.end(), __m.find(4));
  EXPECT_EQ(std::size_t(1), __m.count(5));
  EXPECT_EQ(std::size_t(0), __m.count(4));
}
