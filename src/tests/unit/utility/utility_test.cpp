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
