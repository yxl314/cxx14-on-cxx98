// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container · C++14 标准模式「类型 / 成员 / 模板属性」对拍测试（1.1.10 审查）。
//
// 目标：锁定 1.1.10 三个 P0 修复与 GCC 6.4 类型属性基线：
//   * P0-1（associative #46）：`map`/`multimap::value_compare` 补
//     `first_argument_type`/`second_argument_type`/`result_type` 三个实参/结果别名
//     （GCC 6.4 `stl_map.h:114-127`/`stl_multimap.h:113-126` 经 `binary_function`
//     提供；本库不引入废弃基类，直接 typedef，可观察别名与 traits 一致）；
//   * P0-2（sequences #137）：`vector<T>::iterator`/`const_iterator`
//     （`__normal_iterator`）的 default/explicit 构造按 GCC 6.4
//     `stl_iterator.h:773-778` 带 `CXX14_DETAIL_CONSTEXPR` → C++14 下为 literal type
//     且可常量构造；转换构造保持非 constexpr（GCC 6.4 同）；`vector<bool>` 位迭代器
//     保持非 literal（`_Bit_iterator` 无 constexpr 构造）；
//   * P0-3（associative #47）：9 个透明 `<void>` 特化（`less<void>` + 8 个比较/逻辑
//     特化）迁入 `detail/container/functional.hpp`，只包含容器公开头即可用
//     `map<int,int,cxx14::less<>>`、`set<int,cxx14::greater<>>`、
//     `unordered_set<int,cxx14::hash<int>,cxx14::equal_to<>>` 的异构查找；
//   * A（sequences #138 / associative #48）：序列/关联/无序/适配器容器的
//     trivial/trivially_copyable/standard_layout/literal/empty/default/copy 属性表
//     与本地 GCC 6.4 头基线（`-nostdinc++` 直测）逐项一致；默认比较器别名
//     `map/set/multimap/multiset::key_compare == cxx14::less<int>`、
//     `priority_queue::value_compare == cxx14::less<int>`（1.1.9 P0-3 后续）；
//   * B（sequences #139 / associative #49）：实现定义边界登记——
//     `list<int>` 在 GCC 6.4 CXX11 ABI 下 `is_standard_layout=0`（`_List_node<size_t>`
//     派生节点），本库 `_List_node_base` 两指针 → `=1`、sizeof 16 vs 24；
//     `vector<bool>::reference` 默认构造（GCC 6.4/本库=1、宿主 libstdc++ 15=0）与
//     `vector<bool>::iterator` literal（GCC 6.4/本库=0、宿主=1）锁 GCC 6.4。
//
// 口径说明：实现定义项（容器对象 `is_standard_layout`、布局、`vector<bool>` 代理）
// 一律锁本地 GCC 6.4 基线；宿主 `::std` 只在标准强制可观察语义上对拍（如
// `value_compare` 比较结果、异构查找结果、`less<>` 函数对象结果）。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级）；只经公开聚合头
// `<cxx14/container/container.hpp>`（不引 `<cxx14/functional/functional.hpp>`
// 或 `<cxx14/cxx14.hpp>`，使「仅容器单头可用」自身被测试锁定）。
// 不含条件编译/平台探测/实现宏；不引 `cxx14::detail::` 内部名。

#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <deque>
#include <forward_list>
#include <functional>
#include <iterator>
#include <list>
#include <map>
#include <queue>
#include <set>
#include <stack>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace
{

// 检测嵌套 `is_transparent` 的 C++98 兼容 SFINAE 探针（仅依赖公开 typedef）。
template <typename _Tp>
struct HasIsTransparent
{
  template <typename _Up>
  static char
  test(typename _Up::is_transparent *);

  template <typename _Up>
  static long
  test(...);

  enum
  {
    value = sizeof(test<_Tp>(0)) == sizeof(char)
  };
};

typedef cxx14::vector<int> CxxVec;
typedef ::std::vector<int> StdVec;
typedef cxx14::vector<bool> CxxVecBool;
typedef ::std::vector<bool> StdVecBool;
typedef cxx14::list<int> CxxList;
typedef ::std::list<int> StdList;
typedef cxx14::forward_list<int> CxxForwardList;

} // namespace

// P0-2：`vector<T>::iterator`/`const_iterator` 在 C++14 下是 literal type，且
// default / explicit 构造为 constexpr（GCC 6.4 `stl_iterator.h:773-778`）。
// CONTRACT: container-sequences:137
TEST(ContainerCxx14TypeAttrs, VectorIteratorsAreLiteralAndConstexprConstructible)
{
  static_assert(::std::is_literal_type<CxxVec::iterator>::value,
                "vector<int>::iterator must be a literal type in C++14");
  static_assert(::std::is_literal_type<CxxVec::const_iterator>::value,
                "vector<int>::const_iterator must be a literal type in C++14");
  static_assert(::std::is_literal_type<CxxVec::iterator>::value
                      == ::std::is_literal_type<StdVec::iterator>::value,
                "iterator literal-ness matches std in C++14 mode");
  static_assert(::std::is_literal_type<CxxVec::const_iterator>::value
                      == ::std::is_literal_type<StdVec::const_iterator>::value,
                "const_iterator literal-ness matches std in C++14 mode");
  static_assert(::std::is_trivially_copyable<CxxVec::iterator>::value,
                "iterator stays trivially copyable (GCC 6.4 baseline)");
  static_assert(::std::is_standard_layout<CxxVec::iterator>::value,
                "iterator stays standard-layout (GCC 6.4 baseline)");
  static_assert(::std::is_default_constructible<CxxVec::iterator>::value,
                "iterator stays default-constructible");

  // 常量表达式构造：default ctor 与 explicit 指针 ctor 必须可在常量表达式求值
  // （GCC 6.4 `_GLIBCXX_CONSTEXPR __normal_iterator() : _M_current() { }` /
  //  `_GLIBCXX_CONSTEXPR explicit __normal_iterator(const _Iterator& __i)`）。
  constexpr CxxVec::iterator __it0;
  constexpr CxxVec::const_iterator __cit0;
  constexpr int *__null_ptr = 0;
  constexpr const int *__cnull_ptr = 0;
  constexpr CxxVec::iterator __it1(__null_ptr);
  constexpr CxxVec::const_iterator __cit1(__cnull_ptr);

  // 运行期：常量构造出的迭代器与默认构造等价（null 基址），且迭代器语义不变。
  EXPECT_EQ(__it0.base(), static_cast<int *>(0));
  EXPECT_EQ(__cit0.base(), static_cast<const int *>(0));
  EXPECT_EQ(__it1.base(), static_cast<int *>(0));
  EXPECT_EQ(__cit1.base(), static_cast<const int *>(0));

  CxxVec __v;
  __v.push_back(7);
  __v.push_back(9);
  __v.push_back(11);

  CxxVec::iterator __it(__v.begin());
  EXPECT_EQ(*__it, 7);
  ++__it;
  EXPECT_EQ(*__it, 9);
  --__it;
  EXPECT_EQ(*__it, 7);
  EXPECT_EQ(*(__it + 2), 11);
  EXPECT_EQ(__v.end().base(), __v.data() + 3);

  // iterator → const_iterator 转换构造仍可用（转换构造按 GCC 6.4 保持非 constexpr）。
  CxxVec::const_iterator __ci = __v.begin();
  EXPECT_EQ(*__ci, 7);
  ++__ci;
  EXPECT_EQ(*__ci, 9);
  EXPECT_EQ(__ci.base(), __v.data() + 1);

  // 默认构造的迭代器两两相等（null 基址），与 std 一致。
  EXPECT_TRUE(CxxVec::iterator() == CxxVec::iterator());
  EXPECT_TRUE(CxxVec::const_iterator() == CxxVec::const_iterator());
  EXPECT_FALSE(CxxVec::iterator() != CxxVec::iterator());

  // 与 ::std 的同表达式运行期对拍。
  StdVec __sv;
  __sv.push_back(7);
  __sv.push_back(9);
  __sv.push_back(11);
  StdVec::iterator __sit(__sv.begin());
  EXPECT_EQ(*__sit, *__it);
  EXPECT_EQ(*(__sit + 2), *(__it + 2));
  EXPECT_EQ(StdVec::iterator().base(), CxxVec::iterator().base());
}

// B（sequences #139）：`vector<bool>` 位迭代器保持非 literal（`_Bit_iterator`
// 无 constexpr 构造，GCC 6.4/本库=0；宿主 libstdc++ 15 为 1，锁 GCC 6.4）；
// `vector<bool>::reference` 默认构造在 GCC 6.4/本库为真（宿主 15 为假，锁 GCC 6.4）；
// `const_reference` 为 bool（GCC 6.4 与标准一致）。
// CONTRACT: container-sequences:139
TEST(ContainerCxx14TypeAttrs, VectorBoolIteratorAndReferenceBoundaries)
{
  static_assert(!::std::is_literal_type<CxxVecBool::iterator>::value,
                "vector<bool>::iterator must stay non-literal (GCC 6.4 baseline)");
  static_assert(!::std::is_literal_type<CxxVecBool::const_iterator>::value,
                "vector<bool>::const_iterator must stay non-literal (GCC 6.4)");
  static_assert(::std::is_trivially_copyable<CxxVecBool::iterator>::value,
                "vector<bool>::iterator stays trivially copyable (GCC 6.4)");
  static_assert(::std::is_standard_layout<CxxVecBool::iterator>::value,
                "vector<bool>::iterator stays standard-layout (GCC 6.4)");
  static_assert(::std::is_default_constructible<CxxVecBool::iterator>::value,
                "vector<bool>::iterator stays default-constructible");

  // 位代理 reference：默认构造=1、trivially_copyable=0、standard-layout=1、
  // literal=0（GCC 6.4 实测；宿主 libstdc++ 15 的默认构造为 0）。
  static_assert(::std::is_default_constructible<CxxVecBool::reference>::value,
                "vector<bool>::reference default-constructible (GCC 6.4 baseline)");
  static_assert(::std::is_standard_layout<CxxVecBool::reference>::value,
                "vector<bool>::reference standard-layout (GCC 6.4 baseline)");
  static_assert(!::std::is_trivially_copyable<CxxVecBool::reference>::value,
                "vector<bool>::reference not trivially copyable (GCC 6.4 baseline)");
  static_assert(!::std::is_literal_type<CxxVecBool::reference>::value,
                "vector<bool>::reference not literal (GCC 6.4 baseline)");
  static_assert(::std::is_copy_constructible<CxxVecBool::reference>::value,
                "vector<bool>::reference copy-constructible");
  static_assert(::std::is_same<CxxVecBool::const_reference, bool>::value,
                "vector<bool>::const_reference is bool (GCC 6.4 / [vector.bool])");

  // 默认构造的 reference 不读取位存储（GCC 6.4 `_Bit_reference()` 置空指针/掩码）。
  CxxVecBool::reference __def_ref;
  (void)__def_ref;

  // 位迭代器运行期语义不变（跨字遍历）。
  CxxVecBool __vb;
  for (int __i = 0; __i < 70; ++__i)
  {
    __vb.push_back((__i % 3) == 0);
  }
  int __ones = 0;
  for (CxxVecBool::iterator __bi = __vb.begin(); __bi != __vb.end(); ++__bi)
  {
    if (*__bi)
    {
      ++__ones;
    }
  }
  int __std_ones = 0;
  StdVecBool __svb;
  for (int __i = 0; __i < 70; ++__i)
  {
    __svb.push_back((__i % 3) == 0);
  }
  for (StdVecBool::iterator __sbi = __svb.begin(); __sbi != __svb.end(); ++__sbi)
  {
    if (*__sbi)
    {
      ++__std_ones;
    }
  }
  EXPECT_EQ(__ones, 24);
  EXPECT_EQ(__ones, __std_ones);
  EXPECT_EQ(__vb.size(), static_cast<std::size_t>(70));
}

// P0-1：`map`/`multimap::value_compare` 三个实参/结果别名（GCC 6.4 经
// `binary_function` 提供；本库直接 typedef，可观察面一致）。
// CONTRACT: container-associative:46
TEST(ContainerCxx14TypeAttrs, MapAndMultimapValueCompareArgumentTypes)
{
  typedef cxx14::map<int, ::std::string> CxxMap;
  typedef cxx14::multimap<int, ::std::string> CxxMultiMap;
  typedef cxx14::map<int, int> CxxIntMap;

  static_assert(::std::is_same<CxxMap::value_compare::first_argument_type,
                               CxxMap::value_type>::value,
                "map::value_compare::first_argument_type is value_type");
  static_assert(::std::is_same<CxxMap::value_compare::second_argument_type,
                               CxxMap::value_type>::value,
                "map::value_compare::second_argument_type is value_type");
  static_assert(::std::is_same<CxxMap::value_compare::result_type, bool>::value,
                "map::value_compare::result_type is bool");
  static_assert(::std::is_same<CxxMultiMap::value_compare::first_argument_type,
                               CxxMultiMap::value_type>::value,
                "multimap::value_compare::first_argument_type is value_type");
  static_assert(::std::is_same<CxxMultiMap::value_compare::second_argument_type,
                               CxxMultiMap::value_type>::value,
                "multimap::value_compare::second_argument_type is value_type");
  static_assert(::std::is_same<CxxMultiMap::value_compare::result_type, bool>::value,
                "multimap::value_compare::result_type is bool");
  static_assert(::std::is_same<CxxIntMap::value_compare::first_argument_type,
                               CxxIntMap::value_type>::value,
                "map<int,int>::value_compare::first_argument_type is value_type");
  static_assert(::std::is_same<CxxIntMap::value_compare::result_type, bool>::value,
                "map<int,int>::value_compare::result_type is bool");

  // 与 ::std 对拍 result_type（两侧都是 bool；first/second 的类型命名空间不同，
  // 不能判 is_same，只作别名存在性与可调用性对拍）。
  static_assert(::std::is_same<CxxMap::value_compare::result_type,
                               ::std::map<int, ::std::string>::value_compare::result_type>::value,
                "result_type matches std");
  static_assert(::std::is_same<CxxMap::value_compare::result_type,
                               ::std::multimap<int, ::std::string>::value_compare::result_type>::value,
                "multimap result_type matches std");

  // 三个别名存在 ⇒ `value_compare` 可作二元谓词参数（C++98 风格边界的正面可观察面）。
  static_assert(
      ::std::is_same<
          decltype(::std::declval<CxxIntMap::value_compare>()(
              ::std::declval<const CxxIntMap::value_type &>(),
              ::std::declval<const CxxIntMap::value_type &>())),
          bool>::value,
      "value_compare call result is bool");
  static_assert(
      ::std::is_convertible<CxxIntMap::value_compare::first_argument_type &,
                            const CxxIntMap::value_type &>::value,
      "first_argument_type is usable as value_type");
}

// P0-1（语义与 traits）：`value_compare` 受保护构造、不可默认构造、可拷贝、
// 比较结果与 ::std 逐项对拍。
// CONTRACT: container-associative:46
TEST(ContainerCxx14TypeAttrs, MapAndMultimapValueCompareTraitsAndCall)
{
  typedef cxx14::map<int, int> CxxMap;
  typedef cxx14::multimap<int, int> CxxMultiMap;

  static_assert(!::std::is_default_constructible<CxxMap::value_compare>::value,
                "value_compare not default-constructible (protected ctor)");
  static_assert(!::std::is_constructible<CxxMap::value_compare,
                                         CxxMap::key_compare>::value,
                "value_compare(comp) is protected (GCC 6.4 baseline)");
  static_assert(::std::is_copy_constructible<CxxMap::value_compare>::value,
                "value_compare copy-constructible");
  static_assert(::std::is_trivially_copyable<CxxMap::value_compare>::value,
                "value_compare trivially copyable (GCC 6.4 baseline)");
  static_assert(!::std::is_trivial<CxxMap::value_compare>::value,
                "value_compare not trivial (no default ctor)");
  static_assert(::std::is_standard_layout<CxxMap::value_compare>::value,
                "value_compare standard-layout (GCC 6.4 baseline)");
  static_assert(!::std::is_empty<CxxMap::value_compare>::value,
                "value_compare not empty (GCC 6.4 baseline)");
  static_assert(!::std::is_literal_type<CxxMap::value_compare>::value,
                "value_compare not literal (GCC 6.4 baseline)");
  static_assert(::std::is_same<CxxMap::value_compare,
                               CxxMultiMap::value_compare>::value == false,
                "map/multimap value_compare are distinct types");
  static_assert(::std::is_copy_constructible<CxxMultiMap::value_compare>::value,
                "multimap value_compare copy-constructible");
  static_assert(!::std::is_default_constructible<CxxMultiMap::value_compare>::value,
                "multimap value_compare not default-constructible");

  CxxMap __m;
  __m[3] = 30;
  __m[1] = 10;
  __m[2] = 20;
  ::std::map<int, int> __sm;
  __sm[3] = 30;
  __sm[1] = 10;
  __sm[2] = 20;

  CxxMap::value_compare __vc = __m.value_comp();
  ::std::map<int, int>::value_compare __svc = __sm.value_comp();

  CxxMap::const_iterator __first = __m.begin();
  CxxMap::const_iterator __second = __first;
  ++__second;
  ::std::map<int, int>::const_iterator __sfirst = __sm.begin();
  ::std::map<int, int>::const_iterator __ssecond = __sfirst;
  ++__ssecond;

  // 同键：两个方向都 false；不同键：小者为 true，反之为 false。
  EXPECT_FALSE(__vc(*__first, *__first));
  EXPECT_EQ(__vc(*__first, *__first), __svc(*__sfirst, *__sfirst));
  EXPECT_TRUE(__vc(*__first, *__second));
  EXPECT_FALSE(__vc(*__second, *__first));
  EXPECT_EQ(__vc(*__first, *__second), __svc(*__sfirst, *__ssecond));
  EXPECT_EQ(__vc(*__second, *__first), __svc(*__ssecond, *__sfirst));

  // 构造 value_type 形态的实参直接比较（别名可作谓词使用的可观察证据）。
  CxxMap::value_type __a(1, 0);
  CxxMap::value_type __b(2, 0);
  EXPECT_TRUE(__vc(__a, __b));
  EXPECT_FALSE(__vc(__b, __a));
  EXPECT_FALSE(__vc(__a, __a));

  // multimap：同键不同 value 仍为等价（false）；不同键按 key 比较。
  CxxMultiMap __mm;
  __mm.insert(cxx14::make_pair(1, 10));
  __mm.insert(cxx14::make_pair(1, 20));
  __mm.insert(cxx14::make_pair(2, 30));
  CxxMultiMap::value_compare __mvc = __mm.value_comp();
  CxxMultiMap::const_iterator __mi = __mm.begin();
  CxxMultiMap::const_iterator __mj = __mi;
  ++__mj;
  EXPECT_FALSE(__mvc(*__mi, *__mj));
  EXPECT_FALSE(__mvc(*__mj, *__mi));
  ++__mj; // 指向 key=2
  EXPECT_TRUE(__mvc(*__mi, *__mj));
  CxxMultiMap::value_type __ma(1, 0);
  CxxMultiMap::value_type __mb(2, 0);
  EXPECT_TRUE(__mvc(__ma, __mb));
  EXPECT_FALSE(__mvc(__mb, __ma));

  // 与 ::std 的 multimap 对拍。
  ::std::multimap<int, int> __smm;
  __smm.insert(::std::make_pair(1, 10));
  __smm.insert(::std::make_pair(1, 20));
  __smm.insert(::std::make_pair(2, 30));
  ::std::multimap<int, int>::value_compare __smvc = __smm.value_comp();
  EXPECT_EQ(__mvc(__ma, __mb), __smvc(::std::make_pair(1, 0), ::std::make_pair(2, 0)));
  EXPECT_EQ(__mvc(__mb, __ma), __smvc(::std::make_pair(2, 0), ::std::make_pair(1, 0)));
}

// P0-3：9 个透明 `<void>` 特化带 `is_transparent` 且按 GCC 6.4 `stl_function.h`
// 语义工作（`less<void>` 在 cxx14 顶层，其余 8 个在 `detail::container` 并经
// using 公开到 `cxx14`；`less<int>` 等主模板保持非透明）。
// CONTRACT: container-associative:47
TEST(ContainerCxx14TypeAttrs, TransparentSpecializationsHaveIsTransparentAndWork)
{
  static_assert(HasIsTransparent<cxx14::less<> >::value,
                "less<void> has nested is_transparent");
  static_assert(HasIsTransparent<cxx14::greater<> >::value,
                "greater<void> has nested is_transparent");
  static_assert(HasIsTransparent<cxx14::equal_to<> >::value,
                "equal_to<void> has nested is_transparent");
  static_assert(HasIsTransparent<cxx14::not_equal_to<> >::value,
                "not_equal_to<void> has nested is_transparent");
  static_assert(HasIsTransparent<cxx14::less_equal<> >::value,
                "less_equal<void> has nested is_transparent");
  static_assert(HasIsTransparent<cxx14::greater_equal<> >::value,
                "greater_equal<void> has nested is_transparent");
  static_assert(HasIsTransparent<cxx14::logical_and<> >::value,
                "logical_and<void> has nested is_transparent");
  static_assert(HasIsTransparent<cxx14::logical_or<> >::value,
                "logical_or<void> has nested is_transparent");
  static_assert(HasIsTransparent<cxx14::logical_not<> >::value,
                "logical_not<void> has nested is_transparent");

  // 主模板（具体类型实参）不带 is_transparent，保持 1.1.5/1.1.9 口径。
  static_assert(!HasIsTransparent<cxx14::less<int> >::value,
                "less<int> is not transparent");
  static_assert(!HasIsTransparent<cxx14::greater<int> >::value,
                "greater<int> is not transparent");
  static_assert(!HasIsTransparent<cxx14::equal_to<int> >::value,
                "equal_to<int> is not transparent");
  static_assert(!HasIsTransparent<cxx14::logical_and<int> >::value,
                "logical_and<int> is not transparent");

  // 异构实参可调用（两个实参类型不同，无需先转换）。
  cxx14::less<> __less;
  cxx14::greater<> __greater;
  cxx14::equal_to<> __eq;
  cxx14::not_equal_to<> __ne;
  cxx14::less_equal<> __le;
  cxx14::greater_equal<> __ge;
  cxx14::logical_and<> __and;
  cxx14::logical_or<> __or;
  cxx14::logical_not<> __not;

  EXPECT_TRUE(__less(1, 2L));
  EXPECT_FALSE(__less(2, 1L));
  EXPECT_FALSE(__less(5, 5L));
  EXPECT_TRUE(__less(1L, 2));
  EXPECT_EQ(__less(1, 2L), ::std::less<>()(1, 2L));
  EXPECT_EQ(__less(2, 1L), ::std::less<>()(2, 1L));

  EXPECT_TRUE(__greater(2, 1L));
  EXPECT_FALSE(__greater(1, 2L));
  EXPECT_EQ(__greater(2L, 1), ::std::greater<>()(2L, 1));

  EXPECT_TRUE(__eq(2, 2L));
  EXPECT_FALSE(__eq(2, 3L));
  EXPECT_EQ(__eq(2, 2L), ::std::equal_to<>()(2, 2L));
  EXPECT_TRUE(__ne(2, 3L));
  EXPECT_FALSE(__ne(2, 2L));
  EXPECT_EQ(__ne(2, 3L), ::std::not_equal_to<>()(2, 3L));

  EXPECT_TRUE(__le(2, 2L));
  EXPECT_TRUE(__le(1, 2L));
  EXPECT_FALSE(__le(3, 2L));
  EXPECT_EQ(__le(2, 2L), ::std::less_equal<>()(2, 2L));

  EXPECT_TRUE(__ge(2L, 2));
  EXPECT_FALSE(__ge(1L, 2));
  EXPECT_EQ(__ge(2L, 2), ::std::greater_equal<>()(2L, 2));

  EXPECT_TRUE(__and(1, 2));
  EXPECT_FALSE(__and(0, 2));
  EXPECT_EQ(__and(1, 2), ::std::logical_and<>()(1, 2));
  EXPECT_TRUE(__or(0, 3));
  EXPECT_FALSE(__or(0, 0));
  EXPECT_EQ(__or(0, 3), ::std::logical_or<>()(0, 3));
  EXPECT_TRUE(__not(0));
  EXPECT_FALSE(__not(1));
  EXPECT_EQ(__not(0), ::std::logical_not<>()(0));

  // 主模板具体类型仍照旧工作。
  EXPECT_TRUE(cxx14::less<int>()(1, 2));
  EXPECT_FALSE(cxx14::less<int>()(2, 1));
  EXPECT_TRUE(cxx14::less<long>()(1L, 2L));
  EXPECT_TRUE(cxx14::greater<int>()(2, 1));
  EXPECT_TRUE(cxx14::equal_to<int>()(3, 3));
  EXPECT_TRUE(cxx14::logical_and<int>()(1, 0) == false);
}

// P0-3：只经容器公开头（`container.hpp`，不含 `functional/functional.hpp`/
// `cxx14.hpp`）即可用透明比较器启用 map/set/unordered_* 的异构查找。
// CONTRACT: container-associative:47
TEST(ContainerCxx14TypeAttrs, TransparentComparatorsEnableHeterogeneousLookupFromSingleHeader)
{
  // map + less<>：float/long 键查找直接参与重载。
  cxx14::map<int, int, cxx14::less<> > __m;
  __m[1] = 10;
  __m[2] = 20;
  __m[3] = 30;
  ::std::map<int, int, ::std::less<> > __sm;
  __sm[1] = 10;
  __sm[2] = 20;
  __sm[3] = 30;

  cxx14::map<int, int, cxx14::less<> >::iterator __it = __m.find(2L);
  EXPECT_TRUE(__it != __m.end());
  EXPECT_EQ(__it->first, 2);
  EXPECT_EQ(__it->second, 20);
  EXPECT_EQ(__it->second, __sm.find(2L)->second);
  EXPECT_TRUE(__m.find(9L) == __m.end());
  EXPECT_EQ(__m.count(3L), static_cast<std::size_t>(1));
  EXPECT_EQ(__m.count(9L), static_cast<std::size_t>(0));
  EXPECT_EQ(__m.lower_bound(2L)->first, 2);
  EXPECT_EQ(__m.upper_bound(2L)->first, 3);
  EXPECT_EQ(__m.lower_bound(2L)->first, __sm.lower_bound(2L)->first);
  cxx14::pair<cxx14::map<int, int, cxx14::less<> >::iterator,
              cxx14::map<int, int, cxx14::less<> >::iterator>
      __er = __m.equal_range(2L);
  EXPECT_EQ(__er.first->first, 2);
  EXPECT_EQ(__er.second->first, 3);
  EXPECT_EQ(__m.find(2L)->second, __m.find(2)->second);

  // set + greater<>：降序 + 异构查找。
  cxx14::set<int, cxx14::greater<> > __s;
  __s.insert(1);
  __s.insert(2);
  __s.insert(3);
  ::std::set<int, ::std::greater<> > __ss;
  __ss.insert(1);
  __ss.insert(2);
  __ss.insert(3);
  EXPECT_EQ(*__s.begin(), 3);
  EXPECT_EQ(*__s.begin(), *__ss.begin());
  EXPECT_TRUE(__s.find(2L) != __s.end());
  EXPECT_EQ(*__s.find(2L), 2);
  EXPECT_EQ(__s.count(1L), static_cast<std::size_t>(1));
  EXPECT_TRUE(__s.find(7L) == __s.end());

  // multiset + less<>。
  cxx14::multiset<int, cxx14::less<> > __ms;
  __ms.insert(2);
  __ms.insert(2);
  __ms.insert(3);
  EXPECT_EQ(__ms.count(2L), static_cast<std::size_t>(2));
  EXPECT_EQ(__ms.lower_bound(2L), __ms.begin());

  // unordered_set + equal_to<> + hash：异构键查找（long 键）。
  cxx14::unordered_set<int, cxx14::hash<int>, cxx14::equal_to<> > __us;
  __us.insert(1);
  __us.insert(2);
  __us.insert(3);
  ::std::unordered_set<int> __sus;
  __sus.insert(1);
  __sus.insert(2);
  __sus.insert(3);
  EXPECT_TRUE(__us.find(2L) != __us.end());
  EXPECT_EQ(*__us.find(2L), 2);
  EXPECT_TRUE(__us.find(9L) == __us.end());
  EXPECT_EQ(__us.count(3L), static_cast<std::size_t>(1));
  EXPECT_EQ(__us.count(2L), __sus.count(2));

  // unordered_map + equal_to<>。
  cxx14::unordered_map<int, int, cxx14::hash<int>, cxx14::equal_to<> > __um;
  __um[5] = 50;
  __um[6] = 60;
  EXPECT_TRUE(__um.find(5L) != __um.end());
  EXPECT_EQ(__um.find(5L)->second, 50);
  EXPECT_EQ(__um.count(6L), static_cast<std::size_t>(1));

  // 字符串键 + const char* 异构查找（less<> 直接比较 string 与 C 串）。
  cxx14::map<::std::string, int, cxx14::less<> > __maps;
  __maps["a"] = 1;
  __maps["b"] = 2;
  ::std::map<::std::string, int, ::std::less<> > __smaps;
  __smaps["a"] = 1;
  __smaps["b"] = 2;
  EXPECT_TRUE(__maps.find("b") != __maps.end());
  EXPECT_EQ(__maps.find("b")->second, 2);
  EXPECT_EQ(__maps.find("b")->second, __smaps.find("b")->second);
  EXPECT_TRUE(__maps.find("z") == __maps.end());

  // 比较器别名与默认值：key_compare 即 cxx14::less<>/less<int>。
  static_assert(::std::is_same<cxx14::map<int, int, cxx14::less<> >::key_compare,
                               cxx14::less<> >::value,
                "map key_compare is less<>");
  static_assert(::std::is_same<cxx14::set<int, cxx14::greater<> >::key_compare,
                               cxx14::greater<> >::value,
                "set key_compare is greater<>");
}

// A（sequences #138）：序列容器公开类型属性表与 GCC 6.4 头基线逐项一致。
// 数值来源：`-nostdinc++ -isystem third_party/gcc-6.4/include/c++/6` 直测
// （triv/tc/sl/lit/empty/def/copy）。
// CONTRACT: container-sequences:138
TEST(ContainerCxx14TypeAttrs, SequenceTypeAttributesMatchGcc64Baseline)
{
  typedef cxx14::deque<int> CxxDeque;

  // vector<int> / deque<int> / forward_list<int>：0/0/1/0/0/1/1。
  static_assert(!::std::is_trivial<CxxVec>::value, "vector not trivial");
  static_assert(!::std::is_trivially_copyable<CxxVec>::value,
                "vector not trivially copyable");
  static_assert(::std::is_standard_layout<CxxVec>::value,
                "vector standard-layout (GCC 6.4)");
  static_assert(!::std::is_literal_type<CxxVec>::value, "vector not literal");
  static_assert(!::std::is_empty<CxxVec>::value, "vector not empty");
  static_assert(::std::is_default_constructible<CxxVec>::value,
                "vector default-constructible");
  static_assert(::std::is_copy_constructible<CxxVec>::value,
                "vector copy-constructible");

  static_assert(!::std::is_trivial<CxxDeque>::value, "deque not trivial");
  static_assert(!::std::is_trivially_copyable<CxxDeque>::value,
                "deque not trivially copyable");
  static_assert(::std::is_standard_layout<CxxDeque>::value,
                "deque standard-layout (GCC 6.4)");
  static_assert(!::std::is_literal_type<CxxDeque>::value, "deque not literal");
  static_assert(!::std::is_empty<CxxDeque>::value, "deque not empty");
  static_assert(::std::is_default_constructible<CxxDeque>::value,
                "deque default-constructible");
  static_assert(::std::is_copy_constructible<CxxDeque>::value,
                "deque copy-constructible");

  static_assert(!::std::is_trivial<CxxForwardList>::value,
                "forward_list not trivial");
  static_assert(!::std::is_trivially_copyable<CxxForwardList>::value,
                "forward_list not trivially copyable");
  static_assert(::std::is_standard_layout<CxxForwardList>::value,
                "forward_list standard-layout (GCC 6.4)");
  static_assert(!::std::is_literal_type<CxxForwardList>::value,
                "forward_list not literal");
  static_assert(!::std::is_empty<CxxForwardList>::value,
                "forward_list not empty");
  static_assert(::std::is_default_constructible<CxxForwardList>::value,
                "forward_list default-constructible");

  // list<int>：0/0/1/0/0/1/1（standard_layout=1 为 B 边界，GCC 6.4 为 0，见 #139）。
  static_assert(!::std::is_trivial<CxxList>::value, "list not trivial");
  static_assert(!::std::is_trivially_copyable<CxxList>::value,
                "list not trivially copyable");
  static_assert(::std::is_standard_layout<CxxList>::value,
                "list standard-layout in cxx14 (B: GCC 6.4 is not; see #139)");
  static_assert(!::std::is_literal_type<CxxList>::value, "list not literal");
  static_assert(!::std::is_empty<CxxList>::value, "list not empty");
  static_assert(::std::is_default_constructible<CxxList>::value,
                "list default-constructible");
  static_assert(::std::is_copy_constructible<CxxList>::value,
                "list copy-constructible");

  // array<int,3> / array<int,0>：1/1/1/1/0/1/1（聚合、literal）。
  static_assert(::std::is_trivial<cxx14::array<int, 3> >::value,
                "array<int,3> trivial (GCC 6.4)");
  static_assert(::std::is_trivially_copyable<cxx14::array<int, 3> >::value,
                "array<int,3> trivially copyable");
  static_assert(::std::is_standard_layout<cxx14::array<int, 3> >::value,
                "array<int,3> standard-layout");
  static_assert(::std::is_literal_type<cxx14::array<int, 3> >::value,
                "array<int,3> literal");
  static_assert(!::std::is_empty<cxx14::array<int, 3> >::value,
                "array<int,3> not empty");
  static_assert(::std::is_default_constructible<cxx14::array<int, 3> >::value,
                "array<int,3> default-constructible");
  static_assert(::std::is_trivial<cxx14::array<int, 0> >::value,
                "array<int,0> trivial (GCC 6.4)");
  static_assert(::std::is_literal_type<cxx14::array<int, 0> >::value,
                "array<int,0> literal");
  static_assert(::std::is_standard_layout<cxx14::array<int, 0> >::value,
                "array<int,0> standard-layout");

  // vector<bool>：0/0/1/0/0/1/1；位迭代器 0/1/1/0/0/1/1（literal=0 见 #139）。
  static_assert(!::std::is_trivial<CxxVecBool>::value, "vector<bool> not trivial");
  static_assert(!::std::is_trivially_copyable<CxxVecBool>::value,
                "vector<bool> not trivially copyable");
  static_assert(::std::is_standard_layout<CxxVecBool>::value,
                "vector<bool> standard-layout (GCC 6.4)");
  static_assert(!::std::is_literal_type<CxxVecBool>::value,
                "vector<bool> not literal");
  static_assert(::std::is_default_constructible<CxxVecBool>::value,
                "vector<bool> default-constructible");
  static_assert(::std::is_copy_constructible<CxxVecBool>::value,
                "vector<bool> copy-constructible");
  static_assert(::std::is_trivially_copyable<CxxVecBool::iterator>::value,
                "vector<bool>::iterator trivially copyable (GCC 6.4)");
  static_assert(::std::is_trivially_copyable<CxxVecBool::const_iterator>::value,
                "vector<bool>::const_iterator trivially copyable (GCC 6.4)");

  // 运行期烟测：上述类型均可用（属性断言之外的可构造/可遍历证据）。
  CxxVec __v(3, 7);
  EXPECT_EQ(__v.size(), static_cast<std::size_t>(3));
  CxxDeque __d;
  __d.push_back(1);
  __d.push_back(2);
  EXPECT_EQ(__d.front(), 1);
  __d.pop_front();
  EXPECT_EQ(__d.front(), 2);
  CxxList __l;
  __l.push_back(5);
  __l.push_back(6);
  EXPECT_EQ(__l.size(), static_cast<std::size_t>(2));
  CxxForwardList __fl;
  __fl.push_front(9);
  __fl.push_front(8);
  EXPECT_EQ(*__fl.begin(), 8);
  cxx14::array<int, 3> __a = {{1, 2, 3}};
  EXPECT_EQ(cxx14::get<2>(__a), 3);
  CxxVecBool __vb(4, true);
  EXPECT_EQ(__vb.size(), static_cast<std::size_t>(4));
  EXPECT_TRUE(__vb[0]);
  EXPECT_TRUE(__vb[3]);
  EXPECT_EQ(sizeof(__a), 3 * sizeof(int));
}

// A（associative #48）：关联/无序/适配器容器类型属性表与 GCC 6.4 一致
// （0/0/1/0/0/1/1 全表），默认比较器别名为 cxx14::less<int>（1.1.9 P0-3 后续）。
// B 注记（#49）：此表 `standard_layout=1` 与 GCC 6.4 一致，而宿主 libstdc++ 15
// 的 map/set/unordered_* 为 0——锁 GCC 6.4，不随宿主漂移。
// CONTRACT: container-associative:48
// CONTRACT: container-associative:49
TEST(ContainerCxx14TypeAttrs, AssociativeAndAdaptorTypeAttributesMatchGcc64Baseline)
{
  typedef cxx14::multimap<int, int> CxxMultiMap;
  typedef cxx14::set<int> CxxSet;
  typedef cxx14::multiset<int> CxxMultiSet;
  typedef cxx14::unordered_map<int, int> CxxUMap;
  typedef cxx14::unordered_multimap<int, int> CxxUMultiMap;
  typedef cxx14::unordered_set<int> CxxUSet;
  typedef cxx14::unordered_multiset<int> CxxUMultiSet;
  typedef cxx14::queue<int> CxxQueue;
  typedef cxx14::stack<int> CxxStack;
  typedef cxx14::priority_queue<int> CxxPQ;

  static_assert(!::std::is_trivial<cxx14::map<int, int> >::value,
                "map not trivial");
  static_assert(!::std::is_trivially_copyable<cxx14::map<int, int> >::value,
                "map not trivially copyable");
  static_assert(::std::is_standard_layout<cxx14::map<int, int> >::value,
                "map standard-layout (GCC 6.4; host std15 differs, #49)");
  static_assert(!::std::is_literal_type<cxx14::map<int, int> >::value,
                "map not literal");
  static_assert(!::std::is_empty<cxx14::map<int, int> >::value, "map not empty");
  static_assert(::std::is_default_constructible<cxx14::map<int, int> >::value,
                "map default-constructible");
  static_assert(::std::is_copy_constructible<cxx14::map<int, int> >::value,
                "map copy-constructible");

  static_assert(!::std::is_trivial<CxxMultiMap>::value, "multimap not trivial");
  static_assert(::std::is_standard_layout<CxxMultiMap>::value,
                "multimap standard-layout (GCC 6.4)");
  static_assert(!::std::is_literal_type<CxxMultiMap>::value,
                "multimap not literal");
  static_assert(::std::is_copy_constructible<CxxMultiMap>::value,
                "multimap copy-constructible");

  static_assert(!::std::is_trivial<CxxSet>::value, "set not trivial");
  static_assert(::std::is_standard_layout<CxxSet>::value,
                "set standard-layout (GCC 6.4)");
  static_assert(!::std::is_literal_type<CxxSet>::value, "set not literal");
  static_assert(::std::is_default_constructible<CxxSet>::value,
                "set default-constructible");

  static_assert(!::std::is_trivial<CxxMultiSet>::value, "multiset not trivial");
  static_assert(::std::is_standard_layout<CxxMultiSet>::value,
                "multiset standard-layout (GCC 6.4)");
  static_assert(!::std::is_literal_type<CxxMultiSet>::value,
                "multiset not literal");

  static_assert(!::std::is_trivial<CxxUMap>::value, "unordered_map not trivial");
  static_assert(!::std::is_trivially_copyable<CxxUMap>::value,
                "unordered_map not trivially copyable");
  static_assert(::std::is_standard_layout<CxxUMap>::value,
                "unordered_map standard-layout (GCC 6.4; host std15 differs)");
  static_assert(!::std::is_literal_type<CxxUMap>::value,
                "unordered_map not literal");
  static_assert(!::std::is_empty<CxxUMap>::value, "unordered_map not empty");
  static_assert(::std::is_default_constructible<CxxUMap>::value,
                "unordered_map default-constructible");
  static_assert(::std::is_copy_constructible<CxxUMap>::value,
                "unordered_map copy-constructible");

  static_assert(::std::is_standard_layout<CxxUMultiMap>::value,
                "unordered_multimap standard-layout (GCC 6.4)");
  static_assert(::std::is_standard_layout<CxxUSet>::value,
                "unordered_set standard-layout (GCC 6.4)");
  static_assert(::std::is_standard_layout<CxxUMultiSet>::value,
                "unordered_multiset standard-layout (GCC 6.4)");
  static_assert(!::std::is_literal_type<CxxUSet>::value,
                "unordered_set not literal");

  // 适配器：queue/stack/pq 在 GCC 6.4 均为 0/0/1/0/0/1/1（沿底层容器属性）。
  static_assert(!::std::is_trivial<CxxQueue>::value, "queue not trivial");
  static_assert(!::std::is_trivially_copyable<CxxQueue>::value,
                "queue not trivially copyable");
  static_assert(::std::is_standard_layout<CxxQueue>::value,
                "queue standard-layout (GCC 6.4)");
  static_assert(!::std::is_literal_type<CxxQueue>::value, "queue not literal");
  static_assert(!::std::is_empty<CxxQueue>::value, "queue not empty");
  static_assert(::std::is_default_constructible<CxxQueue>::value,
                "queue default-constructible");
  static_assert(::std::is_copy_constructible<CxxQueue>::value,
                "queue copy-constructible");

  static_assert(!::std::is_trivial<CxxStack>::value, "stack not trivial");
  static_assert(!::std::is_trivially_copyable<CxxStack>::value,
                "stack not trivially copyable");
  static_assert(::std::is_standard_layout<CxxStack>::value,
                "stack standard-layout (GCC 6.4)");
  static_assert(!::std::is_literal_type<CxxStack>::value, "stack not literal");
  static_assert(::std::is_copy_constructible<CxxStack>::value,
                "stack copy-constructible");

  static_assert(!::std::is_trivial<CxxPQ>::value, "priority_queue not trivial");
  static_assert(!::std::is_trivially_copyable<CxxPQ>::value,
                "priority_queue not trivially copyable");
  static_assert(::std::is_standard_layout<CxxPQ>::value,
                "priority_queue standard-layout (GCC 6.4)");
  static_assert(!::std::is_literal_type<CxxPQ>::value,
                "priority_queue not literal");
  static_assert(!::std::is_empty<CxxPQ>::value, "priority_queue not empty");
  static_assert(::std::is_default_constructible<CxxPQ>::value,
                "priority_queue default-constructible");
  static_assert(::std::is_copy_constructible<CxxPQ>::value,
                "priority_queue copy-constructible");

  // 默认比较器别名（1.1.9 P0-3 后续）：map/multimap/set/multiset 默认 key_compare
  // 与 priority_queue 默认 value_compare 为 cxx14::less<int> 同一类型。
  static_assert(::std::is_same<cxx14::map<int, int>::key_compare,
                               cxx14::less<int> >::value,
                "map default key_compare is cxx14::less<int>");
  static_assert(::std::is_same<CxxMultiMap::key_compare,
                               cxx14::less<int> >::value,
                "multimap default key_compare is cxx14::less<int>");
  static_assert(::std::is_same<CxxSet::key_compare,
                               cxx14::less<int> >::value,
                "set default key_compare is cxx14::less<int>");
  static_assert(::std::is_same<CxxMultiSet::key_compare,
                               cxx14::less<int> >::value,
                "multiset default key_compare is cxx14::less<int>");
  static_assert(::std::is_same<CxxPQ::value_compare,
                               cxx14::less<int> >::value,
                "priority_queue default value_compare is cxx14::less<int>");
  static_assert(::std::is_same<cxx14::map<int, int, cxx14::less<> >::key_compare,
                               cxx14::less<> >::value,
                "map key_compare is transparent less<> when requested");
  static_assert(::std::is_same<CxxPQ::container_type,
                               cxx14::vector<int> >::value,
                "priority_queue default container_type is cxx14::vector<int>");

  // 运行期烟测：默认比较器与 ::std 行为一致。
  cxx14::map<int, int> __m;
  __m[2] = 20;
  __m[1] = 10;
  EXPECT_EQ(__m.begin()->first, 1);
  CxxSet __s;
  __s.insert(2);
  __s.insert(1);
  EXPECT_EQ(*__s.begin(), 1);
  cxx14::unordered_set<int> __us;
  __us.insert(3);
  __us.insert(4);
  EXPECT_EQ(__us.size(), static_cast<std::size_t>(2));
  CxxQueue __q;
  __q.push(1);
  __q.push(2);
  EXPECT_EQ(__q.front(), 1);
  EXPECT_EQ(__q.back(), 2);
  CxxStack __st;
  __st.push(1);
  __st.push(2);
  EXPECT_EQ(__st.top(), 2);
  CxxPQ __pq;
  __pq.push(3);
  __pq.push(1);
  __pq.push(2);
  EXPECT_EQ(__pq.top(), 3);
  EXPECT_EQ(__pq.size(), static_cast<std::size_t>(3));
}

// B（associative #50）：无序容器 `local_iterator`/`const_local_iterator` 的
// `is_trivially_copyable` 为实现定义边界：本库 `_Hashtable_traits<true,…>`
// 固定 cache=true → `_Local_iterator_base<true>` 成员均默认 → tc=1；GCC 6.4
// 对 `std::hash<int>` 走 `__cache_default=false` → `<false>` 带用户拷贝/赋值/
// 析构 → tc=0（宿主 libstdc++ 15 亦 0）。该属性非 C++14 [iterator.requirements]
// 强制；改 cache 会牵动节点布局与既有设计，登记 B 不修。其余标准布局/默认构造/
// 拷贝/桶内遍历语义与 GCC 6.4 一致。
// CONTRACT: container-associative:50
TEST(ContainerCxx14TypeAttrs, UnorderedLocalIteratorTriviallyCopyableBoundary)
{
  typedef cxx14::unordered_set<int> CxxUSet;
  typedef cxx14::unordered_multiset<int> CxxUMultiSet;
  typedef cxx14::unordered_map<int, int> CxxUMap;

  static_assert(::std::is_trivially_copyable<CxxUSet::local_iterator>::value,
                "cxx14 local_iterator trivially copyable (B: GCC 6.4 is not)");
  static_assert(
    ::std::is_trivially_copyable<CxxUSet::const_local_iterator>::value,
    "cxx14 const_local_iterator trivially copyable (B)");
  static_assert(
    ::std::is_trivially_copyable<CxxUMultiSet::local_iterator>::value,
    "cxx14 multiset local_iterator trivially copyable (B)");
  static_assert(::std::is_trivially_copyable<CxxUMap::local_iterator>::value,
                "cxx14 map local_iterator trivially copyable (B)");

  // 与 GCC 6.4 一致的部分：标准布局、可默认构造、可拷贝/赋值。
  static_assert(::std::is_standard_layout<CxxUSet::local_iterator>::value,
                "local_iterator standard-layout (GCC 6.4 matches)");
  static_assert(::std::is_default_constructible<CxxUSet::local_iterator>::value,
                "local_iterator default-constructible (GCC 6.4 matches)");
  static_assert(::std::is_copy_constructible<CxxUSet::local_iterator>::value,
                "local_iterator copy-constructible (GCC 6.4 matches)");
  static_assert(::std::is_copy_assignable<CxxUSet::local_iterator>::value,
                "local_iterator copy-assignable (GCC 6.4 matches)");

  // 运行期：桶内遍历/递增/解引用语义不受平凡性差异影响。
  CxxUSet __us;
  __us.insert(1);
  __us.insert(17);
  __us.insert(33);
  const CxxUSet::size_type __bkt = __us.bucket_count() - 1;
  std::size_t __n = 0;
  for (CxxUSet::local_iterator __it = __us.begin(__bkt);
       __it != __us.end(__bkt); ++__it)
    {
      static_cast<void>(*__it);
      ++__n;
    }
  EXPECT_EQ(__n, static_cast<std::size_t>(__us.bucket_size(__bkt)));
  EXPECT_EQ(__us.size(), static_cast<std::size_t>(3));

  CxxUMap __um;
  __um[5] = 50;
  const CxxUMap::size_type __mbkt = __um.bucket(5);
  CxxUMap::local_iterator __mit = __um.begin(__mbkt);
  CxxUMap::const_local_iterator __cit = __mit;
  EXPECT_TRUE(__mit != __um.end(__mbkt));
  EXPECT_EQ(__cit->first, 5);
  EXPECT_EQ(__cit->second, 50);
  ++__cit;
  EXPECT_TRUE(__cit == __um.end(__mbkt));
}

// B（sequences #139）：`list<int>` 的 `is_standard_layout` 为实现定义边界——
// GCC 6.4 CXX11 ABI 节点带数据（`_List_node<size_t>`，派生→非 SL、24B），
// 本库节点基类 `_List_node_base` 仅两指针（16B）→ SL=1。不修（改布局会破坏
// 既有 ABI/EBO 与节点基类复用）；测试锁定当前值并在契约登记。
// CONTRACT: container-sequences:139
TEST(ContainerCxx14TypeAttrs, ListStandardLayoutBoundaryIsImplementationDefined)
{
  static_assert(::std::is_standard_layout<CxxList>::value,
                "cxx14 list<int> standard-layout (B: GCC 6.4 CXX11 ABI is not)");
  static_assert(::std::is_standard_layout<CxxForwardList>::value,
                "cxx14 forward_list<int> standard-layout (GCC 6.4 matches)");

  // 布局证据：当前节点基类仅两指针（64 位 16B）；GCC 6.4 CXX11 ABI 为 24B。
  EXPECT_EQ(sizeof(CxxList), static_cast<std::size_t>(2) * sizeof(void *));
  EXPECT_TRUE(sizeof(CxxList) < sizeof(StdList));

  // 标准可观察语义不因布局差异改变：双向遍历、size、splice、reverse 正常。
  CxxList __l;
  __l.push_back(1);
  __l.push_back(2);
  __l.push_back(3);
  EXPECT_EQ(__l.size(), static_cast<std::size_t>(3));
  CxxList __other;
  __other.push_back(9);
  __l.splice(__l.begin(), __other);
  EXPECT_EQ(__l.size(), static_cast<std::size_t>(4));
  EXPECT_EQ(*__l.begin(), 9);
  __l.reverse();
  EXPECT_EQ(*__l.begin(), 3);
  // 逆序后（3,2,1,9）rbegin 指向末尾元素 9。
  CxxList::reverse_iterator __ri = __l.rbegin();
  EXPECT_EQ(*__ri, 9);
  ++__ri;
  EXPECT_EQ(*__ri, 1);
}
