/* ===========================================================================
 * container 序列半区 · 公开接口签名级一致性探针（v8.3 接口级防逃逸）
 *
 * 把 docs/test-contract/container-sequences.md §1 的每条 A/B 契约行变成
 * 「可编译的精确签名检查 + 真实调用」：
 *   - 接口不存在 / 重载缺失            → 编译失败（bug 信号）
 *   - 返回类型不符（承诺 iterator 却 void）
 *   - 参数类型 / 引用性 / 常量性不符
 *   - 类模板/别名未提供
 *
 * 门禁：tools/conformance_guard.py 要求每个 A/B 行有
 * `// CONFORMANCE-ROW: container-sequences:<行号>` 标记且标记块含宏；
 * 探针文件禁止条件编译。签名从契约表（标准承诺）推导，不照抄头文件。
 * =========================================================================== */

#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>

#include "api_probe/conformance.hpp"

namespace
{

typedef cxx14::array<int, 3> A3;
typedef cxx14::vector<int> V;
typedef cxx14::vector<bool> VB;
typedef cxx14::deque<int> D;
typedef cxx14::list<int> L;
typedef cxx14::forward_list<int> FL;

// emplace/emplace_back 的 0~8 元定长重载要求「实参组合可构造元素」；用一个
// 带 0~8 个 int 构造函数的辅助类型锁定全部元数（否则 int 无法从 (int,int) 构造）。
struct Many
{
  Many() {}
  explicit Many(const int&) {}
  Many(const int&, const int&) {}
  Many(const int&, const int&, const int&) {}
  Many(const int&, const int&, const int&, const int&) {}
  Many(const int&, const int&, const int&, const int&, const int&) {}
  Many(const int&, const int&, const int&, const int&, const int&,
       const int&) {}
  Many(const int&, const int&, const int&, const int&, const int&,
       const int&, const int&) {}
  Many(const int&, const int&, const int&, const int&, const int&,
       const int&, const int&, const int&) {}
};
typedef cxx14::vector<Many> VM;

// C++98 的移动入口是显式 tag 载体：move-only 元素类型（拷贝构造私有），
// 只能经 tag 形态插入；用于锁定契约 B 类边界（row 122）。
struct MoveOnly
{
  int v;
  explicit MoveOnly(int __x) : v(__x) {}
  MoveOnly(const cxx14::tag<MoveOnly>& __x) : v(__x.get().v) {}
  MoveOnly& operator=(const cxx14::tag<MoveOnly>& __x)
  {
    v = __x.get().v;
    return *this;
  }
private:
  MoveOnly(const MoveOnly&);
  MoveOnly& operator=(const MoveOnly&);
};

bool less_int(const int& a, const int& b) { return a < b; }
bool same_int(const int& a, const int& b) { return a == b; }
template <class T>
bool odd(const T& v) { return (v % 2) != 0; }

} // namespace

// ===========================================================================
// 1.1 array（rows 1-14）
// ===========================================================================

// CONFORMANCE-ROW: container-sequences:1
// 比较运算符探针辅助（MSVC 兼容）：`&cxx14::operator==<int>` 会匹配到
// move_iterator/reverse_iterator 的自由比较模板（1 个类型模板参数），MSVC 对
// 参数类型 move_iterator<int> 急切实例化类体（iterator_traits<int>）而报错。
// 改为「具体容器类型的 helper 模板」锁定：表达式 a==b 可编译且结果可转 bool。
namespace
{
template <class _C> bool conf_eq(const _C& __a, const _C& __b) { return __a == __b; }
template <class _C> bool conf_ne(const _C& __a, const _C& __b) { return __a != __b; }
template <class _C> bool conf_lt(const _C& __a, const _C& __b) { return __a < __b; }
template <class _C> bool conf_le(const _C& __a, const _C& __b) { return __a <= __b; }
template <class _C> bool conf_gt(const _C& __a, const _C& __b) { return __a > __b; }
template <class _C> bool conf_ge(const _C& __a, const _C& __b) { return __a >= __b; }
} // namespace

TEST(ApiConfSeq, Row01_ArrayType)
{
  CXX14_CONFORMANCE_TYPE(A3);
  A3 a = {{1, 2, 3}};
  EXPECT_EQ(3u, a.size());
}

// CONFORMANCE-ROW: container-sequences:2
TEST(ApiConfSeq, Row02_ArraySubscript)
{
  CXX14_CONFORMANCE_MEMBER(A3, int&, operator[], (A3::size_type));
  CXX14_CONFORMANCE_MEMBER(A3, const int&, operator[], (A3::size_type) const);
  A3 a = {{1, 2, 3}};
  const A3& ca = a;
  a[0] = 7;
  EXPECT_EQ(7, ca[0]);
}

// CONFORMANCE-ROW: container-sequences:3
TEST(ApiConfSeq, Row03_ArrayAt)
{
  CXX14_CONFORMANCE_MEMBER(A3, int&, at, (A3::size_type));
  CXX14_CONFORMANCE_MEMBER(A3, const int&, at, (A3::size_type) const);
  A3 a = {{1, 2, 3}};
  const A3& ca = a;
  a.at(1) = 9;
  EXPECT_EQ(9, ca.at(1));
  bool threw = false;
  try { (void)ca.at(3); } catch (const std::out_of_range&) { threw = true; }
  EXPECT_TRUE(threw);
}

// CONFORMANCE-ROW: container-sequences:4
TEST(ApiConfSeq, Row04_ArrayFrontBack)
{
  CXX14_CONFORMANCE_MEMBER(A3, int&, front, ());
  CXX14_CONFORMANCE_MEMBER(A3, const int&, front, () const);
  CXX14_CONFORMANCE_MEMBER(A3, int&, back, ());
  CXX14_CONFORMANCE_MEMBER(A3, const int&, back, () const);
  A3 a = {{1, 2, 3}};
  const A3& ca = a;
  a.front() = 4;
  a.back() = 6;
  EXPECT_EQ(4, ca.front());
  EXPECT_EQ(6, ca.back());
}

// CONFORMANCE-ROW: container-sequences:5
TEST(ApiConfSeq, Row05_ArrayData)
{
  CXX14_CONFORMANCE_MEMBER(A3, int*, data, ());
  CXX14_CONFORMANCE_MEMBER(A3, const int*, data, () const);
  A3 a = {{1, 2, 3}};
  const A3& ca = a;
  EXPECT_EQ(1, *ca.data());
  EXPECT_EQ(1, *a.data());
}

// CONFORMANCE-ROW: container-sequences:6
TEST(ApiConfSeq, Row06_ArrayBeginEnd)
{
  CXX14_CONFORMANCE_MEMBER(A3, A3::iterator, begin, ());
  CXX14_CONFORMANCE_MEMBER(A3, A3::const_iterator, begin, () const);
  CXX14_CONFORMANCE_MEMBER(A3, A3::const_iterator, cbegin, () const);
  CXX14_CONFORMANCE_MEMBER(A3, A3::iterator, end, ());
  CXX14_CONFORMANCE_MEMBER(A3, A3::const_iterator, end, () const);
  CXX14_CONFORMANCE_MEMBER(A3, A3::const_iterator, cend, () const);
  A3 a = {{1, 2, 3}};
  const A3& ca = a;
  std::size_t n = 0;
  for (A3::iterator i = a.begin(); i != a.end(); ++i) { ++n; }
  for (A3::const_iterator i = ca.cbegin(); i != ca.cend(); ++i) { ++n; }
  EXPECT_EQ(6u, n);
}

// CONFORMANCE-ROW: container-sequences:7
TEST(ApiConfSeq, Row07_ArrayReverseIterators)
{
  CXX14_CONFORMANCE_MEMBER(A3, A3::reverse_iterator, rbegin, ());
  CXX14_CONFORMANCE_MEMBER(A3, A3::const_reverse_iterator, rbegin, () const);
  CXX14_CONFORMANCE_MEMBER(A3, A3::const_reverse_iterator, crbegin, () const);
  CXX14_CONFORMANCE_MEMBER(A3, A3::reverse_iterator, rend, ());
  CXX14_CONFORMANCE_MEMBER(A3, A3::const_reverse_iterator, rend, () const);
  CXX14_CONFORMANCE_MEMBER(A3, A3::const_reverse_iterator, crend, () const);
  A3 a = {{1, 2, 3}};
  const A3& ca = a;
  EXPECT_EQ(3, *ca.rbegin());
  EXPECT_EQ(3, *ca.crbegin());
  EXPECT_EQ(1, *(ca.crend() - 1));
  EXPECT_EQ(1, *(a.rend() - 1));
}

// CONFORMANCE-ROW: container-sequences:8
TEST(ApiConfSeq, Row08_ArraySizeEmpty)
{
  CXX14_CONFORMANCE_MEMBER(A3, A3::size_type, size, () const);
  CXX14_CONFORMANCE_MEMBER(A3, A3::size_type, max_size, () const);
  CXX14_CONFORMANCE_MEMBER(A3, bool, empty, () const);
  A3 a = {{1, 2, 3}};
  EXPECT_EQ(3u, a.size());
  EXPECT_EQ(3u, a.max_size());
  EXPECT_FALSE(a.empty());
}

// CONFORMANCE-ROW: container-sequences:9
TEST(ApiConfSeq, Row09_ArrayFill)
{
  CXX14_CONFORMANCE_MEMBER(A3, void, fill, (const int&));
  A3 a = {{1, 2, 3}};
  a.fill(5);
  EXPECT_EQ(5, a[0]);
  EXPECT_EQ(5, a[2]);
}

// CONFORMANCE-ROW: container-sequences:10
TEST(ApiConfSeq, Row10_ArrayMemberSwap)
{
  CXX14_CONFORMANCE_MEMBER(A3, void, swap, (A3&));
  A3 a = {{1, 2, 3}};
  A3 b = {{4, 5, 6}};
  a.swap(b);
  EXPECT_EQ(4, a[0]);
  EXPECT_EQ(1, b[0]);
}

// CONFORMANCE-ROW: container-sequences:11
TEST(ApiConfSeq, Row11_ArrayGet)
{
  CXX14_CONFORMANCE_FUNC_T(int&, cxx14::get, <0>, (A3&));
  CXX14_CONFORMANCE_FUNC_T(const int&, cxx14::get, <0>, (const A3&));
  A3 a = {{1, 2, 3}};
  const A3& ca = a;
  cxx14::get<0>(a) = 8;
  int& r = cxx14::get<1>(a);
  const int& cr = cxx14::get<2>(ca);
  EXPECT_EQ(8, cxx14::get<0>(ca));
  EXPECT_EQ(2, r);
  EXPECT_EQ(3, cr);
}

// CONFORMANCE-ROW: container-sequences:12
TEST(ApiConfSeq, Row12_ArrayTupleProtocol)
{
  CXX14_CONFORMANCE_TYPE(cxx14::tuple_size<A3>);
  typedef cxx14::tuple_element<0, A3>::type A3E0;
  typedef cxx14::tuple_element<2, A3>::type A3E2;
  CXX14_CONFORMANCE_SAME(A3E0, int);
  CXX14_CONFORMANCE_SAME(A3E2, int);
  EXPECT_EQ(3u, (std::size_t)cxx14::tuple_size<A3>::value);
}

// CONFORMANCE-ROW: container-sequences:13
TEST(ApiConfSeq, Row13_ArrayComparisons)
{
  CXX14_CONFORMANCE_FUNC_T(bool, conf_eq, <A3>, (const A3&, const A3&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_ne, <A3>, (const A3&, const A3&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_lt, <A3>, (const A3&, const A3&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_le, <A3>, (const A3&, const A3&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_gt, <A3>, (const A3&, const A3&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_ge, <A3>, (const A3&, const A3&));
  A3 a = {{1, 2, 3}};
  A3 b = {{1, 2, 3}};
  A3 c = {{1, 2, 4}};
  EXPECT_TRUE(a == b);
  EXPECT_TRUE(a != c);
  EXPECT_TRUE(a < c);
  EXPECT_TRUE(a <= b);
  EXPECT_TRUE(c > a);
  EXPECT_TRUE(c >= a);
}

// CONFORMANCE-ROW: container-sequences:14
TEST(ApiConfSeq, Row14_ArrayFreeSwap)
{
  CXX14_CONFORMANCE_FUNC_T(void, cxx14::swap, <int>, (A3&, A3&));
  A3 a = {{1, 2, 3}};
  A3 b = {{7, 8, 9}};
  swap(a, b);
  EXPECT_EQ(7, a[0]);
  EXPECT_EQ(1, b[0]);
}

// ===========================================================================
// 1.2 vector（rows 15-52）
// ===========================================================================

typedef cxx14::tag<int> TagInt;

// CONFORMANCE-ROW: container-sequences:15
TEST(ApiConfSeq, Row15_VectorAliases)
{
  CXX14_CONFORMANCE_TYPE(V);
  CXX14_CONFORMANCE_SAME(V::value_type, int);
  CXX14_CONFORMANCE_SAME(V::allocator_type, V::allocator_type);
  CXX14_CONFORMANCE_SAME(V::reference, int&);
  CXX14_CONFORMANCE_SAME(V::const_reference, const int&);
  CXX14_CONFORMANCE_SAME(V::pointer, int*);
  CXX14_CONFORMANCE_SAME(V::const_pointer, const int*);
  typedef V::iterator VI;
  typedef V::const_iterator VCI;
  CXX14_CONFORMANCE_TYPE(VI);
  CXX14_CONFORMANCE_TYPE(VCI);
  V v(1, 1);
  VI i = v.begin();
  VCI ci = i;              // iterator -> const_iterator 单向转换
  (void)ci;
  CXX14_CONFORMANCE_SAME(V::size_type, std::size_t);
  CXX14_CONFORMANCE_SAME(V::difference_type, std::ptrdiff_t);
}

// CONFORMANCE-ROW: container-sequences:16
TEST(ApiConfSeq, Row16_VectorDefaultCtor)
{
  V v;
  EXPECT_TRUE(v.empty());
  V::allocator_type a;
  V va(a);
  EXPECT_TRUE(va.empty());
  CXX14_CONFORMANCE_TYPE(V);   // 空实参无法用 CTOR 宏（vexing parse），用类型存在 + 真实默认构造锁定
  CXX14_CONFORMANCE_CTOR(V, (a));
}

// CONFORMANCE-ROW: container-sequences:17
TEST(ApiConfSeq, Row17_VectorSizeCtors)
{
  V::allocator_type a;
  V v1(3);
  V v2(3, a);
  V v3(2, 7);
  V v4(2, 7, a);
  EXPECT_EQ(3u, v1.size());
  EXPECT_EQ(3u, v2.size());
  EXPECT_EQ(7, v3[0]);
  EXPECT_EQ(7, v4[0]);
  CXX14_CONFORMANCE_CTOR(V, (3));
  CXX14_CONFORMANCE_CTOR(V, (3, a));
  CXX14_CONFORMANCE_CTOR(V, (2, 7));
  CXX14_CONFORMANCE_CTOR(V, (2, 7, a));
}

// CONFORMANCE-ROW: container-sequences:18
TEST(ApiConfSeq, Row18_VectorRangeCtor)
{
  int data[3] = {1, 2, 3};
  V v(data, data + 3);
  V::allocator_type a;
  V v2(data, data + 3, a);
  EXPECT_EQ(3u, v.size());
  EXPECT_EQ(2, v2[1]);
  CXX14_CONFORMANCE_CTOR(V, (data, data + 3));
  CXX14_CONFORMANCE_CTOR(V, (data, data + 3, a));
}

// CONFORMANCE-ROW: container-sequences:19
TEST(ApiConfSeq, Row19_VectorCopyCtor)
{
  V src(2, 4);
  V copy(src);
  V::allocator_type a;
  V copy2(src, a);
  EXPECT_EQ(2u, copy.size());
  EXPECT_EQ(4, copy2[0]);
  CXX14_CONFORMANCE_CTOR(V, (src));
  CXX14_CONFORMANCE_CTOR(V, (src, a));
}

// CONFORMANCE-ROW: container-sequences:20
TEST(ApiConfSeq, Row20_VectorTagMoveCtor)
{
  V src(3, 5);
  V moved(cxx14::move(src));
  EXPECT_TRUE(src.empty());
  EXPECT_EQ(3u, moved.size());
  V src2(2, 6);
  V::allocator_type a;
  V moved2(cxx14::move(src2), a);
  EXPECT_EQ(2u, moved2.size());
  CXX14_CONFORMANCE_CTOR(V, (cxx14::move(moved)));
  CXX14_CONFORMANCE_CTOR(V, (cxx14::move(moved2), a));
}

// CONFORMANCE-ROW: container-sequences:21
TEST(ApiConfSeq, Row21_VectorDestructor)
{
  CXX14_CONFORMANCE_TYPE(V);
  V* p = new V(3, 1);
  delete p;              // 显式析构 + 释放
  SUCCEED();
}

// CONFORMANCE-ROW: container-sequences:22
TEST(ApiConfSeq, Row22_VectorCopyAssign)
{
  V a(2, 1);
  V b(4, 2);
  V& r = (b = a);
  EXPECT_EQ(&b, &r);
  EXPECT_EQ(2u, b.size());
  CXX14_CONFORMANCE_MEMBER(V, V&, operator=, (const V&));
}

// CONFORMANCE-ROW: container-sequences:23
TEST(ApiConfSeq, Row23_VectorTagAssign)
{
  V a(2, 1);
  V b(3, 2);
  V& r = (b = cxx14::move(a));
  EXPECT_EQ(&b, &r);
  EXPECT_EQ(2u, b.size());
  EXPECT_TRUE(a.empty());
  CXX14_CONFORMANCE_MEMBER(V, V&, operator=, (const cxx14::tag<V>&));
}

// CONFORMANCE-ROW: container-sequences:24
TEST(ApiConfSeq, Row24_VectorAssignFill)
{
  V v(2, 1);
  v.assign(4, 9);
  EXPECT_EQ(4u, v.size());
  EXPECT_EQ(9, v[0]);
  CXX14_CONFORMANCE_MEMBER(V, void, assign, (V::size_type, const int&));
}

// CONFORMANCE-ROW: container-sequences:25
TEST(ApiConfSeq, Row25_VectorAssignRange)
{
  int data[3] = {1, 2, 3};
  V v(2, 9);
  v.assign(data, data + 3);
  EXPECT_EQ(3u, v.size());
  EXPECT_EQ(2, v[1]);
  CXX14_CONFORMANCE_MEMBER_T(V, void, assign, <int*>, (int*, int*));
}

// CONFORMANCE-ROW: container-sequences:26
TEST(ApiConfSeq, Row26_VectorGetAllocator)
{
  V v(1, 1);
  V::allocator_type a = v.get_allocator();
  (void)a;
  // get_allocator 由私有基类继承提供（成员指针转换受 inaccessible base 限制），
  // 用真实返回类型绑定锁定签名。
  CXX14_CONFORMANCE_TYPE(V::allocator_type);
}

// CONFORMANCE-ROW: container-sequences:27
TEST(ApiConfSeq, Row27_VectorAt)
{
  CXX14_CONFORMANCE_MEMBER(V, int&, at, (V::size_type));
  CXX14_CONFORMANCE_MEMBER(V, const int&, at, (V::size_type) const);
  V v(2, 3);
  const V& cv = v;
  v.at(0) = 8;
  EXPECT_EQ(8, cv.at(0));
  bool threw = false;
  try { (void)cv.at(2); } catch (const std::out_of_range&) { threw = true; }
  EXPECT_TRUE(threw);
}

// CONFORMANCE-ROW: container-sequences:28
TEST(ApiConfSeq, Row28_VectorSubscript)
{
  CXX14_CONFORMANCE_MEMBER(V, int&, operator[], (V::size_type));
  CXX14_CONFORMANCE_MEMBER(V, const int&, operator[], (V::size_type) const);
  V v(2, 3);
  const V& cv = v;
  v[1] = 4;
  EXPECT_EQ(4, cv[1]);
}

// CONFORMANCE-ROW: container-sequences:29
TEST(ApiConfSeq, Row29_VectorFrontBack)
{
  CXX14_CONFORMANCE_MEMBER(V, int&, front, ());
  CXX14_CONFORMANCE_MEMBER(V, const int&, front, () const);
  CXX14_CONFORMANCE_MEMBER(V, int&, back, ());
  CXX14_CONFORMANCE_MEMBER(V, const int&, back, () const);
  V v(2, 1);
  const V& cv = v;
  v.front() = 5;
  v.back() = 6;
  EXPECT_EQ(5, cv.front());
  EXPECT_EQ(6, cv.back());
}

// CONFORMANCE-ROW: container-sequences:30
TEST(ApiConfSeq, Row30_VectorData)
{
  CXX14_CONFORMANCE_MEMBER(V, int*, data, ());
  CXX14_CONFORMANCE_MEMBER(V, const int*, data, () const);
  V v(2, 1);
  const V& cv = v;
  EXPECT_EQ(1, *v.data());
  EXPECT_EQ(&v[0], v.data());
  EXPECT_EQ(&cv[0], cv.data());
}

// CONFORMANCE-ROW: container-sequences:31
TEST(ApiConfSeq, Row31_VectorIterators)
{
  CXX14_CONFORMANCE_MEMBER(V, V::iterator, begin, ());
  CXX14_CONFORMANCE_MEMBER(V, V::const_iterator, begin, () const);
  CXX14_CONFORMANCE_MEMBER(V, V::const_iterator, cbegin, () const);
  CXX14_CONFORMANCE_MEMBER(V, V::iterator, end, ());
  CXX14_CONFORMANCE_MEMBER(V, V::const_iterator, end, () const);
  CXX14_CONFORMANCE_MEMBER(V, V::const_iterator, cend, () const);
  CXX14_CONFORMANCE_MEMBER(V, V::reverse_iterator, rbegin, ());
  CXX14_CONFORMANCE_MEMBER(V, V::const_reverse_iterator, rbegin, () const);
  CXX14_CONFORMANCE_MEMBER(V, V::const_reverse_iterator, crbegin, () const);
  CXX14_CONFORMANCE_MEMBER(V, V::reverse_iterator, rend, ());
  CXX14_CONFORMANCE_MEMBER(V, V::const_reverse_iterator, rend, () const);
  CXX14_CONFORMANCE_MEMBER(V, V::const_reverse_iterator, crend, () const);
  V v(2, 3);
  const V& cv = v;
  std::size_t n = 0;
  for (V::iterator i = v.begin(); i != v.end(); ++i) { ++n; }
  for (V::const_iterator i = cv.cbegin(); i != cv.cend(); ++i) { ++n; }
  for (V::reverse_iterator i = v.rbegin(); i != v.rend(); ++i) { ++n; }
  for (V::const_reverse_iterator i = cv.crbegin(); i != cv.crend(); ++i) { ++n; }
  EXPECT_EQ(8u, n);
}

// CONFORMANCE-ROW: container-sequences:32
TEST(ApiConfSeq, Row32_VectorCapacity)
{
  CXX14_CONFORMANCE_MEMBER(V, V::size_type, size, () const);
  CXX14_CONFORMANCE_MEMBER(V, V::size_type, max_size, () const);
  CXX14_CONFORMANCE_MEMBER(V, V::size_type, capacity, () const);
  CXX14_CONFORMANCE_MEMBER(V, bool, empty, () const);
  V v(2, 1);
  EXPECT_EQ(2u, v.size());
  EXPECT_GE(v.max_size(), v.capacity());
  EXPECT_GE(v.capacity(), v.size());
  EXPECT_FALSE(v.empty());
}

// CONFORMANCE-ROW: container-sequences:33
TEST(ApiConfSeq, Row33_VectorReserve)
{
  CXX14_CONFORMANCE_MEMBER(V, void, reserve, (V::size_type));
  V v(2, 1);
  v.reserve(16);
  EXPECT_GE(v.capacity(), 16u);
  bool threw = false;
  try { v.reserve(v.max_size() + 1); } catch (const std::length_error&) { threw = true; }
  EXPECT_TRUE(threw);
}

// CONFORMANCE-ROW: container-sequences:34
TEST(ApiConfSeq, Row34_VectorShrinkToFit)
{
  CXX14_CONFORMANCE_MEMBER(V, void, shrink_to_fit, ());
  V v;
  v.reserve(8);
  v.push_back(1);
  v.shrink_to_fit();
  EXPECT_EQ(1u, v.size());
}

// CONFORMANCE-ROW: container-sequences:35
TEST(ApiConfSeq, Row35_VectorClear)
{
  CXX14_CONFORMANCE_MEMBER(V, void, clear, ());
  V v(3, 1);
  v.clear();
  EXPECT_TRUE(v.empty());
  EXPECT_GE(v.capacity(), 3u);
}

// CONFORMANCE-ROW: container-sequences:36
TEST(ApiConfSeq, Row36_VectorInsertValue)
{
  CXX14_CONFORMANCE_MEMBER(V, V::iterator, insert,
                            (V::const_iterator, const int&));
  V v(2, 1);
  V::iterator r = v.insert(v.cbegin(), 7);
  EXPECT_EQ(7, *r);
  EXPECT_EQ(3u, v.size());
}

// CONFORMANCE-ROW: container-sequences:37
TEST(ApiConfSeq, Row37_VectorInsertTag)
{
  CXX14_CONFORMANCE_MEMBER(V, V::iterator, insert,
                            (V::const_iterator, const cxx14::tag<int>&));
  V v(2, 1);
  int nine = 9;
  V::iterator r = v.insert(v.cbegin(), cxx14::move(nine));
  EXPECT_EQ(9, *r);
  EXPECT_EQ(3u, v.size());
}

// CONFORMANCE-ROW: container-sequences:38
TEST(ApiConfSeq, Row38_VectorInsertFill)
{
  CXX14_CONFORMANCE_MEMBER(V, V::iterator, insert,
                            (V::const_iterator, V::size_type, const int&));
  V v(2, 1);
  v.reserve(8);                  // 预留容量：GCC 11 -O3 会把 fill 目标误判为原 2 元素分配
  V::iterator r = v.insert(v.cbegin(), 3, 7);
  EXPECT_EQ(7, *r);
  EXPECT_EQ(5u, v.size());
  V::iterator r0 = v.insert(v.cend(), (V::size_type)0, 4);
  EXPECT_TRUE(r0 == v.cend());
}

// CONFORMANCE-ROW: container-sequences:39
TEST(ApiConfSeq, Row39_VectorInsertRange)
{
  CXX14_CONFORMANCE_MEMBER_T(V, V::iterator, insert, <int*>,
                              (V::const_iterator, int*, int*));
  int data[2] = {5, 6};
  V v(2, 1);
  V::iterator r = v.insert(v.cbegin(), data, data + 2);
  EXPECT_EQ(5, *r);
  EXPECT_EQ(4u, v.size());
  V::iterator r0 = v.insert(v.cend(), data, data);
  EXPECT_TRUE(r0 == v.cend());
}

// CONFORMANCE-ROW: container-sequences:40
TEST(ApiConfSeq, Row40_VectorEmplaceArities)
{
  CXX14_CONFORMANCE_MEMBER(VM, VM::iterator, emplace, (VM::const_iterator));
  CXX14_CONFORMANCE_MEMBER(VM, VM::iterator, emplace, (VM::const_iterator, const int&));
  CXX14_CONFORMANCE_MEMBER(VM, VM::iterator, emplace, (VM::const_iterator, const int&, const int&));
  CXX14_CONFORMANCE_MEMBER(VM, VM::iterator, emplace, (VM::const_iterator, const int&, const int&, const int&));
  CXX14_CONFORMANCE_MEMBER(VM, VM::iterator, emplace, (VM::const_iterator, const int&, const int&, const int&, const int&));
  CXX14_CONFORMANCE_MEMBER(VM, VM::iterator, emplace, (VM::const_iterator, const int&, const int&, const int&, const int&, const int&));
  CXX14_CONFORMANCE_MEMBER(VM, VM::iterator, emplace, (VM::const_iterator, const int&, const int&, const int&, const int&, const int&, const int&));
  CXX14_CONFORMANCE_MEMBER(VM, VM::iterator, emplace, (VM::const_iterator, const int&, const int&, const int&, const int&, const int&, const int&, const int&));
  CXX14_CONFORMANCE_MEMBER(VM, VM::iterator, emplace, (VM::const_iterator, const int&, const int&, const int&, const int&, const int&, const int&, const int&, const int&));
  VM v;
  VM::iterator i0 = v.emplace(v.cend());
  VM::iterator i1 = v.emplace(v.cend(), 1);
  VM::iterator i2 = v.emplace(v.cend(), 1, 2);
  VM::iterator i3 = v.emplace(v.cend(), 1, 2, 3);
  VM::iterator i4 = v.emplace(v.cend(), 1, 2, 3, 4);
  VM::iterator i5 = v.emplace(v.cend(), 1, 2, 3, 4, 5);
  VM::iterator i6 = v.emplace(v.cend(), 1, 2, 3, 4, 5, 6);
  VM::iterator i7 = v.emplace(v.cend(), 1, 2, 3, 4, 5, 6, 7);
  VM::iterator i8 = v.emplace(v.cend(), 1, 2, 3, 4, 5, 6, 7, 8);
  (void)i0; (void)i1; (void)i2; (void)i3; (void)i4;
  (void)i5; (void)i6; (void)i7; (void)i8;
  EXPECT_EQ(9u, v.size());
}

// CONFORMANCE-ROW: container-sequences:41
TEST(ApiConfSeq, Row41_VectorErase)
{
  CXX14_CONFORMANCE_MEMBER(V, V::iterator, erase, (V::const_iterator));
  CXX14_CONFORMANCE_MEMBER(V, V::iterator, erase, (V::const_iterator, V::const_iterator));
  V v(4, 1);
  V::iterator r = v.erase(v.cbegin());
  EXPECT_TRUE(r == v.begin());
  V::iterator r2 = v.erase(v.cbegin(), v.cbegin() + 2);
  EXPECT_EQ(1u, v.size());
  EXPECT_TRUE(r2 == v.begin());
}

// CONFORMANCE-ROW: container-sequences:42
TEST(ApiConfSeq, Row42_VectorPushBack)
{
  CXX14_CONFORMANCE_MEMBER(V, void, push_back, (const int&));
  CXX14_CONFORMANCE_MEMBER(V, void, push_back, (const cxx14::tag<int>&));
  V v;
  v.push_back(1);
  int two = 2;
  v.push_back(cxx14::move(two));
  EXPECT_EQ(2u, v.size());
  EXPECT_EQ(2, v[1]);
}

// CONFORMANCE-ROW: container-sequences:43
TEST(ApiConfSeq, Row43_VectorEmplaceBack)
{
  CXX14_CONFORMANCE_MEMBER(VM, void, emplace_back, ());
  CXX14_CONFORMANCE_MEMBER(VM, void, emplace_back, (const int&));
  CXX14_CONFORMANCE_MEMBER(VM, void, emplace_back, (const int&, const int&));
  CXX14_CONFORMANCE_MEMBER(VM, void, emplace_back, (const int&, const int&, const int&));
  CXX14_CONFORMANCE_MEMBER(VM, void, emplace_back, (const int&, const int&, const int&, const int&));
  CXX14_CONFORMANCE_MEMBER(VM, void, emplace_back, (const int&, const int&, const int&, const int&, const int&));
  CXX14_CONFORMANCE_MEMBER(VM, void, emplace_back, (const int&, const int&, const int&, const int&, const int&, const int&));
  CXX14_CONFORMANCE_MEMBER(VM, void, emplace_back, (const int&, const int&, const int&, const int&, const int&, const int&, const int&));
  CXX14_CONFORMANCE_MEMBER(VM, void, emplace_back, (const int&, const int&, const int&, const int&, const int&, const int&, const int&, const int&));
  VM v;
  v.emplace_back();
  v.emplace_back(1);
  v.emplace_back(1, 2);
  v.emplace_back(1, 2, 3);
  v.emplace_back(1, 2, 3, 4);
  v.emplace_back(1, 2, 3, 4, 5);
  v.emplace_back(1, 2, 3, 4, 5, 6);
  v.emplace_back(1, 2, 3, 4, 5, 6, 7);
  v.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(9u, v.size());
}

// CONFORMANCE-ROW: container-sequences:44
TEST(ApiConfSeq, Row44_VectorPopBack)
{
  CXX14_CONFORMANCE_MEMBER(V, void, pop_back, ());
  V v(2, 1);
  v.pop_back();
  EXPECT_EQ(1u, v.size());
}

// CONFORMANCE-ROW: container-sequences:45
TEST(ApiConfSeq, Row45_VectorResize)
{
  CXX14_CONFORMANCE_MEMBER(V, void, resize, (V::size_type));
  CXX14_CONFORMANCE_MEMBER(V, void, resize, (V::size_type, int));
  V v(2, 1);
  v.resize(4);
  EXPECT_EQ(4u, v.size());
  v.resize(6, 3);
  EXPECT_EQ(6u, v.size());
  EXPECT_EQ(3, v[4]);
  v.resize(1);
  EXPECT_EQ(1u, v.size());
}

// CONFORMANCE-ROW: container-sequences:46
TEST(ApiConfSeq, Row46_VectorSwap)
{
  CXX14_CONFORMANCE_MEMBER(V, void, swap, (V&));
  V a(2, 1);
  V b(4, 2);
  a.swap(b);
  EXPECT_EQ(4u, a.size());
  EXPECT_EQ(2u, b.size());
  swap(a, b);
  EXPECT_EQ(2u, a.size());
}

// CONFORMANCE-ROW: container-sequences:47
TEST(ApiConfSeq, Row47_VectorComparisons)
{
  CXX14_CONFORMANCE_FUNC_T(bool, conf_eq, <V>, (const V&, const V&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_ne, <V>, (const V&, const V&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_lt, <V>, (const V&, const V&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_le, <V>, (const V&, const V&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_gt, <V>, (const V&, const V&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_ge, <V>, (const V&, const V&));
  V a(2, 1);
  V b(2, 1);
  V c(3, 2);
  EXPECT_TRUE(a == b);
  EXPECT_TRUE(a != c);
  EXPECT_TRUE(a < c);
  EXPECT_TRUE(a <= b);
  EXPECT_TRUE(c > a);
  EXPECT_TRUE(c >= a);
}

// CONFORMANCE-ROW: container-sequences:48
TEST(ApiConfSeq, Row48_VectorBoolReference)
{
  CXX14_CONFORMANCE_TYPE(VB::reference);
  CXX14_CONFORMANCE_TYPE(VB::const_reference);
  VB vb(4, false);
  VB::reference r = vb[0];
  r = true;
  EXPECT_TRUE(vb[0]);
  r.flip();
  EXPECT_FALSE(vb[0]);
  const VB& cvb = vb;
  VB::const_reference cr = cvb[1];
  EXPECT_FALSE(cr);
  bool b = r;
  EXPECT_FALSE(b);
}

// CONFORMANCE-ROW: container-sequences:49
TEST(ApiConfSeq, Row49_VectorBoolIterators)
{
  CXX14_CONFORMANCE_TYPE(VB::iterator);
  CXX14_CONFORMANCE_TYPE(VB::const_iterator);
  CXX14_CONFORMANCE_TYPE(VB::reverse_iterator);
  CXX14_CONFORMANCE_TYPE(VB::const_reverse_iterator);
  VB vb;
  vb.push_back(true);
  vb.push_back(false);
  vb.push_back(true);
  VB::iterator i = vb.begin();
  VB::iterator j = i + 2;
  EXPECT_EQ(2, j - i);
  EXPECT_TRUE(*i);
  EXPECT_FALSE(j[-1]);
  ++i;
  --j;
  EXPECT_TRUE(i == j);
  i += 1;
  j -= 1;
  EXPECT_TRUE(j < i);
  EXPECT_TRUE(vb.end() - vb.begin() == 3);
  VB::const_iterator ci = vb.cbegin();
  (void)ci;
  VB::reverse_iterator ri = vb.rbegin();
  (void)ri;
}

// CONFORMANCE-ROW: container-sequences:50
TEST(ApiConfSeq, Row50_VectorBoolFlip)
{
  CXX14_CONFORMANCE_MEMBER(VB, void, flip, ());
  VB vb(3, false);
  vb.flip();
  EXPECT_TRUE(vb[0]);
  EXPECT_TRUE(vb[2]);
}

// CONFORMANCE-ROW: container-sequences:51
TEST(ApiConfSeq, Row51_VectorBoolData)
{
  CXX14_CONFORMANCE_MEMBER(VB, void, data, ());
  VB vb(1, true);
  vb.data();
  SUCCEED();
}

// CONFORMANCE-ROW: container-sequences:52
TEST(ApiConfSeq, Row52_VectorBoolRest)
{
  VB vb(2, true);
  VB::size_type n = vb.capacity() + 1;
  vb.reserve(8);
  EXPECT_GE(vb.capacity(), 8u);
  vb.resize(3, false);
  EXPECT_EQ(3u, vb.size());
  vb.assign(2, true);
  EXPECT_EQ(2u, vb.size());
  vb.insert(vb.cbegin(), false);
  vb.insert(vb.cbegin(), 2, true);
  VB other(2, true);
  vb.insert(vb.cend(), other.cbegin(), other.cend());
  vb.erase(vb.cbegin());
  vb.erase(vb.cbegin(), vb.cbegin() + 1);
  VB tmp(1, true);
  vb.swap(tmp);
  EXPECT_TRUE((vb == tmp) == false);
  CXX14_CONFORMANCE_MEMBER(VB, VB::iterator, insert, (VB::const_iterator, const bool&));
  CXX14_CONFORMANCE_MEMBER(VB, VB::iterator, insert, (VB::const_iterator, VB::size_type, const bool&));
  CXX14_CONFORMANCE_MEMBER(VB, VB::iterator, erase, (VB::const_iterator));
  CXX14_CONFORMANCE_MEMBER(VB, VB::iterator, erase, (VB::const_iterator, VB::const_iterator));
  CXX14_CONFORMANCE_MEMBER(VB, void, swap, (VB&));
  (void)n;
}

// ===========================================================================
// 1.3 deque（rows 53-66；rows 67/68 无门禁标记，行为测试覆盖）
// ===========================================================================

// CONFORMANCE-ROW: container-sequences:53
TEST(ApiConfSeq, Row53_DequeAliases)
{
  CXX14_CONFORMANCE_TYPE(D);
  CXX14_CONFORMANCE_SAME(D::value_type, int);
  CXX14_CONFORMANCE_SAME(D::reference, int&);
  CXX14_CONFORMANCE_SAME(D::const_reference, const int&);
  CXX14_CONFORMANCE_SAME(D::pointer, int*);
  CXX14_CONFORMANCE_SAME(D::const_pointer, const int*);
  CXX14_CONFORMANCE_TYPE(D::iterator);
  CXX14_CONFORMANCE_TYPE(D::const_iterator);
  CXX14_CONFORMANCE_TYPE(D::reverse_iterator);
  CXX14_CONFORMANCE_TYPE(D::const_reverse_iterator);
  CXX14_CONFORMANCE_SAME(D::size_type, std::size_t);
  CXX14_CONFORMANCE_SAME(D::difference_type, std::ptrdiff_t);
  D d(2, 1);
  D::iterator i = d.begin();
  D::iterator j = i + 1;
  EXPECT_EQ(1, j - i);
}

// CONFORMANCE-ROW: container-sequences:54
TEST(ApiConfSeq, Row54_DequeConstructors)
{
  D::allocator_type a;
  D d0;
  D d1(a);
  D d2(3);
  D d3(3, a);
  D d4(2, 7);
  D d5(2, 7, a);
  int data[3] = {1, 2, 3};
  D d6(data, data + 3);
  D d7(data, data + 3, a);
  D d8(d6);
  D d9(d6, a);
  D d10(cxx14::move(d8));
  D d11(cxx14::move(d9), a);
  EXPECT_EQ(0u, d0.size());
  EXPECT_EQ(3u, d2.size());
  EXPECT_EQ(7, d4[0]);
  EXPECT_EQ(2, d6[1]);
  EXPECT_EQ(3u, d10.size());
  CXX14_CONFORMANCE_CTOR(D, (3));
  CXX14_CONFORMANCE_CTOR(D, (2, 7));
  CXX14_CONFORMANCE_CTOR(D, (data, data + 3));
  CXX14_CONFORMANCE_CTOR(D, (d6));
  CXX14_CONFORMANCE_CTOR(D, (cxx14::move(d7)));
  (void)d1; (void)d3; (void)d5; (void)d11;
}

// CONFORMANCE-ROW: container-sequences:55
TEST(ApiConfSeq, Row55_DequeAssign)
{
  CXX14_CONFORMANCE_MEMBER(D, D&, operator=, (const D&));
  CXX14_CONFORMANCE_MEMBER(D, D&, operator=, (const cxx14::tag<D>&));
  D a(2, 1);
  D b(3, 2);
  D& r = (b = a);
  EXPECT_EQ(&b, &r);
  EXPECT_EQ(2u, b.size());
  D c(2, 5);
  b = cxx14::move(c);
  EXPECT_EQ(2u, b.size());
}

// CONFORMANCE-ROW: container-sequences:56
TEST(ApiConfSeq, Row56_DequeAssignForms)
{
  CXX14_CONFORMANCE_MEMBER(D, void, assign, (D::size_type, const int&));
  CXX14_CONFORMANCE_MEMBER_T(D, void, assign, <int*>, (int*, int*));
  int data[3] = {1, 2, 3};
  D d(2, 9);
  d.assign(4, 1);
  EXPECT_EQ(4u, d.size());
  d.assign(data, data + 3);
  EXPECT_EQ(3u, d.size());
  EXPECT_EQ(2, d[1]);
}

// CONFORMANCE-ROW: container-sequences:57
TEST(ApiConfSeq, Row57_DequeElementAccess)
{
  CXX14_CONFORMANCE_MEMBER(D, int&, at, (D::size_type));
  CXX14_CONFORMANCE_MEMBER(D, const int&, at, (D::size_type) const);
  CXX14_CONFORMANCE_MEMBER(D, int&, operator[], (D::size_type));
  CXX14_CONFORMANCE_MEMBER(D, const int&, operator[], (D::size_type) const);
  CXX14_CONFORMANCE_MEMBER(D, int&, front, ());
  CXX14_CONFORMANCE_MEMBER(D, const int&, front, () const);
  CXX14_CONFORMANCE_MEMBER(D, int&, back, ());
  CXX14_CONFORMANCE_MEMBER(D, const int&, back, () const);
  D d(3, 1);
  const D& cd = d;
  d.at(0) = 7;
  d[1] = 8;
  d.front() = 4;
  d.back() = 5;
  EXPECT_EQ(4, cd.at(0));   // front() 赋值覆盖 at(0)
  EXPECT_EQ(8, cd[1]);
  EXPECT_EQ(4, cd.front());
  EXPECT_EQ(5, cd.back());
  bool threw = false;
  try { (void)cd.at(3); } catch (const std::out_of_range&) { threw = true; }
  EXPECT_TRUE(threw);
}

// CONFORMANCE-ROW: container-sequences:58
TEST(ApiConfSeq, Row58_DequeIterators)
{
  CXX14_CONFORMANCE_MEMBER(D, D::iterator, begin, ());
  CXX14_CONFORMANCE_MEMBER(D, D::const_iterator, begin, () const);
  CXX14_CONFORMANCE_MEMBER(D, D::const_iterator, cbegin, () const);
  CXX14_CONFORMANCE_MEMBER(D, D::iterator, end, ());
  CXX14_CONFORMANCE_MEMBER(D, D::const_iterator, end, () const);
  CXX14_CONFORMANCE_MEMBER(D, D::const_iterator, cend, () const);
  CXX14_CONFORMANCE_MEMBER(D, D::reverse_iterator, rbegin, ());
  CXX14_CONFORMANCE_MEMBER(D, D::const_reverse_iterator, rbegin, () const);
  CXX14_CONFORMANCE_MEMBER(D, D::const_reverse_iterator, crbegin, () const);
  CXX14_CONFORMANCE_MEMBER(D, D::reverse_iterator, rend, ());
  CXX14_CONFORMANCE_MEMBER(D, D::const_reverse_iterator, rend, () const);
  CXX14_CONFORMANCE_MEMBER(D, D::const_reverse_iterator, crend, () const);
  D d(4, 1);
  const D& cd = d;
  D::iterator i = d.begin();
  D::iterator j = i + 2;
  EXPECT_EQ(2, j - i);
  EXPECT_EQ(1, i[1]);
  ++i; --j;
  EXPECT_TRUE(i == j);
  D::const_iterator ci = cd.cbegin();
  (void)ci;
  D::reverse_iterator ri = d.rbegin();
  (void)ri;
  EXPECT_TRUE(cd.crbegin() != cd.crend());
  EXPECT_TRUE(d.rend() != d.rbegin());
}

// CONFORMANCE-ROW: container-sequences:59
TEST(ApiConfSeq, Row59_DequeCapacity)
{
  CXX14_CONFORMANCE_MEMBER(D, D::size_type, size, () const);
  CXX14_CONFORMANCE_MEMBER(D, D::size_type, max_size, () const);
  CXX14_CONFORMANCE_MEMBER(D, bool, empty, () const);
  D d(2, 1);
  EXPECT_EQ(2u, d.size());
  EXPECT_GE(d.max_size(), d.size());
  EXPECT_FALSE(d.empty());
}

// CONFORMANCE-ROW: container-sequences:60
TEST(ApiConfSeq, Row60_DequeShrinkToFit)
{
  CXX14_CONFORMANCE_MEMBER(D, void, shrink_to_fit, ());
  D d(2, 1);
  d.push_back(3);
  d.shrink_to_fit();
  EXPECT_EQ(3u, d.size());
}

// CONFORMANCE-ROW: container-sequences:61
TEST(ApiConfSeq, Row61_DequePush)
{
  CXX14_CONFORMANCE_MEMBER(D, void, push_back, (const int&));
  CXX14_CONFORMANCE_MEMBER(D, void, push_back, (const cxx14::tag<int>&));
  CXX14_CONFORMANCE_MEMBER(D, void, push_front, (const int&));
  CXX14_CONFORMANCE_MEMBER(D, void, push_front, (const cxx14::tag<int>&));
  D d;
  d.push_back(1);
  int two = 2;
  d.push_back(cxx14::move(two));
  d.push_front(0);
  int minus = -1;
  d.push_front(cxx14::move(minus));
  EXPECT_EQ(4u, d.size());
  EXPECT_EQ(-1, d.front());
  EXPECT_EQ(2, d.back());
}

// CONFORMANCE-ROW: container-sequences:62
TEST(ApiConfSeq, Row62_DequePop)
{
  CXX14_CONFORMANCE_MEMBER(D, void, pop_back, ());
  CXX14_CONFORMANCE_MEMBER(D, void, pop_front, ());
  D d(2, 1);
  d.pop_back();
  EXPECT_EQ(1u, d.size());
  d.pop_front();
  EXPECT_TRUE(d.empty());
}

// CONFORMANCE-ROW: container-sequences:63
TEST(ApiConfSeq, Row63_DequeEmplace)
{
  typedef cxx14::deque<Many> DM;
  CXX14_CONFORMANCE_MEMBER(DM, void, emplace_back, ());
  CXX14_CONFORMANCE_MEMBER(DM, void, emplace_back, (const int&, const int&));
  CXX14_CONFORMANCE_MEMBER(DM, void, emplace_front, ());
  CXX14_CONFORMANCE_MEMBER(DM, void, emplace_front, (const int&, const int&));
  CXX14_CONFORMANCE_MEMBER(DM, DM::iterator, emplace, (DM::const_iterator));
  CXX14_CONFORMANCE_MEMBER(DM, DM::iterator, emplace, (DM::const_iterator, const int&));
  CXX14_CONFORMANCE_MEMBER(DM, DM::iterator, emplace, (DM::const_iterator, const int&, const int&));
  DM d;
  d.emplace_back();
  d.emplace_back(1, 2);
  d.emplace_front();
  d.emplace_front(3, 4);
  DM::iterator i0 = d.emplace(d.cend());
  DM::iterator i1 = d.emplace(d.cend(), 1);
  DM::iterator i2 = d.emplace(d.cend(), 1, 2);
  (void)i0; (void)i1; (void)i2;
  EXPECT_EQ(7u, d.size());
}

// CONFORMANCE-ROW: container-sequences:64
TEST(ApiConfSeq, Row64_DequeInsert)
{
  CXX14_CONFORMANCE_MEMBER(D, D::iterator, insert, (D::const_iterator, const int&));
  CXX14_CONFORMANCE_MEMBER(D, D::iterator, insert, (D::const_iterator, D::size_type, const int&));
  CXX14_CONFORMANCE_MEMBER_T(D, D::iterator, insert, <int*>, (D::const_iterator, int*, int*));
  CXX14_CONFORMANCE_MEMBER(D, D::iterator, insert, (D::const_iterator, const cxx14::tag<int>&));
  D d(2, 1);
  int data[2] = {5, 6};
  D::iterator i1 = d.insert(d.cbegin(), 7);
  EXPECT_EQ(7, *i1);
  D::iterator i2 = d.insert(d.cend(), 2, 8);
  EXPECT_EQ(8, *i2);
  D::iterator i3 = d.insert(d.cbegin(), data, data + 2);
  EXPECT_EQ(5, *i3);
  int nine = 9;
  D::iterator i4 = d.insert(d.cbegin(), cxx14::move(nine));
  EXPECT_EQ(9, *i4);
  EXPECT_EQ(8u, d.size());
}

// CONFORMANCE-ROW: container-sequences:65
TEST(ApiConfSeq, Row65_DequeErase)
{
  CXX14_CONFORMANCE_MEMBER(D, D::iterator, erase, (D::const_iterator));
  CXX14_CONFORMANCE_MEMBER(D, D::iterator, erase, (D::const_iterator, D::const_iterator));
  D d(4, 1);
  D::iterator r = d.erase(d.cbegin());
  EXPECT_EQ(3u, d.size());
  EXPECT_TRUE(r == d.begin());
  r = d.erase(d.cbegin(), d.cbegin() + 2);
  EXPECT_EQ(1u, d.size());
  EXPECT_TRUE(r == d.begin());
}

// CONFORMANCE-ROW: container-sequences:66
TEST(ApiConfSeq, Row66_DequeResize)
{
  CXX14_CONFORMANCE_MEMBER(D, void, resize, (D::size_type));
  CXX14_CONFORMANCE_MEMBER(D, void, resize, (D::size_type, const D::value_type&));
  D d(2, 1);
  d.resize(4);
  EXPECT_EQ(4u, d.size());
  d.resize(6, 3);
  EXPECT_EQ(6u, d.size());
  EXPECT_EQ(3, d[4]);
  d.resize(1);
  EXPECT_EQ(1u, d.size());
}

// ===========================================================================
// 1.4 list（rows 69-90）
// ===========================================================================

// CONFORMANCE-ROW: container-sequences:69
TEST(ApiConfSeq, Row69_ListAliases)
{
  CXX14_CONFORMANCE_TYPE(L);
  CXX14_CONFORMANCE_SAME(L::value_type, int);
  CXX14_CONFORMANCE_SAME(L::reference, int&);
  CXX14_CONFORMANCE_SAME(L::const_reference, const int&);
  CXX14_CONFORMANCE_SAME(L::pointer, int*);
  CXX14_CONFORMANCE_SAME(L::const_pointer, const int*);
  CXX14_CONFORMANCE_TYPE(L::iterator);
  CXX14_CONFORMANCE_TYPE(L::const_iterator);
  CXX14_CONFORMANCE_TYPE(L::reverse_iterator);
  CXX14_CONFORMANCE_TYPE(L::const_reverse_iterator);
  CXX14_CONFORMANCE_SAME(L::size_type, std::size_t);
  CXX14_CONFORMANCE_SAME(L::difference_type, std::ptrdiff_t);
  L l;
  l.push_back(1);
  L::iterator i = l.begin();
  ++i;
  EXPECT_TRUE(i == l.end());
}

// CONFORMANCE-ROW: container-sequences:70
TEST(ApiConfSeq, Row70_ListConstructors)
{
  L::allocator_type a;
  L l0;
  L l1(a);
  L l2(3);
  L l3(3, a);
  L l4(2, 7);
  L l5(2, 7, a);
  int data[3] = {1, 2, 3};
  L l6(data, data + 3);
  L l7(data, data + 3, a);
  L l8(l6);
  L l9(l6, a);
  L l10(cxx14::move(l8));
  L l11(cxx14::move(l9), a);
  EXPECT_EQ(0u, l0.size());
  EXPECT_EQ(3u, l2.size());
  EXPECT_EQ(1, l6.front());
  EXPECT_EQ(3u, l10.size());
  CXX14_CONFORMANCE_CTOR(L, (3));
  CXX14_CONFORMANCE_CTOR(L, (2, 7));
  CXX14_CONFORMANCE_CTOR(L, (data, data + 3));
  CXX14_CONFORMANCE_CTOR(L, (l6));
  CXX14_CONFORMANCE_CTOR(L, (cxx14::move(l7)));
  (void)l1; (void)l3; (void)l5; (void)l11;
}

// CONFORMANCE-ROW: container-sequences:71
TEST(ApiConfSeq, Row71_ListAssign)
{
  CXX14_CONFORMANCE_MEMBER(L, L&, operator=, (const L&));
  CXX14_CONFORMANCE_MEMBER(L, L&, operator=, (const cxx14::tag<L>&));
  L a(2, 1);
  L b(3, 2);
  L& r = (b = a);
  EXPECT_EQ(&b, &r);
  EXPECT_EQ(2u, b.size());
  L c(2, 5);
  b = cxx14::move(c);
  EXPECT_EQ(2u, b.size());
}

// CONFORMANCE-ROW: container-sequences:72
TEST(ApiConfSeq, Row72_ListAssignForms)
{
  CXX14_CONFORMANCE_MEMBER(L, void, assign, (L::size_type, const int&));
  CXX14_CONFORMANCE_MEMBER_T(L, void, assign, <int*>, (int*, int*));
  int data[3] = {1, 2, 3};
  L l(2, 9);
  l.assign(4, 1);
  EXPECT_EQ(4u, l.size());
  l.assign(data, data + 3);
  EXPECT_EQ(3u, l.size());
  EXPECT_EQ(2, *(++l.begin()));
}

// CONFORMANCE-ROW: container-sequences:73
TEST(ApiConfSeq, Row73_ListGetAllocator)
{
  CXX14_CONFORMANCE_TYPE(L::allocator_type);
  L l(1, 1);
  L::allocator_type a = l.get_allocator();
  (void)a;
}

// CONFORMANCE-ROW: container-sequences:74
TEST(ApiConfSeq, Row74_ListCapacity)
{
  CXX14_CONFORMANCE_MEMBER(L, bool, empty, () const);
  CXX14_CONFORMANCE_MEMBER(L, L::size_type, size, () const);
  CXX14_CONFORMANCE_MEMBER(L, L::size_type, max_size, () const);
  L l(2, 1);
  EXPECT_FALSE(l.empty());
  EXPECT_EQ(2u, l.size());
  EXPECT_GE(l.max_size(), l.size());
}

// CONFORMANCE-ROW: container-sequences:75
TEST(ApiConfSeq, Row75_ListFrontBack)
{
  CXX14_CONFORMANCE_MEMBER(L, int&, front, ());
  CXX14_CONFORMANCE_MEMBER(L, const int&, front, () const);
  CXX14_CONFORMANCE_MEMBER(L, int&, back, ());
  CXX14_CONFORMANCE_MEMBER(L, const int&, back, () const);
  L l(2, 1);
  const L& cl = l;
  l.front() = 4;
  l.back() = 5;
  EXPECT_EQ(4, cl.front());
  EXPECT_EQ(5, cl.back());
}

// CONFORMANCE-ROW: container-sequences:76
TEST(ApiConfSeq, Row76_ListIterators)
{
  CXX14_CONFORMANCE_MEMBER(L, L::iterator, begin, ());
  CXX14_CONFORMANCE_MEMBER(L, L::const_iterator, begin, () const);
  CXX14_CONFORMANCE_MEMBER(L, L::const_iterator, cbegin, () const);
  CXX14_CONFORMANCE_MEMBER(L, L::iterator, end, ());
  CXX14_CONFORMANCE_MEMBER(L, L::const_iterator, end, () const);
  CXX14_CONFORMANCE_MEMBER(L, L::const_iterator, cend, () const);
  CXX14_CONFORMANCE_MEMBER(L, L::reverse_iterator, rbegin, ());
  CXX14_CONFORMANCE_MEMBER(L, L::const_reverse_iterator, rbegin, () const);
  CXX14_CONFORMANCE_MEMBER(L, L::const_reverse_iterator, crbegin, () const);
  CXX14_CONFORMANCE_MEMBER(L, L::reverse_iterator, rend, ());
  CXX14_CONFORMANCE_MEMBER(L, L::const_reverse_iterator, rend, () const);
  CXX14_CONFORMANCE_MEMBER(L, L::const_reverse_iterator, crend, () const);
  L l(3, 1);
  const L& cl = l;
  std::size_t n = 0;
  for (L::iterator i = l.begin(); i != l.end(); ++i) { ++n; }
  for (L::const_iterator i = cl.cbegin(); i != cl.cend(); ++i) { ++n; }
  for (L::reverse_iterator i = l.rbegin(); i != l.rend(); ++i) { ++n; }
  for (L::const_reverse_iterator i = cl.crbegin(); i != cl.crend(); ++i) { ++n; }
  EXPECT_EQ(12u, n);
}

// CONFORMANCE-ROW: container-sequences:77
TEST(ApiConfSeq, Row77_ListInsert)
{
  CXX14_CONFORMANCE_MEMBER(L, L::iterator, insert, (L::const_iterator, const int&));
  CXX14_CONFORMANCE_MEMBER(L, L::iterator, insert, (L::const_iterator, L::size_type, const int&));
  CXX14_CONFORMANCE_MEMBER_T(L, L::iterator, insert, <int*>, (L::const_iterator, int*, int*));
  CXX14_CONFORMANCE_MEMBER(L, L::iterator, insert, (L::const_iterator, const cxx14::tag<int>&));
  L l(2, 1);
  int data[2] = {5, 6};
  L::iterator i1 = l.insert(l.cbegin(), 7);
  EXPECT_EQ(7, *i1);
  L::iterator i2 = l.insert(l.cend(), 2, 8);
  EXPECT_EQ(8, *i2);
  L::iterator i3 = l.insert(l.cbegin(), data, data + 2);
  EXPECT_EQ(5, *i3);
  int nine = 9;
  L::iterator i4 = l.insert(l.cbegin(), cxx14::move(nine));
  EXPECT_EQ(9, *i4);
  EXPECT_EQ(8u, l.size());
}

// CONFORMANCE-ROW: container-sequences:78
TEST(ApiConfSeq, Row78_ListEmplace)
{
  typedef cxx14::list<Many> LM;
  CXX14_CONFORMANCE_MEMBER(LM, void, emplace_front, ());
  CXX14_CONFORMANCE_MEMBER(LM, void, emplace_front, (const int&, const int&));
  CXX14_CONFORMANCE_MEMBER(LM, void, emplace_back, ());
  CXX14_CONFORMANCE_MEMBER(LM, void, emplace_back, (const int&, const int&));
  CXX14_CONFORMANCE_MEMBER(LM, LM::iterator, emplace, (LM::const_iterator));
  CXX14_CONFORMANCE_MEMBER(LM, LM::iterator, emplace, (LM::const_iterator, const int&));
  CXX14_CONFORMANCE_MEMBER(LM, LM::iterator, emplace, (LM::const_iterator, const int&, const int&));
  LM l;
  l.emplace_front();
  l.emplace_front(1, 2);
  l.emplace_back();
  l.emplace_back(1, 2);
  LM::iterator i0 = l.emplace(l.cend());
  LM::iterator i1 = l.emplace(l.cend(), 1);
  LM::iterator i2 = l.emplace(l.cend(), 1, 2);
  (void)i0; (void)i1; (void)i2;
  EXPECT_EQ(7u, l.size());
}

// CONFORMANCE-ROW: container-sequences:79
TEST(ApiConfSeq, Row79_ListErase)
{
  CXX14_CONFORMANCE_MEMBER(L, L::iterator, erase, (L::const_iterator));
  CXX14_CONFORMANCE_MEMBER(L, L::iterator, erase, (L::const_iterator, L::const_iterator));
  L l(4, 1);
  L::iterator r = l.erase(l.cbegin());
  EXPECT_EQ(3u, l.size());
  EXPECT_TRUE(r == l.begin());
  L::iterator first = l.begin();
  L::iterator last = l.end();
  r = l.erase(first, last);
  EXPECT_TRUE(l.empty());
  EXPECT_TRUE(r == l.end());
}

// CONFORMANCE-ROW: container-sequences:80
TEST(ApiConfSeq, Row80_ListPushPop)
{
  CXX14_CONFORMANCE_MEMBER(L, void, push_back, (const int&));
  CXX14_CONFORMANCE_MEMBER(L, void, push_back, (const cxx14::tag<int>&));
  CXX14_CONFORMANCE_MEMBER(L, void, push_front, (const int&));
  CXX14_CONFORMANCE_MEMBER(L, void, push_front, (const cxx14::tag<int>&));
  CXX14_CONFORMANCE_MEMBER(L, void, pop_back, ());
  CXX14_CONFORMANCE_MEMBER(L, void, pop_front, ());
  L l;
  l.push_back(1);
  int two = 2;
  l.push_back(cxx14::move(two));
  l.push_front(0);
  int minus = -1;
  l.push_front(cxx14::move(minus));
  EXPECT_EQ(4u, l.size());
  l.pop_back();
  l.pop_front();
  EXPECT_EQ(2u, l.size());
}

// CONFORMANCE-ROW: container-sequences:81
TEST(ApiConfSeq, Row81_ListResize)
{
  CXX14_CONFORMANCE_MEMBER(L, void, resize, (L::size_type));
  CXX14_CONFORMANCE_MEMBER(L, void, resize, (L::size_type, const L::value_type&));
  L l(2, 1);
  l.resize(4);
  EXPECT_EQ(4u, l.size());
  l.resize(6, 3);
  EXPECT_EQ(6u, l.size());
  l.resize(1);
  EXPECT_EQ(1u, l.size());
}

// CONFORMANCE-ROW: container-sequences:82
TEST(ApiConfSeq, Row82_ListClear)
{
  CXX14_CONFORMANCE_MEMBER(L, void, clear, ());
  L l(3, 1);
  l.clear();
  EXPECT_TRUE(l.empty());
}

// CONFORMANCE-ROW: container-sequences:83
TEST(ApiConfSeq, Row83_ListSplice)
{
  CXX14_CONFORMANCE_MEMBER(L, void, splice, (L::const_iterator, L&));
  CXX14_CONFORMANCE_MEMBER(L, void, splice, (L::const_iterator, L&, L::const_iterator));
  CXX14_CONFORMANCE_MEMBER(L, void, splice, (L::const_iterator, L&, L::const_iterator, L::const_iterator));
  L a(2, 1);
  L b(2, 2);
  a.splice(a.cend(), b);
  EXPECT_EQ(4u, a.size());
  EXPECT_TRUE(b.empty());
  L c(3, 3);
  a.splice(a.cbegin(), c, c.cbegin());
  EXPECT_EQ(5u, a.size());
  EXPECT_EQ(2u, c.size());
  L d(3, 4);
  a.splice(a.cend(), d, d.cbegin(), d.end());
  EXPECT_EQ(8u, a.size());
  EXPECT_TRUE(d.empty());
}

// CONFORMANCE-ROW: container-sequences:84
TEST(ApiConfSeq, Row84_ListRemove)
{
  CXX14_CONFORMANCE_MEMBER(L, void, remove, (const int&));
  CXX14_CONFORMANCE_MEMBER(L, void, remove_if, (bool (*)(const int&)));
  L l;
  l.push_back(1); l.push_back(2); l.push_back(1);
  l.remove(1);
  EXPECT_EQ(1u, l.size());
  EXPECT_EQ(2, l.front());
  l.push_back(3);
  l.remove_if(odd<int>);
  EXPECT_EQ(1u, l.size());
}

// CONFORMANCE-ROW: container-sequences:85
TEST(ApiConfSeq, Row85_ListUnique)
{
  CXX14_CONFORMANCE_MEMBER(L, void, unique, ());
  CXX14_CONFORMANCE_MEMBER(L, void, unique, (bool (*)(const int&, const int&)));
  L l;
  l.push_back(1); l.push_back(1); l.push_back(2);
  l.unique();
  EXPECT_EQ(2u, l.size());
  l.push_back(2);
  l.unique(same_int);
  EXPECT_EQ(2u, l.size());
}

// CONFORMANCE-ROW: container-sequences:86
TEST(ApiConfSeq, Row86_ListMerge)
{
  CXX14_CONFORMANCE_MEMBER(L, void, merge, (L&));
  CXX14_CONFORMANCE_MEMBER(L, void, merge, (L&, bool (*)(const int&, const int&)));
  L a; a.push_back(1); a.push_back(3);
  L b; b.push_back(2);
  a.merge(b);
  EXPECT_EQ(3u, a.size());
  EXPECT_TRUE(b.empty());
  L c; c.push_back(0);
  L d; d.push_back(4);
  c.merge(d, less_int);
  EXPECT_EQ(2u, c.size());
}

// CONFORMANCE-ROW: container-sequences:87
TEST(ApiConfSeq, Row87_ListSort)
{
  CXX14_CONFORMANCE_MEMBER(L, void, sort, ());
  CXX14_CONFORMANCE_MEMBER(L, void, sort, (bool (*)(const int&, const int&)));
  L l;
  l.push_back(2); l.push_back(1);
  l.sort(less_int);
  EXPECT_EQ(1, l.front());
  l.sort();
  EXPECT_EQ(1, l.front());
}

// CONFORMANCE-ROW: container-sequences:88
TEST(ApiConfSeq, Row88_ListReverse)
{
  CXX14_CONFORMANCE_MEMBER(L, void, reverse, ());
  L l;
  l.push_back(1); l.push_back(2);
  l.reverse();
  EXPECT_EQ(2, l.front());
}

// CONFORMANCE-ROW: container-sequences:89
TEST(ApiConfSeq, Row89_ListSwap)
{
  CXX14_CONFORMANCE_MEMBER(L, void, swap, (L&));
  L a(2, 1);
  L b(3, 2);
  a.swap(b);
  EXPECT_EQ(3u, a.size());
  swap(a, b);
  EXPECT_EQ(2u, a.size());
}

// CONFORMANCE-ROW: container-sequences:90
TEST(ApiConfSeq, Row90_ListComparisons)
{
  CXX14_CONFORMANCE_FUNC_T(bool, conf_eq, <L>, (const L&, const L&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_ne, <L>, (const L&, const L&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_lt, <L>, (const L&, const L&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_le, <L>, (const L&, const L&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_gt, <L>, (const L&, const L&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_ge, <L>, (const L&, const L&));
  L a(2, 1);
  L b(2, 1);
  L c(3, 2);
  EXPECT_TRUE(a == b);
  EXPECT_TRUE(a != c);
  EXPECT_TRUE(a < c);
  EXPECT_TRUE(a <= b);
  EXPECT_TRUE(c > a);
  EXPECT_TRUE(c >= a);
}

// ===========================================================================
// 1.5 forward_list（rows 92-114）
// ===========================================================================

// CONFORMANCE-ROW: container-sequences:92
TEST(ApiConfSeq, Row92_ForwardListAliases)
{
  CXX14_CONFORMANCE_TYPE(FL);
  CXX14_CONFORMANCE_SAME(FL::value_type, int);
  CXX14_CONFORMANCE_SAME(FL::reference, int&);
  CXX14_CONFORMANCE_SAME(FL::const_reference, const int&);
  CXX14_CONFORMANCE_SAME(FL::pointer, int*);
  CXX14_CONFORMANCE_SAME(FL::const_pointer, const int*);
  CXX14_CONFORMANCE_TYPE(FL::iterator);
  CXX14_CONFORMANCE_TYPE(FL::const_iterator);
  CXX14_CONFORMANCE_SAME(FL::size_type, std::size_t);
  CXX14_CONFORMANCE_SAME(FL::difference_type, std::ptrdiff_t);
  FL fl;
  fl.push_front(1);
  FL::iterator i = fl.begin();
  EXPECT_EQ(1, *i);
}

// CONFORMANCE-ROW: container-sequences:93
TEST(ApiConfSeq, Row93_ForwardListConstructors)
{
  FL::allocator_type a;
  FL f0;
  FL f1(a);
  FL f2(3);
  FL f3(3, a);
  FL f4(2, 7);
  FL f5(2, 7, a);
  int data[3] = {1, 2, 3};
  FL f6(data, data + 3);
  FL f7(data, data + 3, a);
  FL f8(f6);
  FL f9(f6, a);
  FL f10(cxx14::move(f8));
  FL f11(cxx14::move(f9), a);
  EXPECT_TRUE(f0.empty());
  EXPECT_EQ(3u, cxx14::distance(f2.begin(), f2.end()));
  EXPECT_EQ(1, *f6.begin());
  EXPECT_EQ(3u, cxx14::distance(f10.begin(), f10.end()));
  CXX14_CONFORMANCE_CTOR(FL, (3));
  CXX14_CONFORMANCE_CTOR(FL, (2, 7));
  CXX14_CONFORMANCE_CTOR(FL, (data, data + 3));
  CXX14_CONFORMANCE_CTOR(FL, (f6));
  CXX14_CONFORMANCE_CTOR(FL, (cxx14::move(f7)));
  (void)f1; (void)f3; (void)f5; (void)f11;
}

// CONFORMANCE-ROW: container-sequences:94
TEST(ApiConfSeq, Row94_ForwardListAssign)
{
  CXX14_CONFORMANCE_MEMBER(FL, FL&, operator=, (const FL&));
  CXX14_CONFORMANCE_MEMBER(FL, FL&, operator=, (const cxx14::tag<FL>&));
  FL a(2, 1);
  FL b(3, 2);
  FL& r = (b = a);
  EXPECT_EQ(&b, &r);
  FL c(2, 5);
  b = cxx14::move(c);
  EXPECT_EQ(2u, cxx14::distance(b.begin(), b.end()));
}

// CONFORMANCE-ROW: container-sequences:95
TEST(ApiConfSeq, Row95_ForwardListAssignForms)
{
  CXX14_CONFORMANCE_MEMBER(FL, void, assign, (FL::size_type, const int&));
  CXX14_CONFORMANCE_MEMBER_T(FL, void, assign, <int*>, (int*, int*));
  int data[3] = {1, 2, 3};
  FL fl(2, 9);
  fl.assign(4, 1);
  EXPECT_EQ(4u, cxx14::distance(fl.begin(), fl.end()));
  fl.assign(data, data + 3);
  EXPECT_EQ(3u, cxx14::distance(fl.begin(), fl.end()));
  EXPECT_EQ(2, *(++fl.begin()));
}

// CONFORMANCE-ROW: container-sequences:96
TEST(ApiConfSeq, Row96_ForwardListGetAllocator)
{
  CXX14_CONFORMANCE_TYPE(FL::allocator_type);
  FL fl(1, 1);
  FL::allocator_type a = fl.get_allocator();
  (void)a;
}

// CONFORMANCE-ROW: container-sequences:97
TEST(ApiConfSeq, Row97_ForwardListBeforeBegin)
{
  CXX14_CONFORMANCE_MEMBER(FL, FL::iterator, before_begin, ());
  CXX14_CONFORMANCE_MEMBER(FL, FL::const_iterator, before_begin, () const);
  CXX14_CONFORMANCE_MEMBER(FL, FL::const_iterator, cbefore_begin, () const);
  FL fl;
  fl.push_front(1);
  const FL& cfl = fl;
  FL::iterator b = fl.before_begin();
  FL::const_iterator cb = cfl.before_begin();
  FL::const_iterator ccb = cfl.cbefore_begin();
  EXPECT_TRUE(++b == fl.begin());
  EXPECT_TRUE(++cb == cfl.begin());
  EXPECT_TRUE(++ccb == cfl.cbegin());
}

// CONFORMANCE-ROW: container-sequences:98
TEST(ApiConfSeq, Row98_ForwardListIterators)
{
  CXX14_CONFORMANCE_MEMBER(FL, FL::iterator, begin, ());
  CXX14_CONFORMANCE_MEMBER(FL, FL::const_iterator, begin, () const);
  CXX14_CONFORMANCE_MEMBER(FL, FL::const_iterator, cbegin, () const);
  CXX14_CONFORMANCE_MEMBER(FL, FL::iterator, end, ());
  CXX14_CONFORMANCE_MEMBER(FL, FL::const_iterator, end, () const);
  CXX14_CONFORMANCE_MEMBER(FL, FL::const_iterator, cend, () const);
  FL fl(3, 1);
  const FL& cfl = fl;
  std::size_t n = 0;
  for (FL::iterator i = fl.begin(); i != fl.end(); ++i) { ++n; }
  for (FL::const_iterator i = cfl.cbegin(); i != cfl.cend(); ++i) { ++n; }
  EXPECT_EQ(6u, n);
}

// CONFORMANCE-ROW: container-sequences:99
TEST(ApiConfSeq, Row99_ForwardListCapacity)
{
  CXX14_CONFORMANCE_MEMBER(FL, bool, empty, () const);
  CXX14_CONFORMANCE_MEMBER(FL, FL::size_type, max_size, () const);
  FL fl;
  EXPECT_TRUE(fl.empty());
  EXPECT_GE(fl.max_size(), (FL::size_type)1);
}

// CONFORMANCE-ROW: container-sequences:100
TEST(ApiConfSeq, Row100_ForwardListFront)
{
  CXX14_CONFORMANCE_MEMBER(FL, int&, front, ());
  CXX14_CONFORMANCE_MEMBER(FL, const int&, front, () const);
  FL fl(2, 1);
  const FL& cfl = fl;
  fl.front() = 7;
  EXPECT_EQ(7, cfl.front());
}

// CONFORMANCE-ROW: container-sequences:101
TEST(ApiConfSeq, Row101_ForwardListInsertAfter)
{
  CXX14_CONFORMANCE_MEMBER(FL, FL::iterator, insert_after,
                            (FL::const_iterator, const int&));
  CXX14_CONFORMANCE_MEMBER(FL, FL::iterator, insert_after,
                            (FL::const_iterator, FL::size_type, const int&));
  CXX14_CONFORMANCE_MEMBER_T(FL, FL::iterator, insert_after, <int*>,
                              (FL::const_iterator, int*, int*));
  CXX14_CONFORMANCE_MEMBER(FL, FL::iterator, insert_after,
                            (FL::const_iterator, const cxx14::tag<int>&));
  FL fl(2, 1);
  int data[2] = {5, 6};
  FL::iterator i1 = fl.insert_after(fl.before_begin(), 7);
  EXPECT_EQ(7, *i1);
  FL::iterator i2 = fl.insert_after(fl.before_begin(), 2, 8);
  EXPECT_EQ(8, *i2);
  FL::iterator i3 = fl.insert_after(fl.before_begin(), data, data + 2);
  EXPECT_EQ(6, *i3);   // C++14：返回最后插入元素（[forwardlist.modifiers]）
  int nine = 9;
  FL::iterator i4 = fl.insert_after(fl.before_begin(), cxx14::move(nine));
  EXPECT_EQ(9, *i4);
  EXPECT_EQ(8u, cxx14::distance(fl.begin(), fl.end()));
}

// CONFORMANCE-ROW: container-sequences:102
TEST(ApiConfSeq, Row102_ForwardListEmplace)
{
  typedef cxx14::forward_list<Many> FLM;
  CXX14_CONFORMANCE_MEMBER(FLM, void, emplace_front, ());
  CXX14_CONFORMANCE_MEMBER(FLM, void, emplace_front, (const int&, const int&));
  CXX14_CONFORMANCE_MEMBER(FLM, FLM::iterator, emplace_after, (FLM::const_iterator));
  CXX14_CONFORMANCE_MEMBER(FLM, FLM::iterator, emplace_after, (FLM::const_iterator, const int&));
  CXX14_CONFORMANCE_MEMBER(FLM, FLM::iterator, emplace_after, (FLM::const_iterator, const int&, const int&));
  FLM fl;
  fl.emplace_front();
  fl.emplace_front(1, 2);
  FLM::iterator i0 = fl.emplace_after(fl.before_begin());
  FLM::iterator i1 = fl.emplace_after(fl.before_begin(), 1);
  FLM::iterator i2 = fl.emplace_after(fl.before_begin(), 1, 2);
  (void)i0; (void)i1; (void)i2;
  EXPECT_EQ(5u, cxx14::distance(fl.begin(), fl.end()));
}

// CONFORMANCE-ROW: container-sequences:103
TEST(ApiConfSeq, Row103_ForwardListEraseAfter)
{
  CXX14_CONFORMANCE_MEMBER(FL, FL::iterator, erase_after, (FL::const_iterator));
  CXX14_CONFORMANCE_MEMBER(FL, FL::iterator, erase_after, (FL::const_iterator, FL::const_iterator));
  FL fl(4, 1);
  FL::iterator r = fl.erase_after(fl.before_begin());
  EXPECT_EQ(3u, cxx14::distance(fl.begin(), fl.end()));
  EXPECT_EQ(fl.begin(), r);
  FL::const_iterator first = fl.cbefore_begin();
  r = fl.erase_after(first, fl.cend());
  EXPECT_TRUE(fl.empty());
  EXPECT_TRUE(r == fl.end());
}

// CONFORMANCE-ROW: container-sequences:104
TEST(ApiConfSeq, Row104_ForwardListPushPop)
{
  CXX14_CONFORMANCE_MEMBER(FL, void, push_front, (const int&));
  CXX14_CONFORMANCE_MEMBER(FL, void, push_front, (const cxx14::tag<int>&));
  CXX14_CONFORMANCE_MEMBER(FL, void, pop_front, ());
  FL fl;
  fl.push_front(1);
  int two = 2;
  fl.push_front(cxx14::move(two));
  EXPECT_EQ(2u, cxx14::distance(fl.begin(), fl.end()));
  fl.pop_front();
  EXPECT_EQ(1, fl.front());
}

// CONFORMANCE-ROW: container-sequences:105
TEST(ApiConfSeq, Row105_ForwardListResize)
{
  CXX14_CONFORMANCE_MEMBER(FL, void, resize, (FL::size_type));
  CXX14_CONFORMANCE_MEMBER(FL, void, resize, (FL::size_type, const FL::value_type&));
  FL fl(2, 1);
  fl.resize(4);
  EXPECT_EQ(4u, cxx14::distance(fl.begin(), fl.end()));
  fl.resize(6, 3);
  EXPECT_EQ(6u, cxx14::distance(fl.begin(), fl.end()));
  fl.resize(1);
  EXPECT_EQ(1u, cxx14::distance(fl.begin(), fl.end()));
}

// CONFORMANCE-ROW: container-sequences:106
TEST(ApiConfSeq, Row106_ForwardListClear)
{
  CXX14_CONFORMANCE_MEMBER(FL, void, clear, ());
  FL fl(3, 1);
  fl.clear();
  EXPECT_TRUE(fl.empty());
}

// CONFORMANCE-ROW: container-sequences:107
TEST(ApiConfSeq, Row107_ForwardListSpliceAfter)
{
  CXX14_CONFORMANCE_MEMBER(FL, void, splice_after, (FL::const_iterator, FL&));
  CXX14_CONFORMANCE_MEMBER(FL, void, splice_after, (FL::const_iterator, FL&, FL::const_iterator));
  CXX14_CONFORMANCE_MEMBER(FL, void, splice_after,
                            (FL::const_iterator, FL&, FL::const_iterator, FL::const_iterator));
  FL a(2, 1);
  FL b(2, 2);
  a.splice_after(a.before_begin(), b);
  EXPECT_EQ(4u, cxx14::distance(a.begin(), a.end()));
  EXPECT_TRUE(b.empty());
  FL c(3, 3);
  a.splice_after(a.before_begin(), c, c.before_begin());
  EXPECT_EQ(5u, cxx14::distance(a.begin(), a.end()));
  EXPECT_EQ(2u, cxx14::distance(c.begin(), c.end()));
  FL d(3, 4);
  a.splice_after(a.before_begin(), d, d.before_begin(), d.end());
  EXPECT_EQ(8u, cxx14::distance(a.begin(), a.end()));
  EXPECT_TRUE(d.empty());
}

// CONFORMANCE-ROW: container-sequences:108
TEST(ApiConfSeq, Row108_ForwardListRemove)
{
  CXX14_CONFORMANCE_MEMBER(FL, void, remove, (const int&));
  CXX14_CONFORMANCE_MEMBER(FL, void, remove_if, (bool (*)(const int&)));
  FL fl;
  fl.push_front(1); fl.push_front(2); fl.push_front(1);
  fl.remove(1);
  EXPECT_EQ(1u, cxx14::distance(fl.begin(), fl.end()));
  EXPECT_EQ(2, fl.front());
  fl.push_front(3);
  fl.remove_if(odd<int>);
  EXPECT_EQ(1u, cxx14::distance(fl.begin(), fl.end()));
}

// CONFORMANCE-ROW: container-sequences:109
TEST(ApiConfSeq, Row109_ForwardListUnique)
{
  CXX14_CONFORMANCE_MEMBER(FL, void, unique, ());
  CXX14_CONFORMANCE_MEMBER(FL, void, unique, (bool (*)(const int&, const int&)));
  FL fl;
  fl.push_front(2); fl.push_front(1); fl.push_front(1);
  fl.unique();
  EXPECT_EQ(2u, cxx14::distance(fl.begin(), fl.end()));
  fl.push_front(1);
  fl.unique(less_int);
  EXPECT_EQ(2u, cxx14::distance(fl.begin(), fl.end()));
}

// CONFORMANCE-ROW: container-sequences:110
TEST(ApiConfSeq, Row110_ForwardListMerge)
{
  CXX14_CONFORMANCE_MEMBER(FL, void, merge, (FL&));
  CXX14_CONFORMANCE_MEMBER(FL, void, merge, (FL&, bool (*)(const int&, const int&)));
  FL a; a.push_front(3); a.push_front(1);
  FL b; b.push_front(2);
  a.merge(b);
  EXPECT_EQ(3u, cxx14::distance(a.begin(), a.end()));
  EXPECT_TRUE(b.empty());
  FL c; c.push_front(0);
  FL d; d.push_front(4);
  c.merge(d, less_int);
  EXPECT_EQ(2u, cxx14::distance(c.begin(), c.end()));
}

// CONFORMANCE-ROW: container-sequences:111
TEST(ApiConfSeq, Row111_ForwardListSort)
{
  CXX14_CONFORMANCE_MEMBER(FL, void, sort, ());
  CXX14_CONFORMANCE_MEMBER(FL, void, sort, (bool (*)(const int&, const int&)));
  FL fl;
  fl.push_front(1); fl.push_front(2);
  fl.sort(less_int);
  EXPECT_EQ(1, fl.front());
  fl.sort();
  EXPECT_EQ(1, fl.front());
}

// CONFORMANCE-ROW: container-sequences:112
TEST(ApiConfSeq, Row112_ForwardListReverse)
{
  CXX14_CONFORMANCE_MEMBER(FL, void, reverse, ());
  FL fl;
  fl.push_front(1); fl.push_front(2);
  fl.reverse();
  EXPECT_EQ(1, fl.front());
}

// CONFORMANCE-ROW: container-sequences:113
TEST(ApiConfSeq, Row113_ForwardListSwap)
{
  CXX14_CONFORMANCE_MEMBER(FL, void, swap, (FL&));
  FL a(2, 1);
  FL b(3, 2);
  a.swap(b);
  EXPECT_EQ(3u, cxx14::distance(a.begin(), a.end()));
  swap(a, b);
  EXPECT_EQ(2u, cxx14::distance(a.begin(), a.end()));
}

// CONFORMANCE-ROW: container-sequences:114
TEST(ApiConfSeq, Row114_ForwardListComparisons)
{
  CXX14_CONFORMANCE_FUNC_T(bool, conf_eq, <FL>, (const FL&, const FL&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_ne, <FL>, (const FL&, const FL&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_lt, <FL>, (const FL&, const FL&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_le, <FL>, (const FL&, const FL&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_gt, <FL>, (const FL&, const FL&));
  CXX14_CONFORMANCE_FUNC_T(bool, conf_ge, <FL>, (const FL&, const FL&));
  FL a(2, 1);
  FL b(2, 1);
  FL c(3, 2);
  EXPECT_TRUE(a == b);
  EXPECT_TRUE(a != c);
  EXPECT_TRUE(a < c);
  EXPECT_TRUE(a <= b);
  EXPECT_TRUE(c > a);
  EXPECT_TRUE(c >= a);
}

// ===========================================================================
// 1.6/1.7 B 类边界（rows 121-124；row 125 门禁未解析，仍探针覆盖 max_size）
// ===========================================================================

// CONFORMANCE-ROW: container-sequences:121
TEST(ApiConfSeq, Row121_EmplaceUpperBoundEight)
{
  // 0~8 元定长重载是契约上界；第 9 元必须无重载（负向
  // tests/negative/container/neg_sequence_vector_emplace_back_9_args.cpp 证明）。
  typedef cxx14::vector<Many> VM8;
  CXX14_CONFORMANCE_MEMBER(VM8, void, emplace_back,
                            (const int&, const int&, const int&, const int&,
                             const int&, const int&, const int&, const int&));
  CXX14_CONFORMANCE_MEMBER(VM8, VM8::iterator, emplace,
                            (VM8::const_iterator, const int&, const int&, const int&,
                             const int&, const int&, const int&, const int&, const int&));
  VM8 v;
  v.emplace_back(1, 2, 3, 4, 5, 6, 7, 8);
  VM8::iterator i = v.emplace(v.cend(), 1, 2, 3, 4, 5, 6, 7, 8);
  (void)i;
  EXPECT_EQ(2u, v.size());
}

// CONFORMANCE-ROW: container-sequences:122
TEST(ApiConfSeq, Row122_MoveOnlyTagEntry)
{
  // C++98 的移动入口是显式 tag 载体：move-only 元素只能走 tag 形态；
  // 拷贝入口要求 CopyInsertable（负向 neg_sequence_move_only_element.cpp）。
  typedef cxx14::vector<MoveOnly> VMO;
  CXX14_CONFORMANCE_MEMBER(VMO, void, push_back, (const cxx14::tag<MoveOnly>&));
  CXX14_CONFORMANCE_MEMBER(VMO, VMO::iterator, insert,
                            (VMO::const_iterator, const cxx14::tag<MoveOnly>&));
  VMO v;
  MoveOnly m(1);
  v.push_back(cxx14::move(m));
  MoveOnly n(2);
  VMO::iterator i = v.insert(v.cbegin(), cxx14::move(n));
  EXPECT_EQ(2, i->v);
  EXPECT_EQ(2u, v.size());
}

// CONFORMANCE-ROW: container-sequences:123
TEST(ApiConfSeq, Row123_ForwardListSpliceAfterEmptyRange)
{
  // B 类继承边界：before_first == before_last == other.before_begin() 的
  // 最左空区间形态与 GCC 6.4 同源（行为测试锁定，不用会泄漏的形态做回归）。
  CXX14_CONFORMANCE_MEMBER(FL, void, splice_after,
                            (FL::const_iterator, FL&, FL::const_iterator, FL::const_iterator));
  FL a(2, 1);
  FL b(2, 2);
  // 契约锁定的是 4 参形态存在性；运行期用非空区间（空区间最左形态与 GCC 6.4
  // 继承边界同源，避免用会泄漏的形态做回归）。
  FL::const_iterator second = b.begin();
  ++second;
  a.splice_after(a.before_begin(), b, b.before_begin(), second);  // 移动 b 首元素
  EXPECT_EQ(3u, cxx14::distance(a.begin(), a.end()));
  EXPECT_EQ(1u, cxx14::distance(b.begin(), b.end()));
}

// CONFORMANCE-ROW: container-sequences:124
TEST(ApiConfSeq, Row124_DequeShrinkToFitCopySemantics)
{
  // B 类：deque::shrink_to_fit 以「临时 vector 逐元素 move_if_noexcept + swap」
  // 复刻，元素搬运为拷贝语义 -> move-only 元素不可用（文档化降级）。
  CXX14_CONFORMANCE_MEMBER(D, void, shrink_to_fit, ());
  D d(2, 1);
  d.shrink_to_fit();
  EXPECT_EQ(2u, d.size());
}

TEST(ApiConfSeq, Row125_MaxSizeAllContainers)
{
  // 契约 §1.7 #125（门禁未解析到该行，仍按契约补探针）：全部容器 max_size
  // 返回 size_type（底层 allocator::max_size 基线口径）。
  CXX14_CONFORMANCE_MEMBER(A3, A3::size_type, max_size, () const);
  CXX14_CONFORMANCE_MEMBER(V, V::size_type, max_size, () const);
  CXX14_CONFORMANCE_MEMBER(D, D::size_type, max_size, () const);
  CXX14_CONFORMANCE_MEMBER(L, L::size_type, max_size, () const);
  CXX14_CONFORMANCE_MEMBER(FL, FL::size_type, max_size, () const);
  A3 a = {{1, 2, 3}};
  V v(1, 1);
  D d(1, 1);
  L l(1, 1);
  FL fl(1, 1);
  EXPECT_GE(a.max_size(), (A3::size_type)3);
  EXPECT_GE(v.max_size(), (V::size_type)1);
  EXPECT_GE(d.max_size(), (D::size_type)1);
  EXPECT_GE(l.max_size(), (L::size_type)1);
  EXPECT_GE(fl.max_size(), (FL::size_type)1);
}

// ===========================================================================
// 附加：覆盖不可由契约行直接表达的合法运行期路径（不新增契约行标记）
// 这些路径均为 A/B 接口语义的一部分（const 反向迭代、deque 扩容/填充插入、
// vector 中间位置 emplace、vector<bool> tag 入口），用于把签名探针同时变成
// 执行覆盖；结构性不可达（异常展开/UB 防御）另见 _review/container-coverage-gaps.md。
// ===========================================================================

TEST(ApiConfSeq, Extra_ConstReverseIterators)
{
  A3 a = {{1, 2, 3}};
  const A3& ca = a;
  EXPECT_EQ(1, *(ca.rend() - 1));
  EXPECT_TRUE(ca.rend() != ca.rbegin());
  D d(3, 1);
  const D& cd = d;
  EXPECT_EQ(1, *cd.rbegin());
  EXPECT_TRUE(cd.rend() != cd.rbegin());
  L l(3, 1);
  const L& cl = l;
  EXPECT_EQ(1, *cl.rbegin());
  EXPECT_TRUE(cl.rend() != cl.rbegin());
  V v(3, 1);
  const V& cv = v;
  EXPECT_EQ(1, *cv.rbegin());
  EXPECT_TRUE(cv.rend() != cv.rbegin());
  EXPECT_TRUE(cv.empty() == false);
  EXPECT_EQ(1, cv.back());
  EXPECT_EQ(1, cv.front());
}

TEST(ApiConfSeq, Extra_VectorEmplaceMiddleAndMany)
{
  // 中间位置 emplace（非 begin/end）覆盖 0 元/多元素的 else 分支。
  VM vm;
  vm.push_back(Many());
  VM::iterator i0 = vm.emplace(vm.begin());
  VM::iterator i1 = vm.emplace(vm.begin(), 1);
  VM::iterator i2 = vm.emplace(vm.begin(), 1, 2);
  VM::iterator i3 = vm.emplace(vm.begin(), 1, 2, 3);
  VM::iterator i4 = vm.emplace(vm.begin(), 1, 2, 3, 4);
  VM::iterator i5 = vm.emplace(vm.begin(), 1, 2, 3, 4, 5);
  VM::iterator i6 = vm.emplace(vm.begin(), 1, 2, 3, 4, 5, 6);
  VM::iterator i7 = vm.emplace(vm.begin(), 1, 2, 3, 4, 5, 6, 7);
  VM::iterator i8 = vm.emplace(vm.begin(), 1, 2, 3, 4, 5, 6, 7, 8);
  (void)i0; (void)i1; (void)i2; (void)i3; (void)i4;
  (void)i5; (void)i6; (void)i7; (void)i8;
  EXPECT_EQ(10u, vm.size());
  V v(1, 1);
  V::iterator p0 = v.emplace(v.begin());
  V::iterator p1 = v.emplace(v.begin(), 2);
  (void)p0; (void)p1;
  EXPECT_EQ(3u, v.size());
}

TEST(ApiConfSeq, Extra_VectorBoolTagAndSwap)
{
  VB src(2, true);
  VB moved(cxx14::move(src));
  EXPECT_EQ(2u, moved.size());
  VB src2(3, false);
  VB::allocator_type a;
  VB moved2(cxx14::move(src2), a);
  EXPECT_EQ(3u, moved2.size());
  VB self(1, true);
  self = cxx14::move(self);     // 自 tag 赋值守卫（自移动后状态未指定；只要求可用）
  self.push_back(true);
  EXPECT_FALSE(self.empty());
  VB other(2, true);
  self.swap(other);
  EXPECT_EQ(2u, self.size());
  self = other;                 // 拷贝赋值
  EXPECT_EQ(2u, self.size());
}

TEST(ApiConfSeq, Extra_DequeGrowthAndFillInsert)
{
  // 触发 _M_reserve_map_at_back/front 的 map 重分配（初始 map 仅 8 节点）。
  D d;
  for (int i = 0; i < 800; ++i) { d.push_back(i); }
  for (int i = 0; i < 800; ++i) { d.push_front(i); }
  EXPECT_EQ(1600u, d.size());
  // 填充插入跨多个节点（>512/节点）覆盖 _M_fill_insert 的多节点 fill。
  D big;
  big.insert(big.begin(), (D::size_type)700, 7);
  EXPECT_EQ(700u, big.size());
  D mid(3, 1);
  typedef cxx14::deque<Many> DM;
  DM dm;
  dm.emplace(dm.begin());
  dm.emplace(dm.end());
  DM::iterator middle = dm.begin();
  ++middle;
  dm.emplace(middle, 1);        // 中间位置（非 begin/end）
  (void)dm;
  // deque 中间位置 0 元 emplace 走 value_type() 分支（__p 非 begin/end）
  D dmid(2, 1);
  D::iterator pos = dmid.begin();
  ++pos;
  D::iterator r = dmid.emplace(pos);
  (void)r;
  EXPECT_EQ(3u, dmid.size());
  (void)mid;
}

TEST(ApiConfSeq, Extra_ShrinkTightDequeMapRealloc)
{
  // shrink_to_fit 已是紧凑状态 -> __vector_shrink_to_fit 返回 false 分支
  V tight(3, 1);
  tight.shrink_to_fit();
  EXPECT_LE(tight.capacity(), tight.size() * 2);
  // deque map 重分配：初始 map 8 节点（8*512 容量），需超过两端空位才触发
  D big;
  for (int i = 0; i < 5000; ++i) { big.push_back(i); }
  for (int i = 0; i < 5000; ++i) { big.push_front(i); }
  EXPECT_EQ(10000u, big.size());
  // 填充插入跨 >=3 节点（每节点 512 元素）覆盖 fill(deque_iterator) 中段循环
  D big2;
  big2.insert(big2.cbegin(), (D::size_type)1200, 7);
  EXPECT_EQ(1200u, big2.size());
  // const_iterator 形态的 tag / fill 插入（契约 C++14 签名）
  D tags(2, 1);
  int x1 = 5;
  D::iterator t1 = tags.insert(tags.cbegin(), cxx14::move(x1));
  int x2 = 6;
  D::iterator t2 = tags.insert(tags.begin(), cxx14::move(x2));
  D::iterator t3 = tags.insert(tags.cbegin(), (D::size_type)2, 9);
  (void)t1; (void)t2; (void)t3;
  EXPECT_EQ(6u, tags.size());
}

TEST(ApiConfSeq, Extra_VectorBoolMoveAssign)
{
  VB src(3, true);
  VB dst(1, false);
  VB::allocator_type a;
  dst = cxx14::move(src);       // 分配器相等 -> O(1) 接管路径
  EXPECT_EQ(3u, dst.size());
  VB src2(2, true);
  VB dst2(a);
  dst2 = cxx14::move(src2);     // 构造后分派
  EXPECT_EQ(2u, dst2.size());
}

TEST(ApiConfSeq, Extra_ForcedOverloadsAndBranches)
{
  // 强制经成员指针调用 const_iterator 形态的 tag/fill insert 重载（确保命中的
  // 是 C++14 承诺的那一条，而不是重载解析到相邻形态）。
  D d(2, 1);
  typedef D::iterator (D::*d_tag_t)(D::const_iterator, const cxx14::tag<int>&);
  d_tag_t dtag = static_cast<d_tag_t>(&D::insert);
  int x1 = 1;
  cxx14::tag<int> dtagv(x1);          // move(int) 对算术类型返回 int&（拷贝）；
  D::iterator r1 = (d.*dtag)(d.cbegin(), dtagv);  // 显式构造 tag 才能实例化 tag 重载
  (void)r1;
  typedef D::iterator (D::*d_fill_t)(D::const_iterator, D::size_type, const int&);
  d_fill_t dfill = static_cast<d_fill_t>(&D::insert);
  D::iterator r2 = (d.*dfill)(d.cbegin(), (D::size_type)2, 3);
  (void)r2;
  L l;
  typedef void (L::*l_pb_t)(const cxx14::tag<int>&);
  l_pb_t lpb = static_cast<l_pb_t>(&L::push_back);
  int y1 = 1;
  cxx14::tag<int> lpbv(y1);
  (l.*lpb)(lpbv);
  typedef L::iterator (L::*l_ins_t)(L::const_iterator, const cxx14::tag<int>&);
  l_ins_t lins = static_cast<l_ins_t>(&L::insert);
  int y2 = 2;
  cxx14::tag<int> linsv(y2);
  (l.*lins)(l.cbegin(), linsv);
  FL fl;
  typedef void (FL::*fl_pf_t)(const cxx14::tag<int>&);
  fl_pf_t flpf = static_cast<fl_pf_t>(&FL::push_front);
  int y3 = 3;
  cxx14::tag<int> flpfv(y3);
  (fl.*flpf)(flpfv);
  typedef FL::iterator (FL::*fl_ins_t)(FL::const_iterator, const cxx14::tag<int>&);
  fl_ins_t flins = static_cast<fl_ins_t>(&FL::insert_after);
  int y4 = 4;
  cxx14::tag<int> flinsv(y4);
  (fl.*flins)(fl.cbegin(), flinsv);
  EXPECT_EQ(2u, l.size());
  EXPECT_EQ(2u, cxx14::distance(fl.begin(), fl.end()));
  // vector<bool> 自拷贝赋值守卫（operator=(const vector&) 的 this==&__x 分支）
  VB vb(2, true);
  VB &vbself = vb;  // 经引用做自赋值（避免 -Wself-assign-overloaded）
  vb = vbself;
  EXPECT_EQ(2u, vb.size());
  // deque map 重分配：清空后保留大 map，再推到边界触发 _M_reallocate_map 的
  // “map 有富余 -> 原地平移 copy/copy_backward”分支。
  D recycle;
  for (int i = 0; i < 6000; ++i) { recycle.push_back(i); }
  recycle.clear();
  for (int i = 0; i < 8000; ++i) { recycle.push_back(i); }
  for (int i = 0; i < 8000; ++i) { recycle.push_front(i); }
  EXPECT_EQ(16000u, recycle.size());
  // deque::assign(n,v) 跨多节点 -> 覆盖 fill(deque_iterator) 的中段节点循环
  D df(600, 1);
  df.assign((D::size_type)1500, 7);
  EXPECT_EQ(1500u, df.size());
}

TEST(ApiConfSeq, Extra_ExplicitTagEntries)
{
  // 契约的 tag 入口是 C++14 T&& 的 C++98 载体；算术类型 move() 返回 int&
  // （等价拷贝），因此显式构造 tag 才能实例化并执行这些重载。
  D d(2, 1);
  int a = 1;
  cxx14::tag<int> ta(a);
  d.push_back(ta);
  int b = 2;
  cxx14::tag<int> tb(b);
  d.push_front(tb);
  int c = 3;
  cxx14::tag<int> tc(c);
  D::iterator di = d.insert(d.cbegin(), tc);
  (void)di;
  L l(2, 1);
  int e = 4;
  cxx14::tag<int> te(e);
  l.push_back(te);
  int f = 5;
  cxx14::tag<int> tf(f);
  l.push_front(tf);
  int g = 6;
  cxx14::tag<int> tg(g);
  L::iterator li = l.insert(l.cbegin(), tg);
  (void)li;
  FL fl(2, 1);
  int h = 7;
  cxx14::tag<int> th(h);
  fl.push_front(th);
  int i = 8;
  cxx14::tag<int> ti(i);
  FL::iterator fi = fl.insert_after(fl.cbegin(), ti);
  (void)fi;
  EXPECT_EQ(5u, l.size());
  EXPECT_EQ(4u, cxx14::distance(fl.begin(), fl.end()));
  // vector<bool> 显式 tag 构造/赋值/插入
  VB sv(2, false);
  cxx14::tag<VB> tsv(sv);      // 容器 tag 载体（vector<bool> 的移动构造入口）
  VB vmoved(tsv);
  (void)vmoved;
  VB self(2, true);
  cxx14::tag<VB> tself(self);
  self = tself;                // tag 自赋值守卫
  VB other(2, true);
  cxx14::tag<VB> tother(other);
  self = tother;               // 相等 allocator 的 O(1) 接管
  EXPECT_EQ(2u, self.size());
}
