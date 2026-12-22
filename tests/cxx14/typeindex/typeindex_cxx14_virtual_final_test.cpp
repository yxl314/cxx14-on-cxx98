// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// 1.1.7 属性审查（virtual/override/final）· typeindex · C++14 标准模式测试
//
// 审计结论（证据化）：typeindex 模块的两个公开类都不是多态类，模块内不存在
// 虚函数、虚析构、override/final 标注或类层次（含内部类）：
//   1. cxx14::type_index：单指针薄封装（const std::type_info* _M_target，
//      private 成员），无基类、无虚函数、无虚析构、无用户声明的析构/拷贝/
//      赋值/移动，非 final（标准 [type.index] 不要求也不允许标记 final），
//      公开成员函数均为非虚且带 CXX14_DETAIL_NOEXCEPT；
//   2. cxx14::hash<cxx14::type_index>：空类仿函数，`operator()` 非虚、带
//      CXX14_DETAIL_NOEXCEPT，无基类、无虚析构、非 final；
//   3. RTTI：模块不实现 type_info，只持有宿主 const std::type_info* 并委托
//      比较/`before`/`name`；用户 final 类型与其多态基类在 RTTI 下照常工作
//      （`typeid` 对 final 类型合法，动态类型仍由 type_info 决定）；
//   4. 访问控制：`_M_target` private，仅公开成员函数可访问（负向
//      neg_typeindex_private_member_not_accessible.cpp 锁定）；
//   5. 非多态证据：`dynamic_cast<void*>(&value)` 必须编译失败（负向
//      neg_typeindex_not_polymorphic.cpp 锁定）；`-Wsuggest-override` 探针
//      零告警；`sizeof` 与 `const std::type_info*` 一致（无 vptr 空间）。
//
// 本文件只 include 公开聚合头与标准库/gtest；不引用 CXX14_DETAIL_* 宏或
// cxx14::detail:: 命名空间（测试纯度 R14）。
// CONTRACT: typeindex:A1
// CONTRACT: typeindex:A2
// CONTRACT: typeindex:A4
// CONTRACT: typeindex:A5
// CONTRACT: typeindex:A6
// CONTRACT: typeindex:A7
// CONTRACT: typeindex:A8
// CONTRACT: typeindex:A9
// CONTRACT: typeindex:A10
// CONTRACT: typeindex:A11
// CONTRACT: typeindex:A12
// CONTRACT: typeindex:A16

#include <cxx14/typeindex/typeindex.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <functional>
#include <string>
#include <type_traits>
#include <typeindex>
#include <typeinfo>
#include <utility>

namespace
{

namespace cxx14_std_mode_selfcheck
{
// 纯语言 C++14 标记：C++14 起 constexpr 函数体允许循环/局部变量（1.1.5 起口径）。
constexpr int sum_to_six()
{
  int total = 0;
  for (int i = 1; i <= 3; ++i)
    total += i;
  return total;
}

static_assert(sum_to_six() == 6, "必须以 C++14 标准模式编译");
}

typedef ::cxx14::type_index cxx14_ti;
typedef ::std::type_index std_ti;
typedef ::cxx14::hash< ::cxx14::type_index> cxx14_ti_hash;
typedef ::std::hash< ::std::type_index> std_ti_hash;

// ---- 声明层证据：两个公开类均非多态、非 final、无虚析构/抽象/虚基类 ----
static_assert(std::is_class<cxx14_ti>::value, "type_index 是类类型");
static_assert(!std::is_polymorphic<cxx14_ti>::value,
              "type_index 无任何虚函数（非多态类）");
static_assert(!std::has_virtual_destructor<cxx14_ti>::value,
              "type_index 无虚析构");
static_assert(!std::is_abstract<cxx14_ti>::value, "type_index 无纯虚函数");
static_assert(!std::is_final<cxx14_ti>::value,
              "type_index 不是 final（标准可派生）");
static_assert(std::is_standard_layout<cxx14_ti>::value,
              "type_index 保持标准布局（单指针成员）");
static_assert(std::is_trivially_copyable<cxx14_ti>::value,
              "type_index 保持可平凡拷贝");
static_assert(std::is_trivially_destructible<cxx14_ti>::value,
              "type_index 析构平凡且非虚");
static_assert(!std::is_default_constructible<cxx14_ti>::value,
              "type_index 无默认构造（与 1.1.5 口径一致）");
static_assert(std::is_copy_constructible<cxx14_ti>::value,
              "type_index 可拷贝构造");
static_assert(std::is_copy_assignable<cxx14_ti>::value,
              "type_index 可拷贝赋值");
static_assert(std::is_nothrow_copy_constructible<cxx14_ti>::value,
              "type_index 拷贝构造不抛");
static_assert(std::is_nothrow_copy_assignable<cxx14_ti>::value,
              "type_index 拷贝赋值不抛");
static_assert(std::is_nothrow_destructible<cxx14_ti>::value,
              "type_index 隐式析构不抛");

// 与宿主 std::type_index 对拍：类层次属性逐项一致。
static_assert(std::is_polymorphic<cxx14_ti>::value ==
                  std::is_polymorphic<std_ti>::value,
              "多态性对拍一致（均非多态）");
static_assert(std::has_virtual_destructor<cxx14_ti>::value ==
                  std::has_virtual_destructor<std_ti>::value,
              "虚析构对拍一致（均无）");
static_assert(std::is_abstract<cxx14_ti>::value ==
                  std::is_abstract<std_ti>::value,
              "抽象性对拍一致（均非抽象）");
static_assert(std::is_final<cxx14_ti>::value ==
                  std::is_final<std_ti>::value,
              "final 属性对拍一致（均非 final）");
static_assert(std::is_standard_layout<cxx14_ti>::value ==
                  std::is_standard_layout<std_ti>::value,
              "标准布局对拍一致");
static_assert(std::is_trivially_copyable<cxx14_ti>::value ==
                  std::is_trivially_copyable<std_ti>::value,
              "平凡拷贝对拍一致");
static_assert(std::is_default_constructible<cxx14_ti>::value ==
                  std::is_default_constructible<std_ti>::value,
              "默认构造对拍一致（均不可默认构造）");
static_assert(std::is_nothrow_destructible<cxx14_ti>::value ==
                  std::is_nothrow_destructible<std_ti>::value,
              "析构异常规范对拍一致");

// 无 vptr 的直接证据：单指针大小且与宿主薄封装同宽。
static_assert(sizeof(cxx14_ti) == sizeof(const ::std::type_info *),
              "type_index 只含一个 type_info 指针（无 vptr/无额外成员）");
static_assert(sizeof(cxx14_ti) == sizeof(std_ti),
              "type_index 与 std::type_index 同宽");

// 仿函数类层次属性。
static_assert(std::is_class<cxx14_ti_hash>::value, "hash 是类类型");
static_assert(!std::is_polymorphic<cxx14_ti_hash>::value,
              "hash<type_index> 非多态");
static_assert(!std::has_virtual_destructor<cxx14_ti_hash>::value,
              "hash<type_index> 无虚析构");
static_assert(!std::is_abstract<cxx14_ti_hash>::value,
              "hash<type_index> 无纯虚函数");
static_assert(!std::is_final<cxx14_ti_hash>::value,
              "hash<type_index> 非 final");
static_assert(std::is_empty<cxx14_ti_hash>::value,
              "hash<type_index> 保持空类（无状态）");
static_assert(std::is_default_constructible<cxx14_ti_hash>::value,
              "hash<type_index> 可默认构造");
static_assert(std::is_nothrow_default_constructible<cxx14_ti_hash>::value,
              "hash<type_index> 默认构造不抛");
static_assert(std::is_copy_constructible<cxx14_ti_hash>::value,
              "hash<type_index> 可拷贝构造");
static_assert(std::is_trivially_copyable<cxx14_ti_hash>::value,
              "hash<type_index> 可平凡拷贝");
static_assert(!std::is_polymorphic<cxx14_ti_hash>::value ==
                  !std::is_polymorphic<std_ti_hash>::value,
              "hash 多态性对拍一致（均非多态）");
static_assert(std::is_empty<cxx14_ti_hash>::value ==
                  std::is_empty<std_ti_hash>::value,
              "hash 空类对拍一致");

// 异常规范：隐式特殊成员不抛；公开构造/哈希不抛（其余 10 处 noexcept 逐项由
// 1.1.5 既有 typeindex_cxx14_spec_test.cpp 复核，见 1.1.7 报告）。
static_assert(
    noexcept(cxx14_ti(std::declval<const ::std::type_info &>())) ==
        noexcept(std_ti(std::declval<const ::std::type_info &>())),
    "type_index 构造异常规范与宿主对拍一致");
static_assert(
    noexcept(std::declval<cxx14_ti_hash &>()(
        std::declval<const cxx14_ti &>())) ==
        noexcept(std::declval<std_ti_hash &>()(
            std::declval<const std_ti &>())),
    "hash<type_index>::operator() 异常规范与宿主对拍一致");

// 可派生性证据：两个公开类均保持非 final（标准不禁止派生；派生对象无 vptr）。
class derived_index : public cxx14_ti
{
public:
  explicit derived_index(const ::std::type_info &info) : cxx14_ti(info) {}
  int tag() const { return 7; }
};

struct derived_hash : cxx14_ti_hash
{
};

static_assert(std::is_base_of<cxx14_ti, derived_index>::value,
              "type_index 可作为公开基类（非 final）");
static_assert(std::is_base_of<cxx14_ti_hash, derived_hash>::value,
              "hash<type_index> 可作为公开基类（非 final）");
static_assert(std::is_convertible<derived_index &, cxx14_ti &>::value,
              "派生类可转换为 type_index 引用");
static_assert(!std::is_polymorphic<derived_index>::value,
              "type_index 的派生类也不被库引入多态性");
static_assert(std::is_nothrow_destructible<derived_index>::value,
              "派生类析构仍不抛（基类析构非虚且不抛）");

// 用户侧 final 类型与多态类：RTTI 动态类型不因 final 改变。
struct poly_base
{
  virtual ~poly_base() {}
  virtual int tag() const { return 1; }
};

struct poly_leaf final : poly_base
{
  int tag() const override { return 2; }
};

struct plain_final final
{
  int value;
};

static_assert(std::is_final<poly_leaf>::value, "poly_leaf 为用户 final 多态类");
static_assert(std::is_polymorphic<poly_leaf>::value, "poly_leaf 多态");
static_assert(std::is_final<plain_final>::value, "plain_final 为用户 final 普通类");
static_assert(!std::is_polymorphic<plain_final>::value, "plain_final 非多态");

// RTTI 可用性：typeid 对 final 类型/多态引用合法且与宿主同源。
inline const ::std::type_info &final_type_info(const poly_base &base)
{
  return typeid(base);
}

TEST(TypeIndexCxx14VirtualFinal, PublicClassesAreNonPolymorphicAndNonFinal)
{
  // 编译期已在上面逐项锁定；运行期复核薄封装语义与可派生。
  EXPECT_EQ(sizeof(cxx14_ti), sizeof(const ::std::type_info *));
  EXPECT_EQ(sizeof(cxx14_ti), sizeof(std_ti));

  cxx14_ti int_index(typeid(int));
  cxx14_ti int_index_again(typeid(int));
  EXPECT_EQ(std::string(int_index.name()), std::string(typeid(int).name()));
  EXPECT_TRUE(int_index == int_index_again);
  EXPECT_TRUE(int_index <= int_index_again);
  EXPECT_TRUE(int_index >= int_index_again);
  EXPECT_FALSE(int_index != int_index_again);
  EXPECT_FALSE(int_index < int_index_again);
  EXPECT_FALSE(int_index > int_index_again);
  EXPECT_EQ(int_index.hash_code(), int_index_again.hash_code());

  derived_index derived(typeid(int));
  EXPECT_EQ(7, derived.tag());
  cxx14_ti sliced = derived;
  EXPECT_TRUE(sliced == int_index);
  EXPECT_FALSE(sliced != int_index);

  derived_hash hash_fn;
  EXPECT_EQ(int_index.hash_code(), hash_fn(int_index));
  cxx14_ti_hash base_hash;
  EXPECT_EQ(base_hash(int_index), hash_fn(sliced));
}

TEST(TypeIndexCxx14VirtualFinal, RttiWorksForFinalAndPolymorphicUserTypes)
{
  poly_leaf leaf;
  poly_base &base_ref = leaf;
  const ::std::type_info &dynamic_info = final_type_info(base_ref);

  // 动态类型是 final 派生类，而不是静态引用类型 poly_base。
  cxx14_ti dynamic_index(dynamic_info);
  cxx14_ti leaf_index(typeid(poly_leaf));
  cxx14_ti base_index(typeid(poly_base));
  EXPECT_TRUE(dynamic_index == leaf_index);
  EXPECT_FALSE(dynamic_index == base_index);
  EXPECT_EQ(std::string(typeid(poly_leaf).name()),
            std::string(dynamic_index.name()));
  EXPECT_EQ(2, base_ref.tag());
}

TEST(TypeIndexCxx14VirtualFinal, OrderingNameAndHashMatchHostForFinalTypes)
{
  const cxx14_ti indexes[] = {
      cxx14_ti(typeid(int)), cxx14_ti(typeid(long)),
      cxx14_ti(typeid(poly_base)), cxx14_ti(typeid(poly_leaf)),
      cxx14_ti(typeid(plain_final)), cxx14_ti(typeid(void *))};
  const std_ti std_indexes[] = {
      std_ti(typeid(int)), std_ti(typeid(long)),
      std_ti(typeid(poly_base)), std_ti(typeid(poly_leaf)),
      std_ti(typeid(plain_final)), std_ti(typeid(void *))};
  const std::size_t count = sizeof(indexes) / sizeof(indexes[0]);

  cxx14_ti_hash cxx14_hash;
  for (std::size_t i = 0; i < count; ++i)
  {
    EXPECT_STREQ(std::string(std_indexes[i].name()).c_str(),
                 std::string(indexes[i].name()).c_str());
    EXPECT_EQ(cxx14_hash(indexes[i]), indexes[i].hash_code());
    EXPECT_EQ(indexes[i].hash_code(), cxx14_ti(indexes[i]).hash_code());
    EXPECT_EQ(indexes[i] == indexes[i], std_indexes[i] == std_indexes[i]);
  }

  // 六比较与宿主 std::type_index 逐对一致；同时验证严格弱序公理。
  for (std::size_t i = 0; i < count; ++i)
  {
    for (std::size_t j = 0; j < count; ++j)
    {
      const bool same = indexes[i] == indexes[j];
      const bool less = indexes[i] < indexes[j];
      const bool greater = indexes[i] > indexes[j];
      const bool less_equal = indexes[i] <= indexes[j];
      const bool greater_equal = indexes[i] >= indexes[j];
      const bool different = indexes[i] != indexes[j];

      EXPECT_EQ(same, std_indexes[i] == std_indexes[j]);
      EXPECT_EQ(less, std_indexes[i] < std_indexes[j]);
      EXPECT_EQ(greater, std_indexes[i] > std_indexes[j]);
      EXPECT_EQ(less_equal, std_indexes[i] <= std_indexes[j]);
      EXPECT_EQ(greater_equal, std_indexes[i] >= std_indexes[j]);
      EXPECT_EQ(different, std_indexes[i] != std_indexes[j]);

      EXPECT_EQ(same, !different);
      EXPECT_EQ(less, !greater && !same);
      EXPECT_EQ(less_equal, !greater);
      EXPECT_EQ(greater_equal, !less);
      EXPECT_FALSE(less && same);
      EXPECT_FALSE(less && greater);
    }
  }
}

TEST(TypeIndexCxx14VirtualFinal, HashAndAccessControlStayUsableForDerivedTypes)
{
  // 派生类经公开继承使用；切片后仍按 type_info 身份比较。
  derived_index derived(typeid(double));
  cxx14_ti direct(typeid(double));
  cxx14_ti copied(derived);
  EXPECT_TRUE(copied == direct);
  EXPECT_EQ(direct.hash_code(), copied.hash_code());
  EXPECT_FALSE(copied.hash_code() == cxx14_ti(typeid(int)).hash_code());

  // hash 仿函数可派生、可默认构造；节点/键值语义不受多态影响。
  derived_hash derived_fn;
  cxx14_ti_hash base_fn;
  EXPECT_EQ(base_fn(direct), derived_fn(direct));
  EXPECT_EQ(base_fn(direct), direct.hash_code());

  // 名称与宿主一致（薄封装不改变 RTTI 字符串）。
  EXPECT_STREQ(typeid(double).name(), direct.name());
  EXPECT_STREQ(std_ti(typeid(double)).name(), direct.name());
}

} // namespace
