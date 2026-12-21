// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// typeindex 单元测试 · 左右值调用 / ref 比较与哈希边界（1.1.2 属性轮：ref 限定）
//
// 契约行：A1（type_info 构造）、A2/A3（拷贝语义）、A4–A9（六个比较成员，均
// `const` 取 const& 形参）、A10（hash_code）、A11（name）、A12（hash<type_index>
// 特化：result_type/argument_type、`size_t operator()(const type_index&) const`）、
// A13/A14（有序/无序容器键）。
//
// 覆盖维度（接口属性审查范围 §2.2 / §2.12 / §3）：
//   1. **右值（临时）type_index** 上的全部比较/name/hash_code 调用；比较结果与
//      宿主 type_info::before / operator== 委托一致（顺序本身实现定义，只锁委托）；
//   2. ref 边界：比较/哈希成员取 `const type_index&`，右值实参与左值实参同形；
//      name() 返回的 `const char*` 指向 type_info 静态存储，临时 type_index 析构
//      后仍有效；
//   3. hash<type_index>：const 函子、临时函子、右值实参调用；成员函数指针签名
//      `size_t (hash::*)(const type_index&) const` 取证；
//   4. 右值作容器键：cxx14 有序/无序容器与宿主 std::set/std::map/std::vector；
//   5. 临时类型不可绑定非 const 左值引用（与 std 同一语言规则），可绑定 const&
//      并延长生命周期。
//
// 纯 C++98：C++98 的“右值”即临时量产生的 prvalue；不拼写 `T&&`。C++14 std 的
// type_index 没有任何 ref-qualified 成员（比较/哈希/name 均 `const` const& 形参），
// 本测试以“右值可调用全部成员”锁定该边界（若将来误加 `&&` 限定会在此编译失败）。

#include <gtest/gtest.h>

#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <typeinfo>
#include <vector>

namespace
{

struct ValueCategoryAlpha
{
};

struct ValueCategoryBeta
{
};

// ref 绑定探针：T(typeid(int)) 是 prvalue，*(T*)0 是左值。
template <typename T>
struct type_index_binding_probe
{
  template <typename U>
  static char nonconst_lref(U &);

  template <typename U>
  static char (&nonconst_lref(...))[2];

  template <typename U>
  static char const_lref(U const &);

  template <typename U>
  static char (&const_lref(...))[2];

  enum
  {
    lvalue_to_nonconst_ref = (sizeof(nonconst_lref<T>(*(T *)0)) == 1 ? 1 : 0),
    rvalue_to_nonconst_ref =
        (sizeof(nonconst_lref<T>(T(typeid(int)))) == 1 ? 1 : 0),
    rvalue_to_const_ref =
        (sizeof(const_lref<T>(T(typeid(int)))) == 1 ? 1 : 0)
  };
};

typedef cxx14::type_index value_category_index;
typedef cxx14::hash<cxx14::type_index> value_category_hash;
typedef type_index_binding_probe<value_category_index> type_index_binding;

} // namespace

// CONTRACT: typeindex:A4
// CONTRACT: typeindex:A5
// CONTRACT: typeindex:A6
// CONTRACT: typeindex:A7
// CONTRACT: typeindex:A8
// CONTRACT: typeindex:A9
TEST(TypeIndexValueCategory, RvalueComparisonDelegatesToHostBefore)
{
  const std::type_info &alpha = typeid(ValueCategoryAlpha);
  const std::type_info &beta = typeid(ValueCategoryBeta);

  // 临时 type_index 作为两侧操作数。
  EXPECT_EQ(alpha == beta,
            value_category_index(alpha) == value_category_index(beta));
  EXPECT_EQ(alpha != beta,
            value_category_index(alpha) != value_category_index(beta));
  EXPECT_EQ(alpha.before(beta),
            value_category_index(alpha) < value_category_index(beta));
  EXPECT_EQ(!beta.before(alpha),
            value_category_index(alpha) <= value_category_index(beta));
  EXPECT_EQ(beta.before(alpha),
            value_category_index(alpha) > value_category_index(beta));
  EXPECT_EQ(!alpha.before(beta),
            value_category_index(alpha) >= value_category_index(beta));

  // 右值 vs 左值 / 左值 vs 右值。
  value_category_index lvalue(alpha);
  EXPECT_TRUE(lvalue == value_category_index(alpha));
  EXPECT_TRUE(value_category_index(alpha) == lvalue);
  EXPECT_FALSE(lvalue < value_category_index(alpha));
  EXPECT_TRUE(lvalue <= value_category_index(alpha));
  EXPECT_TRUE(lvalue >= value_category_index(alpha));
  EXPECT_FALSE(lvalue > value_category_index(alpha));

  // 右值 vs 右值（同一类型）。
  EXPECT_TRUE(value_category_index(alpha) == value_category_index(alpha));
  EXPECT_FALSE(value_category_index(alpha) != value_category_index(alpha));
}

// CONTRACT: typeindex:A10
// CONTRACT: typeindex:A11
TEST(TypeIndexValueCategory, RvalueNameAndHashCode)
{
  const std::type_info &alpha = typeid(ValueCategoryAlpha);

  // 临时对象上的 name()/hash_code()：稳定且与宿主一致（hash 数值不跨实现承诺，
  // 只锁“相等 type_index 同值 + 进程内稳定”，契约 B2）。
  const char *rvalue_name = value_category_index(alpha).name();
  EXPECT_TRUE(rvalue_name != 0);
  EXPECT_STREQ(alpha.name(), rvalue_name);
  EXPECT_EQ(value_category_index(alpha).hash_code(),
            value_category_index(alpha).hash_code());
  EXPECT_EQ(value_category_index(alpha).hash_code(),
            value_category_index(alpha).hash_code());
  EXPECT_STREQ(value_category_index(alpha).name(),
               value_category_index(alpha).name());

  // name() 指针指向 type_info 的静态存储：临时 type_index 析构后仍有效。
  const char *kept = value_category_index(alpha).name();
  EXPECT_STREQ(alpha.name(), kept);
  EXPECT_STREQ(typeid(ValueCategoryBeta).name(),
               value_category_index(typeid(ValueCategoryBeta)).name());
}

// CONTRACT: typeindex:A12
TEST(TypeIndexValueCategory, HashFunctorConstRefArgumentBoundary)
{
  const value_category_index value(typeid(ValueCategoryAlpha));
  const value_category_hash hasher = value_category_hash();

  // const 函子 + 左值/右值实参；临时函子调用（const operator() 可在右值上调用）。
  EXPECT_EQ(value.hash_code(), hasher(value));
  EXPECT_EQ(value.hash_code(),
            hasher(value_category_index(typeid(ValueCategoryAlpha))));
  EXPECT_EQ(value.hash_code(),
            value_category_hash()(value_category_index(typeid(ValueCategoryAlpha))));
  EXPECT_EQ(value.hash_code(), value_category_hash()(value));

  // 成员函数指针签名取证：`size_t (hash::*)(const type_index&) const`。
  std::size_t (value_category_hash::*call)(const value_category_index &) const =
      &value_category_hash::operator();
  EXPECT_EQ(value.hash_code(), (hasher.*call)(value));
  EXPECT_EQ(value.hash_code(), (value_category_hash().*call)(value));

  // 类型成员（A12）：result_type = size_t、argument_type = type_index。
  EXPECT_TRUE((cxx14::is_same<value_category_hash::result_type,
                              std::size_t>::value));
  EXPECT_TRUE((cxx14::is_same<value_category_hash::argument_type,
                              value_category_index>::value));
}

// CONTRACT: typeindex:A1
TEST(TypeIndexValueCategory, RefBindingBoundaries)
{
  // 临时 type_index 只能绑定 const 左值引用；非 const 左值引用在语言层面拒绝。
  EXPECT_TRUE((bool)(type_index_binding::lvalue_to_nonconst_ref));
  EXPECT_FALSE((bool)(type_index_binding::rvalue_to_nonconst_ref));
  EXPECT_TRUE((bool)(type_index_binding::rvalue_to_const_ref));

  // const& 绑定临时并延长生命周期（后续语句中仍可比较/哈希）。
  const value_category_index &bound =
      value_category_index(typeid(ValueCategoryAlpha));
  EXPECT_TRUE(bound == value_category_index(typeid(ValueCategoryAlpha)));
  EXPECT_EQ(bound.hash_code(),
            value_category_index(typeid(ValueCategoryAlpha)).hash_code());
  EXPECT_STREQ(typeid(ValueCategoryAlpha).name(), bound.name());
}

// CONTRACT: typeindex:A2
// CONTRACT: typeindex:A3
TEST(TypeIndexValueCategory, CopyAndAssignmentFromRvalue)
{
  const std::type_info &alpha = typeid(ValueCategoryAlpha);

  value_category_index copied((value_category_index(alpha)));
  EXPECT_TRUE(copied == value_category_index(alpha));
  EXPECT_EQ(copied.hash_code(), value_category_index(alpha).hash_code());

  value_category_index assigned(typeid(ValueCategoryBeta));
  assigned = value_category_index(alpha);
  EXPECT_TRUE(assigned == value_category_index(alpha));

  // 宿主 type_info 隐式转换构造（A1：非 explicit）。
  value_category_index from_type_info = alpha;
  EXPECT_TRUE(from_type_info == value_category_index(alpha));
}

// CONTRACT: typeindex:A13
// CONTRACT: typeindex:A14
TEST(TypeIndexValueCategory, RvalueKeysInContainers)
{
  const std::type_info &alpha = typeid(ValueCategoryAlpha);
  const std::type_info &beta = typeid(ValueCategoryBeta);

  // cxx14 有序容器：右值键插入、临时键查找/计数。
  cxx14::set<value_category_index> ordered;
  ordered.insert(value_category_index(alpha));
  ordered.insert(value_category_index(beta));
  EXPECT_EQ(2u, ordered.size());
  EXPECT_EQ(1u, ordered.count(value_category_index(alpha)));
  EXPECT_TRUE(ordered.find(value_category_index(beta)) != ordered.end());

  cxx14::map<value_category_index, int> mapped;
  mapped[value_category_index(alpha)] = 1;
  mapped[value_category_index(beta)] = 2;
  EXPECT_EQ(1, mapped[value_category_index(alpha)]);

  // cxx14 无序容器：右值键走 hash<type_index> 的 const 函子路径。
  cxx14::unordered_set<value_category_index> hashed;
  hashed.insert(value_category_index(alpha));
  hashed.insert(value_category_index(beta));
  hashed.insert(value_category_index(alpha));
  EXPECT_EQ(2u, hashed.size());
  EXPECT_TRUE(hashed.find(value_category_index(alpha)) != hashed.end());

  // 宿主标准库容器：std::less 走 operator<（A13），右值键/临时键可用。
  std::set<value_category_index> host_ordered;
  host_ordered.insert(value_category_index(alpha));
  host_ordered.insert(value_category_index(beta));
  EXPECT_EQ(2u, host_ordered.size());
  EXPECT_TRUE(host_ordered.find(value_category_index(alpha))
              != host_ordered.end());

  std::map<value_category_index, int> host_mapped;
  host_mapped[value_category_index(alpha)] = 3;
  EXPECT_EQ(3, host_mapped[value_category_index(alpha)]);

  std::vector<value_category_index> host_vector;
  host_vector.push_back(value_category_index(alpha));
  host_vector.push_back(value_category_index(beta));
  EXPECT_EQ(2u, host_vector.size());
  EXPECT_TRUE(host_vector[0] == value_category_index(alpha));
}
