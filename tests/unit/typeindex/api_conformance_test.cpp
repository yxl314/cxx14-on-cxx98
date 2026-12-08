/* ===========================================================================
 * typeindex 模块 · 公开接口签名级一致性探针（v8.3 接口级防逃逸）
 *
 * 目的：把 docs/test-contract/typeindex.md §1 的每一条 A/B 契约行变成
 * 「可编译的精确签名检查 + 真实调用」。行为正确性由 typeindex_test.cpp /
 * oracle 差分保证；本文件负责行为测试抓不到的那一类缺陷：
 *   - 接口不存在 / 重载缺失            → 编译失败（正是要的 bug 信号）
 *   - 返回类型不符（如承诺 iterator 却返回 void）
 *   - 参数类型 / 引用性 / 常量性不符
 *   - 类模板/别名未提供
 *
 * 门禁：tools/conformance_guard.py 强制每个 A/B 契约行有
 * `// CONFORMANCE-ROW: typeindex:<行号>` 标记，且标记块内必须有
 * CXX14_CONFORMANCE_* 宏（空标记不允许）；探针文件禁止条件编译。
 * =========================================================================== */

#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <typeinfo>

#include "api_probe/conformance.hpp"

namespace
{

typedef cxx14::type_index TI;
typedef cxx14::hash<cxx14::type_index> TIHash;
// 含逗号的模板实参类型用 typedef 命名（宏实参里的逗号会拆分参数）
typedef cxx14::map<TI, int> TIOmap;
typedef cxx14::unordered_map<TI, int> TIOumap;

} // namespace

// A1 构造：标准无 explicit，参数为 const std::type_info&（隐式 + 直接初始化）
TEST(ApiConformanceTypeIndex, A1_ConstructFromTypeInfo)
{
  // CONFORMANCE-ROW: typeindex:A1
  const std::type_info& info = typeid(int);
  TI implicit_copy_init = info;      // 非 explicit：拷贝初始化必须成立
  TI direct_init(info);              // 直接初始化
  CXX14_CONFORMANCE_IMPLICIT(TI, info);
  CXX14_CONFORMANCE_IMPLICIT(TI, typeid(int));
  EXPECT_EQ(implicit_copy_init, direct_init);
  CXX14_CONFORMANCE_TYPE(TI);
}

// A2 拷贝构造：CopyConstructible
TEST(ApiConformanceTypeIndex, A2_CopyConstructor)
{
  // CONFORMANCE-ROW: typeindex:A2
  TI src(typeid(double));
  TI copied(src);
  TI copy_init = src;
  CXX14_CONFORMANCE_CTOR(TI, (src));
  CXX14_CONFORMANCE_CTOR(TI, (typeid(int)));
  EXPECT_EQ(src, copied);
  EXPECT_EQ(src, copy_init);
}

// A3 拷贝赋值：CopyAssignable（返回 type_index&）
TEST(ApiConformanceTypeIndex, A3_CopyAssignment)
{
  // CONFORMANCE-ROW: typeindex:A3
  TI a(typeid(int));
  TI b(typeid(double));
  TI& r = (b = a);
  EXPECT_EQ(&r, &b);
  EXPECT_EQ(b, a);
  CXX14_CONFORMANCE_MEMBER(TI, TI&, operator=, (const TI&));
}

// A4 operator==
TEST(ApiConformanceTypeIndex, A4_EqualityOperator)
{
  // CONFORMANCE-ROW: typeindex:A4
  CXX14_CONFORMANCE_MEMBER(TI, bool, operator==, (const TI&) const);
  TI a(typeid(int));
  TI b(typeid(int));
  TI c(typeid(long));
  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a == c);
}

// A5 operator!=
TEST(ApiConformanceTypeIndex, A5_InequalityOperator)
{
  // CONFORMANCE-ROW: typeindex:A5
  CXX14_CONFORMANCE_MEMBER(TI, bool, operator!=, (const TI&) const);
  TI a(typeid(int));
  TI c(typeid(long));
  EXPECT_TRUE(a != c);
  EXPECT_FALSE(a != a);
}

// A6 operator<
TEST(ApiConformanceTypeIndex, A6_LessOperator)
{
  // CONFORMANCE-ROW: typeindex:A6
  CXX14_CONFORMANCE_MEMBER(TI, bool, operator<, (const TI&) const);
  TI a(typeid(int));
  TI b(typeid(long));
  EXPECT_TRUE((a < b) == (a < b));
  EXPECT_FALSE(a < a);
}

// A7 operator<=
TEST(ApiConformanceTypeIndex, A7_LessEqualOperator)
{
  // CONFORMANCE-ROW: typeindex:A7
  CXX14_CONFORMANCE_MEMBER(TI, bool, operator<=, (const TI&) const);
  TI a(typeid(int));
  TI b(typeid(long));
  EXPECT_TRUE(a <= a);
  EXPECT_TRUE((a <= b) == !(b < a));
}

// A8 operator>
TEST(ApiConformanceTypeIndex, A8_GreaterOperator)
{
  // CONFORMANCE-ROW: typeindex:A8
  CXX14_CONFORMANCE_MEMBER(TI, bool, operator>, (const TI&) const);
  TI a(typeid(int));
  TI b(typeid(long));
  EXPECT_TRUE((a > b) == (b < a));
  EXPECT_FALSE(a > a);
}

// A9 operator>=
TEST(ApiConformanceTypeIndex, A9_GreaterEqualOperator)
{
  // CONFORMANCE-ROW: typeindex:A9
  CXX14_CONFORMANCE_MEMBER(TI, bool, operator>=, (const TI&) const);
  TI a(typeid(int));
  TI b(typeid(long));
  EXPECT_TRUE(a >= a);
  EXPECT_TRUE((a >= b) == !(a < b));
}

// A10 hash_code()：返回 std::size_t，const 成员
TEST(ApiConformanceTypeIndex, A10_HashCode)
{
  // CONFORMANCE-ROW: typeindex:A10
  CXX14_CONFORMANCE_MEMBER(TI, std::size_t, hash_code, () const);
  TI a(typeid(int));
  TI b(typeid(int));
  std::size_t ha = a.hash_code();
  std::size_t hb = b.hash_code();
  EXPECT_EQ(ha, hb);
}

// A11 name()：返回 const char*，const 成员
TEST(ApiConformanceTypeIndex, A11_Name)
{
  // CONFORMANCE-ROW: typeindex:A11
  CXX14_CONFORMANCE_MEMBER(TI, const char*, name, () const);
  TI a(typeid(int));
  const char* n = a.name();
  ASSERT_TRUE(n != 0);
  EXPECT_EQ(std::string(n), std::string(typeid(int).name()));
}

// A12 hash<type_index> 特化：result_type/argument_type + operator()
TEST(ApiConformanceTypeIndex, A12_HashSpecialization)
{
  // CONFORMANCE-ROW: typeindex:A12
  CXX14_CONFORMANCE_TYPE(TIHash);
  CXX14_CONFORMANCE_SAME(TIHash::result_type, std::size_t);
  CXX14_CONFORMANCE_SAME(TIHash::argument_type, TI);
  CXX14_CONFORMANCE_MEMBER(TIHash, std::size_t, operator(), (const TI&) const);
  TI a(typeid(int));
  TIHash h;
  TIHash h_copy(h);
  EXPECT_EQ(h(a), a.hash_code());
  EXPECT_EQ(h_copy(a), a.hash_code());
}

// A13 作有序容器键：set / map / multiset
TEST(ApiConformanceTypeIndex, A13_OrderedContainerKey)
{
  // CONFORMANCE-ROW: typeindex:A13
  CXX14_CONFORMANCE_TYPE(cxx14::set<TI>);
  CXX14_CONFORMANCE_TYPE(TIOmap);
  CXX14_CONFORMANCE_TYPE(cxx14::multiset<TI>);

  cxx14::set<TI> s;
  s.insert(TI(typeid(int)));
  s.insert(TI(typeid(double)));
  EXPECT_EQ(static_cast<std::size_t>(2), s.size());
  EXPECT_TRUE(s.find(TI(typeid(int))) != s.end());

  TIOmap m;
  m[TI(typeid(int))] = 7;
  EXPECT_EQ(7, m[TI(typeid(int))]);

  cxx14::multiset<TI> ms;
  ms.insert(TI(typeid(int)));
  ms.insert(TI(typeid(int)));
  EXPECT_EQ(static_cast<std::size_t>(2), ms.size());
}

// A14 作无序容器键：unordered_set / unordered_map（hash<type_index> + ==）
TEST(ApiConformanceTypeIndex, A14_UnorderedContainerKey)
{
  // CONFORMANCE-ROW: typeindex:A14
  CXX14_CONFORMANCE_TYPE(cxx14::unordered_set<TI>);
  CXX14_CONFORMANCE_TYPE(TIOumap);

  cxx14::unordered_set<TI> us;
  us.insert(TI(typeid(int)));
  us.insert(TI(typeid(int)));
  us.insert(TI(typeid(double)));
  EXPECT_EQ(static_cast<std::size_t>(2), us.size());
  EXPECT_TRUE(us.find(TI(typeid(int))) != us.end());

  TIOumap um;
  um[TI(typeid(int))] = 11;
  EXPECT_EQ(11, um[TI(typeid(int))]);
}

// A15 unordered_*<type_index> 的 swap（成员 / ADL / std::swap 三形态）
TEST(ApiConformanceTypeIndex, A15_UnorderedContainerSwap)
{
  // CONFORMANCE-ROW: typeindex:A15
  CXX14_CONFORMANCE_TYPE(cxx14::unordered_set<TI>);
  CXX14_CONFORMANCE_TYPE(TIOumap);

  cxx14::unordered_set<TI> a;
  cxx14::unordered_set<TI> b;
  a.insert(TI(typeid(int)));
  b.insert(TI(typeid(double)));
  a.swap(b);
  EXPECT_TRUE(a.find(TI(typeid(double))) != a.end());
  EXPECT_TRUE(b.find(TI(typeid(int))) != b.end());

  TIOumap m1;
  TIOumap m2;
  m1[TI(typeid(int))] = 1;
  m2[TI(typeid(double))] = 2;
  using cxx14::swap;
  swap(m1, m2);
  EXPECT_EQ(2, m1[TI(typeid(double))]);
  EXPECT_EQ(1, m2[TI(typeid(int))]);
}

// A16 与宿主 std::type_info 互操作：由 typeid 构造、name 一致、==/< 委托一致
TEST(ApiConformanceTypeIndex, A16_HostTypeInfoInterop)
{
  // CONFORMANCE-ROW: typeindex:A16
  CXX14_CONFORMANCE_TYPE(TI);

  const std::type_info& i1 = typeid(int);
  const std::type_info& i2 = typeid(long);
  TI a(i1);
  TI b(i2);
  EXPECT_EQ(a.name(), i1.name());
  EXPECT_TRUE((a == b) == (i1 == i2));
  EXPECT_TRUE((a < b) == i1.before(i2));
}
