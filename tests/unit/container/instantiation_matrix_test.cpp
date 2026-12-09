/* ===========================================================================
 * container 实例化矩阵（v8.3.1 真实项目移植 findings.md B2/B4/B5/B7 的测试侧固化）。
 *
 * 矩阵维度：
 *   类型：整型 / 枚举 / 指针 / 用户类（含可抛拷贝）/ const 键
 *   容器：vector / list / map（顺序、双向、关联代表）
 *   分配器：宿主 std::allocator / cxx14::allocator / 最小分配器 / 有状态分配器
 *   迭代器类别：随机访问（vector）/ 双向（list/map）/ 插入迭代器
 *   代理：vector<bool> 代理引用（reference 非 bool、非 bool&）
 *   异常路径：扩容时元素拷贝抛异常（强保证：size/元素/live 计数不变）
 *
 * C++98 边界：cxx14::begin/end 要求容器提供嵌套 iterator typedef（成员-only
 * range 不支持；A2 由 v8.3.1 在 C++11 消费方言修复中）——本文件只锁可用面。
 * =========================================================================== */

#include <cxx14/container/container.hpp>
#include <cxx14/memory/memory.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <new>
#include <stdexcept>

namespace
{

enum Color { cxx14_container_red = 1, cxx14_container_blue = 2 };

struct Widget
{
  int v;
  Widget() : v(0) { }
  explicit Widget(int x) : v(x) { }
  bool operator<(const Widget& o) const { return v < o.v; }
};

/* ---- 最小 C++98 分配器（只实现标准要求的最小面；allocator_traits 回退路径） ---- */
template <typename T>
struct MinimalAlloc
{
  typedef T value_type;
  typedef T* pointer;
  typedef const T* const_pointer;
  typedef T& reference;
  typedef const T& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  template <typename U>
  struct rebind
  {
    typedef MinimalAlloc<U> other;
  };
  MinimalAlloc() { }
  template <typename U>
  MinimalAlloc(const MinimalAlloc<U>&) { }
  pointer allocate(size_type n, const void* = 0)
  { return static_cast<pointer>(::operator new(n * sizeof(T))); }
  void deallocate(pointer p, size_type) { ::operator delete(p); }
  void construct(pointer p, const_reference v) { new (static_cast<void*>(p)) T(v); }
  void destroy(pointer p) { p->~T(); }
  size_type max_size() const { return size_type(-1) / sizeof(T); }
  pointer address(reference r) const { return &r; }
  const_pointer address(const_reference r) const { return &r; }
};

/* ---- 有状态分配器：rebind/copy/swap 后状态（id）可观察 ---- */
template <typename T>
struct StatefulAlloc
{
  typedef T value_type;
  typedef T* pointer;
  typedef const T* const_pointer;
  typedef T& reference;
  typedef const T& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  int id;
  template <typename U>
  struct rebind
  {
    typedef StatefulAlloc<U> other;
  };
  StatefulAlloc() : id(0) { }
  explicit StatefulAlloc(int i) : id(i) { }
  template <typename U>
  StatefulAlloc(const StatefulAlloc<U>& o) : id(o.id) { }
  pointer allocate(size_type n, const void* = 0)
  { return static_cast<pointer>(::operator new(n * sizeof(T))); }
  void deallocate(pointer p, size_type) { ::operator delete(p); }
  void construct(pointer p, const_reference v) { new (static_cast<void*>(p)) T(v); }
  void destroy(pointer p) { p->~T(); }
  size_type max_size() const { return size_type(-1) / sizeof(T); }
  pointer address(reference r) const { return &r; }
  const_pointer address(const_reference r) const { return &r; }
};
template <typename T>
bool operator==(const StatefulAlloc<T>& a, const StatefulAlloc<T>& b)
{ return a.id == b.id; }
template <typename T>
bool operator!=(const StatefulAlloc<T>& a, const StatefulAlloc<T>& b)
{ return a.id != b.id; }

/* ---- 可抛拷贝类型：预算耗尽时拷贝构造抛 bad_alloc，并统计存活数 ---- */
struct ThrowingCopy
{
  int v;
  static int live;
  static int copies;
  static int throw_after; // >0：第 throw_after 次成功拷贝后开始抛
  ThrowingCopy() : v(0) { ++live; }
  explicit ThrowingCopy(int x) : v(x) { ++live; }
  ThrowingCopy(const ThrowingCopy& o) : v(o.v)
  {
    if (throw_after > 0 && copies >= throw_after)
      throw std::bad_alloc();
    ++copies;
    ++live;
  }
  ThrowingCopy& operator=(const ThrowingCopy& o) { v = o.v; return *this; }
  ~ThrowingCopy() { --live; }
  static void reset(int after)
  {
    live = 0;
    copies = 0;
    throw_after = after;
  }
};
int ThrowingCopy::live = 0;
int ThrowingCopy::copies = 0;
int ThrowingCopy::throw_after = 0;

#define CXX14_MATRIX_CAT_(a, b) a##b
#define CXX14_MATRIX_CAT(a, b) CXX14_MATRIX_CAT_(a, b)
#define CXX14_MATRIX_SAME(A, B) \
  typedef char CXX14_MATRIX_CAT(cxx14_cmatrix_same_, __LINE__)[ \
      (cxx14::is_same<A, B>::value) ? 1 : -1]
#define CXX14_MATRIX_CHECK(Cond) \
  typedef char CXX14_MATRIX_CAT(cxx14_cmatrix_check_, __LINE__)[(Cond) ? 1 : -1]

typedef cxx14::vector<int> VecInt;
typedef cxx14::vector<Color> VecColor;
typedef cxx14::vector<int*> VecPtr;
typedef cxx14::vector<Widget> VecWidget;
typedef cxx14::vector<int, MinimalAlloc<int> > VecMinAlloc;
typedef cxx14::vector<int, StatefulAlloc<int> > VecStateAlloc;
typedef cxx14::list<int> ListInt;
typedef cxx14::list<Widget, MinimalAlloc<Widget> > ListMinAlloc;
typedef cxx14::pair<const int, Widget> MapValue;
typedef cxx14::map<int, Widget> MapIntWidget;
typedef cxx14::vector<bool> VecBool;

CXX14_MATRIX_SAME(VecInt::value_type, int);
CXX14_MATRIX_SAME(VecInt::allocator_type, cxx14::allocator<int>);
CXX14_MATRIX_SAME(VecColor::value_type, Color);
CXX14_MATRIX_SAME(VecPtr::value_type, int*);
CXX14_MATRIX_SAME(VecWidget::value_type, Widget);
CXX14_MATRIX_SAME(VecInt::iterator::iterator_category, cxx14::random_access_iterator_tag);
CXX14_MATRIX_SAME(ListInt::iterator::iterator_category, cxx14::bidirectional_iterator_tag);
CXX14_MATRIX_SAME(MapIntWidget::value_type, MapValue);
CXX14_MATRIX_SAME(MapIntWidget::key_type, int);
CXX14_MATRIX_SAME(MapIntWidget::mapped_type, Widget);
CXX14_MATRIX_SAME(VecMinAlloc::allocator_type, MinimalAlloc<int>);
CXX14_MATRIX_SAME(VecStateAlloc::allocator_type, StatefulAlloc<int>);
CXX14_MATRIX_SAME(VecBool::value_type, bool);
CXX14_MATRIX_CHECK((!cxx14::is_same<VecBool::reference, bool>::value));
CXX14_MATRIX_CHECK((!cxx14::is_same<VecBool::reference, bool&>::value));
CXX14_MATRIX_CHECK(cxx14::is_class<VecBool::reference>::value); // 代理是类类型

// 分配器 rebind 路径（vector<Widget, alloc<Widget>> 用的仍是 MinimalAlloc<Widget>）
CXX14_MATRIX_SAME(MinimalAlloc<int>::rebind<long>::other, MinimalAlloc<long>);
CXX14_MATRIX_SAME(StatefulAlloc<int>::rebind<long>::other, StatefulAlloc<long>);

} // namespace

TEST(ContainerInstantiationMatrix, VectorAcrossTypesAndAllocators)
{
  VecInt vi;
  vi.push_back(1);
  vi.push_back(2);
  EXPECT_EQ(2, (int)vi.size());
  EXPECT_EQ(2, vi[1]);

  VecColor vc;
  vc.push_back(cxx14_container_blue);
  EXPECT_EQ(cxx14_container_blue, vc[0]);

  VecPtr vp;
  int x = 7;
  vp.push_back(&x);
  EXPECT_EQ(7, *vp[0]);

  VecWidget vw;
  vw.push_back(Widget(3));
  EXPECT_EQ(3, vw[0].v);

  VecMinAlloc vm;
  vm.push_back(4);
  EXPECT_EQ(4, vm[0]);

  VecStateAlloc vs(StatefulAlloc<int>(9));
  vs.push_back(5);
  EXPECT_EQ(5, vs[0]);
  EXPECT_EQ(9, vs.get_allocator().id);
}

TEST(ContainerInstantiationMatrix, ListAndMapBidirectionalAndAssociative)
{
  ListInt li;
  li.push_back(1);
  li.push_back(2);
  li.push_front(0);
  EXPECT_EQ(3, (int)li.size());
  ListInt::iterator lit = li.begin();
  ++lit;
  EXPECT_EQ(1, *lit);
  --lit;
  EXPECT_EQ(0, *lit);

  ListMinAlloc lm;
  lm.push_back(Widget(8));
  EXPECT_EQ(8, lm.back().v);

  MapIntWidget m;
  m.insert(cxx14::make_pair(2, Widget(20)));
  m.insert(cxx14::make_pair(1, Widget(10)));
  EXPECT_EQ(2, (int)m.size());
  EXPECT_EQ(10, m[1].v);
  MapIntWidget::iterator mit = m.begin();
  EXPECT_EQ(1, mit->first); // 关联容器有序
  ++mit;
  EXPECT_EQ(2, mit->first);
  cxx14::pair<MapIntWidget::iterator, MapIntWidget::iterator> er =
      m.equal_range(1);
  EXPECT_EQ(1, er.first->first);
  EXPECT_EQ(2, er.second->first);
}

TEST(ContainerInstantiationMatrix, VectorBoolProxyReference)
{
  VecBool vb;
  vb.push_back(true);
  vb.push_back(false);
  vb.push_back(true);
  EXPECT_EQ(3, (int)vb.size());
  VecBool::reference r = vb[1];
  r = true;
  EXPECT_TRUE((bool)vb[1]);
  bool direct = vb[2];
  EXPECT_TRUE(direct);
  VecBool::iterator bit = vb.begin();
  *bit = false;
  EXPECT_FALSE((bool)vb[0]);
}

TEST(ContainerInstantiationMatrix, InsertEraseReturnSemantics)
{
  VecInt v;
  v.push_back(1);
  v.push_back(3);
  VecInt::iterator ins = v.insert(v.begin() + 1, 2);
  EXPECT_EQ(2, *ins);
  EXPECT_EQ(1, (int)(ins - v.begin()));
  VecInt::iterator er = v.erase(v.begin());
  EXPECT_EQ(2, *er);
  EXPECT_EQ(2, (int)v.size());
  VecInt::iterator range_ins = v.insert(v.begin() + 1, 2, 9);
  EXPECT_EQ(9, *range_ins);
  EXPECT_EQ(4, (int)v.size());

  ListInt l;
  l.push_back(1);
  l.push_back(2);
  ListInt::iterator li = l.insert(l.begin(), 0);
  EXPECT_EQ(0, *li);
  ListInt::iterator le = l.erase(l.begin());
  EXPECT_EQ(1, *le);

  MapIntWidget m;
  cxx14::pair<MapIntWidget::iterator, bool> r1 =
      m.insert(cxx14::make_pair(1, Widget(10)));
  EXPECT_TRUE(r1.second);
  cxx14::pair<MapIntWidget::iterator, bool> r2 =
      m.insert(cxx14::make_pair(1, Widget(99)));
  EXPECT_FALSE(r2.second); // 不覆盖已有键
  EXPECT_EQ(10, r2.first->second.v);
}

TEST(ContainerInstantiationMatrix, ThrowingCopyStrongGuarantee)
{
  ThrowingCopy::reset(0);
  {
    cxx14::vector<ThrowingCopy> v;
    v.push_back(ThrowingCopy(1));
    v.push_back(ThrowingCopy(2));
    const std::size_t size_before = v.size();
    const int live_before = ThrowingCopy::live;
    ThrowingCopy extra(3);
    ThrowingCopy::throw_after = ThrowingCopy::copies; // 下一次拷贝即抛
    bool threw = false;
    try
    {
      v.push_back(extra); // 触发扩容：元素拷贝抛异常
    }
    catch (const std::bad_alloc&)
    {
      threw = true;
    }
    ThrowingCopy::throw_after = 0;
    EXPECT_TRUE(threw);
    EXPECT_EQ(size_before, v.size()); // 强保证：size 不变
    EXPECT_EQ(1, v[0].v);
    EXPECT_EQ(2, v[1].v);
    EXPECT_EQ(live_before + 1, ThrowingCopy::live); // only extra alive; no leak
  }
  EXPECT_EQ(0, ThrowingCopy::live);
}
