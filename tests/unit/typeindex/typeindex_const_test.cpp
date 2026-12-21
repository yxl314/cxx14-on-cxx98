// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// typeindex 单元测试 · const 对象 / const 成员 / hash const / 平台差异（1.1.1 属性轮）
//
// 契约行：A1–A12（type_index 成员、hash<type_index> 特化）、A13–A15（容器键）、
// B1/B2（跨 TU/内部链接身份、hash_code 数值只测关系）。
//
// 覆盖维度（接口属性审查范围 §2.1 / §2.11 / §3）：
//   1. 全部比较成员（==/!=/</<=/>/>=）与 hash_code()/name() 以 **const 成员**
//      声明：const type_index 对象/const& 上可调用；const 成员函数指针取证；
//   2. hash<type_index> 的 **const 函子**可调用（C++14 [unord.hash] 的
//      Callable with const 要求）；result_type/argument_type 与 const 拷贝；
//   3. const type_index 作有序/无序容器键（含 const 容器上的 find/count）；
//   4. 平台差异边界（只锁不变量，不锁数值）：hash_code 进程内稳定、相等类型
//      同值、与 hash<type_index>() 一致；name() 非空且与宿主一致；
//      before 顺序委托一致性；hash 数值不与宿主 std::type_index 比较。
//
// 纯 C++98：无标准版本分支；1.1.5 已将 10 处无条件 noexcept 映射为 C++98
// `throw()`（契约 §1 A1–A12/A16 异常保证列）；C++14 标准模式对拍见
// tests/cxx14/typeindex/typeindex_cxx14_spec_test.cpp。

#include <gtest/gtest.h>

#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <string>
#include <typeinfo>

namespace
{

struct ConstAlpha
{
};

struct ConstBeta
{
};

typedef cxx14::type_index cxx_type_index;
typedef cxx14::hash<cxx14::type_index> cxx_type_index_hash;

struct ConstKeyHolder
{
  explicit ConstKeyHolder(const std::type_info &info) : key(info) {}

  // const 成员持有并观察 const type_index：比较/哈希/取值全部 const 路径。
  bool same(const ConstKeyHolder &other) const { return key == other.key; }

  std::size_t hash() const { return key.hash_code(); }

  const cxx_type_index key;
};

} // namespace

// CONTRACT: typeindex:A1
TEST(TypeIndexConst, ConstObjectComparisonsAndObservers)
{
  const cxx_type_index alpha(typeid(ConstAlpha));
  const cxx_type_index alpha_again(typeid(ConstAlpha));
  const cxx_type_index beta(typeid(ConstBeta));
  const cxx_type_index &alpha_ref = alpha;

  // 六个比较在 const 对象上全部可调用。
  EXPECT_TRUE(alpha == alpha_again);
  EXPECT_TRUE(alpha_ref == alpha_again);
  EXPECT_FALSE(alpha == beta);
  EXPECT_TRUE(alpha != beta);
  EXPECT_FALSE(alpha != alpha_again);
  EXPECT_FALSE(alpha < alpha_again);
  EXPECT_TRUE(alpha <= alpha_again);
  EXPECT_TRUE(alpha >= alpha_again);
  EXPECT_FALSE(alpha > alpha_again);

  // 序关系与宿主 type_info::before 委托一致（不锁具体顺序）。
  EXPECT_EQ(typeid(ConstAlpha).before(typeid(ConstBeta)), alpha < beta);
  EXPECT_EQ(typeid(ConstBeta).before(typeid(ConstAlpha)), alpha > beta);
  EXPECT_EQ(!typeid(ConstBeta).before(typeid(ConstAlpha)), alpha <= beta);
  EXPECT_EQ(!typeid(ConstAlpha).before(typeid(ConstBeta)), alpha >= beta);

  // const 对象上的 hash_code/name 观察者。
  EXPECT_EQ(alpha.hash_code(), alpha_ref.hash_code());
  EXPECT_EQ(alpha.hash_code(), alpha_again.hash_code());
  EXPECT_TRUE(alpha.name() != 0);
  EXPECT_STREQ(typeid(ConstAlpha).name(), alpha.name());
  EXPECT_TRUE(std::string(alpha.name()) == std::string(alpha_ref.name()));
}

// CONTRACT: typeindex:A4
// CONTRACT: typeindex:A5
// CONTRACT: typeindex:A6
// CONTRACT: typeindex:A7
// CONTRACT: typeindex:A8
// CONTRACT: typeindex:A9
TEST(TypeIndexConst, ConstMemberFunctionPointers)
{
  const cxx_type_index alpha(typeid(ConstAlpha));
  const cxx_type_index beta(typeid(ConstBeta));

  // 成员函数指针的 const 形态：能取址即证明成员为 const 限定。
  typedef bool (cxx_type_index::*CompareMember)(
      const cxx_type_index &) const;
  typedef std::size_t (cxx_type_index::*HashCodeMember)() const;
  typedef const char *(cxx_type_index::*NameMember)() const;

  CompareMember equal = &cxx_type_index::operator==;
  CompareMember not_equal = &cxx_type_index::operator!=;
  CompareMember less = &cxx_type_index::operator<;
  CompareMember less_equal = &cxx_type_index::operator<=;
  CompareMember greater = &cxx_type_index::operator>;
  CompareMember greater_equal = &cxx_type_index::operator>=;
  HashCodeMember hash_code = &cxx_type_index::hash_code;
  NameMember name = &cxx_type_index::name;

  EXPECT_TRUE((alpha.*equal)(alpha));
  EXPECT_TRUE((alpha.*not_equal)(beta));
  EXPECT_EQ((alpha.*less)(beta), alpha < beta);
  EXPECT_EQ((alpha.*less_equal)(beta), alpha <= beta);
  EXPECT_EQ((alpha.*greater)(beta), alpha > beta);
  EXPECT_EQ((alpha.*greater_equal)(beta), alpha >= beta);
  EXPECT_EQ((alpha.*hash_code)(), alpha.hash_code());
  EXPECT_STREQ((alpha.*name)(), alpha.name());

  // 成员指针在 const 对象上的调用不等同于非 const 重载：上面全部编译通过即证明
  // type_index 没有把观察者误声明为非 const。
}

// CONTRACT: typeindex:A10
// CONTRACT: typeindex:B2
TEST(TypeIndexConst, ConstHashFunctorAndHasherCopy)
{
  const cxx_type_index_hash hasher = cxx_type_index_hash();
  const cxx_type_index alpha(typeid(ConstAlpha));
  const cxx_type_index beta(typeid(ConstBeta));

  // const 函子可调用（[unord.hash] Callable with const）。
  const cxx_type_index_hash::result_type alpha_hash = hasher(alpha);
  EXPECT_EQ(alpha.hash_code(), alpha_hash);
  EXPECT_EQ(hasher(alpha), hasher(alpha));
  const cxx_type_index_hash::argument_type &argument = alpha;
  EXPECT_EQ(alpha_hash, hasher(argument));

  // 临时/右值实参可用（const& 形参）。
  EXPECT_EQ(alpha.hash_code(), hasher(cxx_type_index(typeid(ConstAlpha))));

  // 函子的 const 拷贝/赋值后行为不变。
  const cxx_type_index_hash hasher_copy(hasher);
  EXPECT_EQ(alpha_hash, hasher_copy(alpha));
  cxx_type_index_hash hasher_assigned;
  hasher_assigned = hasher;
  const cxx_type_index_hash &hasher_assigned_ref = hasher_assigned;
  EXPECT_EQ(alpha_hash, hasher_assigned_ref(alpha));

  // 相等类型同 hash（标准唯一硬性要求）；不要求不同类数值不同。
  EXPECT_EQ(hasher(alpha), hasher(cxx_type_index(typeid(ConstAlpha))));
  (void)beta;
}

// CONTRACT: typeindex:A13
// CONTRACT: typeindex:A14
TEST(TypeIndexConst, ConstTypeIndexAsContainerKey)
{
  // 有序容器：const 容器上的 find/count，键为 const type_index。
  cxx14::set<cxx_type_index> ordered;
  ordered.insert(cxx_type_index(typeid(ConstAlpha)));
  ordered.insert(cxx_type_index(typeid(ConstBeta)));
  const cxx14::set<cxx_type_index> &const_ordered = ordered;
  EXPECT_EQ(1u, const_ordered.count(cxx_type_index(typeid(ConstAlpha))));
  EXPECT_TRUE(const_ordered.find(cxx_type_index(typeid(ConstAlpha)))
              != const_ordered.end());

  // 无序容器：hash<type_index> 以 const 函子参与，键为 const type_index。
  cxx14::unordered_set<cxx_type_index> hashed;
  hashed.insert(cxx_type_index(typeid(ConstAlpha)));
  hashed.insert(cxx_type_index(typeid(ConstBeta)));
  hashed.insert(cxx_type_index(typeid(ConstAlpha)));
  const cxx14::unordered_set<cxx_type_index> &const_hashed = hashed;
  EXPECT_EQ(2u, const_hashed.size());
  EXPECT_TRUE(const_hashed.find(cxx_type_index(typeid(ConstBeta)))
              != const_hashed.end());

  // 自定义 const 键持有者：const 成员函数内做比较/哈希。
  const ConstKeyHolder holder_alpha(typeid(ConstAlpha));
  const ConstKeyHolder holder_alpha_again(typeid(ConstAlpha));
  const ConstKeyHolder holder_beta(typeid(ConstBeta));
  EXPECT_TRUE(holder_alpha.same(holder_alpha_again));
  EXPECT_FALSE(holder_alpha.same(holder_beta));
  EXPECT_EQ(holder_alpha.hash(), holder_alpha_again.hash());
}

// CONTRACT: typeindex:A2
// CONTRACT: typeindex:A3
// CONTRACT: typeindex:A12
TEST(TypeIndexConst, ConstValueSemanticsAndCvIdentity)
{
  const cxx_type_index source(typeid(ConstAlpha));
  const cxx_type_index copy(source);
  EXPECT_TRUE(copy == source);
  EXPECT_EQ(copy.hash_code(), source.hash_code());

  cxx_type_index assigned(typeid(ConstBeta));
  assigned = source;
  EXPECT_TRUE(assigned == source);

  // cv 变换：type_index 是值类型，cv 不引入新类型。
  EXPECT_TRUE((cxx14::is_const<const cxx_type_index>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::remove_cv<const cxx_type_index>::type,
               cxx_type_index>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::remove_cv<const volatile cxx_type_index>::type,
               cxx_type_index>::value));
}

// CONTRACT: typeindex:A11
// CONTRACT: typeindex:B2
TEST(TypeIndexConst, PlatformInvariantsOnly)
{
  const cxx_type_index alpha(typeid(ConstAlpha));
  const cxx_type_index alpha_again(typeid(ConstAlpha));
  const cxx_type_index beta(typeid(ConstBeta));

  // name()：非空指针、同类型稳定、与宿主 typeid().name() 一致（内容实现定义）。
  EXPECT_TRUE(alpha.name() != 0);
  EXPECT_STREQ(alpha.name(), alpha_again.name());
  EXPECT_STREQ(typeid(ConstAlpha).name(), alpha.name());

  // hash_code()：进程内稳定 + 相等类型同值；数值不跨实现承诺，
  // 因此不与 std::type_index 数值比较（B2）。
  EXPECT_EQ(alpha.hash_code(), alpha_again.hash_code());
  EXPECT_EQ(alpha.hash_code(), cxx_type_index(typeid(ConstAlpha)).hash_code());
  EXPECT_EQ(alpha.hash_code(), alpha.hash_code());

  // before 与 operator< 委托一致（顺序依宿主 ABI，只锁一致性）。
  EXPECT_EQ(typeid(ConstAlpha).before(typeid(ConstBeta)), alpha < beta);
  EXPECT_EQ(beta < alpha, typeid(ConstBeta).before(typeid(ConstAlpha)));
}
