// ===========================================================================
// src/tests/unit/container/container_hashtable_platform_abstraction_test.cpp
//
// task-109 回归：hashtable_policy 的节点对齐存储已从 libstdc++ 内部
// `__gnu_cxx::__aligned_buffer` 兼容垫片切换为平台 support 的唯一实现
// `cxx14::detail::aligned_buffer`。本 TU 固化替换后的公开行为：
//
//   * unordered_map / unordered_set 的插入、查找、删除、rehash、clear；
//   * over-aligned 值类型（32/64/256）在节点内的地址对齐（插入/查找/
//     删除/重哈希后仍然对齐）；
//   * 只断言公开可观察行为（元素值、size/count、地址对齐），不依赖
//     节点布局、节点大小或具体存储实现。
// ===========================================================================

#include <gtest/gtest.h>

#include <cstddef>

#include <cxx14/container/container.hpp>

namespace
{

struct CXX14_ALIGNAS(32) Aligned32
{
  int v;
};

struct CXX14_ALIGNAS(64) Aligned64
{
  int v;
};

struct CXX14_ALIGNAS(256) Aligned256
{
  int v;
};

struct Aligned64Hash
{
  std::size_t
  operator()(const Aligned64& __a) const
  {
    return static_cast<std::size_t>(__a.v);
  }
};

struct Aligned64Eq
{
  bool
  operator()(const Aligned64& __a, const Aligned64& __b) const
  {
    return __a.v == __b.v;
  }
};

void
check_aligned(const void* __p, std::size_t __align, const char* __what)
{
  std::size_t __addr = reinterpret_cast<std::size_t>(__p);
  EXPECT_EQ(__addr % __align, static_cast<std::size_t>(0))
      << __what << " 地址未按 " << __align << " 对齐: " << __addr;
}

// ---------------------------------------------------------------------------
// unordered_map：插入/查找/删除/rehash/clear。
// ---------------------------------------------------------------------------
TEST(ContainerHashtablePlatformAbstraction, unordered_map_crud)
{
  cxx14::unordered_map<int, int> __m;

  for (int __i = 0; __i < 64; ++__i)
    __m[__i] = __i * 2;

  EXPECT_EQ(__m.size(), static_cast<std::size_t>(64));
  EXPECT_FALSE(__m.empty());

  // 查找命中/未命中。
  cxx14::unordered_map<int, int>::iterator __it = __m.find(10);
  ASSERT_TRUE(__it != __m.end());
  EXPECT_EQ(__it->first, 10);
  EXPECT_EQ(__it->second, 20);
  EXPECT_TRUE(__m.find(64) == __m.end());
  EXPECT_EQ(__m.count(63), static_cast<std::size_t>(1));
  EXPECT_EQ(__m.count(64), static_cast<std::size_t>(0));

  // 删除：键删除 + 迭代器删除 + 重哈希后再删除。
  __m.erase(0);
  EXPECT_TRUE(__m.find(0) == __m.end());
  EXPECT_EQ(__m.size(), static_cast<std::size_t>(63));

  __m.rehash(97);
  EXPECT_EQ(__m.size(), static_cast<std::size_t>(63));
  __it = __m.find(10);
  ASSERT_TRUE(__it != __m.end());
  EXPECT_EQ(__it->second, 20);
  __m.erase(__it);
  EXPECT_TRUE(__m.find(10) == __m.end());
  EXPECT_EQ(__m.size(), static_cast<std::size_t>(62));

  // 汇总值仍一致。
  long __sum = 0;
  for (cxx14::unordered_map<int, int>::iterator __i = __m.begin();
       __i != __m.end(); ++__i)
    __sum += __i->second;
  EXPECT_EQ(__sum, static_cast<long>(2) * (0 + 63) * 64 / 2 - 2 * 0 - 2 * 10);

  __m.clear();
  EXPECT_TRUE(__m.empty());
  EXPECT_EQ(__m.size(), static_cast<std::size_t>(0));
}

// ---------------------------------------------------------------------------
// unordered_set：插入/查找/删除/rehash/clear。
// ---------------------------------------------------------------------------
TEST(ContainerHashtablePlatformAbstraction, unordered_set_crud)
{
  cxx14::unordered_set<int> __s;

  for (int __i = 0; __i < 48; ++__i)
    __s.insert(__i);

  EXPECT_EQ(__s.size(), static_cast<std::size_t>(48));
  EXPECT_EQ(__s.count(7), static_cast<std::size_t>(1));
  EXPECT_EQ(__s.count(48), static_cast<std::size_t>(0));
  EXPECT_TRUE(__s.find(0) != __s.end());
  EXPECT_TRUE(__s.find(48) == __s.end());

  __s.erase(0);
  EXPECT_TRUE(__s.find(0) == __s.end());
  EXPECT_EQ(__s.size(), static_cast<std::size_t>(47));

  __s.rehash(97);
  EXPECT_EQ(__s.size(), static_cast<std::size_t>(47));
  cxx14::unordered_set<int>::iterator __it = __s.find(31);
  ASSERT_TRUE(__it != __s.end());
  __s.erase(__it);
  EXPECT_TRUE(__s.find(31) == __s.end());
  EXPECT_EQ(__s.size(), static_cast<std::size_t>(46));

  __s.clear();
  EXPECT_TRUE(__s.empty());
}

// ---------------------------------------------------------------------------
// over-aligned 存储：插入/查找/删除/rehash 后节点内值地址仍满足对齐。
// ---------------------------------------------------------------------------
template <typename T>
void
check_map_value_alignment(std::size_t __align, const char* __what)
{
  typedef typename cxx14::unordered_map<int, T>::value_type _Value;

  cxx14::unordered_map<int, T> __m;
  for (int __i = 0; __i < 12; ++__i)
    {
      T __v;
      __v.v = __i;
      __m.insert(_Value(__i, __v));
    }

  EXPECT_EQ(__m.size(), static_cast<std::size_t>(12));

  for (typename cxx14::unordered_map<int, T>::iterator __it = __m.begin();
       __it != __m.end(); ++__it)
    {
      check_aligned(static_cast<const void*>(&__it->second), __align, __what);
      EXPECT_EQ(__it->second.v, __it->first);
    }

  // erase + 再次插入 + rehash：节点重建后仍对齐。
  __m.erase(0);
  {
    T __v;
    __v.v = 100;
    __m.insert(_Value(100, __v));
  }
  __m.rehash(97);
  for (typename cxx14::unordered_map<int, T>::iterator __it = __m.begin();
       __it != __m.end(); ++__it)
    {
      check_aligned(static_cast<const void*>(&__it->second), __align, __what);
      EXPECT_EQ(__it->second.v, __it->first);
    }
}

TEST(ContainerHashtablePlatformAbstraction, over_aligned_map_value_storage)
{
  check_map_value_alignment<Aligned32>(32, "unordered_map<int, Aligned32>");
  check_map_value_alignment<Aligned64>(64, "unordered_map<int, Aligned64>");
  check_map_value_alignment<Aligned256>(256, "unordered_map<int, Aligned256>");
}

TEST(ContainerHashtablePlatformAbstraction, over_aligned_set_value_storage)
{
  cxx14::unordered_set<Aligned64, Aligned64Hash, Aligned64Eq> __s;

  for (int __i = 0; __i < 8; ++__i)
    {
      Aligned64 __v;
      __v.v = __i;
      __s.insert(__v);
    }

  EXPECT_EQ(__s.size(), static_cast<std::size_t>(8));

  Aligned64 __probe;
  __probe.v = 3;
  cxx14::unordered_set<Aligned64, Aligned64Hash, Aligned64Eq>::iterator __f
      = __s.find(__probe);
  ASSERT_TRUE(__f != __s.end());
  check_aligned(static_cast<const void*>(&*__f), 64,
                "unordered_set<Aligned64> find");

  __s.erase(__probe);
  EXPECT_TRUE(__s.find(__probe) == __s.end());
  __s.rehash(97);

  for (cxx14::unordered_set<Aligned64, Aligned64Hash, Aligned64Eq>::iterator
           __it = __s.begin(); __it != __s.end(); ++__it)
    check_aligned(static_cast<const void*>(&*__it), 64,
                  "unordered_set<Aligned64>");
}

} // namespace
