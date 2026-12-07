// ===========================================================================
// sequence_deque_tag_alloc_test.cpp —— A-R5-ALLOC-003
// deque(const cxx14::tag<deque>&, const allocator_type&)
// （C++14 `deque(deque&&, const Allocator&)` 的 C++98 载体形态，契约 #54）
//
// 缺陷（v8.0.0）：该构造函数缺失。`deque d(cxx14::move(x), a)` 会经
// `deque(const deque&, const allocator_type&)` 的隐式转换落地（tag 先被
// `deque(const tag<deque>&)` 移动构造为临时 deque，再 copy+alloc）：
//   * 等 allocator 下多一次临时移动 + 逐元素拷贝（元素构造 2 次，std 为 0）；
//   * move-only 元素不可用（copy+alloc 需要拷贝构造）。
//
// 修复后（std C++14 [deque.cons] 语义）：
//   * allocator 相等 -> O(1) 接管源 map（源变空，元素构造 0 次）；
//   * allocator 不等 -> 用传入 allocator 分配存储、逐元素 move_if_noexcept
//     搬运后清空源（源/目标各自正确释放，move-only 元素可用）；
//   * 目标 get_allocator() == 传入的 allocator。
//
// 黑盒：只 include <cxx14/container/container.hpp>，不触 detail/。
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstddef>

namespace
{

long g_mismatch = 0;

template <typename _Tp>
struct IdAlloc
{
  typedef _Tp value_type;
  typedef _Tp *pointer;
  typedef const _Tp *const_pointer;
  typedef _Tp &reference;
  typedef const _Tp &const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template <typename _U>
  struct rebind { typedef IdAlloc<_U> other; };

  int id;
  IdAlloc() : id(0) { }
  explicit IdAlloc(int __i) : id(__i) { }
  template <typename _U>
  IdAlloc(const IdAlloc<_U> &__o) : id(__o.id) { }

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

// 元素构造计数：拷贝构造/赋值计入 copies，tag 移动构造/赋值计入 moves。
struct Tracked
{
  static int copies;
  static int moves;
  static int live;
  int v;

  Tracked() : v(0) { ++live; }
  explicit Tracked(int __x) : v(__x) { ++live; }
  Tracked(const Tracked &__o) : v(__o.v) { ++copies; ++live; }
  Tracked &operator=(const Tracked &__o)
  { v = __o.v; ++copies; return *this; }
  ~Tracked() { --live; }

  Tracked(const cxx14::tag<Tracked> &__o) : v(__o.get().v)
  { ++moves; ++live; __o.get().v = -1; }
  Tracked &operator=(const cxx14::tag<Tracked> &__o)
  { v = __o.get().v; ++moves; __o.get().v = -1; return *this; }
};
int Tracked::copies = 0;
int Tracked::moves = 0;
int Tracked::live = 0;

// move-only 元素（私有拷贝构造，仅 tag 移动构造）。
struct MoveOnly
{
  int v;
  explicit MoveOnly(int __x = 0) : v(__x) { }
  MoveOnly(const MoveOnly &);
  MoveOnly &operator=(const MoveOnly &);
  MoveOnly(const cxx14::tag<MoveOnly> &__o) : v(__o.get().v)
  { __o.get().v = -1; }
  MoveOnly &operator=(const cxx14::tag<MoveOnly> &__o)
  { v = __o.get().v; __o.get().v = -1; return *this; }
};

typedef cxx14::deque<Tracked, IdAlloc<Tracked> > TrackedDeque;
typedef cxx14::deque<MoveOnly, IdAlloc<MoveOnly> > MoveOnlyDeque;

void
fill_tracked(TrackedDeque &__d)
{
  Tracked __a(1), __b(2), __c(3);
  __d.push_back(cxx14::move(__a));
  __d.push_back(cxx14::move(__b));
  __d.push_back(cxx14::move(__c));
}

} // namespace

// 等 allocator：O(1) 接管，元素构造 0 次（std 对照基准 copies=0）。
TEST(DequeTagAllocCtor, EqualAllocatorStealsWithoutElementConstruction)
{
  g_mismatch = 0;
  {
    TrackedDeque __x((IdAlloc<Tracked>(1)));
    fill_tracked(__x);
    const int __copies_before = Tracked::copies;
    const int __moves_before = Tracked::moves;

    TrackedDeque __y(cxx14::move(__x), IdAlloc<Tracked>(1));

    EXPECT_EQ(0, Tracked::copies - __copies_before)
      << "等 allocator 下不得逐元素拷贝（缺陷：回退 copy+alloc）";
    EXPECT_EQ(0, Tracked::moves - __moves_before);
    EXPECT_EQ(std::size_t(3), __y.size());
    EXPECT_TRUE(__x.empty());
    EXPECT_EQ(1, __y.get_allocator().id);
    EXPECT_EQ(1, __y.front().v);
    EXPECT_EQ(3, __y.back().v);
  }
  EXPECT_EQ(0L, g_mismatch) << "不得跨 allocator 释放";
  EXPECT_EQ(0, Tracked::live) << "元素析构配平";
}

// 不等 allocator：用传入 allocator 分配、逐元素 move_if_noexcept 搬运（拷贝 0）。
TEST(DequeTagAllocCtor, UnequalAllocatorMovesElementsIntoGivenAllocator)
{
  g_mismatch = 0;
  {
    TrackedDeque __x((IdAlloc<Tracked>(1)));
    fill_tracked(__x);
    const int __copies_before = Tracked::copies;
    const int __moves_before = Tracked::moves;

    TrackedDeque __y(cxx14::move(__x), IdAlloc<Tracked>(2));

    EXPECT_EQ(0, Tracked::copies - __copies_before)
      << "有 tag 移动入口的元素应走移动而非拷贝";
    EXPECT_EQ(3, Tracked::moves - __moves_before);
    EXPECT_EQ(std::size_t(3), __y.size());
    EXPECT_TRUE(__x.empty());
    EXPECT_EQ(2, __y.get_allocator().id);
    EXPECT_EQ(1, __y.front().v);
    EXPECT_EQ(3, __y.back().v);
  }
  EXPECT_EQ(0L, g_mismatch) << "源节点由源 allocator 释放、目标用传入 allocator";
  EXPECT_EQ(0, Tracked::live);
}

// move-only 元素：两条路径都可用（修复前 copy+alloc 回退不可用）。
TEST(DequeTagAllocCtor, MoveOnlyElement)
{
  g_mismatch = 0;
  {
    MoveOnlyDeque __x((IdAlloc<MoveOnly>(1)));
    MoveOnly __a(7), __b(8);
    __x.push_back(cxx14::move(__a));
    __x.push_back(cxx14::move(__b));

    // 等 allocator：O(1) 接管。
    MoveOnlyDeque __y1(cxx14::move(__x), IdAlloc<MoveOnly>(1));
    EXPECT_EQ(std::size_t(2), __y1.size());
    EXPECT_EQ(7, __y1.front().v);

    // 不等 allocator：move_if_noexcept 搬运。
    MoveOnlyDeque __y2(cxx14::move(__y1), IdAlloc<MoveOnly>(2));
    EXPECT_EQ(std::size_t(2), __y2.size());
    EXPECT_EQ(2, __y2.get_allocator().id);
    EXPECT_EQ(8, __y2.back().v);
    EXPECT_TRUE(__y1.empty());
  }
  EXPECT_EQ(0L, g_mismatch);
}

// 回归锚点：无 allocator 形参的 deque(const tag<deque>&) 仍 O(1) 接管且
// 沿用源 allocator（不与新构造函数产生重载歧义）。
TEST(DequeTagAllocCtor, PlainTagMoveCtorStillWorks)
{
  g_mismatch = 0;
  {
    TrackedDeque __x((IdAlloc<Tracked>(5)));
    fill_tracked(__x);
    const int __copies_before = Tracked::copies;

    TrackedDeque __y(cxx14::move(__x));

    EXPECT_EQ(0, Tracked::copies - __copies_before);
    EXPECT_EQ(5, __y.get_allocator().id);
    EXPECT_EQ(std::size_t(3), __y.size());
    EXPECT_TRUE(__x.empty());
  }
  EXPECT_EQ(0L, g_mismatch);
  EXPECT_EQ(0, Tracked::live);
}

// 新构造函数与 copy+alloc 构造函数不歧义（左值走拷贝、tag 走移动）。
TEST(DequeTagAllocCtor, OverloadResolutionNotAmbiguous)
{
  {
    TrackedDeque __x((IdAlloc<Tracked>(1)));
    fill_tracked(__x);
    const int __copies_before = Tracked::copies;

    TrackedDeque __copy(__x, IdAlloc<Tracked>(1)); // 左值 -> copy+alloc
    EXPECT_EQ(3, Tracked::copies - __copies_before);
    EXPECT_EQ(std::size_t(3), __copy.size());
    EXPECT_EQ(std::size_t(3), __x.size());
  }
  EXPECT_EQ(0, Tracked::live);
}
