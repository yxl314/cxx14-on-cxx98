// ===========================================================================
// allocator_propagation_swap_test.cpp —— A-R5-ALLOC-002
// 12 个容器（+ vector<bool> / 适配器 / 自由 swap）在
// propagate_on_container_swap=true 且 allocator 实例不等时：
// swap 必须交换分配器实例（std C++14 语义，id 1<->2），存储随交换易主，
// 析构阶段 badMM==0（不得跨 allocator deallocate）。
//
// 缺陷（v8.0.0）：容器 allocator_traits 把 propagate_on_container_swap 恒
// 硬编码为 false，成员 swap 只换存储不换分配器实例 -> swap 后析构用错误
// 实例释放（UB）。
//
// 修复后：allocator_traits 按分配器嵌套类型探测 POC-SW（未声明回退 false），
// 各容器 swap 经 __alloc_on_swap / _S_on_swap 分派：
//   * POC-SW=true 且实例不等 -> 交换分配器实例；
//   * POC-SW=true 且实例相等 -> 交换（实例相等，可观察等价）；
//   * POC-SW=false -> 不动分配器（标准此时要求两容器分配器相等，测试只覆盖
//     相等实例）。
//
// 探针分配器在分配块头写实例 id；deallocate 时 id 不符计入 g_mismatch。
//
// 黑盒：只 include <cxx14/container/container.hpp>，不触 detail/。
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstddef>

namespace
{

long g_mismatch = 0;

template <bool _B> struct bool_sel;
template <> struct bool_sel<true> { typedef cxx14::true_type type; };
template <> struct bool_sel<false> { typedef cxx14::false_type type; };

template <typename _Tp, bool _POCS>
struct IdAlloc
{
  typedef _Tp value_type;
  typedef _Tp *pointer;
  typedef const _Tp *const_pointer;
  typedef _Tp &reference;
  typedef const _Tp &const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef typename bool_sel<_POCS>::type propagate_on_container_swap;

  template <typename _U>
  struct rebind { typedef IdAlloc<_U, _POCS> other; };

  int id;
  IdAlloc() : id(0) { }
  explicit IdAlloc(int __i) : id(__i) { }
  template <typename _U>
  IdAlloc(const IdAlloc<_U, _POCS> &__o) : id(__o.id) { }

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
struct Less
{
  bool operator()(int __a, int __b) const { return __a < __b; }
};

typedef cxx14::pair<const int, int> PairCI;

typedef IdAlloc<int, true> AInt;
typedef IdAlloc<PairCI, true> APair;
typedef IdAlloc<int, false> AIntFlat;
typedef IdAlloc<cxx14::pair<const int, int>, false> APairFlat;

typedef cxx14::vector<int, AInt> Vec;
typedef cxx14::deque<int, AInt> Deq;
typedef cxx14::list<int, AInt> Lst;
typedef cxx14::forward_list<int, AInt> Fwd;
typedef cxx14::map<int, int, Less, APair> Map;
typedef cxx14::multimap<int, int, Less, APair> MMap;
typedef cxx14::set<int, Less, AInt> Set;
typedef cxx14::multiset<int, Less, AInt> MSet;
typedef cxx14::unordered_map<int, int, Hash, Eq, APair> UMap;
typedef cxx14::unordered_multimap<int, int, Hash, Eq, APair> UMMap;
typedef cxx14::unordered_set<int, Hash, Eq, AInt> USet;
typedef cxx14::unordered_multiset<int, Hash, Eq, AInt> UMSet;

// ---- 内容填充/求和助手 ------------------------------------------------------

template <typename _C>
int
sum_seq(const _C &__c)
{
  int __s = 0;
  for (typename _C::const_iterator __i = __c.begin(); __i != __c.end(); ++__i)
    __s += *__i;
  return __s;
}

template <typename _C>
int
sum_map(const _C &__c)
{
  int __s = 0;
  for (typename _C::const_iterator __i = __c.begin(); __i != __c.end(); ++__i)
    __s += __i->second;
  return __s;
}

// ---- 逐容器检查 ------------------------------------------------------------

// 序列容器（push_back 族：vector/deque/list）
template <typename _C>
void
check_seq_swap()
{
  typedef typename _C::allocator_type _A;
  g_mismatch = 0;
  {
    _C __c1((_A(1)));
    __c1.push_back(1); __c1.push_back(10); __c1.push_back(100);
    _C __c2((_A(2)));
    __c2.push_back(2); __c2.push_back(20); __c2.push_back(200);

    __c1.swap(__c2);

    EXPECT_EQ(2, __c1.get_allocator().id);
    EXPECT_EQ(1, __c2.get_allocator().id);
    EXPECT_EQ(222, sum_seq(__c1));
    EXPECT_EQ(111, sum_seq(__c2));
  }
  EXPECT_EQ(0L, g_mismatch) << "swap 必须交换分配器实例、不得跨 allocator 释放";
}

void
check_forward_list_swap()
{
  g_mismatch = 0;
  {
    Fwd __c1((AInt(1)));
    __c1.push_front(1); __c1.push_front(10); __c1.push_front(100);
    Fwd __c2((AInt(2)));
    __c2.push_front(2); __c2.push_front(20); __c2.push_front(200);

    __c1.swap(__c2);

    EXPECT_EQ(2, __c1.get_allocator().id);
    EXPECT_EQ(1, __c2.get_allocator().id);
    EXPECT_EQ(222, sum_seq(__c1));
    EXPECT_EQ(111, sum_seq(__c2));
  }
  EXPECT_EQ(0L, g_mismatch);
}

// 有序关联容器（map 家族）
template <typename _C>
void
check_map_swap()
{
  typedef typename _C::allocator_type _A;
  g_mismatch = 0;
  {
    _C __c1(Less(), _A(1));
    __c1.insert(PairCI(1, 1)); __c1.insert(PairCI(10, 10));
    __c1.insert(PairCI(100, 100));
    _C __c2(Less(), _A(2));
    __c2.insert(PairCI(2, 2)); __c2.insert(PairCI(20, 20));
    __c2.insert(PairCI(200, 200));

    __c1.swap(__c2);

    EXPECT_EQ(2, __c1.get_allocator().id);
    EXPECT_EQ(1, __c2.get_allocator().id);
    EXPECT_EQ(222, sum_map(__c1));
    EXPECT_EQ(111, sum_map(__c2));
  }
  EXPECT_EQ(0L, g_mismatch);
}

// 有序关联容器（set 家族）
template <typename _C>
void
check_set_swap()
{
  typedef typename _C::allocator_type _A;
  g_mismatch = 0;
  {
    _C __c1(Less(), _A(1));
    __c1.insert(1); __c1.insert(10); __c1.insert(100);
    _C __c2(Less(), _A(2));
    __c2.insert(2); __c2.insert(20); __c2.insert(200);

    __c1.swap(__c2);

    EXPECT_EQ(2, __c1.get_allocator().id);
    EXPECT_EQ(1, __c2.get_allocator().id);
    EXPECT_EQ(222, sum_seq(__c1));
    EXPECT_EQ(111, sum_seq(__c2));
  }
  EXPECT_EQ(0L, g_mismatch);
}

// 无序关联容器（map 家族）
template <typename _C>
void
check_umap_swap()
{
  typedef typename _C::allocator_type _A;
  g_mismatch = 0;
  {
    _C __c1(0, Hash(), Eq(), _A(1));
    __c1.insert(PairCI(1, 1)); __c1.insert(PairCI(10, 10));
    __c1.insert(PairCI(100, 100));
    _C __c2(0, Hash(), Eq(), _A(2));
    __c2.insert(PairCI(2, 2)); __c2.insert(PairCI(20, 20));
    __c2.insert(PairCI(200, 200));

    __c1.swap(__c2);

    EXPECT_EQ(2, __c1.get_allocator().id);
    EXPECT_EQ(1, __c2.get_allocator().id);
    EXPECT_EQ(222, sum_map(__c1));
    EXPECT_EQ(111, sum_map(__c2));
  }
  EXPECT_EQ(0L, g_mismatch);
}

// 无序关联容器（set 家族）
template <typename _C>
void
check_uset_swap()
{
  typedef typename _C::allocator_type _A;
  g_mismatch = 0;
  {
    _C __c1(0, Hash(), Eq(), _A(1));
    __c1.insert(1); __c1.insert(10); __c1.insert(100);
    _C __c2(0, Hash(), Eq(), _A(2));
    __c2.insert(2); __c2.insert(20); __c2.insert(200);

    __c1.swap(__c2);

    EXPECT_EQ(2, __c1.get_allocator().id);
    EXPECT_EQ(1, __c2.get_allocator().id);
    EXPECT_EQ(222, sum_seq(__c1));
    EXPECT_EQ(111, sum_seq(__c2));
  }
  EXPECT_EQ(0L, g_mismatch);
}

} // namespace

// ---- 成员 swap：12 个容器全覆盖 --------------------------------------------

TEST(AllocatorPropagationSwap, Vector) { check_seq_swap<Vec>(); }
TEST(AllocatorPropagationSwap, Deque) { check_seq_swap<Deq>(); }
TEST(AllocatorPropagationSwap, List) { check_seq_swap<Lst>(); }
TEST(AllocatorPropagationSwap, ForwardList) { check_forward_list_swap(); }
TEST(AllocatorPropagationSwap, Map) { check_map_swap<Map>(); }
TEST(AllocatorPropagationSwap, MultiMap) { check_map_swap<MMap>(); }
TEST(AllocatorPropagationSwap, Set) { check_set_swap<Set>(); }
TEST(AllocatorPropagationSwap, MultiSet) { check_set_swap<MSet>(); }
TEST(AllocatorPropagationSwap, UnorderedMap) { check_umap_swap<UMap>(); }
TEST(AllocatorPropagationSwap, UnorderedMultiMap) { check_umap_swap<UMMap>(); }
TEST(AllocatorPropagationSwap, UnorderedSet) { check_uset_swap<USet>(); }
TEST(AllocatorPropagationSwap, UnorderedMultiSet) { check_uset_swap<UMSet>(); }

// ---- 自由 swap（ADL/限定）走成员 swap，同样交换分配器实例 ------------------

TEST(AllocatorPropagationSwap, FreeSwapVector)
{
  g_mismatch = 0;
  {
    Vec __c1((AInt(1)));
    __c1.push_back(1); __c1.push_back(10);
    Vec __c2((AInt(2)));
    __c2.push_back(2); __c2.push_back(20);
    cxx14::swap(__c1, __c2);
    EXPECT_EQ(2, __c1.get_allocator().id);
    EXPECT_EQ(1, __c2.get_allocator().id);
    EXPECT_EQ(22, sum_seq(__c1));
    EXPECT_EQ(11, sum_seq(__c2));
  }
  EXPECT_EQ(0L, g_mismatch);
}

TEST(AllocatorPropagationSwap, FreeSwapUnorderedMap)
{
  g_mismatch = 0;
  {
    UMap __c1(0, Hash(), Eq(), APair(1));
    __c1.insert(PairCI(1, 1)); __c1.insert(PairCI(10, 10));
    UMap __c2(0, Hash(), Eq(), APair(2));
    __c2.insert(PairCI(2, 2)); __c2.insert(PairCI(20, 20));
    cxx14::swap(__c1, __c2);
    EXPECT_EQ(2, __c1.get_allocator().id);
    EXPECT_EQ(1, __c2.get_allocator().id);
    EXPECT_EQ(22, sum_map(__c1));
    EXPECT_EQ(11, sum_map(__c2));
  }
  EXPECT_EQ(0L, g_mismatch);
}

// ---- vector<bool>（成员 swap 的位存储分配器同样按 POC-SW 交换）------------

TEST(AllocatorPropagationSwap, VectorBool)
{
  typedef cxx14::vector<bool, IdAlloc<bool, true> > BV;
  g_mismatch = 0;
  {
    BV __c1((BV::allocator_type(1)));
    __c1.push_back(true); __c1.push_back(false);
    BV __c2((BV::allocator_type(2)));
    __c2.push_back(false);
    __c1.swap(__c2);
    EXPECT_EQ(2, __c1.get_allocator().id);
    EXPECT_EQ(1, __c2.get_allocator().id);
  }
  EXPECT_EQ(0L, g_mismatch);
}

// ---- 适配器：swap 委托底层容器，POC-SW 语义一致 ---------------------------

TEST(AllocatorPropagationSwap, AdaptersDelegateToContainer)
{
  typedef cxx14::vector<int, AInt> _CVec;
  g_mismatch = 0;
  {
    cxx14::stack<int, _CVec> __s1((_CVec(AInt(1))));
    __s1.push(1); __s1.push(10);
    cxx14::stack<int, _CVec> __s2((_CVec(AInt(2))));
    __s2.push(2); __s2.push(20);
    __s1.swap(__s2);
    EXPECT_EQ(2u, (unsigned)__s1.size());
    EXPECT_EQ(20, __s1.top());
    EXPECT_EQ(10, __s2.top());

    cxx14::queue<int, _CVec> __q1((_CVec(AInt(1))));
    __q1.push(1); __q1.push(10);
    cxx14::queue<int, _CVec> __q2((_CVec(AInt(2))));
    __q2.push(2); __q2.push(20);
    __q1.swap(__q2);
    EXPECT_EQ(20, __q1.back());
    EXPECT_EQ(10, __q2.back());

    cxx14::priority_queue<int, _CVec, Less> __p1(Less(), _CVec(AInt(1)));
    __p1.push(1); __p1.push(10);
    cxx14::priority_queue<int, _CVec, Less> __p2(Less(), _CVec(AInt(2)));
    __p2.push(2); __p2.push(20);
    __p1.swap(__p2);
    EXPECT_EQ(20, __p1.top());
    EXPECT_EQ(10, __p2.top());
  }
  EXPECT_EQ(0L, g_mismatch) << "适配器 swap 委托底层容器后不得跨 allocator 释放";
}

// ---- POC-SW=false：不动分配器（标准要求此时两容器分配器相等）-------------

TEST(AllocatorPropagationSwap, POCSFalseKeepsAllocator)
{
  typedef cxx14::vector<int, AIntFlat> _C;
  g_mismatch = 0;
  {
    _C __c1((_C::allocator_type(1)));
    __c1.push_back(1); __c1.push_back(10);
    _C __c2((_C::allocator_type(1)));
    __c2.push_back(2); __c2.push_back(20);
    __c1.swap(__c2);
    EXPECT_EQ(1, __c1.get_allocator().id);
    EXPECT_EQ(1, __c2.get_allocator().id);
    EXPECT_EQ(22, sum_seq(__c1));
    EXPECT_EQ(11, sum_seq(__c2));
  }
  EXPECT_EQ(0L, g_mismatch);
}

// ---- 等实例 swap（同 id）：无错配释放，内容交换 ----------------------------

TEST(AllocatorPropagationSwap, EqualAllocatorSwap)
{
  g_mismatch = 0;
  {
    UMap __c1(0, Hash(), Eq(), APair(7));
    __c1.insert(PairCI(1, 1));
    UMap __c2(0, Hash(), Eq(), APair(7));
    __c2.insert(PairCI(2, 2)); __c2.insert(PairCI(20, 20));
    __c1.swap(__c2);
    EXPECT_EQ(7, __c1.get_allocator().id);
    EXPECT_EQ(7, __c2.get_allocator().id);
    EXPECT_EQ(std::size_t(2), __c1.size());
    EXPECT_EQ(std::size_t(1), __c2.size());
  }
  EXPECT_EQ(0L, g_mismatch);
}
