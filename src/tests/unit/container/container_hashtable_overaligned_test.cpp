// ===========================================================================
// container_hashtable_overaligned_test.cpp —— 哈希节点的 over-aligned 回归
//
// P21（分析 D8）：哈希节点原用 __gnu_cxx::__aligned_buffer 的 union
// （只含 long double/double/void*/long），对齐最高到 max_align（16），
// over-aligned 值类型（alignas(32/64/256)）的节点值会落错位地址。
// P21 起 __aligned_buffer 统一复用 detail::aligned_buffer（底层规范
// cxx14::aligned_storage 的 1..256 对齐桶），本用例固化：
//   * unordered_map<Key, over-aligned T> / unordered_set<over-aligned T>
//     的节点内值地址满足 CXX14_ALIGNOF(T)（32/64/256 三档）；
//   * 插入/查找/迭代/rehash/erase 后地址仍对齐（节点重建不破坏对齐）；
//   * 规范 aligned_storage 的 32/64/128/256 桶本身可用（保持桶承诺）。
// ===========================================================================

#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstddef>
#include <cstdio>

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
  { return static_cast<std::size_t>(__a.v); }
};

struct Aligned64Eq
{
  bool
  operator()(const Aligned64& __a, const Aligned64& __b) const
  { return __a.v == __b.v; }
};

void
check_aligned(const void* __p, std::size_t __align, const char* __what)
{
  std::size_t __addr = reinterpret_cast<std::size_t>(__p);
  EXPECT_EQ(__addr % __align, static_cast<std::size_t>(0))
      << __what << " 地址未按 " << __align << " 对齐: " << __addr;
}

// unordered_map<Key, T>：节点值（it->second）地址对齐。
template <typename T>
void
check_map_value_alignment(std::size_t __align, const char* __what)
{
  // 避免 make_pair 按值传 over-aligned 的 T：MSVC 不允许对齐要求超过 16 的
  // 值形参（C2719，pair.hpp 的 make_pair(_T1, _T2) 形参即报错），而
  // value_type 的构造形参为 const&，不产生 by-value 对齐要求；插入路径与
  // 原语义一致（仍走 map::insert）。
  typedef typename cxx14::unordered_map<int, T>::value_type _Value;
  cxx14::unordered_map<int, T> __m;
  for (int __i = 0; __i < 12; ++__i)
    {
      T __v;
      __v.v = __i;
      __m.insert(_Value(__i, __v));
    }

  int __seen = 0;
  for (typename cxx14::unordered_map<int, T>::iterator __it = __m.begin();
       __it != __m.end(); ++__it)
    {
      check_aligned(static_cast<const void*>(&__it->second), __align, __what);
      EXPECT_EQ(__it->second.v, __it->first);
      ++__seen;
    }
  EXPECT_EQ(__seen, 12);

  // rehash 会重建节点：重建后仍必须对齐。
  __m.rehash(97);
  for (typename cxx14::unordered_map<int, T>::iterator __it = __m.begin();
       __it != __m.end(); ++__it)
    check_aligned(static_cast<const void*>(&__it->second), __align, __what);

  // erase + 再插入（复用/新分配节点路径）仍对齐。
  __m.erase(0);
  {
    T __v;
    __v.v = 100;
    __m.insert(_Value(100, __v));
  }
  for (typename cxx14::unordered_map<int, T>::iterator __it = __m.begin();
       __it != __m.end(); ++__it)
    check_aligned(static_cast<const void*>(&__it->second), __align, __what);
}

} // namespace

TEST(ContainerHashtableOveraligned, map_value_address_aligned)
{
  check_map_value_alignment<Aligned32>(32, "unordered_map<int, Aligned32>");
  check_map_value_alignment<Aligned64>(64, "unordered_map<int, Aligned64>");
  check_map_value_alignment<Aligned256>(256, "unordered_map<int, Aligned256>");
}

TEST(ContainerHashtableOveraligned, set_value_address_aligned)
{
  cxx14::unordered_set<Aligned64, Aligned64Hash, Aligned64Eq> __s;
  for (int __i = 0; __i < 8; ++__i)
    {
      Aligned64 __v;
      __v.v = __i;
      __s.insert(__v);
    }

  EXPECT_EQ(__s.size(), static_cast<std::size_t>(8));
  std::size_t __seen = 0;
  for (cxx14::unordered_set<Aligned64, Aligned64Hash, Aligned64Eq>::iterator
	   __it = __s.begin(); __it != __s.end(); ++__it)
    {
      check_aligned(static_cast<const void*>(&*__it), 64,
		    "unordered_set<Aligned64>");
      ++__seen;
    }
  EXPECT_EQ(__seen, static_cast<std::size_t>(8));

  // 查找命中（键存在）且地址来自节点存储。
  Aligned64 __probe;
  __probe.v = 3;
  cxx14::unordered_set<Aligned64, Aligned64Hash, Aligned64Eq>::iterator __f
      = __s.find(__probe);
  ASSERT_TRUE(__f != __s.end());
  check_aligned(static_cast<const void*>(&*__f), 64,
		"unordered_set<Aligned64> find");
}

// 对齐桶承诺：规范 aligned_storage 支持 32/64/128/256（over-aligned 同桶）。
TEST(ContainerHashtableOveraligned, aligned_storage_buckets)
{
  typedef cxx14::aligned_storage<sizeof(int), 32>::type S32;
  typedef cxx14::aligned_storage<sizeof(int), 64>::type S64;
  typedef cxx14::aligned_storage<sizeof(int), 128>::type S128;
  typedef cxx14::aligned_storage<sizeof(int), 256>::type S256;

  // 存储只用来取地址验证对齐；显式值初始化，避免 -O2 -Wmaybe-uninitialized
  // 把未初始化的联合体存储误报为「可能未初始化使用」。
  S32 __s32 = S32();
  S64 __s64 = S64();
  S128 __s128 = S128();
  S256 __s256 = S256();

  check_aligned(static_cast<void*>(&__s32), 32, "aligned_storage 32 桶");
  check_aligned(static_cast<void*>(&__s64), 64, "aligned_storage 64 桶");
  check_aligned(static_cast<void*>(&__s128), 128, "aligned_storage 128 桶");
  check_aligned(static_cast<void*>(&__s256), 256, "aligned_storage 256 桶");

  EXPECT_GE(sizeof(S32), sizeof(int));
  EXPECT_GE(sizeof(S64), sizeof(int));
  EXPECT_GE(sizeof(S128), sizeof(int));
  EXPECT_GE(sizeof(S256), sizeof(int));
}
