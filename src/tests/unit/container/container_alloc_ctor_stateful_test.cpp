/* 有状态 allocator 下“分配器扩展构造族”的错配释放/allocator 归属检测。
 *
 * 第四轮 A 类修复的回归锁定（A-R4-CONTAINER-001/002/003/004）：
 *   - `vector` / `vector<bool>` 的 `(const tag<X>&, const allocator_type&)`
 *     此前无条件窃取源存储：目标 allocator 与存储归属不一致，析构时用目标
 *     allocator 释放源 allocator 分配的内存（UB）。
 *   - `unordered_map` / `unordered_multimap` 的 `(const tag<X>&,
 *     const allocator_type&)` 忽略传入 allocator 并 `swap` 源节点（跨
 *     allocator deallocate）；`(const X&, const allocator_type&)` 忽略 `__a`
 *     （`(void)__a`，get_allocator 不等于传入值）。
 *   - `map` / `multimap` 缺 `(const X&, const allocator_type&)` 与
 *     `(const tag<X>&, const allocator_type&)`（C++14 [map.cons]/[multimap.cons]）。
 *
 * 修复后语义：tag 移动+alloc 按**运行期 allocator 相等性**分派——相等 →
 * O(1) 窃取（源变空）；不等 → 用传入 allocator 分配新存储/节点、逐元素
 * move_if_noexcept（无 tag 移动构造则复制），随后清空源；copy+alloc 用
 * 传入 allocator 逐元素复制。全程无跨 allocator 释放。
 *
 * 黑盒：只 include <cxx14/cxx14.hpp> 与 gtest；allocator 用全局登记表记录
 * “指针 -> 分配时 allocator id”，deallocate 时归属不符即计数 g_mismatch。
 */
#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <new>

namespace
{

int g_mismatch = 0;

// 分配失败注入：>0 时按序递减，减到 0 的那次 allocate 抛 std::bad_alloc。
int g_fail_alloc_after = 0;

// 指针 -> 分配实例 id 的全局登记表（单 TU 单线程测试足够）。
struct Registry
{
  void* p[4096];
  int id[4096];
  int n;
  Registry() : n(0) { }
  void add(void* __q, int __id)
  {
    if (n < 4096)
      {
	p[n] = __q;
	id[n] = __id;
	++n;
      }
  }
  int take(void* __q)
  {
    for (int i = n - 1; i >= 0; --i)
      if (p[i] == __q)
	{
	  const int __r = id[i];
	  p[i] = p[n - 1];
	  id[i] = id[n - 1];
	  --n;
	  return __r;
	}
    return -1;
  }
};

Registry g_reg;

template <typename _Tp>
struct IdAlloc
{
  typedef _Tp value_type;
  typedef _Tp* pointer;
  typedef const _Tp* const_pointer;
  typedef _Tp& reference;
  typedef const _Tp& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  template <typename _U> struct rebind { typedef IdAlloc<_U> other; };

  int id;
  IdAlloc() : id(0) { }
  explicit IdAlloc(int __i) : id(__i) { }
  template <typename _U> IdAlloc(const IdAlloc<_U>& __o) : id(__o.id) { }

  pointer allocate(size_type __n, const void* = 0)
  {
    if (g_fail_alloc_after > 0)
      {
	--g_fail_alloc_after;
	if (g_fail_alloc_after == 0)
	  throw std::bad_alloc();
      }
    pointer __q = static_cast<pointer>(::operator new(__n * sizeof(_Tp)));
    g_reg.add(__q, id);
    return __q;
  }
  void deallocate(pointer __q, size_type)
  {
    const int __owner = g_reg.take(__q);
    if (__owner != id)
      ++g_mismatch;
    ::operator delete(__q);
  }
  pointer address(reference __r) const { return &__r; }
  const_pointer address(const_reference __r) const { return &__r; }
  size_type max_size() const { return (size_type)-1 / sizeof(_Tp); }
  static const bool propagate_on_container_copy_assignment = false;
  static const bool propagate_on_container_move_assignment = false;
  static const bool propagate_on_container_swap = false;
  static const bool is_always_equal = false;
};

template <typename _T, typename _U>
bool operator==(const IdAlloc<_T>& __a, const IdAlloc<_U>& __b)
{ return __a.id == __b.id; }

template <typename _T, typename _U>
bool operator!=(const IdAlloc<_T>& __a, const IdAlloc<_U>& __b)
{ return __a.id != __b.id; }

struct Less { bool operator()(int __a, int __b) const { return __a < __b; } };
struct Hash { std::size_t operator()(int __a) const { return (std::size_t)__a; } };
struct Eq { bool operator()(int __a, int __b) const { return __a == __b; } };

typedef IdAlloc<int> AInt;
typedef IdAlloc<bool> ABool;
typedef IdAlloc<cxx14::pair<const int, int> > APair;

// ---------------------------------------------------------------------------
// 序列容器：vector / vector<bool>（push_back 形态）
// ---------------------------------------------------------------------------
template <typename _C>
void check_sequence_alloc_ctors()
{
  typedef typename _C::allocator_type A;
  typedef typename _C::value_type V;

  // (1) tag 移动构造 + 相等 allocator：O(1) 窃取，存储归属一致。
  {
    _C __s(A(1));
    for (int i = 0; i < 3; ++i)
      __s.push_back(static_cast<V>(i));
    const int __m0 = g_mismatch;
    _C __d(cxx14::move(__s), A(1));
    EXPECT_EQ(1, __d.get_allocator().id);
    EXPECT_EQ(3u, (unsigned)__d.size());
    EXPECT_TRUE(__s.empty());
    EXPECT_EQ(0, g_mismatch - __m0);
  }
  EXPECT_EQ(0, g_mismatch);

  // (2) tag 移动构造 + 不等 allocator：用传入 allocator 重建后清空源。
  {
    _C __s(A(1));
    for (int i = 0; i < 3; ++i)
      __s.push_back(static_cast<V>(i));
    const int __m0 = g_mismatch;
    _C __d(cxx14::move(__s), A(2));
    EXPECT_EQ(2, __d.get_allocator().id);
    EXPECT_EQ(3u, (unsigned)__d.size());
    EXPECT_TRUE(__s.empty());
    EXPECT_EQ(static_cast<int>(static_cast<V>(0)),
              static_cast<int>(__d[0]));
    EXPECT_EQ(static_cast<int>(static_cast<V>(2)),
              static_cast<int>(__d[2]));
    EXPECT_EQ(0, g_mismatch - __m0);
  }
  EXPECT_EQ(0, g_mismatch);

  // (3) 拷贝构造 + allocator：目标用传入 allocator，源保持不变。
  {
    _C __s(A(1));
    for (int i = 0; i < 3; ++i)
      __s.push_back(static_cast<V>(i));
    _C __d(__s, A(2));
    EXPECT_EQ(2, __d.get_allocator().id);
    EXPECT_EQ(1, __s.get_allocator().id);
    EXPECT_EQ(3u, (unsigned)__d.size());
    EXPECT_EQ(3u, (unsigned)__s.size());
    EXPECT_EQ(static_cast<int>(static_cast<V>(2)),
              static_cast<int>(__d[2]));
    EXPECT_EQ(static_cast<int>(static_cast<V>(2)),
              static_cast<int>(__s[2]));
  }
  EXPECT_EQ(0, g_mismatch);
}

// ---------------------------------------------------------------------------
// 有序关联容器：map / multimap
// ---------------------------------------------------------------------------
template <typename _C>
void check_ordered_alloc_ctors()
{
  typedef typename _C::allocator_type A;
  typedef typename _C::value_type V;

  // (1) tag 移动 + 相等 allocator
  {
    _C __s(Less(), A(1));
    for (int i = 0; i < 3; ++i)
      __s.insert(V(i, i * 10));
    const int __m0 = g_mismatch;
    _C __d(cxx14::move(__s), A(1));
    EXPECT_EQ(1, __d.get_allocator().id);
    EXPECT_EQ(3u, (unsigned)__d.size());
    EXPECT_TRUE(__s.empty());
    EXPECT_EQ(0, g_mismatch - __m0);
  }
  EXPECT_EQ(0, g_mismatch);

  // (2) tag 移动 + 不等 allocator：目标 allocator 重建节点，源清空。
  {
    _C __s(Less(), A(1));
    for (int i = 0; i < 3; ++i)
      __s.insert(V(i, i * 10));
    const int __m0 = g_mismatch;
    _C __d(cxx14::move(__s), A(2));
    EXPECT_EQ(2, __d.get_allocator().id);
    EXPECT_EQ(3u, (unsigned)__d.size());
    EXPECT_TRUE(__s.empty());
    EXPECT_EQ(1u, (unsigned)__d.count(2));
    EXPECT_EQ(20, __d.find(2)->second);
    EXPECT_EQ(0, g_mismatch - __m0);
  }
  EXPECT_EQ(0, g_mismatch);

  // (3) 拷贝构造 + allocator
  {
    _C __s(Less(), A(1));
    for (int i = 0; i < 3; ++i)
      __s.insert(V(i, i * 10));
    _C __d(__s, A(2));
    EXPECT_EQ(2, __d.get_allocator().id);
    EXPECT_EQ(1, __s.get_allocator().id);
    EXPECT_EQ(3u, (unsigned)__d.size());
    EXPECT_EQ(3u, (unsigned)__s.size());
    EXPECT_EQ(20, __d.find(2)->second);
    EXPECT_EQ(20, __s.find(2)->second);
  }
  EXPECT_EQ(0, g_mismatch);
}

// ---------------------------------------------------------------------------
// 无序关联容器：unordered_map / unordered_multimap / unordered_set /
// unordered_multiset（pair 形态与单值形态两个版本）
// ---------------------------------------------------------------------------
template <typename _C>
void check_unordered_alloc_ctors()
{
  typedef typename _C::allocator_type A;
  typedef typename _C::value_type V;

  // (1) tag 移动 + 相等 allocator
  {
    _C __s(0, Hash(), Eq(), A(1));
    for (int i = 0; i < 3; ++i)
      __s.insert(V(i, i * 10));
    const int __m0 = g_mismatch;
    _C __d(cxx14::move(__s), A(1));
    EXPECT_EQ(1, __d.get_allocator().id);
    EXPECT_EQ(3u, (unsigned)__d.size());
    EXPECT_TRUE(__s.empty());
    EXPECT_EQ(0, g_mismatch - __m0);
  }
  EXPECT_EQ(0, g_mismatch);

  // (2) tag 移动 + 不等 allocator
  {
    _C __s(0, Hash(), Eq(), A(1));
    for (int i = 0; i < 3; ++i)
      __s.insert(V(i, i * 10));
    const int __m0 = g_mismatch;
    _C __d(cxx14::move(__s), A(2));
    EXPECT_EQ(2, __d.get_allocator().id);
    EXPECT_EQ(3u, (unsigned)__d.size());
    EXPECT_TRUE(__s.empty());
    EXPECT_EQ(1u, (unsigned)__d.count(2));
    EXPECT_EQ(20, __d.find(2)->second);
    EXPECT_EQ(0, g_mismatch - __m0);
  }
  EXPECT_EQ(0, g_mismatch);

  // (3) 拷贝构造 + allocator
  {
    _C __s(0, Hash(), Eq(), A(1));
    for (int i = 0; i < 3; ++i)
      __s.insert(V(i, i * 10));
    _C __d(__s, A(2));
    EXPECT_EQ(2, __d.get_allocator().id);
    EXPECT_EQ(1, __s.get_allocator().id);
    EXPECT_EQ(3u, (unsigned)__d.size());
    EXPECT_EQ(3u, (unsigned)__s.size());
    EXPECT_EQ(20, __d.find(2)->second);
    EXPECT_EQ(20, __s.find(2)->second);
  }
  EXPECT_EQ(0, g_mismatch);
}

// unordered_set / unordered_multiset 的元素是单值，没有 find()->second。
template <typename _C>
void check_unordered_set_alloc_ctors()
{
  typedef typename _C::allocator_type A;

  {
    _C __s(0, Hash(), Eq(), A(1));
    for (int i = 0; i < 3; ++i)
      __s.insert(i);
    const int __m0 = g_mismatch;
    _C __d(cxx14::move(__s), A(1));
    EXPECT_EQ(1, __d.get_allocator().id);
    EXPECT_EQ(3u, (unsigned)__d.size());
    EXPECT_TRUE(__s.empty());
    EXPECT_EQ(0, g_mismatch - __m0);
  }
  EXPECT_EQ(0, g_mismatch);

  {
    _C __s(0, Hash(), Eq(), A(1));
    for (int i = 0; i < 3; ++i)
      __s.insert(i);
    const int __m0 = g_mismatch;
    _C __d(cxx14::move(__s), A(2));
    EXPECT_EQ(2, __d.get_allocator().id);
    EXPECT_EQ(3u, (unsigned)__d.size());
    EXPECT_TRUE(__s.empty());
    EXPECT_EQ(1u, (unsigned)__d.count(2));
    EXPECT_EQ(0, g_mismatch - __m0);
  }
  EXPECT_EQ(0, g_mismatch);

  {
    _C __s(0, Hash(), Eq(), A(1));
    for (int i = 0; i < 3; ++i)
      __s.insert(i);
    _C __d(__s, A(2));
    EXPECT_EQ(2, __d.get_allocator().id);
    EXPECT_EQ(1, __s.get_allocator().id);
    EXPECT_EQ(3u, (unsigned)__d.size());
    EXPECT_EQ(3u, (unsigned)__s.size());
    EXPECT_EQ(1u, (unsigned)__d.count(2));
    EXPECT_EQ(1u, (unsigned)__s.count(2));
  }
  EXPECT_EQ(0, g_mismatch);
}

// ---------------------------------------------------------------------------
// 异常注入：不等 allocator 的 (tag<vector>, alloc) 构造清理路径
// （A-R4-CONTAINER-001 新增 catch(...) / _M_deallocate / throw; 行）
//
// ThrowingCopy 无 tag 移动构造 -> cxx14::move_if_noexcept 回退 const T&，
// 逐元素构造走拷贝，可在第 k 次拷贝时确定性抛异常。
// ---------------------------------------------------------------------------
struct ThrowingCopy
{
  int v;
  static int live;       // 活动实例数（构造 ++ / 析构 --）
  static int throw_arm;  // >0：递减，减到 0 的那次拷贝构造抛 int
  explicit ThrowingCopy(int __x) : v(__x) { ++live; }
  ThrowingCopy(const ThrowingCopy& __o) : v(__o.v)
  {
    if (throw_arm > 0)
      {
	--throw_arm;
	if (throw_arm == 0)
	  throw 42;
      }
    ++live;
  }
  ~ThrowingCopy() { --live; }
  ThrowingCopy& operator=(const ThrowingCopy& __o) { v = __o.v; return *this; }
};
int ThrowingCopy::live = 0;
int ThrowingCopy::throw_arm = 0;

typedef IdAlloc<ThrowingCopy> AThrow;

// 不等 allocator：第 2 个元素拷贝时抛 -> helper 销毁已构造的新元素、catch 用
// 目标 allocator 释放新存储、异常传播；源容器保持原状（clear 未执行）。
TEST(ContainerAllocCtorStateful, VectorTagMoveAllocElementThrowCleanup)
{
  typedef cxx14::vector<ThrowingCopy, AThrow> V;
  typedef V::allocator_type A;
  {
    V __s(A(1));
    for (int i = 0; i < 4; ++i)
      __s.push_back(ThrowingCopy(i));
    const int __live0 = ThrowingCopy::live;
    const int __m0 = g_mismatch;
    int __threw = 0;
    ThrowingCopy::throw_arm = 2; // 第 2 次拷贝构造抛 int
    try
      {
	V __d(cxx14::move(__s), A(2));
      }
    catch (int)
      { __threw = 1; }
    ThrowingCopy::throw_arm = 0;
    EXPECT_EQ(1, __threw);
    // 新存储上已构造的元素已被 helper 销毁：无元素泄漏。
    EXPECT_EQ(__live0, ThrowingCopy::live);
    // catch 中 _M_deallocate 用的是自身 allocator（id=2），无跨 allocator 释放。
    EXPECT_EQ(0, g_mismatch - __m0);
    // 源容器未被清空（clear 在成功路径末尾），内容仍合法。
    EXPECT_EQ(4u, (unsigned)__s.size());
    EXPECT_EQ(0, __s[0].v);
    EXPECT_EQ(3, __s[3].v);
  }
  EXPECT_EQ(0, g_mismatch);

  // 异常后再次构造（不残留下一次可用的损坏状态）：成功路径仍正确。
  {
    V __s(A(1));
    for (int i = 0; i < 3; ++i)
      __s.push_back(ThrowingCopy(i));
    V __d(cxx14::move(__s), A(2));
    EXPECT_EQ(3u, (unsigned)__d.size());
    EXPECT_EQ(2, __d[2].v);
    EXPECT_TRUE(__s.empty());
  }
  EXPECT_EQ(0, g_mismatch);
}

// vector<bool>：位代理无元素级拷贝抛异常路径，改为注入目标 allocator 分配失败
// （_M_initialize 抛 bad_alloc），验证异常传播、无泄漏、无错配释放、源不变。
TEST(ContainerAllocCtorStateful, VectorBoolTagMoveAllocAllocThrowCleanup)
{
  typedef cxx14::vector<bool, ABool> B;
  typedef B::allocator_type A;
  B __s(A(1));
  for (int i = 0; i < 9; ++i)
    __s.push_back(i % 2 == 0);
  const int __m0 = g_mismatch;
  int __threw = 0;
  g_fail_alloc_after = 1; // 目标位图分配的第一次 allocate 抛 bad_alloc
  try
    {
      B __d(cxx14::move(__s), A(2));
    }
  catch (std::bad_alloc&)
    { __threw = 1; }
  g_fail_alloc_after = 0;
  EXPECT_EQ(1, __threw);
  EXPECT_EQ(0, g_mismatch - __m0);
  EXPECT_EQ(9u, (unsigned)__s.size());
  // 复原后可正常构造。
  B __d(cxx14::move(__s), A(2));
  EXPECT_EQ(9u, (unsigned)__d.size());
  EXPECT_TRUE(__s.empty());
  EXPECT_EQ(0, g_mismatch);
}

} // namespace

TEST(ContainerAllocCtorStateful, Vector)
{ check_sequence_alloc_ctors<cxx14::vector<int, AInt> >(); }

TEST(ContainerAllocCtorStateful, VectorBool)
{ check_sequence_alloc_ctors<cxx14::vector<bool, ABool> >(); }

TEST(ContainerAllocCtorStateful, Map)
{ check_ordered_alloc_ctors<cxx14::map<int, int, Less, APair> >(); }

TEST(ContainerAllocCtorStateful, MultiMap)
{ check_ordered_alloc_ctors<cxx14::multimap<int, int, Less, APair> >(); }

TEST(ContainerAllocCtorStateful, UnorderedMap)
{ check_unordered_alloc_ctors<cxx14::unordered_map<int, int, Hash, Eq, APair> >(); }

TEST(ContainerAllocCtorStateful, UnorderedMultiMap)
{ check_unordered_alloc_ctors<cxx14::unordered_multimap<int, int, Hash, Eq, APair> >(); }

TEST(ContainerAllocCtorStateful, UnorderedSet)
{ check_unordered_set_alloc_ctors<cxx14::unordered_set<int, Hash, Eq, AInt> >(); }

TEST(ContainerAllocCtorStateful, UnorderedMultiSet)
{ check_unordered_set_alloc_ctors<cxx14::unordered_multiset<int, Hash, Eq, AInt> >(); }
