// ===========================================================================
// utility_test.cpp —— utility 模块公开 API 的最小 CTest 覆盖（task-27）
//
// 18 公开模块口径中 utility 之前只被 tuple_utility 目标间接覆盖；本文件按
// “每模块至少一个公开测试目标”补齐独立入口（只 include 模块聚合头）。
// 覆盖：pair / make_pair / pair 的 tuple 接口（tuple_size/tuple_element/
// get<0>/get<1>）、piecewise_construct、index_sequence 族。
//
// task-25（utility 缺陷修复）追加回归用例，逐条对应 reports/utility.md：
//   BUG-UTILITY-001 引用成员 pair 二参构造（pair<T&,U&> / pair<T&,U>）
//   BUG-UTILITY-002 引用成员 pair 拷贝赋值
//   BUG-UTILITY-003 引用成员 pair::swap 的别名自赋值
//   BUG-UTILITY-004 tag 版 get（平凡/非平凡元素）
//   BUG-UTILITY-005 make_index_sequence 大 N（1024/4096/16384）
//   BUG-UTILITY-006 make_pair(reference_wrapper) 解包为 T&
//   BUG-UTILITY-007 pair 构造/赋值的 SFINAE traits
//   BUG-UTILITY-008 make_integer_sequence 的 _Num 形参类型（负/越界拒绝；
//                   正向用例在此，拒绝用例见 probe/utility/fix_bug008_*.cpp）
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
// make_pair(reference_wrapper) 回归需要 functional 模块的 ref/reference_wrapper
#include <cxx14/functional/functional.hpp>

#include <cstddef>

TEST(Utility, pair_and_make_pair)
{
  cxx14::pair<int, int> __p(1, 2);
  EXPECT_EQ(__p.first, 1);
  EXPECT_EQ(__p.second, 2);

  cxx14::pair<int, int> __q = cxx14::make_pair(5, 6);
  EXPECT_EQ(__q.first, 5);
  EXPECT_EQ(__q.second, 6);

  __p = __q;
  EXPECT_EQ(__p.first, 5);
}

TEST(Utility, pair_tuple_interface)
{
  cxx14::pair<int, long> __p(7, 8L);
  const std::size_t __pair_size
      = cxx14::tuple_size<cxx14::pair<int, long> >::value;
  EXPECT_EQ(__pair_size, static_cast<std::size_t>(2));
  EXPECT_EQ((cxx14::get<0>(__p)), 7);
  EXPECT_EQ((cxx14::get<1>(__p)), 8L);

  const cxx14::pair<int, long> __cp(9, 10L);
  EXPECT_EQ((cxx14::get<0>(__cp)), 9);
  EXPECT_EQ(cxx14::get<1>(__cp), 10L);

  typedef cxx14::tuple_element<0, cxx14::pair<int, long> >::type first_type;
  EXPECT_EQ(sizeof(first_type), sizeof(int));
}

TEST(Utility, piecewise_construct_available)
{
  // GCC <utility> 的 piecewise_construct_t：本库 pair 的 piecewise 构造暂缺
  // （见头注释 B 边界），但类型/对象本身是公开面，必须可见、可拷贝。
  cxx14::piecewise_construct_t __pc = cxx14::piecewise_construct;
  cxx14::piecewise_construct_t __copy(__pc);
  (void)__copy;
  EXPECT_GE(sizeof(cxx14::piecewise_construct_t), static_cast<std::size_t>(1));
}

TEST(Utility, index_sequence_family)
{
  typedef cxx14::make_index_sequence<3>::type __seq3;
  const std::size_t __seq3_size = cxx14::tuple_size<__seq3>::value;
  const std::size_t __seq3_at1 = cxx14::seq_at<__seq3, 1>::value;
  EXPECT_EQ(__seq3_size, static_cast<std::size_t>(3));
  EXPECT_EQ(__seq3_at1, static_cast<std::size_t>(1));

  typedef cxx14::make_integer_sequence<int, 4>::type __iseq4;
  const std::size_t __iseq4_size = cxx14::tuple_size<__iseq4>::value;
  const int __iseq4_at3 = cxx14::seq_at<__iseq4, 3>::value;
  EXPECT_EQ(__iseq4_size, static_cast<std::size_t>(4));
  EXPECT_EQ(__iseq4_at3, 3);
}


// ===========================================================================
// BUG-UTILITY-001/002/003：引用成员 pair（std C++14 合法语义）
// ===========================================================================

TEST(UtilityRegression, pair_ref_member_construct_and_get)
{
  int __x = 1, __y = 2;
  cxx14::pair<int &, int &> __p(__x, __y);
  EXPECT_EQ(__p.first, 1);
  EXPECT_EQ(__p.second, 2);
  EXPECT_EQ(&__p.first, &__x);
  EXPECT_EQ(&__p.second, &__y);

  __p.first = 10;
  EXPECT_EQ(__x, 10);
  EXPECT_EQ((cxx14::get<0>(__p)), 10);
  EXPECT_EQ((cxx14::get<1>(__p)), 2);
  cxx14::get<0>(__p) = 11;
  EXPECT_EQ(__x, 11);

  // 混合引用成员：pair<T&, U>
  long __l = 6L;
  cxx14::pair<int &, long> __m(__x, __l);
  __m.first = 7;
  __m.second = 8L;
  EXPECT_EQ(__x, 7);
  EXPECT_EQ(__m.second, 8L);  // pair<T&, U>：second 是值成员，不影响 __l
  EXPECT_EQ(__l, 6L);

  // const 成员（pair<const int, int>）的构造/拷贝/get
  cxx14::pair<const int, int> __cp(1, 2);
  cxx14::pair<const int, int> __cq(__cp);
  EXPECT_EQ(__cq.first, 1);
  EXPECT_EQ(__cq.second, 2);
  EXPECT_EQ((cxx14::get<0>(__cp)), 1);
}

TEST(UtilityRegression, pair_ref_member_copy_assign)
{
  int __x = 1, __y = 2;
  cxx14::pair<int &, int &> __p(__x, __y);
  cxx14::pair<int &, int &> __q(__y, __x);
  __q = __p;  // BUG-002：引用成员使隐式拷贝赋值被删除，必须显式声明
  EXPECT_EQ(__q.first, __p.first);
  EXPECT_EQ(__q.second, __p.second);
  EXPECT_EQ(&__q.first, &__y);
  EXPECT_EQ(&__q.second, &__x);
}

TEST(UtilityRegression, pair_ref_member_swap)
{
  // BUG-003：三拷贝必须用“去引用”的值临时量；否则退化为别名自赋值。
  int __x = 1, __y = 2, __z = 3;
  cxx14::pair<int &, int &> __p(__x, __y);
  cxx14::pair<int &, int &> __q(__y, __z);
  __p.swap(__q);
  // 与 std::pair<int&,int&>::swap 一致：swap(first) 换 __x/__y，swap(second) 换 __y/__z
  EXPECT_EQ(__x, 2);
  EXPECT_EQ(__y, 3);
  EXPECT_EQ(__z, 1);
  EXPECT_EQ(__p.first, 2);
  EXPECT_EQ(__p.second, 3);

  // 自交换是 no-op
  __p.swap(__p);
  EXPECT_EQ(__p.first, 2);
  EXPECT_EQ(__p.second, 3);

  // 非引用 pair 的成员/非成员 swap 保持原语义
  cxx14::pair<int, long> __a(1, 2L), __b(3, 4L);
  __a.swap(__b);
  EXPECT_EQ(__a.first, 3);
  EXPECT_EQ(__a.second, 4L);
  EXPECT_EQ(__b.first, 1);
  EXPECT_EQ(__b.second, 2L);
  cxx14::swap(__a, __b);
  EXPECT_EQ(__a.first, 1);
  EXPECT_EQ(__b.first, 3);
}

// ===========================================================================
// BUG-UTILITY-004：tag 版 get（C++14 std::get<0>(pair&&) 的 C++98 等价面）
// ===========================================================================

namespace
{

// 非平凡元素：提供 tag 载体构造（模拟 C++11 移动构造入口）
struct UtilityMoveOnly
{
  int v;
  explicit UtilityMoveOnly(int __x) : v(__x) {}
  UtilityMoveOnly(const UtilityMoveOnly &__o) : v(__o.v) {}
  explicit UtilityMoveOnly(const cxx14::tag<UtilityMoveOnly> &__o)
      : v(__o.get().v)
  {
    __o.get().v = -1;
  }
};

// make_pair(reference_wrapper) 的类型判定探针（C++98 无 decltype）
int first_is_refwrapper(const cxx14::pair<cxx14::reference_wrapper<int>, int> &)
{
  return 1;
}

template <typename _Tp>
int first_is_refwrapper(const _Tp &)
{
  return 0;
}

} // namespace

TEST(UtilityRegression, pair_tag_get)
{
  // 平凡元素（旧实现：move() 返回值副本，无法构造 tag<int> -> 硬错）
  cxx14::pair<int, int> __p(11, 22);
  EXPECT_EQ(cxx14::get<0>(cxx14::move(__p)).get(), 11);
  EXPECT_EQ(cxx14::get<1>(cxx14::move(__p)).get(), 22);
  EXPECT_EQ(cxx14::get<0>(cxx14::move(__p)).get(), 11);  // move 仅打 tag，源未变
  EXPECT_EQ(__p.first, 11);

  // 非平凡元素保持可用
  cxx14::pair<UtilityMoveOnly, int> __np(UtilityMoveOnly(3), 4);
  EXPECT_EQ(cxx14::get<0>(cxx14::move(__np)).get().v, 3);
  EXPECT_EQ(__np.first.v, 3);
}

// ===========================================================================
// BUG-UTILITY-005：make_index_sequence 大 N（旧实现线性递归，GCC N>=897 /
// Clang N>=1022 硬错、clang-18 N=1024 ICE；std C++14 到 N=16384 可用）
// ===========================================================================

TEST(UtilityRegression, index_sequence_large)
{
  typedef cxx14::make_index_sequence<1024>::type __seq1024;
  EXPECT_EQ(static_cast<std::size_t>(cxx14::tuple_size<__seq1024>::value), static_cast<std::size_t>(1024));
  EXPECT_EQ(static_cast<long>(cxx14::seq_at<__seq1024, 0>::value), static_cast<std::size_t>(0));
  EXPECT_EQ(static_cast<long>(cxx14::seq_at<__seq1024, 1023>::value),
            static_cast<std::size_t>(1023));

  typedef cxx14::make_index_sequence<4096>::type __seq4096;
  EXPECT_EQ(static_cast<std::size_t>(cxx14::tuple_size<__seq4096>::value), static_cast<std::size_t>(4096));
  EXPECT_EQ(static_cast<long>(cxx14::seq_at<__seq4096, 4095>::value),
            static_cast<std::size_t>(4095));

  typedef cxx14::make_index_sequence<16384>::type __seq16384;
  EXPECT_EQ(static_cast<std::size_t>(cxx14::tuple_size<__seq16384>::value),
            static_cast<std::size_t>(16384));
  EXPECT_EQ(static_cast<long>(cxx14::seq_at<__seq16384, 16383>::value),
            static_cast<std::size_t>(16383));

  typedef cxx14::make_integer_sequence<int, 4096>::type __iseq4096;
  EXPECT_EQ(static_cast<std::size_t>(cxx14::tuple_size<__iseq4096>::value),
            static_cast<std::size_t>(4096));
  EXPECT_EQ(static_cast<long>(cxx14::seq_at<__iseq4096, 0>::value), 0);
  EXPECT_EQ(static_cast<long>(cxx14::seq_at<__iseq4096, 4095>::value), 4095);

  // index_sequence_for 与 make_index_sequence<size> 的编码一致性
  typedef CXX14_TYPELIST_5(int, char, long, short, double) __tl5;
  typedef cxx14::index_sequence_for<__tl5>::type __for5;
  EXPECT_EQ(static_cast<std::size_t>(cxx14::tuple_size<__for5>::value), static_cast<std::size_t>(5));
  EXPECT_EQ(static_cast<long>(cxx14::seq_at<__for5, 4>::value), static_cast<std::size_t>(4));
}

// BUG-UTILITY-008 正向面：_Num 形参类型恢复为 _Tp（元素类型保持 _Tp）
TEST(UtilityRegression, integer_sequence_element_type)
{
  typedef cxx14::make_integer_sequence<char, 3>::type __cseq;
  EXPECT_EQ(static_cast<long>(cxx14::seq_at<__cseq, 0>::value), static_cast<char>(0));
  EXPECT_EQ(static_cast<long>(cxx14::seq_at<__cseq, 2>::value), static_cast<char>(2));

  typedef cxx14::make_integer_sequence<unsigned, 4>::type __useq;
  EXPECT_EQ(static_cast<long>(cxx14::seq_at<__useq, 3>::value), 3u);
}

// ===========================================================================
// BUG-UTILITY-006：make_pair 对 reference_wrapper 做 __decay_and_strip
// ===========================================================================

TEST(UtilityRegression, make_pair_strips_reference_wrapper)
{
  int __x = 42;
  EXPECT_EQ(first_is_refwrapper(cxx14::make_pair(cxx14::ref(__x), 1)), 0);

  // 解包成 int&：first 即 __x 的别名
  cxx14::pair<int &, int> __p = cxx14::make_pair(cxx14::ref(__x), 1);
  EXPECT_EQ(&__p.first, &__x);
  __p.first = 7;
  EXPECT_EQ(__x, 7);
  EXPECT_EQ(__p.second, 1);

  const int __cx = 5;
  cxx14::pair<const int &, int> __cp
      = cxx14::make_pair(cxx14::cref(__cx), 2);
  EXPECT_EQ(&__cp.first, &__cx);
  EXPECT_EQ(__cp.second, 2);

  // 普通类型/数组/函数指针的 decay 语义不受影响
  char __arr[4] = { 'x', 'y', 'z', 0 };
  EXPECT_EQ(cxx14::make_pair(__arr, 2).first[1], 'y');
  const int __ci = 9;
  EXPECT_EQ(cxx14::make_pair(__ci, __ci).first, 9);
}

// ===========================================================================
// BUG-UTILITY-007：pair 构造/赋值的 SFINAE traits（对齐 std C++14）
// ===========================================================================

namespace
{

struct UtilityNoDef
{
  explicit UtilityNoDef(int) {}
};

struct UtilityNonCopy
{
  UtilityNonCopy() {}
  private:
  UtilityNonCopy(const UtilityNonCopy &);
  UtilityNonCopy &operator=(const UtilityNonCopy &);
};

struct UtilityExpl
{
  explicit UtilityExpl(int) {}
};

} // namespace

TEST(UtilityRegression, pair_sfinae_traits)
{
  // 转换构造：explicit-only 源元素不可隐式转换
  EXPECT_FALSE((cxx14::is_convertible<cxx14::pair<int, int>,
                                       cxx14::pair<UtilityExpl, int> >::value));
  // 转换构造：正常可转换仍为真（且可直接初始化）
  EXPECT_TRUE((cxx14::is_convertible<cxx14::pair<int, int>,
                                      cxx14::pair<long, long> >::value));
  EXPECT_TRUE((cxx14::is_constructible<cxx14::pair<long, long>,
                                       const cxx14::pair<int, int> &>::value));

  // 拷贝构造：元素不可拷贝 -> pair 不可拷贝
  EXPECT_FALSE(
      (cxx14::is_copy_constructible<cxx14::pair<UtilityNonCopy, int> >::value));

  // 赋值：const 元素不可赋值
  EXPECT_FALSE((cxx14::is_assignable<cxx14::pair<const int, int> &,
                                     const cxx14::pair<int, int> &>::value));
  EXPECT_FALSE((cxx14::is_assignable<
                cxx14::pair<const int, int> &,
                const cxx14::pair<const int, int> &>::value));
  EXPECT_TRUE((cxx14::is_assignable<cxx14::pair<int, int> &,
                                    const cxx14::pair<int, int> &>::value));

  // 已知 C++98 语言边界（reports/fix_utility.md）：默认构造约束无法在 C++98
  // 表达，is_default_constructible<pair<UtilityNoDef,int>> 仍为 true；
  // 这里不固化该边界的行为断言，只保留说明。
}

// ===========================================================================
// BUG-COMPOSITE-003 收尾（task-40）：pair 的 tag 转发构造
//
// map/unordered_map 的 value_type 是 pair<const K, V>；容器 emplace 在节点内
// 就地构造时传入 tag<K>/tag<V>（cxx14::move 的载体），pair 必须能就地移动
// 构造成员（C++14 pair(U1&&,U2&&) 的 C++98 等价形态）。另加 std::pair 互操作
// 构造：C++98 的 std::make_pair 返回 std::pair（与 cxx14::pair 不同类型）。
// 见 reports/fix_pair_tag.md。
// ===========================================================================

namespace
{

int g_pair_tag_moves = 0;
int g_pair_tag_copies = 0;

// move-only 测试类型：只有 tag 构造（就地移动），拷贝构造私有。
// 与 unique_ptr 的 tag 构造同形态（搬空源）。
class UtilityTagMovable
{
public:
  explicit UtilityTagMovable(int __x) : _M_v(__x) {}
  UtilityTagMovable(const cxx14::tag<UtilityTagMovable> &__o)
      : _M_v(__o.get()._M_v)
  {
    ++g_pair_tag_moves;
    __o.get()._M_v = -1;
  }
  int value() const { return _M_v; }

private:
  UtilityTagMovable(const UtilityTagMovable &);
  UtilityTagMovable &operator=(const UtilityTagMovable &);
  int _M_v;
};

} // namespace

TEST(PairTag, two_tag_construct)
{
  UtilityTagMovable __a(1), __b(2);
  g_pair_tag_moves = 0;
  cxx14::pair<UtilityTagMovable, UtilityTagMovable> __p(cxx14::move(__a),
                                                        cxx14::move(__b));
  EXPECT_EQ(g_pair_tag_moves, 2);
  EXPECT_EQ(__a.value(), -1);
  EXPECT_EQ(__b.value(), -1);
  EXPECT_EQ(__p.first.value(), 1);
  EXPECT_EQ(__p.second.value(), 2);
}

TEST(PairTag, mixed_tag_construct)
{
  // (tag, value)：emplace(move(k), v) 的常见形态
  UtilityTagMovable __a(3);
  g_pair_tag_moves = 0;
  cxx14::pair<UtilityTagMovable, long> __p(cxx14::move(__a), 4L);
  EXPECT_EQ(g_pair_tag_moves, 1);
  EXPECT_EQ(__a.value(), -1);
  EXPECT_EQ(__p.first.value(), 3);
  EXPECT_EQ(__p.second, 4L);

  // (value, tag)
  UtilityTagMovable __b(5);
  g_pair_tag_moves = 0;
  cxx14::pair<long, UtilityTagMovable> __q(6L, cxx14::move(__b));
  EXPECT_EQ(g_pair_tag_moves, 1);
  EXPECT_EQ(__b.value(), -1);
  EXPECT_EQ(__q.first, 6L);
  EXPECT_EQ(__q.second.value(), 5);
}

TEST(PairTag, const_member_cv)
{
  // map 的 value_type：pair<const K, V>，const 成员由 tag 就地初始化
  UtilityTagMovable __a(7);
  g_pair_tag_moves = 0;
  cxx14::pair<const UtilityTagMovable, int> __p(cxx14::move(__a), 8);
  EXPECT_EQ(g_pair_tag_moves, 1);
  EXPECT_EQ(__a.value(), -1);
  EXPECT_EQ(__p.first.value(), 7);
  EXPECT_EQ(__p.second, 8);

  // pair<const K, const V>
  UtilityTagMovable __b(9), __c(10);
  cxx14::pair<const UtilityTagMovable, const UtilityTagMovable> __q(
      cxx14::move(__b), cxx14::move(__c));
  EXPECT_EQ(__b.value(), -1);
  EXPECT_EQ(__c.value(), -1);
  EXPECT_EQ(__q.first.value(), 9);
  EXPECT_EQ(__q.second.value(), 10);
}

TEST(PairTag, std_pair_interop)
{
  // C++98 的 std::make_pair 返回 std::pair（与 cxx14::pair 不同类型）
  UtilityTagMovable __a(11);
  g_pair_tag_moves = 0;
  std::pair<cxx14::tag<UtilityTagMovable>, int> __sp
      = std::make_pair(cxx14::move(__a), 12);
  cxx14::pair<const UtilityTagMovable, int> __p(__sp);
  EXPECT_EQ(g_pair_tag_moves, 1);
  EXPECT_EQ(__a.value(), -1);
  EXPECT_EQ(__p.first.value(), 11);
  EXPECT_EQ(__p.second, 12);

  // 可拷贝类型的 std::pair 互操作
  std::pair<int, long> __ip(13, 14L);
  cxx14::pair<const int, long> __cp(__ip);
  EXPECT_EQ(__cp.first, 13);
  EXPECT_EQ(__cp.second, 14L);
}

TEST(PairTag, sfinae_traits)
{
  // 元素可由 tag 构造 -> pair 的 tag 转发构造可用
  EXPECT_TRUE((cxx14::is_constructible<
               cxx14::pair<const UtilityTagMovable, int>,
               const cxx14::tag<UtilityTagMovable> &, const int &>::value));
  EXPECT_TRUE((cxx14::is_constructible<
               cxx14::pair<UtilityTagMovable, UtilityTagMovable>,
               const cxx14::tag<UtilityTagMovable> &,
               const cxx14::tag<UtilityTagMovable> &>::value));
  // 元素不可由 tag 构造（int 无 tag 构造入口）-> 该构造不可行
  EXPECT_FALSE((cxx14::is_constructible<cxx14::pair<int, int>,
                                        const cxx14::tag<int> &,
                                        const int &>::value));
  // std::pair 互操作构造
  EXPECT_TRUE((cxx14::is_constructible<
               cxx14::pair<const UtilityTagMovable, int>,
               const std::pair<cxx14::tag<UtilityTagMovable>, int> &>::value));
}

TEST(PairTag, regression_value_semantics)
{
  // 引用成员 pair 的折叠回归（BUG-UTILITY-001）
  int __x = 1, __y = 2;
  cxx14::pair<int &, int &> __r(__x, __y);
  __r.first = 10;
  EXPECT_EQ(__x, 10);
  EXPECT_EQ(__y, 2);
  // make_pair decay 回归（BUG-UTILITY-006）
  cxx14::pair<int, int> __p = cxx14::make_pair(__x, __y);
  EXPECT_EQ(__p.first, 10);
  EXPECT_EQ(__p.second, 2);
  // swap 别名回归（BUG-UTILITY-003）
  __p.swap(__p);
  EXPECT_EQ(__p.first, 10);
  // 拷贝赋值回归（BUG-UTILITY-002）
  cxx14::pair<int &, int &> __s(__x, __y);
  __s = __r;
  EXPECT_EQ(__x, 10);
}
