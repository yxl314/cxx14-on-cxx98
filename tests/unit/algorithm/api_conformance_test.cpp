/* ===========================================================================
 * algorithm 模块 · 公开接口签名级一致性探针（v8.3 接口级防逃逸）
 *
 * 目的：把 docs/test-contract/algorithm.md §1 的每一条 A/B 契约行变成
 * 「可编译的精确签名检查 + 真实调用」。覆盖行为测试抓不到的一类缺陷：
 *   - 接口不存在 / 重载缺失            → 编译失败（正是要的 bug 信号）
 *   - 返回类型不符（如承诺 iterator 却返回 void）
 *   - 参数类型 / 引用性 / 常量性不符
 *   - 模板算法在特定迭代器类别下不可实例化（历史 BUG-ALGO-001：
 *     inplace_merge 双向迭代器形态编译失败）
 *   - C++14 新增重载缺失（mismatch/equal 四迭代器形态、pred 版等）
 *
 * 门禁：tools/conformance_guard.py 强制每个 A/B 契约行有
 * `// CONFORMANCE-ROW: algorithm:<行号>` 标记，且标记块内必须有
 * CXX14_CONFORMANCE_* 宏；探针文件禁止条件编译。
 *
 * 签名来源：docs/test-contract/algorithm.md §1 契约表（标准 [algorithms] /
 * [numeric.ops] 签名），不照抄 include/cxx14/algorithm/ 实现；两者不一致即
 * 缺陷（先红后绿，见 docs/test-contract/algorithm.md §5 与
 * _review/algorithm-probes.md）。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <list>
#include <vector>

#include "api_probe/conformance.hpp"

namespace
{

// ---------------------------------------------------------------------------
// 契约边界：按迭代器类别逐一实例化。ProbeIt 是可写最小迭代器，category 由
// 第二模板参数锁定；随机访问算法另用 int* / std::vector 迭代器做真实调用。
// ---------------------------------------------------------------------------
template <class _Tp, class _Cat>
class ProbeIt
{
public:
  typedef _Cat iterator_category;
  typedef _Tp value_type;
  typedef std::ptrdiff_t difference_type;
  typedef _Tp* pointer;
  typedef _Tp& reference;

  ProbeIt() : p_(0) { }
  explicit ProbeIt(_Tp* p) : p_(p) { }

  reference operator*() const { return *p_; }
  reference operator[](difference_type n) const { return p_[n]; }
  pointer operator->() const { return p_; }
  ProbeIt& operator++() { ++p_; return *this; }
  ProbeIt operator++(int) { ProbeIt t(*this); ++p_; return t; }
  ProbeIt& operator--() { --p_; return *this; }
  ProbeIt operator--(int) { ProbeIt t(*this); --p_; return t; }
  ProbeIt& operator+=(difference_type n) { p_ += n; return *this; }
  ProbeIt& operator-=(difference_type n) { p_ -= n; return *this; }
  friend ProbeIt operator+(ProbeIt it, difference_type n) { return ProbeIt(it.p_ + n); }
  friend ProbeIt operator-(ProbeIt it, difference_type n) { return ProbeIt(it.p_ - n); }
  friend difference_type operator-(ProbeIt a, ProbeIt b) { return a.p_ - b.p_; }
  friend bool operator==(ProbeIt a, ProbeIt b) { return a.p_ == b.p_; }
  friend bool operator!=(ProbeIt a, ProbeIt b) { return a.p_ != b.p_; }
  friend bool operator<(ProbeIt a, ProbeIt b) { return a.p_ < b.p_; }
  friend bool operator>(ProbeIt a, ProbeIt b) { return a.p_ > b.p_; }
  friend bool operator<=(ProbeIt a, ProbeIt b) { return a.p_ <= b.p_; }
  friend bool operator>=(ProbeIt a, ProbeIt b) { return a.p_ >= b.p_; }

private:
  _Tp* p_;
};

typedef ProbeIt<int, std::input_iterator_tag>         InIt;
typedef ProbeIt<int, std::forward_iterator_tag>       FwdIt;
typedef ProbeIt<int, std::bidirectional_iterator_tag>  BidiIt;
typedef ProbeIt<int, std::random_access_iterator_tag>  RandIt;
typedef std::list<int>::iterator                       ListIt;

// 谓词 / 比较器 / 运算 / 生成器 / 引擎（C++98，全部函数指针或简单 functor）。
bool is_pos(int v) { return v > 0; }
bool is_even(int v) { return v % 2 == 0; }
bool less_int(int a, int b) { return a < b; }
bool same_int(int a, int b) { return a == b; }
int add_int(int a, int b) { return a + b; }
int inc_int(int a) { return a + 1; }
int gen_next() { static int n = 0; return ++n; }
typedef bool (*BoolFn)(int);
struct Widget
{
  int v;
  Widget() : v(0) { }
  explicit Widget(int x) : v(x) { }
};
struct Engine
{
  unsigned operator()(unsigned n) const { return n ? n - 1 : 0; }
};

} // namespace

// 契约 algorithm.md §1 行 1：AllOf
TEST(ApiConformanceAlgorithm, Row001_AllOf)
{
  // CONFORMANCE-ROW: algorithm:1
  int a[2] = {2, 4};
  InIt f(a), l(a + 2);
  CXX14_CONFORMANCE_FUNC(bool, cxx14::all_of, (InIt, InIt, bool (*)(int)));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::all_of, (FwdIt, FwdIt, bool (*)(int)));
  EXPECT_TRUE(cxx14::all_of(f, l, is_even));
}

// 契约 algorithm.md §1 行 2：AnyOf
TEST(ApiConformanceAlgorithm, Row002_AnyOf)
{
  // CONFORMANCE-ROW: algorithm:2
  int a[2] = {-1, 2};
  InIt f(a), l(a + 2);
  CXX14_CONFORMANCE_FUNC(bool, cxx14::any_of, (InIt, InIt, bool (*)(int)));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::any_of, (FwdIt, FwdIt, bool (*)(int)));
  EXPECT_TRUE(cxx14::any_of(f, l, is_even));
}

// 契约 algorithm.md §1 行 3：NoneOf
TEST(ApiConformanceAlgorithm, Row003_NoneOf)
{
  // CONFORMANCE-ROW: algorithm:3
  int a[2] = {1, 3};
  InIt f(a), l(a + 2);
  CXX14_CONFORMANCE_FUNC(bool, cxx14::none_of, (InIt, InIt, bool (*)(int)));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::none_of, (FwdIt, FwdIt, bool (*)(int)));
  EXPECT_TRUE(cxx14::none_of(f, l, is_even));
}

// 契约 algorithm.md §1 行 4：ForEach
TEST(ApiConformanceAlgorithm, Row004_ForEach)
{
  // CONFORMANCE-ROW: algorithm:4
  int a[2] = {1, 2};
  InIt f(a), l(a + 2);
  CXX14_CONFORMANCE_FUNC(BoolFn, cxx14::for_each, (InIt, InIt, BoolFn));
  EXPECT_TRUE(cxx14::for_each(f, l, is_even) == is_even);
}

// 契约 algorithm.md §1 行 5：Find
TEST(ApiConformanceAlgorithm, Row005_Find)
{
  // CONFORMANCE-ROW: algorithm:5
  int a[3] = {1, 2, 3};
  InIt f(a), l(a + 3);
  CXX14_CONFORMANCE_FUNC(InIt, cxx14::find, (InIt, InIt, const int &));
  CXX14_CONFORMANCE_FUNC(int *, cxx14::find, (int *, int *, const int &));
  EXPECT_EQ(2, *cxx14::find(f, l, 2));
}

// 契约 algorithm.md §1 行 6：FindIf
TEST(ApiConformanceAlgorithm, Row006_FindIf)
{
  // CONFORMANCE-ROW: algorithm:6
  int a[3] = {1, 2, 3};
  InIt f(a), l(a + 3);
  CXX14_CONFORMANCE_FUNC(InIt, cxx14::find_if, (InIt, InIt, bool (*)(int)));
  EXPECT_EQ(2, *cxx14::find_if(f, l, is_even));
}

// 契约 algorithm.md §1 行 7：FindIfNot
TEST(ApiConformanceAlgorithm, Row007_FindIfNot)
{
  // CONFORMANCE-ROW: algorithm:7
  int a[3] = {2, 4, 3};
  InIt f(a), l(a + 3);
  CXX14_CONFORMANCE_FUNC(InIt, cxx14::find_if_not, (InIt, InIt, bool (*)(int)));
  EXPECT_EQ(3, *cxx14::find_if_not(f, l, is_even));
}

// 契约 algorithm.md §1 行 8：FindEnd
TEST(ApiConformanceAlgorithm, Row008_FindEnd)
{
  // CONFORMANCE-ROW: algorithm:8
  int a[5] = {1, 2, 1, 2, 3};
  int p[2] = {1, 2};
  FwdIt f(a), l(a + 5), pf(p), pl(p + 2);
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::find_end, (FwdIt, FwdIt, FwdIt, FwdIt));
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::find_end, (FwdIt, FwdIt, FwdIt, FwdIt, bool (*)(int, int)));
  EXPECT_EQ(FwdIt(a + 2), cxx14::find_end(f, l, pf, pl));
}

// 契约 algorithm.md §1 行 9：FindFirstOf
TEST(ApiConformanceAlgorithm, Row009_FindFirstOf)
{
  // CONFORMANCE-ROW: algorithm:9
  int a[3] = {1, 2, 3};
  int p[2] = {3, 2};
  InIt f(a), l(a + 3);
  FwdIt pf(p), pl(p + 2);
  CXX14_CONFORMANCE_FUNC(InIt, cxx14::find_first_of, (InIt, InIt, FwdIt, FwdIt));
  CXX14_CONFORMANCE_FUNC(InIt, cxx14::find_first_of, (InIt, InIt, FwdIt, FwdIt, bool (*)(int, int)));
  EXPECT_EQ(InIt(a + 1), cxx14::find_first_of(f, l, pf, pl));
}

// 契约 algorithm.md §1 行 10：AdjacentFind
TEST(ApiConformanceAlgorithm, Row010_AdjacentFind)
{
  // CONFORMANCE-ROW: algorithm:10
  int a[4] = {1, 2, 2, 3};
  FwdIt f(a), l(a + 4);
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::adjacent_find, (FwdIt, FwdIt));
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::adjacent_find, (FwdIt, FwdIt, bool (*)(int, int)));
  EXPECT_EQ(FwdIt(a + 1), cxx14::adjacent_find(f, l));
}

// 契约 algorithm.md §1 行 11：Count
TEST(ApiConformanceAlgorithm, Row011_Count)
{
  // CONFORMANCE-ROW: algorithm:11
  int a[4] = {1, 2, 1, 1};
  CXX14_CONFORMANCE_FUNC(std::ptrdiff_t, cxx14::count, (InIt, InIt, const int &));
  EXPECT_EQ(3, cxx14::count(InIt(a), InIt(a + 4), 1));
}

// 契约 algorithm.md §1 行 12：CountIf
TEST(ApiConformanceAlgorithm, Row012_CountIf)
{
  // CONFORMANCE-ROW: algorithm:12
  int a[4] = {1, 2, 3, 4};
  CXX14_CONFORMANCE_FUNC(std::ptrdiff_t, cxx14::count_if, (InIt, InIt, bool (*)(int)));
  EXPECT_EQ(2, cxx14::count_if(InIt(a), InIt(a + 4), is_even));
}

// 契约 algorithm.md §1 行 13：Mismatch3
TEST(ApiConformanceAlgorithm, Row013_Mismatch3)
{
  // CONFORMANCE-ROW: algorithm:13
  int a[3] = {1, 2, 3};
  int b[3] = {1, 9, 3};
  InIt f1(a), l1(a + 3), f2(b);
  typedef cxx14::pair<InIt, InIt> MismatchPair3;
  CXX14_CONFORMANCE_FUNC(MismatchPair3, cxx14::mismatch, (InIt, InIt, InIt));
  CXX14_CONFORMANCE_FUNC(MismatchPair3, cxx14::mismatch, (InIt, InIt, InIt, bool (*)(int, int)));
  EXPECT_EQ(InIt(a + 1), cxx14::mismatch(f1, l1, f2).first);
}

// 契约 algorithm.md §1 行 14：Mismatch4
TEST(ApiConformanceAlgorithm, Row014_Mismatch4)
{
  // CONFORMANCE-ROW: algorithm:14
  int a[3] = {1, 2, 3};
  int b[3] = {1, 2, 3};
  InIt f1(a), l1(a + 3), f2(b), l2(b + 3);
  typedef cxx14::pair<InIt, InIt> MismatchPair4;
  CXX14_CONFORMANCE_FUNC(MismatchPair4, cxx14::mismatch, (InIt, InIt, InIt, InIt));
  CXX14_CONFORMANCE_FUNC(MismatchPair4, cxx14::mismatch, (InIt, InIt, InIt, InIt, bool (*)(int, int)));
  EXPECT_EQ(l1, cxx14::mismatch(f1, l1, f2, l2).first);
}

// 契约 algorithm.md §1 行 15：Equal3
TEST(ApiConformanceAlgorithm, Row015_Equal3)
{
  // CONFORMANCE-ROW: algorithm:15
  int a[3] = {1, 2, 3};
  int b[3] = {1, 2, 3};
  InIt f1(a), l1(a + 3), f2(b);
  CXX14_CONFORMANCE_FUNC(bool, cxx14::equal, (InIt, InIt, InIt));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::equal, (InIt, InIt, InIt, bool (*)(int, int)));
  EXPECT_TRUE(cxx14::equal(f1, l1, f2));
}

// 契约 algorithm.md §1 行 16：Equal4
TEST(ApiConformanceAlgorithm, Row016_Equal4)
{
  // CONFORMANCE-ROW: algorithm:16
  int a[3] = {1, 2, 3};
  int b[3] = {1, 2, 3};
  InIt f1(a), l1(a + 3), f2(b), l2(b + 3);
  CXX14_CONFORMANCE_FUNC(bool, cxx14::equal, (InIt, InIt, InIt, InIt));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::equal, (InIt, InIt, InIt, InIt, bool (*)(int, int)));
  EXPECT_TRUE(cxx14::equal(f1, l1, f2, l2));
  EXPECT_TRUE(cxx14::equal(f1, l1, f2, l2, same_int));
}

// 契约 algorithm.md §1 行 17：IsPermutation3
TEST(ApiConformanceAlgorithm, Row017_IsPermutation3)
{
  // CONFORMANCE-ROW: algorithm:17
  int a[3] = {1, 2, 3};
  int b[3] = {3, 1, 2};
  FwdIt f1(a), l1(a + 3), f2(b);
  CXX14_CONFORMANCE_FUNC(bool, cxx14::is_permutation, (FwdIt, FwdIt, FwdIt));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::is_permutation, (FwdIt, FwdIt, FwdIt, bool (*)(int, int)));
  EXPECT_TRUE(cxx14::is_permutation(f1, l1, f2));
}

// 契约 algorithm.md §1 行 18：IsPermutation4
TEST(ApiConformanceAlgorithm, Row018_IsPermutation4)
{
  // CONFORMANCE-ROW: algorithm:18
  int a[3] = {1, 2, 3};
  int b[3] = {3, 1, 2};
  FwdIt f1(a), l1(a + 3), f2(b), l2(b + 3);
  CXX14_CONFORMANCE_FUNC(bool, cxx14::is_permutation, (FwdIt, FwdIt, FwdIt, FwdIt));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::is_permutation, (FwdIt, FwdIt, FwdIt, FwdIt, bool (*)(int, int)));
  EXPECT_TRUE(cxx14::is_permutation(f1, l1, f2, l2));
}

// 契约 algorithm.md §1 行 19：Search
TEST(ApiConformanceAlgorithm, Row019_Search)
{
  // CONFORMANCE-ROW: algorithm:19
  int a[5] = {1, 2, 3, 2, 3};
  int p[2] = {2, 3};
  FwdIt f(a), l(a + 5), pf(p), pl(p + 2);
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::search, (FwdIt, FwdIt, FwdIt, FwdIt));
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::search, (FwdIt, FwdIt, FwdIt, FwdIt, bool (*)(int, int)));
  EXPECT_EQ(FwdIt(a + 1), cxx14::search(f, l, pf, pl));
}

// 契约 algorithm.md §1 行 20：SearchN
TEST(ApiConformanceAlgorithm, Row020_SearchN)
{
  // CONFORMANCE-ROW: algorithm:20
  int a[5] = {1, 2, 2, 3, 2};
  FwdIt f(a), l(a + 5);
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::search_n, (FwdIt, FwdIt, int, const int &));
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::search_n, (FwdIt, FwdIt, int, const int &, bool (*)(int, int)));
  EXPECT_EQ(FwdIt(a + 1), cxx14::search_n(f, l, 2, 2));
}

// 契约 algorithm.md §1 行 21：Copy
TEST(ApiConformanceAlgorithm, Row021_Copy)
{
  // CONFORMANCE-ROW: algorithm:21
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(int *, cxx14::copy, (InIt, InIt, int *));
  EXPECT_EQ(out + 4, cxx14::copy(InIt(a), InIt(a + 4), out));
}

// 契约 algorithm.md §1 行 22：CopyBackward
TEST(ApiConformanceAlgorithm, Row022_CopyBackward)
{
  // CONFORMANCE-ROW: algorithm:22
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(int *, cxx14::copy_backward, (BidiIt, BidiIt, int *));
  cxx14::copy_backward(BidiIt(a), BidiIt(a + 4), out + 4);
  EXPECT_EQ(0, out[0]);
}

// 契约 algorithm.md §1 行 23：CopyIf
TEST(ApiConformanceAlgorithm, Row023_CopyIf)
{
  // CONFORMANCE-ROW: algorithm:23
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(int *, cxx14::copy_if, (InIt, InIt, int *, bool (*)(int)));
  EXPECT_EQ(out + 3, cxx14::copy_if(InIt(a), InIt(a + 4), out, is_pos));
}

// 契约 algorithm.md §1 行 24：CopyN
TEST(ApiConformanceAlgorithm, Row024_CopyN)
{
  // CONFORMANCE-ROW: algorithm:24
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(int *, cxx14::copy_n, (InIt, int, int *));
  EXPECT_EQ(out + 3, cxx14::copy_n(InIt(a), 3, out));
}

// 契约 algorithm.md §1 行 25：Move
TEST(ApiConformanceAlgorithm, Row025_Move)
{
  // CONFORMANCE-ROW: algorithm:25
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(int *, cxx14::move, (InIt, InIt, int *));
  EXPECT_EQ(out + 4, cxx14::move(InIt(a), InIt(a + 4), out));
}

// 契约 algorithm.md §1 行 26：MoveBackward
TEST(ApiConformanceAlgorithm, Row026_MoveBackward)
{
  // CONFORMANCE-ROW: algorithm:26
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(int *, cxx14::move_backward, (BidiIt, BidiIt, int *));
  cxx14::move_backward(BidiIt(a), BidiIt(a + 4), out + 4);
  EXPECT_EQ(0, out[0]);
}

// 契约 algorithm.md §1 行 27：SwapRanges
TEST(ApiConformanceAlgorithm, Row027_SwapRanges)
{
  // CONFORMANCE-ROW: algorithm:27
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  int c[4] = {1, 1, 1, 1};
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::swap_ranges, (FwdIt, FwdIt, FwdIt));
  EXPECT_EQ(FwdIt(c + 4), cxx14::swap_ranges(FwdIt(a), FwdIt(a + 4), FwdIt(c)));
}

// 契约 algorithm.md §1 行 28：TransformUnary
TEST(ApiConformanceAlgorithm, Row028_TransformUnary)
{
  // CONFORMANCE-ROW: algorithm:28
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(int *, cxx14::transform, (InIt, InIt, int *, int (*)(int)));
  EXPECT_EQ(out + 4, cxx14::transform(InIt(a), InIt(a + 4), out, inc_int));
}

// 契约 algorithm.md §1 行 29：TransformBinary
TEST(ApiConformanceAlgorithm, Row029_TransformBinary)
{
  // CONFORMANCE-ROW: algorithm:29
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(int *, cxx14::transform, (InIt, InIt, InIt, int *, int (*)(int, int)));
  EXPECT_EQ(out + 4, cxx14::transform(InIt(a), InIt(a + 4), InIt(b), out, add_int));
}

// 契约 algorithm.md §1 行 30：Fill
TEST(ApiConformanceAlgorithm, Row030_Fill)
{
  // CONFORMANCE-ROW: algorithm:30
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(void, cxx14::fill, (FwdIt, FwdIt, const int &));
  cxx14::fill(FwdIt(a), FwdIt(a + 4), 7);
  EXPECT_EQ(7, a[3]);
}

// 契约 algorithm.md §1 行 31：FillN
TEST(ApiConformanceAlgorithm, Row031_FillN)
{
  // CONFORMANCE-ROW: algorithm:31
  int a[4] = {0, 2, 4, 6};
  (void)a;
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(int *, cxx14::fill_n, (int *, int, const int &));
  EXPECT_EQ(out + 3, cxx14::fill_n(out, 3, 5));
}

// 契约 algorithm.md §1 行 32：Generate
TEST(ApiConformanceAlgorithm, Row032_Generate)
{
  // CONFORMANCE-ROW: algorithm:32
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(void, cxx14::generate, (FwdIt, FwdIt, int (*)()));
  cxx14::generate(FwdIt(a), FwdIt(a + 4), gen_next);
  EXPECT_TRUE(a[0] > 0);
}

// 契约 algorithm.md §1 行 33：GenerateN
TEST(ApiConformanceAlgorithm, Row033_GenerateN)
{
  // CONFORMANCE-ROW: algorithm:33
  int a[4] = {0, 2, 4, 6};
  (void)a;
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(int *, cxx14::generate_n, (int *, int, int (*)()));
  EXPECT_EQ(out + 3, cxx14::generate_n(out, 3, gen_next));
}

// 契约 algorithm.md §1 行 34：Remove
TEST(ApiConformanceAlgorithm, Row034_Remove)
{
  // CONFORMANCE-ROW: algorithm:34
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::remove, (FwdIt, FwdIt, const int &));
  EXPECT_EQ(FwdIt(a + 3), cxx14::remove(FwdIt(a), FwdIt(a + 4), 0));
}

// 契约 algorithm.md §1 行 35：RemoveIf
TEST(ApiConformanceAlgorithm, Row035_RemoveIf)
{
  // CONFORMANCE-ROW: algorithm:35
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::remove_if, (FwdIt, FwdIt, bool (*)(int)));
  EXPECT_EQ(FwdIt(a + 1), cxx14::remove_if(FwdIt(a), FwdIt(a + 4), is_pos));
}

// 契约 algorithm.md §1 行 36：RemoveCopy
TEST(ApiConformanceAlgorithm, Row036_RemoveCopy)
{
  // CONFORMANCE-ROW: algorithm:36
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(int *, cxx14::remove_copy, (InIt, InIt, int *, const int &));
  EXPECT_EQ(out + 3, cxx14::remove_copy(InIt(a), InIt(a + 4), out, 0));
}

// 契约 algorithm.md §1 行 37：RemoveCopyIf
TEST(ApiConformanceAlgorithm, Row037_RemoveCopyIf)
{
  // CONFORMANCE-ROW: algorithm:37
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(int *, cxx14::remove_copy_if, (InIt, InIt, int *, bool (*)(int)));
  EXPECT_EQ(out + 1, cxx14::remove_copy_if(InIt(a), InIt(a + 4), out, is_pos));
}

// 契约 algorithm.md §1 行 38：Replace
TEST(ApiConformanceAlgorithm, Row038_Replace)
{
  // CONFORMANCE-ROW: algorithm:38
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(void, cxx14::replace, (FwdIt, FwdIt, const int &, const int &));
  cxx14::replace(FwdIt(a), FwdIt(a + 4), 0, 9);
  EXPECT_EQ(9, a[0]);
}

// 契约 algorithm.md §1 行 39：ReplaceIf
TEST(ApiConformanceAlgorithm, Row039_ReplaceIf)
{
  // CONFORMANCE-ROW: algorithm:39
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(void, cxx14::replace_if, (FwdIt, FwdIt, bool (*)(int), const int &));
  cxx14::replace_if(FwdIt(a), FwdIt(a + 4), is_pos, 9);
  EXPECT_EQ(9, a[3]);
}

// 契约 algorithm.md §1 行 40：ReplaceCopy
TEST(ApiConformanceAlgorithm, Row040_ReplaceCopy)
{
  // CONFORMANCE-ROW: algorithm:40
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(int *, cxx14::replace_copy, (InIt, InIt, int *, const int &, const int &));
  EXPECT_EQ(out + 4, cxx14::replace_copy(InIt(a), InIt(a + 4), out, 0, 9));
}

// 契约 algorithm.md §1 行 41：ReplaceCopyIf
TEST(ApiConformanceAlgorithm, Row041_ReplaceCopyIf)
{
  // CONFORMANCE-ROW: algorithm:41
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(int *, cxx14::replace_copy_if, (InIt, InIt, int *, bool (*)(int), const int &));
  EXPECT_EQ(out + 4, cxx14::replace_copy_if(InIt(a), InIt(a + 4), out, is_pos, 9));
}

// 契约 algorithm.md §1 行 42：Reverse
TEST(ApiConformanceAlgorithm, Row042_Reverse)
{
  // CONFORMANCE-ROW: algorithm:42
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(void, cxx14::reverse, (BidiIt, BidiIt));
  cxx14::reverse(BidiIt(a), BidiIt(a + 4));
  EXPECT_EQ(6, a[0]);
}

// 契约 algorithm.md §1 行 43：ReverseCopy
TEST(ApiConformanceAlgorithm, Row043_ReverseCopy)
{
  // CONFORMANCE-ROW: algorithm:43
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(int *, cxx14::reverse_copy, (BidiIt, BidiIt, int *));
  EXPECT_EQ(out + 4, cxx14::reverse_copy(BidiIt(a), BidiIt(a + 4), out));
}

// 契约 algorithm.md §1 行 44：Rotate
TEST(ApiConformanceAlgorithm, Row044_Rotate)
{
  // CONFORMANCE-ROW: algorithm:44
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::rotate, (FwdIt, FwdIt, FwdIt));
  EXPECT_EQ(FwdIt(a + 3), cxx14::rotate(FwdIt(a), FwdIt(a + 1), FwdIt(a + 4)));
}

// 契约 algorithm.md §1 行 45：RotateCopy
TEST(ApiConformanceAlgorithm, Row045_RotateCopy)
{
  // CONFORMANCE-ROW: algorithm:45
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  CXX14_CONFORMANCE_FUNC(int *, cxx14::rotate_copy, (FwdIt, FwdIt, FwdIt, int *));
  EXPECT_EQ(out + 4, cxx14::rotate_copy(FwdIt(a), FwdIt(a + 1), FwdIt(a + 4), out));
}

// 契约 algorithm.md §1 行 46：Shuffle
TEST(ApiConformanceAlgorithm, Row046_Shuffle)
{
  // CONFORMANCE-ROW: algorithm:46
  int a[4] = {0, 2, 4, 6};
  int b[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)b;
  (void)out;
  RandIt f(a), l(a + 4);
  Engine g;
  CXX14_CONFORMANCE_FUNC(void, cxx14::shuffle, (RandIt, RandIt, Engine &));
  cxx14::shuffle(f, l, g);
  EXPECT_EQ(4, (int)(l - f));
}

// 契约 algorithm.md §1 行 48：Unique
TEST(ApiConformanceAlgorithm, Row048_Unique)
{
  // CONFORMANCE-ROW: algorithm:48
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::unique, (FwdIt, FwdIt));
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::unique, (FwdIt, FwdIt, bool (*)(int, int)));
  EXPECT_EQ(FwdIt(a + 4), cxx14::unique(FwdIt(a), FwdIt(a + 4)));
}

// 契约 algorithm.md §1 行 49：UniqueCopy
TEST(ApiConformanceAlgorithm, Row049_UniqueCopy)
{
  // CONFORMANCE-ROW: algorithm:49
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  CXX14_CONFORMANCE_FUNC(int *, cxx14::unique_copy, (InIt, InIt, int *));
  CXX14_CONFORMANCE_FUNC(int *, cxx14::unique_copy, (InIt, InIt, int *, bool (*)(int, int)));
  EXPECT_EQ(out + 4, cxx14::unique_copy(InIt(a), InIt(a + 4), out));
}

// 契约 algorithm.md §1 行 50：Partition
TEST(ApiConformanceAlgorithm, Row050_Partition)
{
  // CONFORMANCE-ROW: algorithm:50
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::partition, (FwdIt, FwdIt, bool (*)(int)));
  EXPECT_TRUE(cxx14::partition(FwdIt(a), FwdIt(a + 4), is_pos) != FwdIt());
}

// 契约 algorithm.md §1 行 51：StablePartition
TEST(ApiConformanceAlgorithm, Row051_StablePartition)
{
  // CONFORMANCE-ROW: algorithm:51
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::stable_partition, (FwdIt, FwdIt, bool (*)(int)));
  EXPECT_TRUE(cxx14::stable_partition(FwdIt(a), FwdIt(a + 4), is_pos) != FwdIt());
}

// 契约 algorithm.md §1 行 52：PartitionCopy
TEST(ApiConformanceAlgorithm, Row052_PartitionCopy)
{
  // CONFORMANCE-ROW: algorithm:52
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  int t[4] = {0, 0, 0, 0}; int ff[4] = {0, 0, 0, 0};
  typedef cxx14::pair<int *, int *> PartCopyPair;
  CXX14_CONFORMANCE_FUNC(PartCopyPair, cxx14::partition_copy, (InIt, InIt, int *, int *, bool (*)(int)));
  cxx14::pair<int *, int *> r = cxx14::partition_copy(InIt(a), InIt(a + 4), t, ff, is_pos);
  EXPECT_EQ(t + 3, r.first);
}

// 契约 algorithm.md §1 行 53：IsPartitioned
TEST(ApiConformanceAlgorithm, Row053_IsPartitioned)
{
  // CONFORMANCE-ROW: algorithm:53
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  CXX14_CONFORMANCE_FUNC(bool, cxx14::is_partitioned, (FwdIt, FwdIt, bool (*)(int)));
  EXPECT_FALSE(cxx14::is_partitioned(FwdIt(a), FwdIt(a + 4), is_pos));
}

// 契约 algorithm.md §1 行 54：PartitionPoint
TEST(ApiConformanceAlgorithm, Row054_PartitionPoint)
{
  // CONFORMANCE-ROW: algorithm:54
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::partition_point, (FwdIt, FwdIt, bool (*)(int)));
  EXPECT_EQ(FwdIt(a + 4), cxx14::partition_point(FwdIt(a), FwdIt(a + 4), is_even));
}

// 契约 algorithm.md §1 行 55：Sort
TEST(ApiConformanceAlgorithm, Row055_Sort)
{
  // CONFORMANCE-ROW: algorithm:55
  int a[4] = {4, 3, 2, 1};
  (void)a;
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  int vec[4] = {4, 3, 2, 1};
  CXX14_CONFORMANCE_FUNC(void, cxx14::sort, (RandIt, RandIt));
  CXX14_CONFORMANCE_FUNC(void, cxx14::sort, (RandIt, RandIt, bool (*)(int, int)));
  cxx14::sort(RandIt(vec), RandIt(vec + 4));
  cxx14::sort(RandIt(vec), RandIt(vec + 4), less_int);
  EXPECT_EQ(1, vec[0]);
}

// 契约 algorithm.md §1 行 56：StableSort
TEST(ApiConformanceAlgorithm, Row056_StableSort)
{
  // CONFORMANCE-ROW: algorithm:56
  int a[4] = {4, 3, 2, 1};
  (void)a;
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  int vec[4] = {4, 3, 2, 1};
  CXX14_CONFORMANCE_FUNC(void, cxx14::stable_sort, (RandIt, RandIt));
  CXX14_CONFORMANCE_FUNC(void, cxx14::stable_sort, (RandIt, RandIt, bool (*)(int, int)));
  cxx14::stable_sort(RandIt(vec), RandIt(vec + 4));
  EXPECT_EQ(1, vec[0]);
}

// 契约 algorithm.md §1 行 57：PartialSort
TEST(ApiConformanceAlgorithm, Row057_PartialSort)
{
  // CONFORMANCE-ROW: algorithm:57
  int a[4] = {4, 3, 2, 1};
  (void)a;
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  int vec[4] = {4, 3, 2, 1};
  CXX14_CONFORMANCE_FUNC(void, cxx14::partial_sort, (RandIt, RandIt, RandIt));
  CXX14_CONFORMANCE_FUNC(void, cxx14::partial_sort, (RandIt, RandIt, RandIt, bool (*)(int, int)));
  cxx14::partial_sort(RandIt(vec), RandIt(vec + 2), RandIt(vec + 4));
  EXPECT_EQ(1, vec[0]);
}

// 契约 algorithm.md §1 行 58：PartialSortCopy
TEST(ApiConformanceAlgorithm, Row058_PartialSortCopy)
{
  // CONFORMANCE-ROW: algorithm:58
  int a[4] = {4, 3, 2, 1};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  int vec[4] = {0, 0, 0, 0};
  CXX14_CONFORMANCE_FUNC(int *, cxx14::partial_sort_copy, (InIt, InIt, int *, int *));
  CXX14_CONFORMANCE_FUNC(int *, cxx14::partial_sort_copy, (InIt, InIt, int *, int *, bool (*)(int, int)));
  EXPECT_EQ(vec + 2, cxx14::partial_sort_copy(InIt(a), InIt(a + 4), vec, vec + 2));
}

// 契约 algorithm.md §1 行 59：NthElement
TEST(ApiConformanceAlgorithm, Row059_NthElement)
{
  // CONFORMANCE-ROW: algorithm:59
  int a[4] = {4, 3, 2, 1};
  (void)a;
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  int vec[4] = {4, 3, 2, 1};
  CXX14_CONFORMANCE_FUNC(void, cxx14::nth_element, (RandIt, RandIt, RandIt));
  CXX14_CONFORMANCE_FUNC(void, cxx14::nth_element, (RandIt, RandIt, RandIt, bool (*)(int, int)));
  cxx14::nth_element(RandIt(vec), RandIt(vec + 1), RandIt(vec + 4));
  EXPECT_EQ(2, vec[1]);
}

// 契约 algorithm.md §1 行 60：IsSorted
TEST(ApiConformanceAlgorithm, Row060_IsSorted)
{
  // CONFORMANCE-ROW: algorithm:60
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  CXX14_CONFORMANCE_FUNC(bool, cxx14::is_sorted, (FwdIt, FwdIt));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::is_sorted, (FwdIt, FwdIt, bool (*)(int, int)));
  EXPECT_TRUE(cxx14::is_sorted(FwdIt(a), FwdIt(a + 4)));
}

// 契约 algorithm.md §1 行 61：IsSortedUntil
TEST(ApiConformanceAlgorithm, Row061_IsSortedUntil)
{
  // CONFORMANCE-ROW: algorithm:61
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::is_sorted_until, (FwdIt, FwdIt));
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::is_sorted_until, (FwdIt, FwdIt, bool (*)(int, int)));
  EXPECT_EQ(FwdIt(a + 4), cxx14::is_sorted_until(FwdIt(a), FwdIt(a + 4)));
}

// 契约 algorithm.md §1 行 62：LowerBound
TEST(ApiConformanceAlgorithm, Row062_LowerBound)
{
  // CONFORMANCE-ROW: algorithm:62
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::lower_bound, (FwdIt, FwdIt, const int &));
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::lower_bound, (FwdIt, FwdIt, const int &, bool (*)(int, int)));
  EXPECT_EQ(FwdIt(a + 1), cxx14::lower_bound(FwdIt(a), FwdIt(a + 4), 2));
}

// 契约 algorithm.md §1 行 63：UpperBound
TEST(ApiConformanceAlgorithm, Row063_UpperBound)
{
  // CONFORMANCE-ROW: algorithm:63
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::upper_bound, (FwdIt, FwdIt, const int &));
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::upper_bound, (FwdIt, FwdIt, const int &, bool (*)(int, int)));
  EXPECT_EQ(FwdIt(a + 2), cxx14::upper_bound(FwdIt(a), FwdIt(a + 4), 2));
}

// 契约 algorithm.md §1 行 64：EqualRange
TEST(ApiConformanceAlgorithm, Row064_EqualRange)
{
  // CONFORMANCE-ROW: algorithm:64
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  typedef cxx14::pair<FwdIt, FwdIt> RangePair;
  CXX14_CONFORMANCE_FUNC(RangePair, cxx14::equal_range, (FwdIt, FwdIt, const int &));
  CXX14_CONFORMANCE_FUNC(RangePair, cxx14::equal_range, (FwdIt, FwdIt, const int &, bool (*)(int, int)));
  EXPECT_EQ(FwdIt(a + 1), cxx14::equal_range(FwdIt(a), FwdIt(a + 4), 2).first);
}

// 契约 algorithm.md §1 行 65：BinarySearch
TEST(ApiConformanceAlgorithm, Row065_BinarySearch)
{
  // CONFORMANCE-ROW: algorithm:65
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  CXX14_CONFORMANCE_FUNC(bool, cxx14::binary_search, (FwdIt, FwdIt, const int &));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::binary_search, (FwdIt, FwdIt, const int &, bool (*)(int, int)));
  EXPECT_TRUE(cxx14::binary_search(FwdIt(a), FwdIt(a + 4), 2));
}

// 契约 algorithm.md §1 行 66：Merge
TEST(ApiConformanceAlgorithm, Row066_Merge)
{
  // CONFORMANCE-ROW: algorithm:66
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  int c[2] = {1, 3};
  CXX14_CONFORMANCE_FUNC(int *, cxx14::merge, (InIt, InIt, InIt, InIt, int *));
  CXX14_CONFORMANCE_FUNC(int *, cxx14::merge, (InIt, InIt, InIt, InIt, int *, bool (*)(int, int)));
  EXPECT_TRUE(cxx14::merge(InIt(a), InIt(a + 4), InIt(c), InIt(c + 2), out) != out);
  EXPECT_TRUE(cxx14::merge(InIt(a), InIt(a + 4), InIt(c), InIt(c + 2), out, less_int) != out);
}

// 契约 algorithm.md §1 行 67：InplaceMerge
TEST(ApiConformanceAlgorithm, Row067_InplaceMerge)
{
  // CONFORMANCE-ROW: algorithm:67
  std::list<int> L;
  L.push_back(1); L.push_back(3); L.push_back(2); L.push_back(4);
  std::list<int>::iterator mid = L.begin(); ++mid; ++mid;
  CXX14_CONFORMANCE_FUNC(void, cxx14::inplace_merge, (BidiIt, BidiIt, BidiIt));
  CXX14_CONFORMANCE_FUNC(void, cxx14::inplace_merge, (ListIt, ListIt, ListIt));
  CXX14_CONFORMANCE_FUNC(void, cxx14::inplace_merge, (ListIt, ListIt, ListIt, bool (*)(int, int)));
  cxx14::inplace_merge(L.begin(), mid, L.end());
  EXPECT_EQ(1, L.front());
}

// 契约 algorithm.md §1 行 68：SetUnion
TEST(ApiConformanceAlgorithm, Row068_SetUnion)
{
  // CONFORMANCE-ROW: algorithm:68
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  int c[2] = {1, 3};
  CXX14_CONFORMANCE_FUNC(int *, cxx14::set_union, (InIt, InIt, InIt, InIt, int *));
  CXX14_CONFORMANCE_FUNC(int *, cxx14::set_union, (InIt, InIt, InIt, InIt, int *, bool (*)(int, int)));
  EXPECT_TRUE(cxx14::set_union(InIt(a), InIt(a + 4), InIt(c), InIt(c + 2), out) != out);
}

// 契约 algorithm.md §1 行 69：SetIntersection
TEST(ApiConformanceAlgorithm, Row069_SetIntersection)
{
  // CONFORMANCE-ROW: algorithm:69
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  int c[2] = {1, 3};
  CXX14_CONFORMANCE_FUNC(int *, cxx14::set_intersection, (InIt, InIt, InIt, InIt, int *));
  CXX14_CONFORMANCE_FUNC(int *, cxx14::set_intersection, (InIt, InIt, InIt, InIt, int *, bool (*)(int, int)));
  EXPECT_TRUE(cxx14::set_intersection(InIt(a), InIt(a + 4), InIt(c), InIt(c + 2), out) >= out);
}

// 契约 algorithm.md §1 行 70：SetDifference
TEST(ApiConformanceAlgorithm, Row070_SetDifference)
{
  // CONFORMANCE-ROW: algorithm:70
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  int c[2] = {1, 3};
  CXX14_CONFORMANCE_FUNC(int *, cxx14::set_difference, (InIt, InIt, InIt, InIt, int *));
  CXX14_CONFORMANCE_FUNC(int *, cxx14::set_difference, (InIt, InIt, InIt, InIt, int *, bool (*)(int, int)));
  EXPECT_TRUE(cxx14::set_difference(InIt(a), InIt(a + 4), InIt(c), InIt(c + 2), out) >= out);
}

// 契约 algorithm.md §1 行 71：SetSymmetricDifference
TEST(ApiConformanceAlgorithm, Row071_SetSymmetricDifference)
{
  // CONFORMANCE-ROW: algorithm:71
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  int c[2] = {1, 3};
  CXX14_CONFORMANCE_FUNC(int *, cxx14::set_symmetric_difference, (InIt, InIt, InIt, InIt, int *));
  CXX14_CONFORMANCE_FUNC(int *, cxx14::set_symmetric_difference, (InIt, InIt, InIt, InIt, int *, bool (*)(int, int)));
  EXPECT_TRUE(cxx14::set_symmetric_difference(InIt(a), InIt(a + 4), InIt(c), InIt(c + 2), out) >= out);
}

// 契约 algorithm.md §1 行 72：Includes
TEST(ApiConformanceAlgorithm, Row072_Includes)
{
  // CONFORMANCE-ROW: algorithm:72
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  int c[2] = {1, 3};
  CXX14_CONFORMANCE_FUNC(bool, cxx14::includes, (InIt, InIt, InIt, InIt));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::includes, (InIt, InIt, InIt, InIt, bool (*)(int, int)));
  EXPECT_FALSE(cxx14::includes(InIt(a), InIt(a + 4), InIt(c), InIt(c + 2)));
}

// 契约 algorithm.md §1 行 73：MakeHeap
TEST(ApiConformanceAlgorithm, Row073_MakeHeap)
{
  // CONFORMANCE-ROW: algorithm:73
  int a[4] = {4, 3, 2, 1};
  (void)a;
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  int vec[4] = {4, 3, 2, 1};
  CXX14_CONFORMANCE_FUNC(void, cxx14::make_heap, (RandIt, RandIt));
  CXX14_CONFORMANCE_FUNC(void, cxx14::make_heap, (RandIt, RandIt, bool (*)(int, int)));
  cxx14::make_heap(RandIt(vec), RandIt(vec + 4));
  EXPECT_TRUE(cxx14::is_heap(RandIt(vec), RandIt(vec + 4)));
}

// 契约 algorithm.md §1 行 74：PushHeap
TEST(ApiConformanceAlgorithm, Row074_PushHeap)
{
  // CONFORMANCE-ROW: algorithm:74
  int a[4] = {4, 3, 2, 1};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  cxx14::make_heap(RandIt(a), RandIt(a + 3));
  a[3] = 9;
  CXX14_CONFORMANCE_FUNC(void, cxx14::push_heap, (RandIt, RandIt));
  CXX14_CONFORMANCE_FUNC(void, cxx14::push_heap, (RandIt, RandIt, bool (*)(int, int)));
  cxx14::push_heap(RandIt(a), RandIt(a + 4));
  EXPECT_EQ(9, a[0]);
}

// 契约 algorithm.md §1 行 75：PopHeap
TEST(ApiConformanceAlgorithm, Row075_PopHeap)
{
  // CONFORMANCE-ROW: algorithm:75
  int a[4] = {4, 3, 2, 1};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  cxx14::make_heap(RandIt(a), RandIt(a + 4));
  CXX14_CONFORMANCE_FUNC(void, cxx14::pop_heap, (RandIt, RandIt));
  CXX14_CONFORMANCE_FUNC(void, cxx14::pop_heap, (RandIt, RandIt, bool (*)(int, int)));
  cxx14::pop_heap(RandIt(a), RandIt(a + 4));
  EXPECT_TRUE(cxx14::is_heap(RandIt(a), RandIt(a + 3)));
}

// 契约 algorithm.md §1 行 76：SortHeap
TEST(ApiConformanceAlgorithm, Row076_SortHeap)
{
  // CONFORMANCE-ROW: algorithm:76
  int a[4] = {4, 3, 2, 1};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  cxx14::make_heap(RandIt(a), RandIt(a + 4));
  CXX14_CONFORMANCE_FUNC(void, cxx14::sort_heap, (RandIt, RandIt));
  CXX14_CONFORMANCE_FUNC(void, cxx14::sort_heap, (RandIt, RandIt, bool (*)(int, int)));
  cxx14::sort_heap(RandIt(a), RandIt(a + 4));
  EXPECT_TRUE(cxx14::is_sorted(RandIt(a), RandIt(a + 4)));
}

// 契约 algorithm.md §1 行 77：IsHeap
TEST(ApiConformanceAlgorithm, Row077_IsHeap)
{
  // CONFORMANCE-ROW: algorithm:77
  int a[4] = {4, 3, 2, 1};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  cxx14::make_heap(RandIt(a), RandIt(a + 4));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::is_heap, (RandIt, RandIt));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::is_heap, (RandIt, RandIt, bool (*)(int, int)));
  EXPECT_TRUE(cxx14::is_heap(RandIt(a), RandIt(a + 4)));
}

// 契约 algorithm.md §1 行 78：IsHeapUntil
TEST(ApiConformanceAlgorithm, Row078_IsHeapUntil)
{
  // CONFORMANCE-ROW: algorithm:78
  int a[4] = {4, 3, 2, 1};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  cxx14::make_heap(RandIt(a), RandIt(a + 4));
  CXX14_CONFORMANCE_FUNC(RandIt, cxx14::is_heap_until, (RandIt, RandIt));
  CXX14_CONFORMANCE_FUNC(RandIt, cxx14::is_heap_until, (RandIt, RandIt, bool (*)(int, int)));
  EXPECT_EQ(RandIt(a + 4), cxx14::is_heap_until(RandIt(a), RandIt(a + 4)));
}

// 契约 algorithm.md §1 行 79：Min
TEST(ApiConformanceAlgorithm, Row079_Min)
{
  // CONFORMANCE-ROW: algorithm:79
  int x = 2, y = 5;
  CXX14_CONFORMANCE_FUNC(const int &, (cxx14::min), (const int &, const int &));
  CXX14_CONFORMANCE_FUNC(const int &, (cxx14::min), (const int &, const int &, bool (*)(int, int)));
  EXPECT_EQ(2, cxx14::min(x, y));
}

// 契约 algorithm.md §1 行 80：Max
TEST(ApiConformanceAlgorithm, Row080_Max)
{
  // CONFORMANCE-ROW: algorithm:80
  int x = 2, y = 5;
  CXX14_CONFORMANCE_FUNC(const int &, (cxx14::max), (const int &, const int &));
  CXX14_CONFORMANCE_FUNC(const int &, (cxx14::max), (const int &, const int &, bool (*)(int, int)));
  EXPECT_EQ(5, cxx14::max(x, y));
}

// 契约 algorithm.md §1 行 81：MinElement
TEST(ApiConformanceAlgorithm, Row081_MinElement)
{
  // CONFORMANCE-ROW: algorithm:81
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::min_element, (FwdIt, FwdIt));
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::min_element, (FwdIt, FwdIt, bool (*)(int, int)));
  EXPECT_EQ(FwdIt(a), cxx14::min_element(FwdIt(a), FwdIt(a + 4)));
}

// 契约 algorithm.md §1 行 82：MaxElement
TEST(ApiConformanceAlgorithm, Row082_MaxElement)
{
  // CONFORMANCE-ROW: algorithm:82
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::max_element, (FwdIt, FwdIt));
  CXX14_CONFORMANCE_FUNC(FwdIt, cxx14::max_element, (FwdIt, FwdIt, bool (*)(int, int)));
  EXPECT_EQ(FwdIt(a + 3), cxx14::max_element(FwdIt(a), FwdIt(a + 4)));
}

// 契约 algorithm.md §1 行 83：MinmaxElement
TEST(ApiConformanceAlgorithm, Row083_MinmaxElement)
{
  // CONFORMANCE-ROW: algorithm:83
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  typedef cxx14::pair<FwdIt, FwdIt> MinmaxPairIt;
  CXX14_CONFORMANCE_FUNC(MinmaxPairIt, cxx14::minmax_element, (FwdIt, FwdIt));
  CXX14_CONFORMANCE_FUNC(MinmaxPairIt, cxx14::minmax_element, (FwdIt, FwdIt, bool (*)(int, int)));
  EXPECT_EQ(FwdIt(a), cxx14::minmax_element(FwdIt(a), FwdIt(a + 4)).first);
}

// 契约 algorithm.md §1 行 84：Minmax
TEST(ApiConformanceAlgorithm, Row084_Minmax)
{
  // CONFORMANCE-ROW: algorithm:84
  int x = 2, y = 5;
  typedef cxx14::pair<int, int> MinmaxPair;
  CXX14_CONFORMANCE_FUNC(MinmaxPair, (cxx14::minmax), (const int &, const int &));
  CXX14_CONFORMANCE_FUNC(MinmaxPair, (cxx14::minmax), (const int &, const int &, bool (*)(int, int)));
  EXPECT_EQ(2, cxx14::minmax(x, y).first);
}

// 契约 algorithm.md §1 行 85：LexCompare
TEST(ApiConformanceAlgorithm, Row085_LexCompare)
{
  // CONFORMANCE-ROW: algorithm:85
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  int c[4] = {0, 2, 4, 6};
  CXX14_CONFORMANCE_FUNC(bool, cxx14::lexicographical_compare, (InIt, InIt, InIt, InIt));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::lexicographical_compare, (InIt, InIt, InIt, InIt, bool (*)(int, int)));
  EXPECT_FALSE(cxx14::lexicographical_compare(InIt(a), InIt(a + 4), InIt(c), InIt(c + 4)));
  EXPECT_FALSE(cxx14::lexicographical_compare(InIt(a), InIt(a + 4), InIt(c), InIt(c + 4), less_int));
}

// 契约 algorithm.md §1 行 86：NextPermutation
TEST(ApiConformanceAlgorithm, Row086_NextPermutation)
{
  // CONFORMANCE-ROW: algorithm:86
  int a[3] = {1, 2, 3};
  CXX14_CONFORMANCE_FUNC(bool, cxx14::next_permutation, (BidiIt, BidiIt));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::next_permutation, (BidiIt, BidiIt, bool (*)(int, int)));
  EXPECT_TRUE(cxx14::next_permutation(BidiIt(a), BidiIt(a + 3)));
}

// 契约 algorithm.md §1 行 87：PrevPermutation
TEST(ApiConformanceAlgorithm, Row087_PrevPermutation)
{
  // CONFORMANCE-ROW: algorithm:87
  int a[3] = {1, 3, 2};
  CXX14_CONFORMANCE_FUNC(bool, cxx14::prev_permutation, (BidiIt, BidiIt));
  CXX14_CONFORMANCE_FUNC(bool, cxx14::prev_permutation, (BidiIt, BidiIt, bool (*)(int, int)));
  EXPECT_TRUE(cxx14::prev_permutation(BidiIt(a), BidiIt(a + 3)));
}

// 契约 algorithm.md §1 行 88：Accumulate
TEST(ApiConformanceAlgorithm, Row088_Accumulate)
{
  // CONFORMANCE-ROW: algorithm:88
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  CXX14_CONFORMANCE_FUNC(int, cxx14::accumulate, (InIt, InIt, int));
  CXX14_CONFORMANCE_FUNC(int, cxx14::accumulate, (InIt, InIt, int, int (*)(int, int)));
  EXPECT_EQ(12, cxx14::accumulate(InIt(a), InIt(a + 4), 0));
}

// 契约 algorithm.md §1 行 89：InnerProduct
TEST(ApiConformanceAlgorithm, Row089_InnerProduct)
{
  // CONFORMANCE-ROW: algorithm:89
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  (void)out;
  int b[4] = {1, 1, 1, 1};
  CXX14_CONFORMANCE_FUNC(int, cxx14::inner_product, (InIt, InIt, InIt, int));
  CXX14_CONFORMANCE_FUNC(int, cxx14::inner_product, (InIt, InIt, InIt, int, int (*)(int, int), int (*)(int, int)));
  EXPECT_TRUE(cxx14::inner_product(InIt(a), InIt(a + 4), InIt(b), 0) >= 0);
}

// 契约 algorithm.md §1 行 90：PartialSum
TEST(ApiConformanceAlgorithm, Row090_PartialSum)
{
  // CONFORMANCE-ROW: algorithm:90
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  CXX14_CONFORMANCE_FUNC(int *, cxx14::partial_sum, (InIt, InIt, int *));
  CXX14_CONFORMANCE_FUNC(int *, cxx14::partial_sum, (InIt, InIt, int *, int (*)(int, int)));
  EXPECT_EQ(out + 4, cxx14::partial_sum(InIt(a), InIt(a + 4), out));
}

// 契约 algorithm.md §1 行 91：AdjacentDifference
TEST(ApiConformanceAlgorithm, Row091_AdjacentDifference)
{
  // CONFORMANCE-ROW: algorithm:91
  int a[4] = {0, 2, 4, 6};
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  CXX14_CONFORMANCE_FUNC(int *, cxx14::adjacent_difference, (InIt, InIt, int *));
  CXX14_CONFORMANCE_FUNC(int *, cxx14::adjacent_difference, (InIt, InIt, int *, int (*)(int, int)));
  EXPECT_EQ(out + 4, cxx14::adjacent_difference(InIt(a), InIt(a + 4), out));
}

// 契约 algorithm.md §1 行 92：Iota
TEST(ApiConformanceAlgorithm, Row092_Iota)
{
  // CONFORMANCE-ROW: algorithm:92
  int a[4] = {0, 2, 4, 6};
  (void)a;
  int out[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  CXX14_CONFORMANCE_FUNC(void, cxx14::iota, (int *, int *, int));
  cxx14::iota(out, out + 4, 5);
  EXPECT_EQ(5, out[0]);
}

// 契约 algorithm.md §1 行 101：IterSwapSwap
TEST(ApiConformanceAlgorithm, Row101_IterSwapSwap)
{
  // CONFORMANCE-ROW: algorithm:101
  int x = 1, y = 2;
  int* p = &x; int* q = &y;
  Widget w1(1), w2(2);
  CXX14_CONFORMANCE_FUNC(void, cxx14::iter_swap, (int *, int *));
  CXX14_CONFORMANCE_FUNC(void, (cxx14::swap), (Widget &, Widget &));
  cxx14::iter_swap(p, q);
  cxx14::swap(w1, w2);
  EXPECT_EQ(2, x);
  EXPECT_EQ(1, y);
  EXPECT_EQ(2, w1.v);
}

// 契约 algorithm.md §1 行 102：RandomAccessSortConstraint
TEST(ApiConformanceAlgorithm, Row102_RandomAccessSortConstraint)
{
  // CONFORMANCE-ROW: algorithm:102
  int vec[4] = {4, 3, 2, 1};
  CXX14_CONFORMANCE_FUNC(void, cxx14::sort, (RandIt, RandIt));
  CXX14_CONFORMANCE_FUNC(void, cxx14::partial_sort, (RandIt, RandIt, RandIt));
  CXX14_CONFORMANCE_FUNC(void, cxx14::nth_element, (RandIt, RandIt, RandIt));
  CXX14_CONFORMANCE_FUNC(void, cxx14::sort, (int *, int *));
  CXX14_CONFORMANCE_FUNC(void, cxx14::partial_sort, (int *, int *, int *));
  CXX14_CONFORMANCE_FUNC(void, cxx14::nth_element, (int *, int *, int *));
  cxx14::sort(vec, vec + 4);
  cxx14::partial_sort(vec, vec + 2, vec + 4);
  cxx14::nth_element(vec, vec + 1, vec + 4);
  EXPECT_EQ(1, vec[0]);
}
