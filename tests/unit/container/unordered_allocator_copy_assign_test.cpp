// ===========================================================================
// unordered_allocator_copy_assign_test.cpp —— A-R5-ALLOC-001
// unordered_map / unordered_multimap / unordered_set / unordered_multiset
// 拷贝赋值在有状态不等分配器下不得跨 allocator 释放
//
// 缺陷（v8.0.0）：`_Hashtable::operator=` 无条件 copy-and-swap —— 副本用
// __ht 的分配器实例分配，swap 只换存储不换分配器实例，临时对象析构时用
// __ht 的实例释放本对象旧存储（跨 allocator deallocate，UB）。
//
// 修复后（std C++14 语义）：
//   * POC-CA=false：目标分配器保持不变、源分配器不受影响，双方元素完整；
//   * POC-CA=true ：目标分配器被复制赋值为源分配器实例（id 变为 1）；
//   * 无论哪种判据，析构阶段 badMM==0（存储只由分配它的实例释放）。
//
// 探针分配器在分配块头写实例 id；deallocate 时 id 不符计入 g_mismatch
// （跨 allocator deallocate 的检测）。
//
// 黑盒：只 include <cxx14/container/container.hpp>，不触 detail/。
// ===========================================================================
#include <gtest/gtest.h>

/* v8.1 warning 矩阵：该用例刻意触发 -Wself-assign-overloaded 形态（语义不变），仅 clang≥13 对该诊断告警（旧 clang 无此诊断，写 pragma 会触发 -Wunknown-pragmas）→ 按 __has_warning 门控定点抑制。 */
#if defined(__clang__)
# if __has_warning("-Wself-assign-overloaded")
#  pragma clang diagnostic ignored "-Wself-assign-overloaded"
# endif
#endif
#include <cxx14/container/container.hpp>

#include <cstddef>

namespace
{

long g_mismatch = 0;

template <bool _B> struct bool_sel;
template <> struct bool_sel<true> { typedef cxx14::true_type type; };
template <> struct bool_sel<false> { typedef cxx14::false_type type; };

template <typename _Tp, bool _POCCA>
struct IdAlloc
{
  typedef _Tp value_type;
  typedef _Tp *pointer;
  typedef const _Tp *const_pointer;
  typedef _Tp &reference;
  typedef const _Tp &const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef typename bool_sel<_POCCA>::type propagate_on_container_copy_assignment;

  template <typename _U>
  struct rebind { typedef IdAlloc<_U, _POCCA> other; };

  int id;
  IdAlloc() : id(0) { }
  explicit IdAlloc(int __i) : id(__i) { }
  template <typename _U>
  IdAlloc(const IdAlloc<_U, _POCCA> &__o) : id(__o.id) { }

  _Tp *allocate(std::size_t __n)
  {
    char *__p = static_cast<char *>(::operator new(__n * sizeof(_Tp) + 16));
    *reinterpret_cast<int *>(__p) = id;
    return reinterpret_cast<_Tp *>(__p + 16);
  }
  void deallocate(_Tp *__p, std::size_t)
  {
    char *__b = reinterpret_cast<char *>(__p) - 16;
    if (*reinterpret_cast<int *>(__b) != id)
      ++g_mismatch;
    ::operator delete(__b);
  }
  std::size_t max_size() const { return (std::size_t)-1 / sizeof(_Tp); }
  bool operator==(const IdAlloc &__o) const { return id == __o.id; }
  bool operator!=(const IdAlloc &__o) const { return id != __o.id; }
};

struct Hash
{
  std::size_t operator()(int __x) const
  { return static_cast<std::size_t>(__x) * 2654435761u; }
};
struct Eq
{
  bool operator()(int __a, int __b) const { return __a == __b; }
};

typedef cxx14::pair<const int, int> PairCI;

typedef IdAlloc<PairCI, false> APairF;
typedef IdAlloc<PairCI, true> APairT;
typedef IdAlloc<int, false> AIntF;
typedef IdAlloc<int, true> AIntT;

typedef cxx14::unordered_map<int, int, Hash, Eq, APairF> UMapF;
typedef cxx14::unordered_map<int, int, Hash, Eq, APairT> UMapT;
typedef cxx14::unordered_multimap<int, int, Hash, Eq, APairF> UMMapF;
typedef cxx14::unordered_multimap<int, int, Hash, Eq, APairT> UMMapT;

typedef cxx14::unordered_set<int, Hash, Eq, AIntF> USetF;
typedef cxx14::unordered_set<int, Hash, Eq, AIntT> USetT;
typedef cxx14::unordered_multiset<int, Hash, Eq, AIntF> UMSetF;
typedef cxx14::unordered_multiset<int, Hash, Eq, AIntT> UMSetT;

template <typename _Map>
void
fill_map(_Map &__m)
{
  for (int __i = 0; __i < 4; ++__i)
    __m.insert(PairCI(__i, __i * 10));
}

template <typename _Set>
void
fill_set(_Set &__s)
{
  for (int __i = 0; __i < 4; ++__i)
    __s.insert(__i);
}

// POC-CA=false：目标分配器实例必须保持原值（id=2），元素改为源的副本。
template <typename _Map>
void
check_map_kept()
{
  typedef typename _Map::allocator_type _A;
  g_mismatch = 0;
  {
    _Map __a(0, Hash(), Eq(), _A(1));
    fill_map(__a);
    _Map __b(0, Hash(), Eq(), _A(2));
    __b.insert(PairCI(100, 1000));
    int __old_b = __b.get_allocator().id;

    __b = __a;

    EXPECT_EQ(__old_b, __b.get_allocator().id);
    EXPECT_EQ(1, __a.get_allocator().id);
    EXPECT_EQ(std::size_t(4), __a.size());
    EXPECT_EQ(std::size_t(4), __b.size());
    ASSERT_NE(__b.end(), __b.find(2));
    EXPECT_EQ(20, __b.find(2)->second);
    EXPECT_EQ(__b.end(), __b.find(100));
  }
  EXPECT_EQ(0L, g_mismatch) << "拷贝赋值不得跨 allocator 释放";
}

template <typename _Set>
void
check_set_kept()
{
  typedef typename _Set::allocator_type _A;
  g_mismatch = 0;
  {
    _Set __a(0, Hash(), Eq(), _A(1));
    fill_set(__a);
    _Set __b(0, Hash(), Eq(), _A(2));
    __b.insert(100);
    int __old_b = __b.get_allocator().id;

    __b = __a;

    EXPECT_EQ(__old_b, __b.get_allocator().id);
    EXPECT_EQ(1, __a.get_allocator().id);
    EXPECT_EQ(std::size_t(4), __a.size());
    EXPECT_EQ(std::size_t(4), __b.size());
    EXPECT_EQ(std::size_t(1), __b.count(2));
    EXPECT_EQ(std::size_t(0), __b.count(100));
  }
  EXPECT_EQ(0L, g_mismatch) << "拷贝赋值不得跨 allocator 释放";
}

// POC-CA=true：目标分配器实例必须被复制赋值为源的实例（id 变为 1）。
template <typename _Map>
void
check_map_propagated()
{
  typedef typename _Map::allocator_type _A;
  g_mismatch = 0;
  {
    _Map __a(0, Hash(), Eq(), _A(1));
    fill_map(__a);
    _Map __b(0, Hash(), Eq(), _A(2));
    __b.insert(PairCI(100, 1000));

    __b = __a;

    EXPECT_EQ(1, __b.get_allocator().id);
    EXPECT_EQ(1, __a.get_allocator().id);
    EXPECT_EQ(std::size_t(4), __b.size());
    ASSERT_NE(__b.end(), __b.find(3));
    EXPECT_EQ(30, __b.find(3)->second);
  }
  EXPECT_EQ(0L, g_mismatch) << "POC-CA 传播路径也不得跨 allocator 释放";
}

template <typename _Set>
void
check_set_propagated()
{
  typedef typename _Set::allocator_type _A;
  g_mismatch = 0;
  {
    _Set __a(0, Hash(), Eq(), _A(1));
    fill_set(__a);
    _Set __b(0, Hash(), Eq(), _A(2));
    __b.insert(100);

    __b = __a;

    EXPECT_EQ(1, __b.get_allocator().id);
    EXPECT_EQ(1, __a.get_allocator().id);
    EXPECT_EQ(std::size_t(4), __b.size());
    EXPECT_EQ(std::size_t(1), __b.count(3));
  }
  EXPECT_EQ(0L, g_mismatch);
}

} // namespace

TEST(UnorderedAllocatorCopyAssign, MapKeepsAllocatorWhenPOCCAFalse)
{ check_map_kept<UMapF>(); }

TEST(UnorderedAllocatorCopyAssign, MultiMapKeepsAllocatorWhenPOCCAFalse)
{ check_map_kept<UMMapF>(); }

TEST(UnorderedAllocatorCopyAssign, SetKeepsAllocatorWhenPOCCAFalse)
{ check_set_kept<USetF>(); }

TEST(UnorderedAllocatorCopyAssign, MultiSetKeepsAllocatorWhenPOCCAFalse)
{ check_set_kept<UMSetF>(); }

TEST(UnorderedAllocatorCopyAssign, MapPropagatesAllocatorWhenPOCCATrue)
{ check_map_propagated<UMapT>(); }

TEST(UnorderedAllocatorCopyAssign, MultiMapPropagatesAllocatorWhenPOCCATrue)
{ check_map_propagated<UMMapT>(); }

TEST(UnorderedAllocatorCopyAssign, SetPropagatesAllocatorWhenPOCCATrue)
{ check_set_propagated<USetT>(); }

TEST(UnorderedAllocatorCopyAssign, MultiSetPropagatesAllocatorWhenPOCCATrue)
{ check_set_propagated<UMSetT>(); }

// 等分配器路径（copy-and-swap 快路径）与自赋值：内容/分配器不变、无错配释放。
TEST(UnorderedAllocatorCopyAssign, EqualAllocatorAndSelfAssign)
{
  typedef UMapF::allocator_type _A;
  g_mismatch = 0;
  {
    UMapF __a(0, Hash(), Eq(), _A(1));
    fill_map(__a);
    UMapF __b(0, Hash(), Eq(), _A(1));
    __b = __a;
    EXPECT_EQ(1, __b.get_allocator().id);
    EXPECT_EQ(std::size_t(4), __b.size());
    ASSERT_NE(__b.end(), __b.find(1));
    EXPECT_EQ(10, __b.find(1)->second);

    __b = __b; // 自赋值安全
    EXPECT_EQ(std::size_t(4), __b.size());
  }
  EXPECT_EQ(0L, g_mismatch);
}

// 源为空时拷贝赋值：目标清空、无错配释放、分配器语义同上。
TEST(UnorderedAllocatorCopyAssign, AssignFromEmpty)
{
  typedef UMapF::allocator_type _A;
  g_mismatch = 0;
  {
    UMapF __a(0, Hash(), Eq(), _A(1));
    UMapF __b(0, Hash(), Eq(), _A(2));
    fill_map(__b);
    __b = __a;
    EXPECT_TRUE(__b.empty());
    EXPECT_EQ(2, __b.get_allocator().id);
  }
  EXPECT_EQ(0L, g_mismatch);
}
