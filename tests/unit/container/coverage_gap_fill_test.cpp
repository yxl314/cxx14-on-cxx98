/* container 决策点分支覆盖收口（task-70）
 *
 * 输入：_review/resid-container.txt（lead 在 _covfull 新口径下的残余决策点分支）。
 * 目标：用真实、合法的公开接口调用补齐 deque/list/forward_list 及同模块被内联
 * 实例化带出的 map/unordered/vector 残余分支；不修改 include/。
 * 每个 TEST 只做公开接口调用与断言，不引入条件编译/运行时跳过。
 */
#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <climits>
#include <cstddef>
#include <iterator>
#include <sstream>
#include <stdexcept>

namespace
{

// 有状态 allocator（id 不相等即 allocator 不相等），用于覆盖
// POCMA=true/false、always_equal=false 的移动赋值分派与 vector<bool> 的
// allocator 不等分支。
template <bool _B> struct bool_sel;
template <> struct bool_sel<true> { typedef cxx14::true_type type; };
template <> struct bool_sel<false> { typedef cxx14::false_type type; };

template <typename _Tp, bool _POCMA = false>
struct IdAlloc
{
  typedef _Tp value_type;
  typedef _Tp* pointer;
  typedef const _Tp* const_pointer;
  typedef _Tp& reference;
  typedef const _Tp& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef typename bool_sel<_POCMA>::type propagate_on_container_move_assignment;
  typedef cxx14::false_type propagate_on_container_swap;
  typedef cxx14::false_type propagate_on_container_copy_assignment;
  typedef cxx14::false_type is_always_equal;
  template <typename _U> struct rebind { typedef IdAlloc<_U, _POCMA> other; };

  int id;
  IdAlloc() : id(0) { }
  explicit IdAlloc(int __i) : id(__i) { }
  template <typename _U> IdAlloc(const IdAlloc<_U, _POCMA>& __o) : id(__o.id) { }

  union _Header { int id; long double align; };
  _Tp* allocate(std::size_t __n)
  {
    char* __p = static_cast<char*>(::operator new(__n * sizeof(_Tp) + sizeof(_Header)));
    reinterpret_cast<_Header*>(__p)->id = id;
    return reinterpret_cast<_Tp*>(__p + sizeof(_Header));
  }
  void deallocate(_Tp* __p, std::size_t)
  {
    char* __b = reinterpret_cast<char*>(__p) - sizeof(_Header);
    ::operator delete(__b);
  }
  std::size_t max_size() const { return (std::size_t)-1 / sizeof(_Tp); }
  bool operator==(const IdAlloc& __o) const { return id == __o.id; }
  bool operator!=(const IdAlloc& __o) const { return id != __o.id; }
};

// 极小 max_size allocator：让 _M_check_len 的「超过 max_size → 抛 length_error」
// 三元/短路分支可安全覆盖（不会真实巨分配）。
template <typename _Tp>
struct TinyAlloc
{
  typedef _Tp value_type;
  typedef _Tp* pointer;
  typedef const _Tp* const_pointer;
  typedef _Tp& reference;
  typedef const _Tp& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef cxx14::false_type propagate_on_container_move_assignment;
  typedef cxx14::false_type propagate_on_container_swap;
  typedef cxx14::false_type propagate_on_container_copy_assignment;
  typedef cxx14::false_type is_always_equal;
  template <typename _U> struct rebind { typedef TinyAlloc<_U> other; };
  TinyAlloc() { }
  template <typename _U> TinyAlloc(const TinyAlloc<_U>&) { }
  _Tp* allocate(std::size_t __n) { return static_cast<_Tp*>(::operator new(__n * sizeof(_Tp))); }
  void deallocate(_Tp* __p, std::size_t) { ::operator delete(__p); }
  std::size_t max_size() const { return 8; }
  bool operator==(const TinyAlloc&) const { return true; }
  bool operator!=(const TinyAlloc&) const { return false; }
};

// deque emplace(pos, a1, a2) 的两参构造载体。
struct PairElem
{
  int a;
  int b;
  PairElem(const int& __a, const int& __b) : a(__a), b(__b) { }
  PairElem(const PairElem& __o) : a(__o.a), b(__o.b) { }
  PairElem& operator=(const PairElem& __o) { a = __o.a; b = __o.b; return *this; }
};

typedef cxx14::deque<int> D;
typedef cxx14::forward_list<int> FL;
typedef cxx14::list<int> L;
typedef cxx14::map<int, int> M;
typedef cxx14::vector<int> V;
typedef cxx14::vector<bool> VB;

// move-only 键（有 tag 移动构造 / 私有拷贝），用于 map operator[](tag) 的
// 「键有 tag 就地移动入口」分支。
struct MoveKey
{
  int v;
  explicit MoveKey(int __v) : v(__v) { }
  MoveKey(const cxx14::tag<MoveKey>& __o) : v(__o.get().v) { }
  MoveKey& operator=(const cxx14::tag<MoveKey>& __o) { v = __o.get().v; return *this; }
private:
  MoveKey(const MoveKey&);
  MoveKey& operator=(const MoveKey&);
};

struct MoveKeyLess
{
  bool operator()(const MoveKey& __a, const MoveKey& __b) const { return __a.v < __b.v; }
};

} // namespace

// ===========================================================================
// deque
// ===========================================================================

TEST(CoverageGapDeque, EmptyAndMovedFromStructures)
{
  // 单参 allocator 构造：map 为 null；析构走 if (_M_map) 的 false 臂。
  D::allocator_type a;
  {
    D null_map_deque(a);
    EXPECT_TRUE(null_map_deque.empty());
  }
  // 源 map 为 null 时 tag+alloc 构造走 if (__x.get()._M_impl._M_map) false 臂。
  {
    D src(a);
    D dst(cxx14::move(src), a);
    EXPECT_TRUE(dst.empty());
  }
  // 空区间 / 零填充：uninitialized_copy/fill 的循环 0 次臂。
  {
    D empty;
    D from_empty(empty.begin(), empty.end());
    EXPECT_TRUE(from_empty.empty());
    D zero_fill((D::size_type)0, 7);
    EXPECT_TRUE(zero_fill.empty());
    D same(3, 1);
    same.resize(3);          // _M_default_append(0)：if (__n) 假臂
  }
}

TEST(CoverageGapDeque, IteratorComparisonBothArms)
{
  D same(4, 1);
  D::iterator b = same.begin();
  D::iterator c = b + 1;
  EXPECT_TRUE(b < c);
  EXPECT_FALSE(c < b);
  EXPECT_TRUE(b == same.begin());
  // const_iterator 同节点比较（node 相同 -> 游标比较臂）。
  D::const_iterator cb = same.cbegin();
  D::const_iterator cc = cb + 1;
  EXPECT_TRUE(cb < cc);
  EXPECT_FALSE(cc < cb);
  EXPECT_TRUE(cb == same.cbegin());
  // 跨节点比较（node 不同 -> 指针比较臂）。
  D big(700, 1);
  D::iterator x = big.begin();
  D::iterator y = x + 600;
  EXPECT_TRUE(x < y);
  EXPECT_FALSE(y < x);
  EXPECT_TRUE(x != y);
}

TEST(CoverageGapDeque, EmplaceAtBeginArms)
{
  D d(2, 1);
  D::iterator r0 = d.emplace(d.begin());
  EXPECT_EQ(0, *r0);
  D::iterator r1 = d.emplace(d.begin(), 7);
  EXPECT_EQ(7, *r1);
  typedef cxx14::deque<PairElem> DP;
  DP p;
  DP::iterator r2 = p.emplace(p.begin(), 1, 2);
  EXPECT_EQ(1, r2->a);
}

TEST(CoverageGapDeque, EraseBranches)
{
  D e(6, 1);
  e.erase(e.begin());            // position==begin true / next!=end true
  e.erase(e.end() - 1);          // position!=begin / next==end
  e.erase(e.begin() + 1);        // position!=begin / next!=end
  D whole(3, 1);
  whole.erase(whole.begin(), whole.end());  // whole-range 特化臂
  EXPECT_TRUE(whole.empty());
  D front_heavy(8, 1);
  front_heavy.erase(front_heavy.begin(), front_heavy.begin() + 2);  // first==begin
  EXPECT_EQ(6u, front_heavy.size());
  D back_heavy(8, 1);
  back_heavy.erase(back_heavy.end() - 2, back_heavy.end());          // last==end
  EXPECT_EQ(6u, back_heavy.size());
  D middle(10, 1);
  middle.erase(middle.begin() + 1, middle.begin() + 2);              // 两条件均真
  EXPECT_EQ(9u, middle.size());
  D empty(2, 1);
  D::iterator same = empty.begin();
  empty.erase(same, same);       // first==last 早退臂
  EXPECT_EQ(2u, empty.size());
}

TEST(CoverageGapDeque, GrowthAndTagInsert)
{
  D d(2, 1);
  d.resize(600);                 // _M_default_append n>0；跨节点 default 初始化
  d.resize(0);                   // 收缩
  D f(600, 9);                   // fill initialize 跨节点
  EXPECT_EQ(600u, f.size());
  D g;
  g.push_back(1);
  int k = 2;
  cxx14::tag<int> tk(k);
  g.insert(g.begin(), tk);       // _M_insert_tag 的 pos==begin 真臂
  int k2 = 3;
  cxx14::tag<int> tk2(k2);
  g.insert(g.end(), tk2);        // pos==end 分支
  EXPECT_EQ(3u, g.size());
}

// ===========================================================================
// forward_list
// ===========================================================================

TEST(CoverageGapForwardList, SpliceNoOpsAndLoops)
{
  FL a(3, 1);
  // splice_after(pos, other, i)：pos==i 与 pos==j 两个 no-op 臂。
  a.splice_after(a.before_begin(), a, a.before_begin());
  FL::const_iterator i = a.before_begin();
  ++i;                            // i == begin
  a.splice_after(i, a, a.before_begin());  // pos == j（j = ++before_begin）
  EXPECT_EQ(3u, cxx14::distance(a.begin(), a.end()));
  // 区间 splice_after：while 循环走到 last（last 非空、循环体执行）与
  // 空区间（条件首个 && 操作数即为假）两臂。
  FL b(2, 2);
  a.splice_after(a.before_begin(), b, b.cbefore_begin(), b.cend());
  EXPECT_EQ(5u, cxx14::distance(a.begin(), a.end()));
  EXPECT_TRUE(b.empty());
  FL c(2, 3);
  FL d;
  d.splice_after(d.before_begin(), c, c.cbefore_begin(), c.cbegin());  // 空区间
  EXPECT_TRUE(d.empty());
  EXPECT_EQ(2u, cxx14::distance(c.begin(), c.end()));
  // 整表 splice_after（other 非空/空）。
  FL e;
  FL f(2, 4);
  e.splice_after(e.before_begin(), f);
  EXPECT_EQ(2u, cxx14::distance(e.begin(), e.end()));
  EXPECT_TRUE(f.empty());
  FL h;
  e.splice_after(e.before_begin(), h);
}

// ===========================================================================
// list
// ===========================================================================

TEST(CoverageGapList, MoveCtorAndAssignPaths)
{
  L empty_src;
  L moved_empty(cxx14::move(empty_src));   // 空源 tag 移动构造：if (!__src.empty()) 假臂
  EXPECT_TRUE(moved_empty.empty());
  L l(3, 1);
  int one[1] = {7};
  l.assign(one, one + 1);                  // 区间短于现有：_M_assign_aux 的 erase 臂
  EXPECT_EQ(1u, l.size());
  int five[5] = {1, 2, 3, 4, 5};
  l.assign(five, five + 5);                // 区间长于现有：push_back 增长臂
  EXPECT_EQ(5u, l.size());
  l.assign(five, five + 5);                // 等长：逐元素赋值臂
  EXPECT_EQ(5u, l.size());
  L self_merge;
  self_merge.push_back(1);
  self_merge.merge(self_merge);            // 自 merge 守卫（this != addressof）
  EXPECT_EQ(1u, self_merge.size());
}

TEST(CoverageGapList, SpliceBranches)
{
  L x(2, 1);
  L y;
  x.splice(x.begin(), y);                  // 空源 splice
  EXPECT_EQ(2u, x.size());
  L a(2, 1);
  L b;
  a.splice(a.begin(), b, b.begin(), b.begin());  // 空区间 splice：if (__first != __last) 假臂
  EXPECT_EQ(2u, a.size());
  L c(2, 1);
  L::const_iterator ci = c.begin();
  c.splice(ci, c, ci);                     // 自 splice pos==i
  EXPECT_EQ(2u, c.size());
  L d(2, 1);
  L e(2, 2);
  d.splice(d.end(), e);                    // 非空源整表 splice（transfer 的 else 分支）
  EXPECT_EQ(4u, d.size());
  EXPECT_TRUE(e.empty());
  L f(2, 1);
  L g(1, 5);
  f.splice(f.begin(), g, g.begin(), g.end());  // 区间 splice 非空
  EXPECT_EQ(3u, f.size());
}

TEST(CoverageGapList, MergeComparisonArms)
{
  L a;
  a.push_back(1);
  a.push_back(3);
  L b;
  b.push_back(2);
  b.push_back(4);
  a.merge(b);                              // *first2 < *first1 真/假两臂
  EXPECT_EQ(4u, a.size());
  EXPECT_TRUE(b.empty());
}

TEST(CoverageGapList, StatefulAllocatorMoveAssign)
{
  typedef IdAlloc<int, false> A;
  typedef cxx14::list<int, A> LIA;
  LIA la((A(1)));
  la.push_back(1);
  la.push_back(2);
  LIA lb((A(2)));
  lb = cxx14::move(la);                    // 不等 allocator：逐元素 move 循环
  EXPECT_EQ(2u, lb.size());
  typedef IdAlloc<int, true> AP;
  typedef cxx14::list<int, AP> LPA;
  LPA pa((AP(1)));
  pa.push_back(3);
  LPA pb((AP(2)));
  pb = cxx14::move(pa);                    // propagate_on_move_assign 真：|| 短路臂
  EXPECT_EQ(1u, pb.size());
}

// ===========================================================================
// map / unordered（容器头内联模板实例化带出的分支臂）
// ===========================================================================

TEST(CoverageGapAssoc, TagSubscriptHintArms)
{
  M m;
  m.insert(M::value_type(2, 2));
  m.insert(M::value_type(4, 4));
  int k_end = 9;
  cxx14::tag<int> t_end(k_end);
  m[t_end] = 90;                           // __i == end() 真臂
  int k_between = 3;
  cxx14::tag<int> t_between(k_between);
  m[t_between] = 30;                       // key_comp 真臂（插入到中间）
  int k_equal = 2;
  cxx14::tag<int> t_equal(k_equal);
  m[t_equal] = 20;                         // key_comp 假臂（命中已有键）
  EXPECT_EQ(20, m.at(2));
  // hint 插入：end / begin / 中间三种 hint 位置。
  M h;
  h.insert(h.end(), M::value_type(1, 1));
  h.insert(h.begin(), M::value_type(0, 0));
  M::iterator mid = h.begin();
  ++mid;
  h.insert(mid, M::value_type(5, 5));
  EXPECT_EQ(3u, h.size());
}

TEST(CoverageGapAssoc, UnorderedEqualityMismatchArms)
{
  typedef cxx14::unordered_map<int, int> UM;
  UM a;
  a.insert(UM::value_type(1, 1));
  UM missing;
  missing.insert(UM::value_type(1, 1));
  missing.insert(UM::value_type(2, 2));
  EXPECT_TRUE(a != missing);               // __j == end() 真臂
  UM differ;
  differ.insert(UM::value_type(1, 9));
  EXPECT_TRUE(a != differ);                // !(__i->second == __j->second) 真臂
  UM same;
  same.insert(UM::value_type(1, 1));
  EXPECT_TRUE(a == same);                  // 两臂均假

  typedef cxx14::unordered_multimap<int, int> UMM;
  UMM ma;
  ma.insert(UMM::value_type(1, 1));
  UMM mb;
  mb.insert(UMM::value_type(1, 1));
  mb.insert(UMM::value_type(1, 2));
  EXPECT_TRUE(ma != mb);                   // __nx != __ny 真臂
  UMM mc;
  mc.insert(UMM::value_type(1, 2));
  EXPECT_TRUE(ma != mc);                   // 计数相等、second 不等：++__na/++__nb 真臂
  UMM md;
  md.insert(UMM::value_type(1, 1));
  EXPECT_TRUE(ma == md);                   // second 相等（假臂）
}

// ===========================================================================
// vector / vector<bool>（容器头内联模板实例化带出的分支臂）
// ===========================================================================

TEST(CoverageGapVector, ResizeShrinkAndInsertFastPaths)
{
  V v(4, 1);
  v.resize(2);                             // resize 收缩臂
  EXPECT_EQ(2u, v.size());
  V tight(2, 1);
  tight.shrink_to_fit();                   // capacity==size 的 false 返回臂
  V fast;
  fast.reserve(4);
  fast.insert(fast.end(), 9);              // insert 末尾快速路径（first 条件真）
  fast.insert(fast.begin(), 8);            // 末尾条件假 -> 慢路径
  fast.insert(fast.begin(), (V::size_type)0, 7);  // fill insert n==0 臂
  fast.erase(fast.begin(), fast.begin());  // erase 空区间臂
  int tk = 5;
  cxx14::tag<int> tagv(tk);
  fast.insert(fast.end(), tagv);           // tag insert 末尾快速路径
  int tk2 = 6;
  cxx14::tag<int> tagv2(tk2);
  fast.insert(fast.begin(), tagv2);        // tag insert 非末尾
  EXPECT_GE(fast.size(), 3u);
}

TEST(CoverageGapVector, CheckLenOverflowWithTinyAlloc)
{
  typedef TinyAlloc<int> TA;
  typedef cxx14::vector<int, TA> VT;
  VT v;
  v.push_back(1);
  bool threw = false;
  try { v.reserve(10); }                   // 请求 10 > max_size 8 -> length_error
  catch (const std::length_error&) { threw = true; }
  EXPECT_TRUE(threw);
  bool threw2 = false;
  try { v.resize(9); }
  catch (const std::length_error&) { threw2 = true; }
  EXPECT_TRUE(threw2);
}

TEST(CoverageGapVector, BoolMaxSizeAndIteratorCompare)
{
  VB vb(1000, true);
  VB::size_type ms = VB().max_size();      // vector<bool>::max_size 三元臂
  EXPECT_GT(ms, (VB::size_type)0);
  VB::size_type ms_tiny = cxx14::vector<bool, TinyAlloc<bool> >().max_size();
  // vector<bool>::max_size = alloc_max * _S_word_bit；word 位宽随平台
  // （LP64: 8*64=512，ILP32: 8*32=256），不能写死 512。
  EXPECT_EQ((VB::size_type)8u * (VB::size_type)(CHAR_BIT * sizeof(unsigned long)),
            ms_tiny);                     // 小 allocator 下三元另一臂
  VB::iterator a = vb.begin();
  VB::iterator b = a + 3;                  // 同字内：偏移比较臂
  EXPECT_TRUE(a < b);
  EXPECT_FALSE(b < a);
  VB::iterator c = a + 700;                // 跨字：指针比较臂
  EXPECT_TRUE(a < c);
  EXPECT_FALSE(c < a);
}

TEST(CoverageGapVector, BoolTagAssignUnequalAllocator)
{
  typedef IdAlloc<bool, false> BA;
  typedef cxx14::vector<bool, BA> VBA;
  VBA src((VBA::size_type)3, true, BA(1));
  VBA dst((VBA::size_type)1, false, BA(2));
  dst = cxx14::move(src);                  // allocator 不相等：assign+clear 分支
  EXPECT_EQ(3u, dst.size());
  EXPECT_TRUE(dst[0]);
  VBA src2((VBA::size_type)2, true, BA(3));
  VBA dst2((VBA::size_type)1, false, BA(3));
  dst2 = cxx14::move(src2);                // allocator 相等：O(1) 接管分支
  EXPECT_EQ(2u, dst2.size());
}

// ===========================================================================
// 第二轮：决策点真臂定向（end/middle emplace、resize 等长、输入迭代器区间、
// move-only 键 tag 下标、容器空/非空 swap 等）
// ===========================================================================

TEST(CoverageGapDeque, EmplaceEndAndMiddleArms)
{
  D d(3, 1);
  D::iterator e0 = d.emplace(d.end());
  EXPECT_EQ(0, *e0);
  D::iterator e1 = d.emplace(d.end(), 7);
  EXPECT_EQ(7, *e1);
  D::iterator m1 = d.emplace(d.begin() + 2, 8);
  EXPECT_EQ(8, *m1);
  typedef cxx14::deque<PairElem> DP;
  DP p(2, PairElem(1, 1));
  DP::iterator e2 = p.emplace(p.end(), 3, 4);
  EXPECT_EQ(3, e2->a);
  DP::iterator m2 = p.emplace(p.begin() + 1, 5, 6);
  EXPECT_EQ(5, m2->a);
}

TEST(CoverageGapDeque, ResizeEqualAndInputRange)
{
  D d(3, 1);
  d.resize(3);                  // 等长：resize 两个比较均为假
  EXPECT_EQ(3u, d.size());
  D empty;
  D from_range(empty.begin(), empty.end());
  EXPECT_TRUE(from_range.empty());
  // 输入迭代器区间构造：_M_range_initialize(input_iterator_tag) 的 push_back 循环。
  std::istringstream iss("1 2 3");
  std::istream_iterator<int> first(iss);
  std::istream_iterator<int> last;
  D input(first, last);
  EXPECT_EQ(3u, input.size());
  EXPECT_EQ(1, input[0]);
}

TEST(CoverageGapList, EmptySwapAndSpliceArms)
{
  L empty;
  L nonempty(2, 1);
  empty.swap(nonempty);         // this 为空、other 非空 swap 分支
  L e1;
  L e2;
  e1.swap(e2);                  // 双方均空 swap 分支（else if 假臂）
  EXPECT_EQ(2u, empty.size());
  EXPECT_TRUE(nonempty.empty());
  L a(2, 1);
  L b(2, 2);
  L::const_iterator e = b.end();
  a.splice(a.begin(), b, e, e); // 空区间 splice：_M_transfer 的 __first != __last 假臂
  EXPECT_EQ(2u, a.size());
  L c(2, 1);
  L::iterator second = c.begin();
  ++second;
  c.splice(second, c, c.begin());  // pos == j（i 的下一元素）的 no-op 臂
  EXPECT_EQ(2u, c.size());
}

TEST(CoverageGapAssoc, MoveOnlyKeyTagSubscript)
{
  typedef cxx14::map<MoveKey, int, MoveKeyLess> MM;
  MM m;
  MoveKey k1(1);
  MoveKey k5(5);
  m.emplace(cxx14::move(k1), 10);
  m.emplace(cxx14::move(k5), 50);
  MoveKey k3(3);
  cxx14::tag<MoveKey> t3(k3);
  m[t3] = 30;                    // lower_bound 命中 5：key_comp(3,5) 真臂
  MoveKey k3b(3);
  EXPECT_EQ(30, m.find(k3b)->second);
  MoveKey k5b(5);
  cxx14::tag<MoveKey> t5(k5b);
  m[t5] = 55;                    // 键已存在：key_comp 假臂（不消费 tag）
  MoveKey k5c(5);
  EXPECT_EQ(55, m.find(k5c)->second);
  MoveKey k9(9);
  cxx14::tag<MoveKey> t9(k9);
  m[t9] = 90;                    // lower_bound == end：真臂
  EXPECT_EQ(4u, m.size());
}

TEST(CoverageGapVector, ResizeEqualAndFillZero)
{
  V v(3, 1);
  v.resize(3);                   // 等长：else if (__new_size < size()) 假臂
  EXPECT_EQ(3u, v.size());
  V w;
  w.reserve(4);
  w.push_back(1);
  w.insert(w.begin(), (V::size_type)0, 9);  // 填充插入 n==0：内部 if (__n) 假臂
  EXPECT_EQ(1u, w.size());
  w.erase(w.begin(), w.begin());            // 空区间 erase：if (__first != __last) 假臂
  EXPECT_EQ(1u, w.size());
  VB vbe(2, true);
  vbe.erase(vbe.begin(), vbe.begin());      // vector<bool> 空区间 erase（无前置 guard）
  EXPECT_EQ(2u, vbe.size());
  VB vbg(2, true);
  vbg.resize(5);                            // vector<bool> 增长（_M_default_append n>0）
  EXPECT_EQ(5u, vbg.size());
  VB vb(3, true);
  vb.resize(2);                             // vector<bool> resize 收缩臂
  vb.resize(2);                             // vector<bool> resize 等长臂
  EXPECT_EQ(2u, vb.size());
}

TEST(CoverageGapVector, TinyAllocBoundaryArms)
{
  typedef TinyAlloc<int> TA;
  typedef cxx14::vector<int, TA> VT;
  VT v;
  v.reserve(8);                  // len=8 == max_size：三元假臂
  EXPECT_EQ(8u, v.max_size());
  bool threw = false;
  try { v.reserve(9); }
  catch (const std::length_error&) { threw = true; }
  EXPECT_TRUE(threw);
  typedef TinyAlloc<bool> TB;
  typedef cxx14::vector<bool, TB> VBT;
  VBT vb;
  // vector<bool> max_size = alloc_max * _S_word_bit（word=unsigned long）：
  // LP64 8*64=512、ILP32 8*32=256，按平台字宽计算。
  const VBT::size_type vb_bits =
      (VBT::size_type)8u * (VBT::size_type)(CHAR_BIT * sizeof(unsigned long));
  vb.reserve(vb_bits);           // bit 容器 len==max_size：三元假臂
  EXPECT_EQ(vb_bits, vb.max_size());
}
