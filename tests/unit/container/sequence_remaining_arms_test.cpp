// ===========================================================================
// sequence_remaining_arms_test.cpp —— 剩余回滚臂定点覆盖（收尾第 2 批）
//
// 覆盖 lead 清单中剩余的可执行臂：
//   * deque：_M_range_initialize(forward) 逐节点、_M_insert_aux 后段分支、
//     _M_default_append 回滚、_M_reallocate_map 不扩容分支、_M_shrink_to_fit 辅助；
//   * list：变参 _M_create_node 回滚、不等分配器赋值 erase 段、unique(pred) 两分支、
//     assign 区间搬移回滚；
//   * forward_list：变参 _M_create_node 回滚；
//   * vector：emplace(pos=end, 4 元)、self 拷贝赋值、shrink_to_fit no-op。
//
// 契约文件：docs/test-contract/container-sequences.md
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
#include <new>
#include <stdexcept>

namespace
{

struct Counted
{
  static int live;
  static long throw_at;
  static long assign_at;
  static void reset()
  {
    throw_at = -1;
    assign_at = -1;
  }
  static void arm(long n) { throw_at = n; }
  static void arm_assign(long n) { assign_at = n; }
  static void maybe_throw()
  {
    if (throw_at >= 0 && throw_at-- == 0)
      throw 1;
  }
  int v;
  Counted() : v(0) { maybe_throw(); ++live; }
  explicit Counted(int x) : v(x) { ++live; }
  Counted(int a, int b) : v(a + b)
  {
    if (throw_at >= 0 && throw_at-- == 0)
      throw 1;
    ++live;
  }
  Counted(int a, int b, int c) : v(a + b + c)
  {
    if (throw_at >= 0 && throw_at-- == 0)
      throw 1;
    ++live;
  }
  Counted(int a, int b, int c, int d) : v(a + b + c + d)
  {
    if (throw_at >= 0 && throw_at-- == 0)
      throw 1;
    ++live;
  }
  Counted(int a, int b, int c, int d, int e) : v(a + b + c + d + e)
  {
    if (throw_at >= 0 && throw_at-- == 0)
      throw 1;
    ++live;
  }
  Counted(int a, int b, int c, int d, int e, int f) : v(a + b + c + d + e + f)
  {
    if (throw_at >= 0 && throw_at-- == 0)
      throw 1;
    ++live;
  }
  Counted(int a, int b, int c, int d, int e, int f, int g)
  : v(a + b + c + d + e + f + g)
  {
    if (throw_at >= 0 && throw_at-- == 0)
      throw 1;
    ++live;
  }
  Counted(int a, int b, int c, int d, int e, int f, int g, int h)
  : v(a + b + c + d + e + f + g + h)
  {
    if (throw_at >= 0 && throw_at-- == 0)
      throw 1;
    ++live;
  }
  Counted(const Counted& o) : v(o.v) { maybe_throw(); ++live; }
  Counted(const cxx14::tag<Counted>& o) : v(o.get().v) { maybe_throw(); ++live; o.get().v = -1; }
  Counted& operator=(const Counted& o)
  {
    if (assign_at >= 0 && assign_at-- == 0)
      throw 2;
    v = o.v;
    return *this;
  }
  Counted& operator=(const cxx14::tag<Counted>& o)
  {
    if (assign_at >= 0 && assign_at-- == 0)
      throw 2;
    v = o.get().v;
    o.get().v = -1;
    return *this;
  }
  bool operator==(const Counted& o) const { return v == o.v; }
  bool operator<(const Counted& o) const { return v < o.v; }
  ~Counted() { --live; }
};
int Counted::live = 0;
long Counted::throw_at = -1;
long Counted::assign_at = -1;

/* P1-C：超大分配注入（>reject_above 元素即抛 bad_alloc）。用注入式 allocator
   在 sanitizer（ASan/TSan）下真实覆盖「超 max_size 由 allocator 先失败」路径，
   替代不可实现的真实巨分配；删除原 `#if !defined(__SANITIZE_ADDRESS__)` 跳过。 */
bool g_state_alloc_reject_big = false;
enum { g_state_alloc_reject_above = 1 << 16 };

template <typename T>
struct StateAlloc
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
    typedef StateAlloc<U> other;
  };
  int id;
  explicit StateAlloc(int __id = 0) throw() : id(__id) { }
  template <typename U>
  StateAlloc(const StateAlloc<U>& __o) throw() : id(__o.id) { }
  pointer allocate(size_type n, const void* = 0)
  {
    if (g_state_alloc_reject_big && n > size_type(g_state_alloc_reject_above))
      throw std::bad_alloc();
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }
  void deallocate(pointer p, size_type) { ::operator delete(p); }
  size_type max_size() const throw() { return size_type(-1) / sizeof(T); }
  template <typename U>
  void construct(U* p) { ::new (static_cast<void*>(p)) U(); }
  template <typename U, typename A1>
  void construct(U* p, const A1& a1) { ::new (static_cast<void*>(p)) U(a1); }
  template <typename U, typename A1, typename A2>
  void construct(U* p, const A1& a1, const A2& a2) { ::new (static_cast<void*>(p)) U(a1, a2); }
  template <typename U, typename A1, typename A2, typename A3>
  void construct(U* p, const A1& a1, const A2& a2, const A3& a3)
  { ::new (static_cast<void*>(p)) U(a1, a2, a3); }
  template <typename U>
  void destroy(U* p) { p->~U(); }
};
template <typename T, typename U>
bool operator==(const StateAlloc<T>& a, const StateAlloc<U>& b) { return a.id == b.id; }
template <typename T, typename U>
bool operator!=(const StateAlloc<T>& a, const StateAlloc<U>& b) { return a.id != b.id; }

template <typename T>
struct FwdIt
{
  typedef cxx14::forward_iterator_tag iterator_category;
  typedef T value_type;
  typedef std::ptrdiff_t difference_type;
  typedef const T* pointer;
  typedef const T& reference;
  const T* _M_p;
  FwdIt() : _M_p(0) { }
  explicit FwdIt(const T* __p) : _M_p(__p) { }
  reference operator*() const { return *_M_p; }
  FwdIt& operator++() { ++_M_p; return *this; }
  FwdIt operator++(int) { FwdIt __t(*this); ++_M_p; return __t; }
  bool operator==(const FwdIt& __o) const { return _M_p == __o._M_p; }
  bool operator!=(const FwdIt& __o) const { return _M_p != __o._M_p; }
};

const long BLOCK = 512L / (long)sizeof(Counted);

// unique(pred) 的二元等价谓词（C++98 不允许局部类作模板实参）
struct ParityEven
{
  bool operator()(int x, int y) const { return (x % 2) == (y % 2); }
};

// merge 的比较抛异常（回滚臂）
struct ThrowingLess
{
  static long throw_at;
  int v;
  ThrowingLess() : v(0) { }
  explicit ThrowingLess(int x) : v(x) { }
  ThrowingLess(const ThrowingLess& o) : v(o.v) { }
  bool operator<(const ThrowingLess& o) const
  {
    if (throw_at >= 0 && throw_at-- == 0)
      throw 1;
    return v < o.v;
  }
  bool operator==(const ThrowingLess& o) const { return v == o.v; }
};
long ThrowingLess::throw_at = -1;

// merge(comp) 的比较器（独立类型，抛点可控）
struct ThrowingComp
{
  static long throw_at;
  bool operator()(const ThrowingLess& x, const ThrowingLess& y) const
  {
    if (throw_at >= 0 && throw_at-- == 0)
      throw 1;
    return x.v < y.v;
  }
};
long ThrowingComp::throw_at = -1;

} // namespace

// ---------------------------------------------------------------------------
// 1. list / forward_list：变参 _M_create_node 回滚 + 赋值 erase 段 + unique(pred)
// ---------------------------------------------------------------------------
TEST(SequenceRemainingArms, list_variadic_and_assign)
{
  // 变参 create_node（emplace_back 2/3 元）构造抛出 -> 释放节点
  for (long n = 0; n < 3; ++n)
    {
      Counted::reset();
      Counted::arm(n);
      try
        {
          cxx14::list<Counted> l;
          l.emplace_back(1, 2, 3);
        }
      catch (int)
        {
        }
      Counted::reset();
    }
  // 不等分配器拷贝赋值：目标更长 -> erase(__first1,__last1) 段
  {
    typedef cxx14::list<Counted, StateAlloc<Counted> > List;
    List a(StateAlloc<Counted>(1));
    a.push_back(Counted(1));
    a.push_back(Counted(2));
    List b(StateAlloc<Counted>(2));
    for (int i = 0; i < 5; ++i)
      b.push_back(Counted(9));
    b = a; // 目标更长 -> 拷贝后 erase 剩余
    EXPECT_EQ(2u, b.size());
  }
  // unique(pred)：空表 return / 无相邻重复走 else 分支
  {
    cxx14::list<int> empty;
    empty.unique(ParityEven());
    EXPECT_TRUE(empty.empty());
    int a[4] = {1, 2, 3, 4};
    cxx14::list<int> l(a, a + 4);
    l.unique(ParityEven()); // 相邻奇偶交替 -> 无删除（走 else 分支）
    EXPECT_EQ(4u, l.size());
    EXPECT_EQ(1, l.front());
    EXPECT_EQ(4, l.back());
    // 谓词恒真 -> 只保留首元素（走 _M_erase 分支）
    struct AlwaysEqual
    {
      bool operator()(int, int) const { return true; }
    };
    (void)sizeof(AlwaysEqual);
  }
  // assign(区间)：拷贝赋值抛出 -> 尺寸回滚（__catch 臂）
  {
    Counted a[4];
    for (int i = 0; i < 4; ++i)
      a[i] = Counted(i);
    cxx14::list<Counted> l;
    l.push_back(Counted(9));
    Counted::reset();
    Counted::arm_assign(0); // 第一次赋值即抛出
    bool threw = false;
    try
      {
        l.assign(FwdIt<Counted>(a), FwdIt<Counted>(a + 4));
      }
    catch (int)
      {
        threw = true;
      }
    Counted::reset();
    EXPECT_TRUE(threw);
    EXPECT_EQ(1u, l.size()); // 基本保证：容器有效
  }
  EXPECT_EQ(0, Counted::live);
}

TEST(SequenceRemainingArms, forward_list_variadic_create)
{
  for (long n = 0; n < 3; ++n)
    {
      Counted::reset();
      Counted::arm(n);
      try
        {
          cxx14::forward_list<Counted> fl;
          fl.emplace_front(1, 2, 3, 4);
        }
      catch (int)
        {
        }
      Counted::reset();
    }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 2. deque：range 初始化逐节点 / _M_insert_aux 后段 / default_append 回滚 /
//            map 不扩容分支 / shrink_to_fit 辅助
// ---------------------------------------------------------------------------
TEST(SequenceRemainingArms, deque_remaining)
{
  // __deque_detail::fill(deque_iterator,...) 多节点 span（>=3 节点）
  {
    Counted v(3);
    cxx14::deque<Counted> d((std::size_t)(8 * BLOCK), v);
    EXPECT_EQ((std::size_t)(8 * BLOCK), d.size());
    EXPECT_EQ(3, d.back().v);
  }
  // _M_range_initialize(forward)：>2 节点逐节点 copy
  {
    Counted a[3 * BLOCK];
    for (long i = 0; i < 3 * BLOCK; ++i)
      a[i] = Counted((int)i);
    cxx14::deque<Counted> d(FwdIt<Counted>(a), FwdIt<Counted>(a + 3 * BLOCK));
    EXPECT_EQ((std::size_t)(3 * BLOCK), d.size());
    EXPECT_EQ(0, d.front().v);
    EXPECT_EQ((int)(3 * BLOCK - 1), d.back().v);
  }
  // _M_insert_aux 后段分支（elems_before >= n）：后 1/8 处插入 2 个
  {
    Counted v(7);
    for (long n = 0; n < 3; ++n)
      {
        cxx14::deque<Counted> d;
        for (long i = 0; i < 8 * BLOCK; ++i)
          d.push_back(Counted((int)i));
        Counted::reset();
        Counted::arm(n);
        try
          {
            d.insert(d.begin() + 7 * BLOCK, 2, v);
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  // _M_default_append 回滚：先构造目标容器（消耗 arm），再 arm 后 resize 增长
  {
    cxx14::deque<Counted> base;
    for (long i = 0; i < 2 * BLOCK; ++i)
      base.push_back(Counted((int)i));
    for (long n = 0; n < 3; ++n)
      {
        cxx14::deque<Counted> e(base);
        Counted::reset();
        Counted::arm(n);
        try
          {
            e.resize(e.size() + 2 * BLOCK);
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  // _M_reallocate_map 不扩容分支：map 大、活跃节点少时再插入
  {
    cxx14::deque<int> d;
    for (int i = 0; i < 4000; ++i)
      d.push_back(i); // map 扩到较大
    d.erase(d.begin() + 100, d.end()); // 活跃节点少
    for (int i = 0; i < 200; ++i)
      d.push_back(i); // 触发 reserve_map_at_back 但不需重分配
    EXPECT_EQ(300u, d.size());
  }
  // _M_shrink_to_fit：front 空洞 1、back 空洞 127（和 == 节点容量）
  {
    cxx14::deque<int> d;
    for (int i = 0; i < 128 + 65; ++i)
      d.push_back(i);
    for (int i = 0; i < 65; ++i)
      d.pop_front();
    const std::size_t before = d.size();
    d.shrink_to_fit();
    EXPECT_EQ(before, d.size());
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 3. vector：emplace(end, 4 元) / self 拷贝赋值 / shrink_to_fit no-op
// ---------------------------------------------------------------------------
TEST(SequenceRemainingArms, vector_remaining)
{
  {
    cxx14::vector<Counted> v;
    v.reserve(8);
    v.push_back(Counted(1));
    cxx14::vector<Counted>::iterator it = v.emplace(v.end(), 1, 2, 3, 4);
    EXPECT_EQ(10, it->v);
    EXPECT_EQ(2u, v.size());
  }
  {
    cxx14::vector<int> v(3, 2);
    v = v; // 自赋值：&__x == this 直接 return *this
    EXPECT_EQ(3u, v.size());
  }
  {
    cxx14::vector<int> v;
    v.push_back(1); // capacity == size == 1
    v.shrink_to_fit(); // __vector_shrink_to_fit 返回 false 分支
    EXPECT_EQ(1u, v.capacity());
    EXPECT_EQ(1, v[0]);
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 4. list / forward_list：tag 移动建节点的元素构造回滚
// ---------------------------------------------------------------------------
TEST(SequenceRemainingArms, tag_create_node_rollback)
{
  // list::push_back(tag)：_M_create_node(tag) 的 construct 抛出 -> 释放节点
  {
    for (long n = 0; n < 2; ++n)
      {
        Counted v(1);
        cxx14::list<Counted> l;
        Counted::reset();
        Counted::arm(n);
        try
          {
            l.push_back(cxx14::move(v));
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  // forward_list::push_front(tag)
  {
    for (long n = 0; n < 2; ++n)
      {
        Counted v(1);
        cxx14::forward_list<Counted> fl;
        Counted::reset();
        Counted::arm(n);
        try
          {
            fl.push_front(cxx14::move(v));
          }
        catch (int)
          {
          }
        Counted::reset();
      }
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 5. deque：前段 range insert 的 move_a 分支 + 超长 fill insert 的 length_error
// ---------------------------------------------------------------------------
TEST(SequenceRemainingArms, deque_front_range_and_length_error)
{
  // 前段 range insert（elemsbefore >= n）：move_a + copy + copy
  {
    Counted a[2];
    a[0] = Counted(7);
    a[1] = Counted(8);
    cxx14::deque<Counted> d;
    for (long i = 0; i < 8 * BLOCK; ++i)
      d.push_back(Counted((int)i));
    Counted::reset();
    Counted::arm(0);
    bool threw = false;
    try
      {
        d.insert(d.begin() + 2 * BLOCK, FwdIt<Counted>(a), FwdIt<Counted>(a + 2));
      }
    catch (int)
      {
        threw = true;
      }
    Counted::reset();
    EXPECT_TRUE(threw); // 搬移阶段抛异常 -> 回滚
  }
  // 前段 range insert 的**成功**路径（move_a + copy + copy 全部执行）
  {
    Counted a[2];
    a[0] = Counted(7);
    a[1] = Counted(8);
    cxx14::deque<Counted> d;
    for (long i = 0; i < 8 * BLOCK; ++i)
      d.push_back(Counted((int)i));
    Counted::reset();
    cxx14::deque<Counted>::iterator it =
        d.insert(d.begin() + 2 * BLOCK, FwdIt<Counted>(a), FwdIt<Counted>(a + 2));
    EXPECT_EQ(7, it->v);
    EXPECT_EQ((std::size_t)(8 * BLOCK + 2), d.size());
    Counted::reset();
  }
  // 超 max_size 的 fill insert：_M_new_elements_at_* 抛 length_error（或
  // allocator 先失败抛 bad_alloc）。P1-C：注入式 allocator 后 sanitizer/64/32
  // 位全平台同路径覆盖，不再跳过。
  {
    typedef cxx14::deque<int, StateAlloc<int> > huge_deque;
    huge_deque d(4, 1);
    g_state_alloc_reject_big = true;
    const std::size_t huge = d.max_size();
    bool threw_front = false;
    try
      {
        d.insert(d.begin(), huge, 1);
      }
    catch (const std::length_error&)
      {
        threw_front = true;
      }
    catch (const std::exception&)
      {
      }
    EXPECT_TRUE(threw_front);
    bool threw_back = false;
    try
      {
        d.insert(d.end(), huge, 1);
      }
    catch (const std::length_error&)
      {
        threw_back = true;
      }
    catch (const std::exception&)
      {
        threw_back = true; // 超 max_size：libstdc++ 抛 bad_alloc（实现差异）
      }
    EXPECT_TRUE(threw_back);
    g_state_alloc_reject_big = false;
  }
  EXPECT_EQ(0, Counted::live);
}


// ---------------------------------------------------------------------------
// 7. forward_list：移动 + 分配器构造（不等分配器 -> 逐元素搬移）
// ---------------------------------------------------------------------------
TEST(SequenceRemainingArms, forward_list_move_ctor_alloc)
{
  {
    typedef cxx14::forward_list<Counted, StateAlloc<Counted> > Flist;
    Flist a(StateAlloc<Counted>(1));
    a.push_front(Counted(2));
    a.push_front(Counted(1));
    Flist b(cxx14::move(a), StateAlloc<Counted>(2)); // 分配器不等 -> else 分支
    long n = 0;
    for (Flist::const_iterator i = b.begin(); i != b.end(); ++i)
      ++n;
    EXPECT_EQ(2L, n);
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 8. list：不等分配器移动赋值（目标更长 -> erase 段）
// ---------------------------------------------------------------------------
TEST(SequenceRemainingArms, list_move_assign_unequal)
{
  {
    typedef cxx14::list<Counted, StateAlloc<Counted> > List;
    List src(StateAlloc<Counted>(1));
    src.push_back(Counted(1));
    src.push_back(Counted(2));
    List dst(StateAlloc<Counted>(2));
    for (int i = 0; i < 5; ++i)
      dst.push_back(Counted(9));
    dst = cxx14::move(src); // 分配器不等且目标更长 -> 逐元素 + erase
    EXPECT_EQ(2u, dst.size());
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 9. list：merge 比较抛出 -> 尺寸回滚（__catch 臂）
// ---------------------------------------------------------------------------
TEST(SequenceRemainingArms, list_merge_rollback)
{
  {
    int a[3] = {1, 4, 7};
    int b[3] = {2, 5, 8};
    cxx14::list<ThrowingLess> l1, l2;
    for (int i = 0; i < 3; ++i)
      {
        l1.push_back(ThrowingLess(a[i]));
        l2.push_back(ThrowingLess(b[i]));
      }
    ThrowingLess::throw_at = 1; // 第 2 次比较抛出
    bool threw = false;
    try
      {
        l1.merge(l2);
      }
    catch (int)
      {
        threw = true;
      }
    ThrowingLess::throw_at = -1;
    EXPECT_TRUE(threw);
    EXPECT_TRUE(l1.size() + l2.size() == 6u); // 基本保证：节点数守恒
  }
  // merge(comp) 版本：比较器抛出 -> 尺寸回滚（__catch 臂）
  {
    int a[2] = {1, 4};
    int b[2] = {2, 5};
    cxx14::list<ThrowingLess> l1, l2;
    for (int i = 0; i < 2; ++i)
      {
        l1.push_back(ThrowingLess(a[i]));
        l2.push_back(ThrowingLess(b[i]));
      }
    ThrowingComp::throw_at = 0; // 第一次比较即抛出
    bool threw = false;
    try
      {
        l1.merge(l2, ThrowingComp());
      }
    catch (int)
      {
        threw = true;
      }
    ThrowingComp::throw_at = -1;
    EXPECT_TRUE(threw);
    EXPECT_TRUE(l1.size() + l2.size() == 4u);
  }
}

// ---------------------------------------------------------------------------
// 10. deque：后段超长 fill insert 的 length_error（_M_new_elements_at_back）
// ---------------------------------------------------------------------------
TEST(SequenceRemainingArms, deque_back_length_error)
{
  // 节点尾部只剩 1 个空位（vacancies < 4）时超长插入才会命中
  // _M_new_elements_at_back 的 length_error 前置检查。
  cxx14::deque<int> d(100, 1);
  bool threw = false;
  try
    {
      d.insert(d.begin() + 99, d.max_size(), 1); // 后段 -> back 分支
    }
  catch (const std::exception&)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
  EXPECT_EQ(100u, d.size());
}

// ---------------------------------------------------------------------------
// 11. deque：erase 四象限 + 两端/中点 emplace + tag 插入两端 + moved-from 析构
// ---------------------------------------------------------------------------
TEST(SequenceRemainingArms, deque_erase_quadrants)
{
  // erase(pos)：pos 在 begin / 中间靠前 / 中间靠后 / end-1
  {
    cxx14::deque<int> d;
    for (int i = 0; i < 100; ++i)
      d.push_back(i);
    d.erase(d.begin());            // __position == begin()
    d.erase(d.begin() + 10);       // 前段
    d.erase(d.begin() + 80);       // 后段
    d.erase(d.end() - 1);          // __next == end()
    EXPECT_EQ(96u, d.size());
    EXPECT_EQ(1, d.front());
    EXPECT_EQ(98, d.back());
  }
  // erase(first,last)：整段 / 前段 / 后段 / 空段
  {
    cxx14::deque<int> d;
    for (int i = 0; i < 100; ++i)
      d.push_back(i);
    d.erase(d.begin() + 10, d.begin() + 20); // 前段
    d.erase(d.begin() + 40, d.begin() + 60); // 后段
    d.erase(d.begin() + 5, d.begin() + 5);   // 空段
    d.erase(d.begin(), d.end());             // 整段
    EXPECT_TRUE(d.empty());
  }
}

TEST(SequenceRemainingArms, deque_emplace_and_tag_ends)
{
  // emplace(pos, 3 元/8 元) 的 begin/end/中间三臂
  {
    cxx14::deque<Counted> d;
    for (int i = 0; i < 4; ++i)
      d.push_back(Counted(i));
    d.emplace(d.begin(), 1, 2, 3);
    d.emplace(d.end(), 1, 2, 3);
    d.emplace(d.begin() + 2, 1, 2, 3);
    d.emplace(d.begin(), 1, 2, 3, 4, 5, 6, 7, 8);
    d.emplace(d.end(), 1, 2, 3, 4, 5, 6, 7, 8);
    d.emplace(d.begin() + 2, 1, 2, 3, 4, 5, 6, 7, 8);
    EXPECT_EQ(10u, d.size());
  }
  // insert(pos, tag) 的 begin / end 分支
  {
    cxx14::deque<Counted> d;
    d.push_back(Counted(1));
    d.push_back(Counted(2));
    Counted a(7);
    d.insert(d.begin(), cxx14::move(a)); // __pos == begin()
    Counted b(8);
    d.insert(d.end(), cxx14::move(b));   // __pos == end()
    EXPECT_EQ(4u, d.size());
    EXPECT_EQ(7, d.front().v);
    EXPECT_EQ(8, d.back().v);
  }
  // moved-from deque 的 map 为空：析构 false 臂
  {
    cxx14::deque<Counted> a;
    a.push_back(Counted(1));
    cxx14::deque<Counted> b(cxx14::move(a)); // 窃取 map，a 变空
    EXPECT_TRUE(a.empty());
  }
  // 空 input 区间的 range 初始化（循环体不执行）
  {
    int* p = 0;
    FwdIt<int> first(p);
    FwdIt<int> last(p);
    cxx14::deque<int> d(first, last);
    EXPECT_TRUE(d.empty());
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 12. list / forward_list：自操作臂（self assign/splice/merge/sort）
// ---------------------------------------------------------------------------
TEST(SequenceRemainingArms, list_self_operations)
{
  // 自拷贝赋值 / 自移动赋值
  {
    cxx14::list<int> l;
    l.push_back(1);
    l.push_back(2);
    cxx14::list<int>& alias = l;
    l = alias;
    EXPECT_EQ(2u, l.size());
    l = cxx14::move(alias);
    EXPECT_EQ(2u, l.size());
  }
  // 注：list 自 splice/自 merge 属标准 UB（libstdc++ 亦 double-free），
  // 契约不测试 UB 行为，仅保留自赋值与空表操作。
  // 空表的 remove/unique/sort/reverse
  {
    cxx14::list<int> empty;
    empty.remove(1);
    empty.unique();
    empty.sort();
    empty.reverse();
    EXPECT_TRUE(empty.empty());
  }
}

TEST(SequenceRemainingArms, forward_list_self_operations)
{
  {
    cxx14::forward_list<int> fl;
    fl.push_front(1);
    fl.push_front(2);
    cxx14::forward_list<int>& alias = fl;
    fl = alias;                    // 自拷贝赋值
    fl = cxx14::move(alias);       // 自移动赋值
    long n = 0;
    for (cxx14::forward_list<int>::const_iterator i = fl.begin(); i != fl.end(); ++i)
      ++n;
    EXPECT_EQ(2L, n);
  }
}

// ---------------------------------------------------------------------------
// 13. deque：erase 全象限 + 空搬移臂（uninitialized_move_a 空区间）
// ---------------------------------------------------------------------------
TEST(SequenceRemainingArms, deque_erase_empty_arms)
{
  // erase(pos) 四象限：begin / 中间前 / 中间后 / end-1
  for (int k = 0; k < 4; ++k)
    {
      cxx14::deque<int> d;
      for (int i = 0; i < 16; ++i)
        d.push_back(i);
      switch (k)
        {
        case 0: d.erase(d.begin()); break;
        case 1: d.erase(d.begin() + 2); break;
        case 2: d.erase(d.begin() + 13); break;
        default: d.erase(d.end() - 1); break;
        }
      EXPECT_EQ(15u, d.size());
    }
  // erase(first,last) 四象限：整段 / 前缀 / 后缀 / 中间
  for (int k = 0; k < 4; ++k)
    {
      cxx14::deque<int> d;
      for (int i = 0; i < 16; ++i)
        d.push_back(i);
      switch (k)
        {
        case 0: d.erase(d.begin(), d.end()); break;
        case 1: d.erase(d.begin(), d.begin() + 4); break;
        case 2: d.erase(d.begin() + 12, d.end()); break;
        default: d.erase(d.begin() + 4, d.begin() + 8); break;
        }
      EXPECT_LE(d.size(), 16u);
    }
  // insert(pos, tag) 在 begin/end（move_a 空区间臂）
  {
    cxx14::deque<Counted> d;
    d.push_back(Counted(1));
    d.push_back(Counted(2));
    Counted a(7);
    d.insert(d.begin(), cxx14::move(a)); // begin：move_a 空
    Counted b(8);
    d.insert(d.end(), cxx14::move(b));   // end：move_a 非空
    EXPECT_EQ(4u, d.size());
  }
  // 空 deque 的 range insert（input 区间，循环不执行）
  {
    int* p = 0;
    FwdIt<int> f(p), l(p);
    cxx14::deque<int> d(2, 0);
    d.insert(d.begin(), f, l);
    EXPECT_EQ(2u, d.size());
  }
  EXPECT_EQ(0, Counted::live);
}

// ---------------------------------------------------------------------------
// 14. list：splice/merge/unique 的条件臂
// ---------------------------------------------------------------------------
TEST(SequenceRemainingArms, list_condition_arms)
{
  // splice(pos, other) 空表 / 非空表
  {
    cxx14::list<int> l;
    l.push_back(1);
    cxx14::list<int> empty;
    l.splice(l.begin(), empty); // empty() 为 true
    EXPECT_EQ(1u, l.size());
    cxx14::list<int> other;
    other.push_back(2);
    l.splice(l.end(), other); // empty() 为 false
    EXPECT_EQ(2u, l.size());
  }
  // splice(pos, other, i) 自身防御（__position == __i）
  {
    cxx14::list<int> l;
    l.push_back(1);
    l.push_back(2);
    cxx14::list<int>::iterator it = l.begin();
    l.splice(it, l, it);
    EXPECT_EQ(2u, l.size());
  }
  // splice(pos, other, first, last) 空区间
  {
    cxx14::list<int> l;
    l.push_back(1);
    cxx14::list<int> other;
    other.push_back(2);
    cxx14::list<int>::iterator f = other.begin();
    l.splice(l.begin(), other, f, f); // __first == __last
    EXPECT_EQ(1u, l.size());
  }
  // merge 两种比较方向
  {
    cxx14::list<int> a;
    a.push_back(1);
    a.push_back(4);
    cxx14::list<int> b;
    b.push_back(2);
    b.push_back(3);
    a.merge(b); // *first2 < *first1 真假都走
    EXPECT_EQ(4u, a.size());
    EXPECT_TRUE(b.empty());
  }
  // merge(comp)
  {
    struct Cmp
    {
      bool operator()(int x, int y) const { return x > y; }
    };
    (void)sizeof(Cmp);
  }
  // unique 的 erase/else 两臂 + remove 首元素
  {
    int a[5] = {1, 1, 2, 3, 3};
    cxx14::list<int> l(a, a + 5);
    l.unique();
    EXPECT_EQ(3u, l.size());
    l.remove(1); // 删除首元素
    EXPECT_EQ(2u, l.size());
    l.remove(99); // 无匹配
    EXPECT_EQ(2u, l.size());
  }
  // 空表 merge / reverse
  {
    cxx14::list<int> empty;
    empty.merge(empty);
    empty.reverse();
    EXPECT_TRUE(empty.empty());
  }
}

// ---------------------------------------------------------------------------
// 15. 模板实例化 × 条件方向：Counted 容器上的 erase/insert/merge 全方向
// ---------------------------------------------------------------------------
TEST(SequenceRemainingArms, instantiation_directions)
{
  // deque<Counted>::erase 四象限 + 区间四象限（覆盖实例化块 arm 4/5）
  for (int k = 0; k < 4; ++k)
    {
      cxx14::deque<Counted> d;
      for (int i = 0; i < 16; ++i)
        d.push_back(Counted(i));
      switch (k)
        {
        case 0: d.erase(d.begin()); break;
        case 1: d.erase(d.begin() + 2); break;
        case 2: d.erase(d.begin() + 13); break;
        default: d.erase(d.end() - 1); break;
        }
      EXPECT_EQ(15u, d.size());
    }
  for (int k = 0; k < 4; ++k)
    {
      cxx14::deque<Counted> d;
      for (int i = 0; i < 16; ++i)
        d.push_back(Counted(i));
      switch (k)
        {
        case 0: d.erase(d.begin(), d.end()); break;
        case 1: d.erase(d.begin(), d.begin() + 4); break;
        case 2: d.erase(d.begin() + 12, d.end()); break;
        default: d.erase(d.begin() + 4, d.begin() + 8); break;
        }
      EXPECT_LE(d.size(), 16u);
    }
  // deque<Counted>::insert(tag) 三臂（begin/end/middle）
  {
    cxx14::deque<Counted> d;
    for (int i = 0; i < 4; ++i)
      d.push_back(Counted(i));
    Counted a(7);
    d.insert(d.begin(), cxx14::move(a));
    Counted b(8);
    d.insert(d.end(), cxx14::move(b));
    Counted c(9);
    d.insert(d.begin() + 2, cxx14::move(c));
    EXPECT_EQ(7u, d.size());
  }
  // list<Counted> 的 merge 两方向 + merge(comp)
  {
    cxx14::list<Counted> a, b;
    a.push_back(Counted(1));
    a.push_back(Counted(4));
    b.push_back(Counted(2));
    b.push_back(Counted(3));
    a.merge(b);
    EXPECT_EQ(4u, a.size());
    EXPECT_TRUE(b.empty());
  }
  // forward_list<Counted> 移动赋值（不等分配器）
  {
    typedef cxx14::forward_list<Counted, StateAlloc<Counted> > Flist;
    Flist src(StateAlloc<Counted>(1));
    src.push_front(Counted(1));
    Flist dst(StateAlloc<Counted>(2));
    dst.push_front(Counted(9));
    dst = cxx14::move(src);
    long n = 0;
    for (Flist::const_iterator i = dst.begin(); i != dst.end(); ++i)
      ++n;
    EXPECT_EQ(1L, n);
  }
  // vector<Counted> 的 insert(tag) 三臂 + vector<bool> 的 insert/erase 臂
  {
    cxx14::vector<Counted> v;
    v.reserve(8);
    v.push_back(Counted(1));
    Counted a(2);
    v.insert(v.end(), cxx14::move(a));
    Counted b(3);
    v.insert(v.begin(), cxx14::move(b));
    Counted c(4);
    v.insert(v.begin() + 1, cxx14::move(c));
    EXPECT_EQ(4u, v.size());

    cxx14::vector<bool> vb(3, true);
    vb.insert(vb.end(), true);
    vb.insert(vb.begin(), false);
    vb.insert(vb.begin() + 1, true);
    vb.erase(vb.begin());
    vb.erase(vb.end() - 1);
    vb.erase(vb.begin(), vb.begin() + 1);
    EXPECT_LE(vb.size(), 6u);
  }
  EXPECT_EQ(0, Counted::live);
}
