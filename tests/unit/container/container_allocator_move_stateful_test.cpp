/* 有状态 allocator 下 12 容器 tag 移动构造/赋值：allocator 传播与错配释放检测。
 *
 * A-011 修复（CAP-CONT 发现）：序列/无序容器 tag 移动赋值在 POCMA=false 且
 * allocator 不相等时直接窃取存储，导致目标容器用自身 allocator 释放源
 * allocator 分配的内存（UB）。修复后按 allocator 相等性分派：相等 → O(1)
 * 窃取；不等 → 逐元素 move_if_noexcept 到自身 allocator 存储（源分别正确
 * 释放/保留元素），错配释放计数必须为 0。
 *
 * IdAlloc 在分配块头写实例 id，deallocate 时 id 不符即计入 g_mismatch。
 */
#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <cstddef>

namespace
{

int g_mismatch = 0;

template <bool _B> struct bool_sel;
template <> struct bool_sel<true> { typedef cxx14::true_type type; };
template <> struct bool_sel<false> { typedef cxx14::false_type type; };

template <typename _Tp, bool POCMA = false>
struct IdAlloc
{
  typedef _Tp value_type;
  typedef _Tp* pointer;
  typedef const _Tp* const_pointer;
  typedef _Tp& reference;
  typedef const _Tp& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef typename bool_sel<POCMA>::type propagate_on_container_move_assignment;
  typedef cxx14::false_type propagate_on_container_swap;
  typedef cxx14::false_type propagate_on_container_copy_assignment;
  template <typename _U> struct rebind { typedef IdAlloc<_U, POCMA> other; };

  int id;
  IdAlloc() : id(0) { }
  explicit IdAlloc(int __i) : id(__i) { }
  template <typename _U> IdAlloc(const IdAlloc<_U, POCMA>& __o) : id(__o.id) { }

  // 头部不仅存 id，还负责把返回指针抬到最大对齐（原实现 +sizeof(int)=4 偏移
  // 对 int*/pair 等 8 字节对齐类型是未对齐指针，UBSan 报 misaligned store；
  // 这是测试分配器自身缺陷，非容器库问题）。
  union _Header
  {
    int id;
    long double align;
  };
  _Tp* allocate(std::size_t __n)
  {
    char* __p = static_cast<char*>(::operator new(__n * sizeof(_Tp) + sizeof(_Header)));
    reinterpret_cast<_Header*>(__p)->id = id;
    return reinterpret_cast<_Tp*>(__p + sizeof(_Header));
  }
  void deallocate(_Tp* __p, std::size_t)
  {
    char* __b = reinterpret_cast<char*>(__p) - sizeof(_Header);
    if (reinterpret_cast<_Header*>(__b)->id != id) ++g_mismatch;
    ::operator delete(__b);
  }
  std::size_t max_size() const { return (std::size_t)-1 / sizeof(_Tp); }
  bool operator==(const IdAlloc& __o) const { return id == __o.id; }
  bool operator!=(const IdAlloc& __o) const { return id != __o.id; }
};

struct Less { bool operator()(int a, int b) const { return a < b; } };
struct Hash { std::size_t operator()(int a) const { return (std::size_t)a; } };
struct Eq { bool operator()(int a, int b) const { return a == b; } };

typedef IdAlloc<int> AInt;
typedef IdAlloc<cxx14::pair<const int, int> > APair;

// 序列容器：push_back 形态（vector/deque/list）
template <typename _C>
void check_pb_container()
{
  typedef typename _C::allocator_type A;
  {
    _C __s(A(1));
    for (int i = 0; i < 3; ++i) __s.push_back(i);
    const int __m0 = g_mismatch;
    _C __d(cxx14::move(__s));
    EXPECT_EQ(1, __d.get_allocator().id);
    EXPECT_EQ(0, g_mismatch - __m0);
    EXPECT_TRUE(__s.empty());
    EXPECT_EQ(3u, (unsigned)__d.size());
  }
  EXPECT_EQ(0, g_mismatch);
  {
    _C __s(A(1));
    for (int i = 0; i < 3; ++i) __s.push_back(i);
    _C __d(A(2));
    for (int i = 0; i < 2; ++i) __d.push_back(i + 10);
    const int __m0 = g_mismatch;
    __d = cxx14::move(__s);
    EXPECT_EQ(2, __d.get_allocator().id);
    EXPECT_EQ(0, g_mismatch - __m0);
    EXPECT_TRUE(__s.empty());
    EXPECT_EQ(3u, (unsigned)__d.size());
  }
  EXPECT_EQ(0, g_mismatch);
  {
    // allocator 相等：O(1) 窃取路径
    _C __s(A(1));
    for (int i = 0; i < 3; ++i) __s.push_back(i);
    _C __d(A(1));
    const int __m0 = g_mismatch;
    __d = cxx14::move(__s);
    EXPECT_EQ(1, __d.get_allocator().id);
    EXPECT_EQ(0, g_mismatch - __m0);
    EXPECT_TRUE(__s.empty());
  }
  EXPECT_EQ(0, g_mismatch);
}

// list：源容器在不等 allocator 移动赋值后保持有效（元素被移出，非空，std 语义）
void check_list()
{
  typedef cxx14::list<int, AInt> C;
  typedef C::allocator_type A;
  {
    C __s(A(1));
    for (int i = 0; i < 3; ++i) __s.push_back(i);
    const int __m0 = g_mismatch;
    C __d(cxx14::move(__s));
    EXPECT_EQ(1, __d.get_allocator().id);
    EXPECT_EQ(0, g_mismatch - __m0);
    EXPECT_TRUE(__s.empty());
  }
  EXPECT_EQ(0, g_mismatch);
  {
    C __s(A(1));
    for (int i = 0; i < 3; ++i) __s.push_back(i);
    C __d(A(2));
    __d.push_back(10);
    const int __m0 = g_mismatch;
    __d = cxx14::move(__s);
    EXPECT_EQ(2, __d.get_allocator().id);
    EXPECT_EQ(0, g_mismatch - __m0);
    EXPECT_FALSE(__s.empty());
  }
  EXPECT_EQ(0, g_mismatch);
}

// forward_list：源容器在不等 allocator 移动赋值后保持有效（元素被移出，非空）
void check_forward_list()
{
  typedef cxx14::forward_list<int, AInt> C;
  typedef C::allocator_type A;
  {
    C __s(A(1));
    for (int i = 0; i < 3; ++i) __s.push_front(i);
    const int __m0 = g_mismatch;
    C __d(cxx14::move(__s));
    EXPECT_EQ(1, __d.get_allocator().id);
    EXPECT_EQ(0, g_mismatch - __m0);
    EXPECT_TRUE(__s.empty());
  }
  EXPECT_EQ(0, g_mismatch);
  {
    C __s(A(1));
    for (int i = 0; i < 3; ++i) __s.push_front(i);
    C __d(A(2));
    for (int i = 0; i < 2; ++i) __d.push_front(i + 10);
    const int __m0 = g_mismatch;
    __d = cxx14::move(__s);
    EXPECT_EQ(2, __d.get_allocator().id);
    EXPECT_EQ(0, g_mismatch - __m0);
    // std 语义：源保持有效且非空（元素被移出，节点不删除）
    EXPECT_FALSE(__s.empty());
  }
  EXPECT_EQ(0, g_mismatch);
}

// 有序关联容器（A-006 已修：此处仅回归）
template <typename _C>
void check_ord_container()
{
  typedef typename _C::allocator_type A;
  {
    _C __s(Less(), A(1));
    for (int i = 0; i < 3; ++i) __s.insert(cxx14::pair<const int, int>(i, i));
    const int __m0 = g_mismatch;
    _C __d(cxx14::move(__s));
    EXPECT_EQ(1, __d.get_allocator().id);
    EXPECT_EQ(0, g_mismatch - __m0);
    EXPECT_TRUE(__s.empty());
  }
  EXPECT_EQ(0, g_mismatch);
  {
    _C __s(Less(), A(1));
    for (int i = 0; i < 3; ++i) __s.insert(cxx14::pair<const int, int>(i, i));
    _C __d(Less(), A(2));
    __d.insert(cxx14::pair<const int, int>(10, 10));
    const int __m0 = g_mismatch;
    __d = cxx14::move(__s);
    EXPECT_EQ(2, __d.get_allocator().id);
    EXPECT_EQ(0, g_mismatch - __m0);
    EXPECT_TRUE(__s.empty());
  }
  EXPECT_EQ(0, g_mismatch);
}

template <typename _C>
void check_ord_set()
{
  typedef typename _C::allocator_type A;
  {
    _C __s(Less(), A(1));
    for (int i = 0; i < 3; ++i) __s.insert(i);
    const int __m0 = g_mismatch;
    _C __d(cxx14::move(__s));
    EXPECT_EQ(1, __d.get_allocator().id);
    EXPECT_EQ(0, g_mismatch - __m0);
    EXPECT_TRUE(__s.empty());
  }
  EXPECT_EQ(0, g_mismatch);
  {
    _C __s(Less(), A(1));
    for (int i = 0; i < 3; ++i) __s.insert(i);
    _C __d(Less(), A(2));
    __d.insert(10);
    const int __m0 = g_mismatch;
    __d = cxx14::move(__s);
    EXPECT_EQ(2, __d.get_allocator().id);
    EXPECT_EQ(0, g_mismatch - __m0);
    EXPECT_TRUE(__s.empty());
  }
  EXPECT_EQ(0, g_mismatch);
}

template <typename _C>
void check_uord_container()
{
  typedef typename _C::allocator_type A;
  {
    _C __s(0, Hash(), Eq(), A(1));
    for (int i = 0; i < 3; ++i) __s.insert(cxx14::pair<const int, int>(i, i));
    const int __m0 = g_mismatch;
    _C __d(cxx14::move(__s));
    EXPECT_EQ(1, __d.get_allocator().id);
    EXPECT_EQ(0, g_mismatch - __m0);
    EXPECT_TRUE(__s.empty());
  }
  EXPECT_EQ(0, g_mismatch);
  {
    _C __s(0, Hash(), Eq(), A(1));
    for (int i = 0; i < 3; ++i) __s.insert(cxx14::pair<const int, int>(i, i));
    _C __d(0, Hash(), Eq(), A(2));
    __d.insert(cxx14::pair<const int, int>(10, 10));
    const int __m0 = g_mismatch;
    __d = cxx14::move(__s);
    EXPECT_EQ(2, __d.get_allocator().id);
    EXPECT_EQ(0, g_mismatch - __m0);
    EXPECT_TRUE(__s.empty());
  }
  EXPECT_EQ(0, g_mismatch);
}

template <typename _C>
void check_uord_set()
{
  typedef typename _C::allocator_type A;
  {
    _C __s(0, Hash(), Eq(), A(1));
    for (int i = 0; i < 3; ++i) __s.insert(i);
    const int __m0 = g_mismatch;
    _C __d(cxx14::move(__s));
    EXPECT_EQ(1, __d.get_allocator().id);
    EXPECT_EQ(0, g_mismatch - __m0);
    EXPECT_TRUE(__s.empty());
  }
  EXPECT_EQ(0, g_mismatch);
  {
    _C __s(0, Hash(), Eq(), A(1));
    for (int i = 0; i < 3; ++i) __s.insert(i);
    _C __d(0, Hash(), Eq(), A(2));
    __d.insert(10);
    const int __m0 = g_mismatch;
    __d = cxx14::move(__s);
    EXPECT_EQ(2, __d.get_allocator().id);
    EXPECT_EQ(0, g_mismatch - __m0);
    EXPECT_TRUE(__s.empty());
  }
  EXPECT_EQ(0, g_mismatch);
}

} // namespace

TEST(ContainerAllocatorMoveStateful, Vector)
{ check_pb_container<cxx14::vector<int, AInt> >(); }

TEST(ContainerAllocatorMoveStateful, Deque)
{ check_pb_container<cxx14::deque<int, AInt> >(); }

TEST(ContainerAllocatorMoveStateful, List)
{ check_list(); }

TEST(ContainerAllocatorMoveStateful, ForwardList)
{ check_forward_list(); }

TEST(ContainerAllocatorMoveStateful, Map)
{ check_ord_container<cxx14::map<int, int, Less, APair> >(); }

TEST(ContainerAllocatorMoveStateful, MultiMap)
{ check_ord_container<cxx14::multimap<int, int, Less, APair> >(); }

TEST(ContainerAllocatorMoveStateful, Set)
{ check_ord_set<cxx14::set<int, Less, AInt> >(); }

TEST(ContainerAllocatorMoveStateful, MultiSet)
{ check_ord_set<cxx14::multiset<int, Less, AInt> >(); }

TEST(ContainerAllocatorMoveStateful, UnorderedMap)
{ check_uord_container<cxx14::unordered_map<int, int, Hash, Eq, APair> >(); }

TEST(ContainerAllocatorMoveStateful, UnorderedMultiMap)
{ check_uord_container<cxx14::unordered_multimap<int, int, Hash, Eq, APair> >(); }

TEST(ContainerAllocatorMoveStateful, UnorderedSet)
{ check_uord_set<cxx14::unordered_set<int, Hash, Eq, AInt> >(); }

TEST(ContainerAllocatorMoveStateful, UnorderedMultiSet)
{ check_uord_set<cxx14::unordered_multiset<int, Hash, Eq, AInt> >(); }
