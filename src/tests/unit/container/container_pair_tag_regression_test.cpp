// ===========================================================================
// container_pair_tag_regression_test.cpp —— BUG-COMPOSITE-003 收尾回归（task-40）
//
// 关联容器（map/multimap/unordered_map）对 move-only 键的 emplace / insert /
// operator[] 端到端语义：节点内就地构造 pair<const K, V>（pair 的 tag 转发
// 构造 + 容器 args 转发），不产生额外拷贝；重复键时 operator[] 不消耗实参。
// 另覆盖 hashtable 就地 emplace 的异常安全（哈希抛出时节点被回收）。
//
// 对应报告：reports/fix_pair_tag.md
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <utility>

namespace
{

struct UptrLess
{
  bool operator()(const cxx14::unique_ptr<int> &__a,
                  const cxx14::unique_ptr<int> &__b) const
  {
    return *__a < *__b;
  }
};

struct UptrHash
{
  ::std::size_t operator()(const cxx14::unique_ptr<int> &__p) const
  {
    return static_cast< ::std::size_t>(*__p);
  }
};

// 可移动键：tag 构造搬空源，拷贝计数（验证“零拷贝”）
struct MoveKey
{
  static int copies;
  static int tag_moves;
  int v;

  explicit MoveKey(int __x) : v(__x) {}
  MoveKey(const MoveKey &__o) : v(__o.v) { ++copies; }
  MoveKey(const cxx14::tag<MoveKey> &__o) : v(__o.get().v)
  {
    ++tag_moves;
    __o.get().v = -1;
  }
  MoveKey &operator=(const MoveKey &__o)
  {
    v = __o.v;
    ++copies;
    return *this;
  }
  bool operator<(const MoveKey &__o) const { return v < __o.v; }
};

int MoveKey::copies = 0;
int MoveKey::tag_moves = 0;

struct MoveKeyHash
{
  ::std::size_t operator()(const MoveKey &__k) const
  {
    return static_cast< ::std::size_t>(__k.v);
  }
};

struct MoveKeyEqual
{
  bool operator()(const MoveKey &__a, const MoveKey &__b) const
  {
    return __a.v == __b.v;
  }
};

struct ThrowingHash
{
  static bool s_throw;
  ::std::size_t operator()(int __k) const
  {
    if (s_throw)
      throw 42;
    return static_cast< ::std::size_t>(__k);
  }
};

bool ThrowingHash::s_throw = false;

} // namespace

TEST(ContainerPairTag, map_move_only_key)
{
  typedef cxx14::unique_ptr<int> UP;
  cxx14::map<UP, int, UptrLess> __m;

  // emplace(tag<K>, V)
  UP __k(new int(1));
  __m.emplace(cxx14::move(__k), 10);
  EXPECT_TRUE(!__k);
  EXPECT_EQ(__m.size(), static_cast<std::size_t>(1));
  EXPECT_EQ(__m.begin()->second, 10);

  // insert(std::make_pair(tag<K>, V))
  UP __k2(new int(2));
  __m.insert(std::make_pair(cxx14::move(__k2), 20));
  EXPECT_TRUE(!__k2);
  EXPECT_EQ(__m.size(), static_cast<std::size_t>(2));
  UP __probe(new int(2));
  EXPECT_TRUE(__m.find(__probe) != __m.end());

  // operator[](tag<K>)：未命中插入 / 命中不消耗实参
  UP __k3(new int(3));
  __m[cxx14::move(__k3)] = 30;
  EXPECT_TRUE(!__k3);
  EXPECT_EQ(__m.size(), static_cast<std::size_t>(3));
  UP __k4(new int(3));
  __m[cxx14::move(__k4)] = 31;
  EXPECT_TRUE(__k4 && *__k4 == 3);
  EXPECT_EQ(__m.begin()->second, 10);
  EXPECT_EQ(__m.size(), static_cast<std::size_t>(3));
}

TEST(ContainerPairTag, multimap_move_only_key)
{
  typedef cxx14::unique_ptr<int> UP;
  cxx14::multimap<UP, int, UptrLess> __m;
  UP __k1(new int(4)), __k2(new int(4));
  __m.insert(std::make_pair(cxx14::move(__k1), 41));
  __m.insert(std::make_pair(cxx14::move(__k2), 42));
  EXPECT_TRUE(!__k1 && !__k2);
  EXPECT_EQ(__m.size(), static_cast<std::size_t>(2));
  cxx14::multimap<UP, int, UptrLess>::const_iterator __it = __m.begin();
  EXPECT_EQ(__it->second, 41);
  ++__it;
  EXPECT_EQ(__it->second, 42);
}

TEST(ContainerPairTag, unordered_map_move_only_key)
{
  typedef cxx14::unique_ptr<int> UP;
  cxx14::unordered_map<UP, int, UptrHash> __m;
  UP __k(new int(5));
  __m.emplace(cxx14::move(__k), 50);
  EXPECT_TRUE(!__k);
  EXPECT_EQ(__m.size(), static_cast<std::size_t>(1));
  UP __k2(new int(6));
  __m[cxx14::move(__k2)] = 60;
  EXPECT_TRUE(!__k2);
  EXPECT_EQ(__m.size(), static_cast<std::size_t>(2));
}

TEST(ContainerPairTag, zero_copy_paths)
{
  // map::emplace / insert(std::make_pair) / operator[] 均不产生拷贝
  typedef cxx14::map<MoveKey, int> M;
  M __m;
  MoveKey::copies = MoveKey::tag_moves = 0;
  MoveKey __k1(1);
  __m.emplace(cxx14::move(__k1), 10);
  EXPECT_EQ(MoveKey::copies, 0);
  EXPECT_EQ(MoveKey::tag_moves, 1);
  EXPECT_EQ(__k1.v, -1);

  MoveKey __k2(2);
  __m.insert(std::make_pair(cxx14::move(__k2), 20));
  EXPECT_EQ(MoveKey::copies, 0);
  EXPECT_EQ(MoveKey::tag_moves, 2);

  MoveKey __k3(3);
  __m[cxx14::move(__k3)] = 30;
  EXPECT_EQ(MoveKey::copies, 0);
  EXPECT_EQ(MoveKey::tag_moves, 3);
  EXPECT_EQ(__m.size(), static_cast<std::size_t>(3));

  // 命中已存在键：operator[] 不消耗实参、无拷贝
  MoveKey::copies = MoveKey::tag_moves = 0;
  MoveKey __k4(3);
  __m[cxx14::move(__k4)] = 31;
  EXPECT_EQ(MoveKey::copies, 0);
  EXPECT_EQ(MoveKey::tag_moves, 0);
  EXPECT_EQ(__k4.v, 3);
}

TEST(ContainerPairTag, trivial_key_tag_fallback)
{
  // 平凡键（int）没有 tag 移动入口：operator[](tag<int>) 退回拷贝形态
  cxx14::map<int, int> __m;
  int __key = 30;
  cxx14::tag<int> __kt(__key);
  __m[__kt] = 300;
  EXPECT_EQ(__m.size(), static_cast<std::size_t>(1));
  EXPECT_EQ(__m.at(30), 300);

  cxx14::unordered_map<int, int> __u;
  cxx14::tag<int> __kt2(__key);
  __u[__kt2] = 301;
  EXPECT_EQ(__u.size(), static_cast<std::size_t>(1));
  EXPECT_EQ(__u.at(30), 301);
}

TEST(ContainerPairTag, hashtable_emplace_exception_safety)
{
  // 哈希抛出时：就地构造的节点必须被回收（否则泄漏/双析构）
  cxx14::unordered_map<int, int, ThrowingHash> __m;
  ThrowingHash::s_throw = true;
  bool __threw = false;
  try
    {
      __m.emplace(1, 10);
    }
  catch (int)
    {
      __threw = true;
    }
  EXPECT_TRUE(__threw);
  EXPECT_TRUE(__m.empty());

  // 恢复后正常工作
  ThrowingHash::s_throw = false;
  __m.emplace(1, 10);
  EXPECT_EQ(__m.size(), static_cast<std::size_t>(1));
  EXPECT_EQ(__m.at(1), 10);
}

TEST(ContainerPairTag, copyable_key_regression)
{
  cxx14::map<int, int> __m;
  __m.emplace(1, 10);
  __m.insert(std::make_pair(2, 20));
  __m[3] = 30;
  EXPECT_EQ(__m.size(), static_cast<std::size_t>(3));
  EXPECT_EQ(__m.at(1), 10);
  EXPECT_EQ(__m.at(2), 20);
  EXPECT_EQ(__m.at(3), 30);

  cxx14::unordered_map<int, int> __u;
  __u.emplace(1, 11);
  __u.insert(std::make_pair(2, 22));
  __u[3] = 33;
  EXPECT_EQ(__u.size(), static_cast<std::size_t>(3));
  EXPECT_EQ(__u.at(1), 11);
  EXPECT_EQ(__u.at(2), 22);
  EXPECT_EQ(__u.at(3), 33);
}
