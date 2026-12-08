/* ===========================================================================
 * container 关联/无序/adapters 半区 · 公开接口签名级一致性探针（v8.3）
 *
 * 把 docs/test-contract/container-associative.md §1 的每条 A/B 契约行变成
 * 「可编译的精确签名检查 + 真实调用」。门禁：
 * tools/conformance_guard.py --module container；
 * 标记 `// CONFORMANCE-ROW: container-associative:<行号>`，每块至少一个宏；
 * 探针文件禁止条件编译；签名从契约表（标准承诺）推导。
 * =========================================================================== */

#include <cxx14/container/container.hpp>
#include <cxx14/typeindex/typeindex.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>

#include "api_probe/conformance.hpp"

namespace
{

typedef cxx14::map<int, int> M;
typedef cxx14::multimap<int, int> MM;
typedef cxx14::set<int> S;
typedef cxx14::multiset<int> MS;
typedef cxx14::pair<const int, int> MVal;
typedef MVal& MRef;
typedef const MVal& MConstRef;
typedef cxx14::pair<M::iterator, bool> MInsRet;

typedef cxx14::unordered_map<int, int> UM;
typedef cxx14::unordered_multimap<int, int> UMM;
typedef cxx14::unordered_set<int> US;
typedef cxx14::unordered_multiset<int> UMS;
typedef cxx14::pair<const int, int> UMVal;
typedef cxx14::pair<UM::iterator, bool> UMInsRet;

// 0~8 元定长 emplace 的实参组合辅助类型（与序列探针 Many 同构）。
struct ManyA
{
  int v;
  ManyA() : v(0) {}
  explicit ManyA(const int& x) : v(x) {}
  ManyA(const int& x1, const int& x2) : v(x1 + x2) {}
  ManyA(const int& x1, const int& x2, const int& x3) : v(x1 + x2 + x3) {}
  ManyA(const int& x1, const int& x2, const int& x3, const int& x4)
      : v(x1 + x2 + x3 + x4) {}
  ManyA(const int& x1, const int& x2, const int& x3, const int& x4,
        const int& x5) : v(x1 + x2 + x3 + x4 + x5) {}
  ManyA(const int& x1, const int& x2, const int& x3, const int& x4,
        const int& x5, const int& x6) : v(x1 + x2 + x3 + x4 + x5 + x6) {}
  ManyA(const int& x1, const int& x2, const int& x3, const int& x4,
        const int& x5, const int& x6, const int& x7)
      : v(x1 + x2 + x3 + x4 + x5 + x6 + x7) {}
  ManyA(const int& x1, const int& x2, const int& x3, const int& x4,
        const int& x5, const int& x6, const int& x7, const int& x8)
      : v(x1 + x2 + x3 + x4 + x5 + x6 + x7 + x8) {}
};
bool operator<(const ManyA& a, const ManyA& b) { return a.v < b.v; }
typedef cxx14::set<ManyA> SM;

// 透明比较器（row 7 的 B 类透明重载入口）。
struct TLess
{
  typedef void is_transparent;
  bool operator()(const int& a, const int& b) const { return a < b; }
  bool operator()(const int& a, const long& b) const { return (long)a < b; }
  bool operator()(const long& a, const int& b) const { return a < (long)b; }
  bool operator()(const long& a, const long& b) const { return a < b; }
};
typedef cxx14::map<int, int, TLess> MT;

} // namespace

// ===========================================================================
// 1.1 有序关联容器（rows 1-11）
// ===========================================================================

// CONFORMANCE-ROW: container-associative:1
// 比较运算符探针辅助（MSVC 兼容）：`&cxx14::operator==<int>` 会匹配到
// move_iterator/reverse_iterator 的自由比较模板（1 个类型模板参数），MSVC 对其
// 参数类型 move_iterator<int> 急切实例化类体（iterator_traits<int>）而报错。
// 改为「具体容器类型的 helper 模板」锁定：表达式 a==b 可编译且结果为 bool。
namespace
{
template <class _C> bool conf_eq(const _C& __a, const _C& __b) { return __a == __b; }
template <class _C> bool conf_ne(const _C& __a, const _C& __b) { return __a != __b; }
template <class _C> bool conf_lt(const _C& __a, const _C& __b) { return __a < __b; }
template <class _C> bool conf_le(const _C& __a, const _C& __b) { return __a <= __b; }
template <class _C> bool conf_gt(const _C& __a, const _C& __b) { return __a > __b; }
template <class _C> bool conf_ge(const _C& __a, const _C& __b) { return __a >= __b; }
} // namespace

TEST(ApiConfAssoc, Row01_Aliases)
{
  CXX14_CONFORMANCE_TYPE(M);
  CXX14_CONFORMANCE_SAME(M::key_type, int);
  CXX14_CONFORMANCE_SAME(M::mapped_type, int);
  CXX14_CONFORMANCE_SAME(M::value_type, MVal);
  CXX14_CONFORMANCE_TYPE(M::key_compare);
  CXX14_CONFORMANCE_TYPE(M::value_compare);
  CXX14_CONFORMANCE_TYPE(M::allocator_type);
  CXX14_CONFORMANCE_TYPE(M::iterator);
  CXX14_CONFORMANCE_TYPE(M::const_iterator);
  CXX14_CONFORMANCE_TYPE(M::reverse_iterator);
  CXX14_CONFORMANCE_TYPE(M::const_reverse_iterator);
  CXX14_CONFORMANCE_SAME(M::size_type, std::size_t);
  CXX14_CONFORMANCE_SAME(M::difference_type, std::ptrdiff_t);
  CXX14_CONFORMANCE_SAME(M::reference, MRef);
  CXX14_CONFORMANCE_SAME(M::const_reference, MConstRef);
  CXX14_CONFORMANCE_TYPE(S);
  CXX14_CONFORMANCE_SAME(S::value_type, int);
  CXX14_CONFORMANCE_SAME(S::key_type, int);
  CXX14_CONFORMANCE_TYPE(S::value_compare);
  CXX14_CONFORMANCE_TYPE(MM);
  CXX14_CONFORMANCE_TYPE(MS);
  M m;
  m.insert(cxx14::make_pair(1, 2));
  M::iterator i = m.begin();
  M::const_iterator ci = i;
  (void)ci;
  EXPECT_EQ(2, m.begin()->second);
}

// CONFORMANCE-ROW: container-associative:2
TEST(ApiConfAssoc, Row02_ConstructorFamily)
{
  M::key_compare cmp;
  M::allocator_type a;
  M::value_type v1(1, 1);
  M::value_type v2(2, 2);
  const M::value_type vals[2] = {v1, v2};
  M m0;
  M m1(cmp);
  M m2(cmp, a);
  M m3(a);
  M m4(&vals[0], &vals[2]);
  M m5(&vals[0], &vals[2], cmp);
  M m6(&vals[0], &vals[2], cmp, a);
  M m7(m4);
  M m8(m4, a);
  M m9(cxx14::move(m7));
  M m10(cxx14::move(m8), a);
  EXPECT_EQ(2u, m4.size());
  EXPECT_EQ(2u, m9.size());
  CXX14_CONFORMANCE_TYPE(M);   // 空实参 CTOR 宏会 vexing parse；默认构造由 m0 真实调用锁定
  CXX14_CONFORMANCE_CTOR(M, (cmp));
  CXX14_CONFORMANCE_CTOR(M, (cmp, a));
  CXX14_CONFORMANCE_CTOR(M, (&vals[0], &vals[2]));
  CXX14_CONFORMANCE_CTOR(M, (m4));
  CXX14_CONFORMANCE_CTOR(M, (m4, a));
  CXX14_CONFORMANCE_CTOR(M, (cxx14::move(m5)));
  // set/multiset/multimap 同族构造（契约行覆盖全四容器）
  S s0;
  S s1(cmp);
  S s2(cmp, a);
  S s3(a);
  const int svals[2] = {1, 2};
  S s4(svals, svals + 2);
  S s5(svals, svals + 2, cmp);
  S s6(svals, svals + 2, cmp, a);
  S s7(s4);
  S s8(s4, a);
  S s9(cxx14::move(s7));
  S s10(cxx14::move(s8), a);
  EXPECT_EQ(2u, s4.size());
  EXPECT_EQ(2u, s9.size());
  (void)m0; (void)m1; (void)m2; (void)m3; (void)m5; (void)m6; (void)m10;
  (void)s0; (void)s1; (void)s2; (void)s3; (void)s5; (void)s6; (void)s10;
}

// CONFORMANCE-ROW: container-associative:3
TEST(ApiConfAssoc, Row03_Assignment)
{
  CXX14_CONFORMANCE_MEMBER(M, M&, operator=, (const M&));
  CXX14_CONFORMANCE_MEMBER(M, M&, operator=, (const cxx14::tag<M>&));
  M a;
  a.insert(cxx14::make_pair(1, 1));
  M b;
  b.insert(cxx14::make_pair(2, 2));
  M& r = (b = a);
  EXPECT_EQ(&b, &r);
  EXPECT_EQ(1u, b.size());
  M c;
  c.insert(cxx14::make_pair(3, 3));
  b = cxx14::move(c);
  EXPECT_EQ(1u, b.size());
  M &bself = b;              // 经引用做自赋值（避免 -Wself-assign-overloaded）
  b = bself;                 // 自拷贝赋值
  b = cxx14::move(bself);    // 自 tag 赋值
  EXPECT_EQ(1u, b.size());
}

// CONFORMANCE-ROW: container-associative:4
TEST(ApiConfAssoc, Row04_Iterators)
{
  CXX14_CONFORMANCE_MEMBER(M, M::iterator, begin, ());
  CXX14_CONFORMANCE_MEMBER(M, M::const_iterator, begin, () const);
  CXX14_CONFORMANCE_MEMBER(M, M::const_iterator, cbegin, () const);
  CXX14_CONFORMANCE_MEMBER(M, M::iterator, end, ());
  CXX14_CONFORMANCE_MEMBER(M, M::const_iterator, end, () const);
  CXX14_CONFORMANCE_MEMBER(M, M::const_iterator, cend, () const);
  CXX14_CONFORMANCE_MEMBER(M, M::reverse_iterator, rbegin, ());
  CXX14_CONFORMANCE_MEMBER(M, M::const_reverse_iterator, rbegin, () const);
  CXX14_CONFORMANCE_MEMBER(M, M::const_reverse_iterator, crbegin, () const);
  CXX14_CONFORMANCE_MEMBER(M, M::reverse_iterator, rend, ());
  CXX14_CONFORMANCE_MEMBER(M, M::const_reverse_iterator, rend, () const);
  CXX14_CONFORMANCE_MEMBER(M, M::const_reverse_iterator, crend, () const);
  M m;
  m.insert(cxx14::make_pair(2, 2));
  m.insert(cxx14::make_pair(1, 1));
  const M& cm = m;
  std::size_t n = 0;
  for (M::iterator i = m.begin(); i != m.end(); ++i) { ++n; }
  for (M::const_iterator i = cm.cbegin(); i != cm.cend(); ++i) { ++n; }
  for (M::reverse_iterator i = m.rbegin(); i != m.rend(); ++i) { ++n; }
  for (M::const_reverse_iterator i = cm.crbegin(); i != cm.crend(); ++i) { ++n; }
  EXPECT_EQ(8u, n);
  EXPECT_EQ(1, m.begin()->first);
}

// CONFORMANCE-ROW: container-associative:5
TEST(ApiConfAssoc, Row05_Capacity)
{
  CXX14_CONFORMANCE_MEMBER(M, bool, empty, () const);
  CXX14_CONFORMANCE_MEMBER(M, M::size_type, size, () const);
  CXX14_CONFORMANCE_MEMBER(M, M::size_type, max_size, () const);
  M m;
  EXPECT_TRUE(m.empty());
  m.insert(cxx14::make_pair(1, 1));
  EXPECT_EQ(1u, m.size());
  EXPECT_GE(m.max_size(), m.size());
}

// CONFORMANCE-ROW: container-associative:6
TEST(ApiConfAssoc, Row06_Modifiers)
{
  CXX14_CONFORMANCE_MEMBER(M, void, clear, ());
  CXX14_CONFORMANCE_MEMBER(M, MInsRet, insert, (const M::value_type&));
  CXX14_CONFORMANCE_MEMBER(M, M::iterator, insert, (M::const_iterator, const M::value_type&));
  CXX14_CONFORMANCE_MEMBER(M, void, insert, (M::const_iterator, M::const_iterator));
  CXX14_CONFORMANCE_MEMBER(M, M::iterator, erase, (M::const_iterator));
  CXX14_CONFORMANCE_MEMBER(M, M::iterator, erase, (M::const_iterator, M::const_iterator));
  CXX14_CONFORMANCE_MEMBER(M, M::size_type, erase, (const M::key_type&));
  CXX14_CONFORMANCE_MEMBER(M, void, swap, (M&));
  M m;
  m.clear();
  cxx14::pair<M::iterator, bool> r = m.insert(M::value_type(1, 1));
  EXPECT_TRUE(r.second);
  M::iterator hint = m.begin();
  M::iterator ih = m.insert(hint, M::value_type(2, 2));
  EXPECT_EQ(2, ih->first);
  m.emplace(3, 3);
  m.emplace(cxx14::make_pair(4, 4));
  m.emplace_hint(hint, 5, 5);
  m.insert(m.begin(), m.end());
  M tmp;
  tmp.insert(M::value_type(9, 9));
  m.swap(tmp);
  EXPECT_EQ(1u, m.size());
  M::size_type erased = m.erase(9);
  EXPECT_EQ(1u, erased);
  m.insert(M::value_type(10, 10));
  m.erase(m.begin());
  m.erase(m.begin(), m.end());
  EXPECT_TRUE(m.empty());
}

// CONFORMANCE-ROW: container-associative:7
TEST(ApiConfAssoc, Row07_Lookup)
{
  CXX14_CONFORMANCE_MEMBER(M, M::size_type, count, (const M::key_type&) const);
  CXX14_CONFORMANCE_MEMBER(M, M::iterator, find, (const M::key_type&));
  CXX14_CONFORMANCE_MEMBER(M, M::const_iterator, find, (const M::key_type&) const);
  CXX14_CONFORMANCE_MEMBER(M, M::iterator, lower_bound, (const M::key_type&));
  CXX14_CONFORMANCE_MEMBER(M, M::const_iterator, lower_bound, (const M::key_type&) const);
  CXX14_CONFORMANCE_MEMBER(M, M::iterator, upper_bound, (const M::key_type&));
  CXX14_CONFORMANCE_MEMBER(M, M::const_iterator, upper_bound, (const M::key_type&) const);
  CXX14_CONFORMANCE_TYPE(M::key_type);
  M m;
  m.insert(cxx14::make_pair(1, 1));
  m.insert(cxx14::make_pair(3, 3));
  const M& cm = m;
  EXPECT_EQ(1u, cm.count(1));
  EXPECT_TRUE(m.find(3) != m.end());
  EXPECT_TRUE(cm.find(2) == cm.end());
  EXPECT_EQ(3, m.lower_bound(2)->first);
  EXPECT_EQ(3, cm.lower_bound(2)->first);
  EXPECT_EQ(3, m.upper_bound(1)->first);   // 第一个 > 1 的键
  EXPECT_EQ(3, cm.upper_bound(1)->first);
  // 透明重载（B 类）：用 long 实参直接查 int 键，不产生临时 int。
  MT mt;
  mt.insert(cxx14::make_pair(1, 1));
  CXX14_CONFORMANCE_MEMBER_T(MT, MT::iterator, find, <long>, (const long&));
  CXX14_CONFORMANCE_MEMBER_T(MT, MT::size_type, count, <long>, (const long&) const);
  EXPECT_TRUE(mt.find(1L) != mt.end());
  EXPECT_EQ(1u, mt.count(1L));
}

// CONFORMANCE-ROW: container-associative:8
TEST(ApiConfAssoc, Row08_Observers)
{
  CXX14_CONFORMANCE_MEMBER(M, M::key_compare, key_comp, () const);
  CXX14_CONFORMANCE_MEMBER(M, M::value_compare, value_comp, () const);
  M m;
  M::key_compare kc = m.key_comp();
  M::value_compare vc = m.value_comp();
  EXPECT_TRUE(kc(1, 2));
  EXPECT_FALSE(kc(2, 1));
  EXPECT_TRUE(vc(M::value_type(1, 0), M::value_type(2, 0)));
}

// CONFORMANCE-ROW: container-associative:9
TEST(ApiConfAssoc, Row09_MapSpecific)
{
  CXX14_CONFORMANCE_MEMBER(M, M::mapped_type&, at, (const M::key_type&));
  CXX14_CONFORMANCE_MEMBER(M, const M::mapped_type&, at, (const M::key_type&) const);
  CXX14_CONFORMANCE_MEMBER(M, M::mapped_type&, operator[], (const M::key_type&));
  CXX14_CONFORMANCE_MEMBER(M, M::mapped_type&, operator[], (const cxx14::tag<M::key_type>&));
  M m;
  m[1] = 10;
  EXPECT_EQ(10, m.at(1));
  int key = 2;
  m[cxx14::move(key)] = 20;
  EXPECT_EQ(20, m.at(2));
  bool threw = false;
  try { (void)m.at(3); } catch (const std::out_of_range&) { threw = true; }
  EXPECT_TRUE(threw);
}

// CONFORMANCE-ROW: container-associative:10
TEST(ApiConfAssoc, Row10_AllocatorAwareness)
{
  CXX14_CONFORMANCE_TYPE(M::allocator_type);
  CXX14_CONFORMANCE_MEMBER(M, M::allocator_type, get_allocator, () const);
  M m;
  M::allocator_type a = m.get_allocator();
  (void)a;
  m.insert(M::value_type(1, 1));      // 分配
  M copy(m);                          // 拷贝分配
  M assigned;
  assigned = m;                       // 赋值分配
  m.clear();                          // 释放节点
  m.swap(copy);
  EXPECT_EQ(1u, m.size());
  EXPECT_EQ(1u, assigned.size());
}

// CONFORMANCE-ROW: container-associative:11
TEST(ApiConfAssoc, Row11_Comparisons)
{
  CXX14_CONFORMANCE_FUNC_T(bool, conf_eq, <M>, (const M&, const M&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_ne, <M>, (const M&, const M&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_lt, <M>, (const M&, const M&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_le, <M>, (const M&, const M&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_gt, <M>, (const M&, const M&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_ge, <M>, (const M&, const M&));
  M a, b, c;
  a.insert(M::value_type(1, 1));
  b.insert(M::value_type(1, 1));
  c.insert(M::value_type(1, 2));
  EXPECT_TRUE(a == b);
  EXPECT_TRUE(a != c);
  EXPECT_TRUE(a < c);
  EXPECT_TRUE(a <= b);
  EXPECT_TRUE(c > a);
  EXPECT_TRUE(c >= a);
}

// ===========================================================================
// 1.2 无序关联容器（rows 12-26）
// ===========================================================================

// CONFORMANCE-ROW: container-associative:12
TEST(ApiConfAssoc, Row12_UnorderedAliases)
{
  CXX14_CONFORMANCE_TYPE(UM);
  CXX14_CONFORMANCE_SAME(UM::key_type, int);
  CXX14_CONFORMANCE_SAME(UM::mapped_type, int);
  CXX14_CONFORMANCE_SAME(UM::value_type, UMVal);
  CXX14_CONFORMANCE_TYPE(UM::hasher);
  CXX14_CONFORMANCE_TYPE(UM::key_equal);
  CXX14_CONFORMANCE_TYPE(UM::allocator_type);
  CXX14_CONFORMANCE_TYPE(UM::iterator);
  CXX14_CONFORMANCE_TYPE(UM::const_iterator);
  CXX14_CONFORMANCE_TYPE(UM::local_iterator);
  CXX14_CONFORMANCE_TYPE(UM::const_local_iterator);
  CXX14_CONFORMANCE_SAME(UM::size_type, std::size_t);
  CXX14_CONFORMANCE_TYPE(US);
  CXX14_CONFORMANCE_TYPE(UMM);
  CXX14_CONFORMANCE_TYPE(UMS);
  CXX14_CONFORMANCE_SAME(US::value_type, int);
}

// CONFORMANCE-ROW: container-associative:13
TEST(ApiConfAssoc, Row13_UnorderedConstructors)
{
  UM::hasher h;
  UM::key_equal eq;
  UM::allocator_type a;
  UM::value_type vals[2] = {UM::value_type(1, 1), UM::value_type(2, 2)};
  UM m0;
  UM m1(17);
  UM m2(17, h);
  UM m3(17, h, eq);
  UM m4(17, h, eq, a);
  UM m5(a);
  UM m6(&vals[0], &vals[2]);
  UM m7(&vals[0], &vals[2], 17);
  UM m8(&vals[0], &vals[2], 17, h);
  UM m9(&vals[0], &vals[2], 17, h, eq);
  UM m10(m6);
  UM m11(m6, a);
  UM m12(cxx14::move(m10));
  UM m13(cxx14::move(m11), a);
  EXPECT_EQ(2u, m6.size());
  EXPECT_EQ(2u, m12.size());
  CXX14_CONFORMANCE_CTOR(UM, (17));
  CXX14_CONFORMANCE_CTOR(UM, (17, h, eq));
  CXX14_CONFORMANCE_CTOR(UM, (17, h, eq, a));
  CXX14_CONFORMANCE_CTOR(UM, (&vals[0], &vals[2]));
  CXX14_CONFORMANCE_CTOR(UM, (m6));
  CXX14_CONFORMANCE_CTOR(UM, (m6, a));
  CXX14_CONFORMANCE_CTOR(UM, (cxx14::move(m7)));
  (void)m0; (void)m1; (void)m2; (void)m3; (void)m4; (void)m5;
  (void)m8; (void)m9; (void)m13;
}

// CONFORMANCE-ROW: container-associative:14
TEST(ApiConfAssoc, Row14_UnorderedAssignment)
{
  CXX14_CONFORMANCE_MEMBER(UM, UM&, operator=, (const UM&));
  CXX14_CONFORMANCE_MEMBER(UM, UM&, operator=, (const cxx14::tag<UM>&));
  UM a;
  a.insert(UM::value_type(1, 1));
  UM b;
  b.insert(UM::value_type(2, 2));
  UM& r = (b = a);
  EXPECT_EQ(&b, &r);
  EXPECT_EQ(1u, b.size());
  UM c;
  c.insert(UM::value_type(3, 3));
  b = cxx14::move(c);
  EXPECT_EQ(1u, b.size());
  UM &bself = b;
  b = bself;
  b = cxx14::move(bself);
  EXPECT_EQ(1u, b.size());
}

// CONFORMANCE-ROW: container-associative:15
TEST(ApiConfAssoc, Row15_UnorderedIterators)
{
  CXX14_CONFORMANCE_MEMBER(UM, UM::iterator, begin, ());
  CXX14_CONFORMANCE_MEMBER(UM, UM::const_iterator, begin, () const);
  CXX14_CONFORMANCE_MEMBER(UM, UM::const_iterator, cbegin, () const);
  CXX14_CONFORMANCE_MEMBER(UM, UM::iterator, end, ());
  CXX14_CONFORMANCE_MEMBER(UM, UM::const_iterator, end, () const);
  CXX14_CONFORMANCE_MEMBER(UM, UM::const_iterator, cend, () const);
  UM m;
  m.insert(UM::value_type(1, 1));
  const UM& cm = m;
  std::size_t n = 0;
  for (UM::iterator i = m.begin(); i != m.end(); ++i) { ++n; }
  for (UM::const_iterator i = cm.cbegin(); i != cm.cend(); ++i) { ++n; }
  EXPECT_EQ(2u, n);
}

// CONFORMANCE-ROW: container-associative:16
TEST(ApiConfAssoc, Row16_UnorderedCapacity)
{
  CXX14_CONFORMANCE_MEMBER(UM, bool, empty, () const);
  CXX14_CONFORMANCE_MEMBER(UM, UM::size_type, size, () const);
  CXX14_CONFORMANCE_MEMBER(UM, UM::size_type, max_size, () const);
  UM m;
  EXPECT_TRUE(m.empty());
  m.insert(UM::value_type(1, 1));
  EXPECT_EQ(1u, m.size());
  EXPECT_GE(m.max_size(), m.size());
}

// CONFORMANCE-ROW: container-associative:17
TEST(ApiConfAssoc, Row17_UnorderedModifiers)
{
  CXX14_CONFORMANCE_MEMBER(UM, void, clear, ());
  CXX14_CONFORMANCE_MEMBER(UM, UMInsRet, insert, (const UM::value_type&));
  CXX14_CONFORMANCE_MEMBER(UM, UM::iterator, insert, (UM::const_iterator, const UM::value_type&));
  CXX14_CONFORMANCE_MEMBER(UM, void, insert, (UM::const_iterator, UM::const_iterator));
  CXX14_CONFORMANCE_MEMBER(UM, UM::iterator, erase, (UM::const_iterator));
  CXX14_CONFORMANCE_MEMBER(UM, UM::iterator, erase, (UM::const_iterator, UM::const_iterator));
  CXX14_CONFORMANCE_MEMBER(UM, UM::size_type, erase, (const UM::key_type&));
  CXX14_CONFORMANCE_MEMBER(UM, void, swap, (UM&));
  UM m;
  m.clear();
  cxx14::pair<UM::iterator, bool> r = m.insert(UM::value_type(1, 1));
  EXPECT_TRUE(r.second);
  m.insert(m.begin(), UM::value_type(2, 2));
  m.emplace(3, 3);
  m.emplace(cxx14::make_pair(4, 4));
  m.emplace_hint(m.begin(), 5, 5);
  // 有序 set 的 0~8 元 emplace（associative 半区同族接口的元数上界）
  SM sm;
  sm.emplace();
  sm.emplace(1);
  sm.emplace(1, 2);
  sm.emplace(1, 2, 3);
  sm.emplace(1, 2, 3, 4);
  sm.emplace(1, 2, 3, 4, 5);
  sm.emplace(1, 2, 3, 4, 5, 6);
  sm.emplace(1, 2, 3, 4, 5, 6, 7);
  sm.emplace(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(9u, sm.size());   // 9 个和值互不相同（0,1,3,6,10,15,21,28,36）
  UM tmp;
  tmp.insert(UM::value_type(9, 9));
  m.swap(tmp);
  EXPECT_EQ(1u, m.size());
  EXPECT_EQ(1u, m.erase(9));
  m.insert(UM::value_type(7, 7));
  m.insert(UM::value_type(8, 8));
  m.erase(m.begin());                       // 非空单点删除
  EXPECT_EQ(1u, m.size());
  m.erase(m.begin(), m.end());              // 非空区间删除
  EXPECT_TRUE(m.empty());
}

// CONFORMANCE-ROW: container-associative:18
TEST(ApiConfAssoc, Row18_UnorderedLookup)
{
  CXX14_CONFORMANCE_MEMBER(UM, UM::size_type, count, (const UM::key_type&) const);
  CXX14_CONFORMANCE_MEMBER(UM, UM::iterator, find, (const UM::key_type&));
  CXX14_CONFORMANCE_MEMBER(UM, UM::const_iterator, find, (const UM::key_type&) const);
  UM m;
  m.insert(UM::value_type(1, 1));
  const UM& cm = m;
  EXPECT_EQ(1u, cm.count(1));
  EXPECT_TRUE(m.find(1) != m.end());
  EXPECT_TRUE(cm.find(2) == cm.end());
}

// CONFORMANCE-ROW: container-associative:19
TEST(ApiConfAssoc, Row19_Buckets)
{
  CXX14_CONFORMANCE_MEMBER(UM, UM::size_type, bucket_count, () const);
  CXX14_CONFORMANCE_MEMBER(UM, UM::size_type, max_bucket_count, () const);
  CXX14_CONFORMANCE_MEMBER(UM, UM::size_type, bucket_size, (UM::size_type) const);
  CXX14_CONFORMANCE_MEMBER(UM, UM::size_type, bucket, (const UM::key_type&) const);
  UM m(17);
  m.insert(UM::value_type(1, 1));
  m.insert(UM::value_type(2, 2));
  unsigned long total = 0;
  for (UM::size_type b = 0; b < m.bucket_count(); ++b)
    total += m.bucket_size(b);
  EXPECT_EQ(m.size(), total);
  EXPECT_LT(m.bucket(1), m.bucket_count());
  EXPECT_GE(m.max_bucket_count(), m.bucket_count());
}

// CONFORMANCE-ROW: container-associative:20
TEST(ApiConfAssoc, Row20_LocalIterators)
{
  CXX14_CONFORMANCE_MEMBER(UM, UM::local_iterator, begin, (UM::size_type));
  CXX14_CONFORMANCE_MEMBER(UM, UM::const_local_iterator, begin, (UM::size_type) const);
  CXX14_CONFORMANCE_MEMBER(UM, UM::local_iterator, end, (UM::size_type));
  CXX14_CONFORMANCE_MEMBER(UM, UM::const_local_iterator, end, (UM::size_type) const);
  CXX14_CONFORMANCE_MEMBER(UM, UM::const_local_iterator, cbegin, (UM::size_type) const);
  CXX14_CONFORMANCE_MEMBER(UM, UM::const_local_iterator, cend, (UM::size_type) const);
  UM m(17);
  m.insert(UM::value_type(1, 1));
  m.insert(UM::value_type(2, 2));
  const UM& cm = m;
  unsigned long counted = 0;
  for (UM::size_type b = 0; b < m.bucket_count(); ++b)
  {
    unsigned long local = 0;
    for (UM::local_iterator i = m.begin(b); i != m.end(b); ++i) { ++local; }
    unsigned long clocal = 0;
    for (UM::const_local_iterator i = cm.cbegin(b); i != cm.cend(b); ++i) { ++clocal; }
    EXPECT_EQ(local, clocal);
    counted += local;
  }
  EXPECT_EQ(m.size(), counted);
}

// CONFORMANCE-ROW: container-associative:21
TEST(ApiConfAssoc, Row21_HashPolicy)
{
  CXX14_CONFORMANCE_MEMBER(UM, float, load_factor, () const);
  CXX14_CONFORMANCE_MEMBER(UM, float, max_load_factor, () const);
  CXX14_CONFORMANCE_MEMBER(UM, void, max_load_factor, (float));
  CXX14_CONFORMANCE_MEMBER(UM, void, rehash, (UM::size_type));
  CXX14_CONFORMANCE_MEMBER(UM, void, reserve, (UM::size_type));
  UM m;
  m.max_load_factor(1.0f);
  EXPECT_GT(m.max_load_factor(), 0.0f);
  m.rehash(32);
  EXPECT_GE((float)m.load_factor(), 0.0f);
  m.reserve(64);
  EXPECT_GE(m.bucket_count(), (UM::size_type)1);
}

// CONFORMANCE-ROW: container-associative:22
TEST(ApiConfAssoc, Row22_IteratorValidity)
{
  CXX14_CONFORMANCE_TYPE(UM);   // 失效语义为运行期行为，类型完整 + 下方真实验证
  // rehash 后迭代器失效但引用/指针保持有效；reserve 未触发 rehash 时迭代器有效。
  UM m(17);
  m.insert(UM::value_type(1, 1));
  UM::mapped_type& ref = m.begin()->second;
  ref = 42;
  m.rehash(64);                      // 失效迭代器，但引用仍有效
  EXPECT_EQ(42, ref);
  UM::const_iterator it = m.begin();
  m.reserve(m.bucket_count());       // 不触发 rehash
  EXPECT_TRUE(it == m.begin());
}

// CONFORMANCE-ROW: container-associative:23
TEST(ApiConfAssoc, Row23_UnorderedObservers)
{
  CXX14_CONFORMANCE_MEMBER(UM, UM::hasher, hash_function, () const);
  CXX14_CONFORMANCE_MEMBER(UM, UM::key_equal, key_eq, () const);
  UM m;
  UM::hasher h = m.hash_function();
  UM::key_equal eq = m.key_eq();
  EXPECT_EQ(h(1), h(1));
  EXPECT_TRUE(eq(1, 1));
}

// CONFORMANCE-ROW: container-associative:24
TEST(ApiConfAssoc, Row24_UnorderedAllocatorAwareness)
{
  CXX14_CONFORMANCE_TYPE(UM::allocator_type);
  CXX14_CONFORMANCE_MEMBER(UM, UM::allocator_type, get_allocator, () const);
  UM m;
  UM::allocator_type a = m.get_allocator();
  (void)a;
  m.insert(UM::value_type(1, 1));
  UM copy(m);
  UM assigned;
  assigned = m;
  m.clear();
  m.swap(copy);
  EXPECT_EQ(1u, m.size());
  EXPECT_EQ(1u, assigned.size());
}

// CONFORMANCE-ROW: container-associative:25
TEST(ApiConfAssoc, Row25_UnorderedComparisons)
{
  CXX14_CONFORMANCE_FUNC_T(bool, conf_eq, <UM>, (const UM&, const UM&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_ne, <UM>, (const UM&, const UM&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_eq, <US>, (const US&, const US&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_ne, <US>, (const US&, const US&));
  UM a, b, c;
  a.insert(UM::value_type(1, 1));
  b.insert(UM::value_type(1, 1));
  c.insert(UM::value_type(1, 2));
  EXPECT_TRUE(a == b);
  EXPECT_TRUE(a != c);
  US sa, sb;
  sa.insert(1);
  sb.insert(1);
  EXPECT_TRUE(sa == sb);
}

// CONFORMANCE-ROW: container-associative:26
TEST(ApiConfAssoc, Row26_TypeIndexKey)
{
  typedef cxx14::unordered_map<cxx14::type_index, int> TIM;
  CXX14_CONFORMANCE_TYPE(TIM);
  CXX14_CONFORMANCE_MEMBER(TIM, void, swap, (TIM&));
  TIM a;
  a.insert(TIM::value_type(cxx14::type_index(typeid(int)), 1));
  TIM b;
  b.insert(TIM::value_type(cxx14::type_index(typeid(long)), 2));
  a.swap(b);
  EXPECT_EQ(1u, a.size());
  swap(a, b);              // 自由 swap（ADL）
  EXPECT_EQ(1u, b.size());
}

// ===========================================================================
// 1.3 容器适配器（rows 27-30）
// ===========================================================================

typedef cxx14::queue<int> Q;
typedef cxx14::stack<int> St;
typedef cxx14::priority_queue<int> PQ;

// CONFORMANCE-ROW: container-associative:27
TEST(ApiConfAssoc, Row27_Queue)
{
  CXX14_CONFORMANCE_TYPE(Q);
  CXX14_CONFORMANCE_SAME(Q::value_type, int);
  CXX14_CONFORMANCE_TYPE(Q::container_type);
  CXX14_CONFORMANCE_TYPE(Q::size_type);
  CXX14_CONFORMANCE_SAME(Q::reference, int&);
  CXX14_CONFORMANCE_SAME(Q::const_reference, const int&);
  Q::container_type c(3, 1);
  Q q0;
  Q q1(c);
  Q q2(q1);
  Q q3(cxx14::move(q2));
  Q& r = (q0 = q3);
  EXPECT_EQ(&q0, &r);
  q0.push(2);
  int two = 3;
  q0.push(cxx14::move(two));
  q0.emplace(4);
  q0.pop();
  EXPECT_EQ(1, q0.front());   // q0 由 q1 的 3 元素底层容器拷贝而来
  EXPECT_EQ(4, q0.back());
  EXPECT_EQ(5u, q0.size());
  EXPECT_FALSE(q0.empty());
  Q other;
  q0.swap(other);
  swap(q0, other);
  EXPECT_EQ(5u, q0.size());
  Q x, y;
  x.push(1); y.push(1);
  EXPECT_TRUE(x == y);
  EXPECT_TRUE(x <= y);
  EXPECT_TRUE(x >= y);
  EXPECT_FALSE(x != y);
  EXPECT_FALSE(x < y);
  EXPECT_FALSE(x > y);
  CXX14_CONFORMANCE_MEMBER(Q, void, push, (const int&));
  CXX14_CONFORMANCE_MEMBER(Q, void, push, (const cxx14::tag<int>&));
  CXX14_CONFORMANCE_MEMBER(Q, void, pop, ());
  CXX14_CONFORMANCE_MEMBER(Q, void, swap, (Q&));
}

// CONFORMANCE-ROW: container-associative:28
TEST(ApiConfAssoc, Row28_Stack)
{
  CXX14_CONFORMANCE_TYPE(St);
  CXX14_CONFORMANCE_SAME(St::value_type, int);
  CXX14_CONFORMANCE_TYPE(St::container_type);
  CXX14_CONFORMANCE_TYPE(St::size_type);
  CXX14_CONFORMANCE_SAME(St::reference, int&);
  CXX14_CONFORMANCE_SAME(St::const_reference, const int&);
  St::container_type c(3, 1);
  St s0;
  St s1(c);
  St s2(s1);
  St s3(cxx14::move(s2));
  St& r = (s0 = s3);
  EXPECT_EQ(&s0, &r);
  s0.push(2);
  int two = 3;
  s0.push(cxx14::move(two));
  s0.emplace(4);
  s0.pop();
  EXPECT_EQ(3, s0.top());
  EXPECT_EQ(5u, s0.size());
  EXPECT_FALSE(s0.empty());
  St other;
  s0.swap(other);
  swap(s0, other);
  EXPECT_EQ(5u, s0.size());
  St x, y;
  x.push(1); y.push(1);
  EXPECT_TRUE(x == y);
  EXPECT_TRUE(x <= y);
  EXPECT_TRUE(x >= y);
  EXPECT_FALSE(x != y);
  EXPECT_FALSE(x < y);
  EXPECT_FALSE(x > y);
  CXX14_CONFORMANCE_MEMBER(St, void, push, (const int&));
  CXX14_CONFORMANCE_MEMBER(St, void, push, (const cxx14::tag<int>&));
  CXX14_CONFORMANCE_MEMBER(St, void, pop, ());
  CXX14_CONFORMANCE_MEMBER(St, void, swap, (St&));
}

// CONFORMANCE-ROW: container-associative:29
TEST(ApiConfAssoc, Row29_PriorityQueue)
{
  CXX14_CONFORMANCE_TYPE(PQ);
  CXX14_CONFORMANCE_SAME(PQ::value_type, int);
  CXX14_CONFORMANCE_TYPE(PQ::value_compare);
  CXX14_CONFORMANCE_TYPE(PQ::container_type);
  CXX14_CONFORMANCE_TYPE(PQ::size_type);
  CXX14_CONFORMANCE_SAME(PQ::reference, int&);
  CXX14_CONFORMANCE_SAME(PQ::const_reference, const int&);
  PQ::container_type c(3, 1);
  PQ::value_compare cmp;
  PQ p0;
  PQ p1(cmp);
  PQ p2(cmp, c);
  int vals[3] = {1, 2, 3};
  PQ p3(vals, vals + 3);
  PQ p4(vals, vals + 3, cmp);
  PQ p5(p4);
  PQ p6(cxx14::move(p5));
  PQ& r = (p0 = p6);
  EXPECT_EQ(&p0, &r);
  p0.push(1);
  int two = 2;
  p0.push(cxx14::move(two));
  p0.emplace(3);
  EXPECT_EQ(3, p0.top());
  p0.pop();
  EXPECT_EQ(3, p0.top());   // 原容器中已有 3，emplace(3) 又加一个
  EXPECT_EQ(5u, p0.size());
  EXPECT_FALSE(p0.empty());
  PQ other;
  p0.swap(other);
  swap(p0, other);
  EXPECT_EQ(5u, p0.size());
  CXX14_CONFORMANCE_MEMBER(PQ, void, push, (const int&));
  CXX14_CONFORMANCE_MEMBER(PQ, void, push, (const cxx14::tag<int>&));
  CXX14_CONFORMANCE_MEMBER(PQ, void, pop, ());
  CXX14_CONFORMANCE_MEMBER(PQ, void, swap, (PQ&));
}

// CONFORMANCE-ROW: container-associative:30
TEST(ApiConfAssoc, Row30_AdapterComparisons)
{
  CXX14_CONFORMANCE_FUNC_T(bool, conf_eq, <Q>, (const Q&, const Q&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_ne, <Q>, (const Q&, const Q&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_lt, <Q>, (const Q&, const Q&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_le, <Q>, (const Q&, const Q&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_gt, <Q>, (const Q&, const Q&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_ge, <Q>, (const Q&, const Q&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_eq, <St>, (const St&, const St&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_ne, <St>, (const St&, const St&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_lt, <St>, (const St&, const St&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_le, <St>, (const St&, const St&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_gt, <St>, (const St&, const St&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_ge, <St>, (const St&, const St&));
  // queue/stack 提供六个比较运算（A 类）；priority_queue 不提供任何比较
  // （C 类，负向 neg_adapter_priority_queue_compare.cpp 证明）。
  Q q1, q2;
  q1.push(1);
  q2.push(1);
  EXPECT_TRUE(q1 == q2);
  EXPECT_TRUE(q1 != q1 ? false : true);  // 锁 != 存在且与 == 互斥
  EXPECT_TRUE(q1 <= q2);
  EXPECT_TRUE(q1 >= q2);
  EXPECT_FALSE(q1 < q2);
  EXPECT_FALSE(q1 > q2);
  St s1, s2;
  s1.push(1);
  s2.push(1);
  EXPECT_TRUE(s1 == s2);
  EXPECT_TRUE(s1 != s2 ? false : true);
  EXPECT_TRUE(s1 <= s2);
  EXPECT_TRUE(s1 >= s2);
  EXPECT_FALSE(s1 < s2);
  EXPECT_FALSE(s1 > s2);
}

// ===========================================================================
// 附加：覆盖合法但契约行未直接表达的路径（const 反向迭代、map hint 插入）
// ===========================================================================

TEST(ApiConfAssoc, Extra_ConstReverseAndHint)
{
  M m;
  m.insert(M::value_type(1, 1));
  const M& cm = m;
  EXPECT_EQ(1, cm.rend() != cm.rbegin() ? cm.rbegin()->first : 0);
  EXPECT_TRUE(cm.rend() != cm.rbegin());
  M::iterator hint = m.begin();
  M::iterator ih = m.insert(hint, M::value_type(2, 2));
  EXPECT_EQ(2, ih->first);
  M::const_iterator chint = cm.begin();
  M::iterator ih2 = m.insert(chint, M::value_type(3, 3));
  EXPECT_EQ(3, ih2->first);
  S s;
  s.insert(1);
  const S& cs = s;
  EXPECT_TRUE(cs.rend() != cs.rbegin());
  UM um;
  um.insert(UM::value_type(1, 1));
  const UM& cum = um;
  EXPECT_TRUE(cum.cbegin() != cum.cend());
  EXPECT_TRUE(cum.begin() != cum.end());
}
