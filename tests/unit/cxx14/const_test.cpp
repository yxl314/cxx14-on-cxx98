// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 伞头单元测试（六）：const / volatile / mutable 属性族（1.1.1 第一轮）。
//
// 审计面（docs/验证/1.1.1/umbrella-version.md）：伞头 cxx14.hpp 与版本头
// version.hpp 本身没有自己的运行时语义，const 族的落点是「经伞头聚合导出的
// const 属性」与「版本宏/版本函数的 const 常量语义」：
//   * 版本宏可用于常量表达式（数组界 / 枚举 / 命名空间 const / 类内 static const）
//     且三元组 == 编码 == 版本串一致（契约 #8）；
//   * 版本函数返回 `const char*`（只读指针；非 const 指针赋值编译期拒绝由负向
//     探针锁定），内容嵌入 CXX14_VERSION_STRING（契约 #8）；
//   * 伞头聚合导出的 const 限定静态成员（integral_constant::value、is_same/
//     true_type/false_type::value、tuple_size::value、ratio::num/den）可读且可
//     在 const 上下文使用（契约 #1/#2）；
//   * 只 include 伞头时，17 个模块代表性公开类型在 **const 对象/const 引用** 上
//     的观察器可用（容器/智能指针/chrono/tuple/utility/functional/bitset/
//     typeindex/concurrency/iterator/atomic/error/memory/algorithm 等，
//     契约 #1/#2/#3/#9）；
//   * 伞头重复包含幂等；版本宏/版本函数不因包含次数变化（契约 #3）。
//
// 只包含公开入口：<cxx14/cxx14.hpp>（含重复包含）与 <cxx14/version.hpp>；
// 无平台/编译器/语言标准分支（版本宏的 `#if` 可用性由外部探针
// `/home/wpx/桌面/tmp/cxx14-111-probes-umbrella/version_if_probe.cpp` 锁定，
// 避免测试 TU 内出现条件编译分支）。
#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>
// 重复包含幂等（契约 #3 的包含面部分，也覆盖伞头 include guard）。
#include <cxx14/cxx14.hpp>
// 顶层公开基础头（契约 #8 的版本入口；与伞头包含等价）。
#include <cxx14/version.hpp>

#include <sstream>
#include <string>
#include <typeinfo>

namespace
{

// 版本宏必须可用于常量表达式（契约 #8）：编码 == 三元组展开、ATLEAST 单调、
// 可作数组界/枚举值/命名空间 const（任一条不成立本 TU 编译失败）。
typedef char version_is_encoded
  [(CXX14_VERSION == CXX14_VERSION_MAJOR * 10000 + CXX14_VERSION_MINOR * 100
                  + CXX14_VERSION_PATCH)
       ? 1
       : -1];
typedef char version_atleast_guard_is_constant_expression
  [(CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR,
                          CXX14_VERSION_PATCH)
    && !CXX14_VERSION_ATLEAST(100, 0, 0))
       ? 1
       : -1];

enum { version_enum_value = CXX14_VERSION };
const int version_namespace_const = CXX14_VERSION;
char version_array_bound[(CXX14_VERSION > 0) ? 1 : -1];

struct version_static_holder
{
  static const int value = CXX14_VERSION;
};
const int version_static_holder::value;

// 各聚合模块的代表性 const 观察者辅助类型：只用于读 const 对象。
struct move_const_probe
{
  int value;
  explicit move_const_probe(int v) : value(v) { }
  move_const_probe(const cxx14::tag<move_const_probe> &other)
    : value(other.get().value) { }
};

} // namespace

// CONTRACT: cxx14:8 —— 版本宏可用于常量表达式：数组界、枚举、命名空间 const、
// 类内 static const，且三元组 == 编码 == 版本串三者一致。
TEST(UmbrellaConst, VersionMacrosUsableInConstContexts)
{
  EXPECT_EQ(1u, sizeof(version_array_bound));
  EXPECT_EQ(0, static_cast<int>(version_array_bound[0]));
  EXPECT_EQ(CXX14_VERSION, static_cast<int>(version_enum_value));
  EXPECT_EQ(CXX14_VERSION, version_namespace_const);
  EXPECT_EQ(CXX14_VERSION, version_static_holder::value);

  EXPECT_EQ(CXX14_VERSION_MAJOR * 10000 + CXX14_VERSION_MINOR * 100
              + CXX14_VERSION_PATCH,
            CXX14_VERSION);
  EXPECT_TRUE((bool)(CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR,
                                           CXX14_VERSION_MINOR,
                                           CXX14_VERSION_PATCH)));
  EXPECT_FALSE((bool)(CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR + 1, 0, 0)));

  std::ostringstream expected;
  expected << CXX14_VERSION_MAJOR << '.' << CXX14_VERSION_MINOR << '.'
           << CXX14_VERSION_PATCH;
  const std::string version_string(CXX14_VERSION_STRING);
  EXPECT_EQ(expected.str(), version_string);
}

// CONTRACT: cxx14:8 —— 版本函数返回 `const char*`：可赋给 const 指针、内容稳定、
// 嵌入编译期版本串；const 指针可绑定到 const char* const（只读语义）。
TEST(UmbrellaConst, VersionFunctionReturnsConstCString)
{
  const char *version = cxx14::smart_ptr_module_version();
  ASSERT_TRUE(version != 0);
  EXPECT_TRUE(version[0] != '\0');
  // 精确期望常量（src/libs.cpp 唯一实现）：模块名 + 编译期版本串 + 构建标识；
  // 同时覆盖「非空」「含 CXX14_VERSION_STRING」「含 cxx14」。
  EXPECT_STREQ("cxx14::smart_ptr " CXX14_VERSION_STRING
               " (pure C++98, ported from GCC 6.4 libstdc++)",
               version);

  const char *const const_version = version;
  EXPECT_STREQ(const_version, cxx14::smart_ptr_module_version());
  EXPECT_TRUE(std::string(const_version).find(CXX14_VERSION_STRING)
              != std::string::npos);
}

// CONTRACT: cxx14:1 —— 伞头聚合导出的 const 限定静态成员可读且可用于 const
// 上下文（C++14 对应 static constexpr 成员；C++98 为类内 static const + 类外定义）。
TEST(UmbrellaConst, ConstQualifiedStaticsReadableThroughUmbrella)
{
  EXPECT_EQ(3, static_cast<int>(cxx14::integral_constant<int, 3>::value));
  const int &integral_constant_reference = cxx14::integral_constant<int, 3>::value;
  EXPECT_EQ(3, integral_constant_reference);

  EXPECT_TRUE((bool)(cxx14::is_same<int, int>::value));
  EXPECT_FALSE((bool)(cxx14::is_same<int, long>::value));
  EXPECT_TRUE((bool)(cxx14::true_type::value));
  EXPECT_FALSE((bool)(cxx14::false_type::value));
  EXPECT_TRUE((bool)(cxx14::is_const<const int>::value));
  EXPECT_FALSE((bool)(cxx14::is_const<int>::value));

  EXPECT_EQ(2u, (unsigned)(cxx14::tuple_size<cxx14::tuple<int, char> >::value));
  EXPECT_EQ(1, static_cast<int>(cxx14::ratio<1, 1000>::num));
  EXPECT_EQ(1000, static_cast<int>(cxx14::ratio<1, 1000>::den));
  const cxx14::intmax_t &ratio_num_reference = cxx14::ratio<3, 1000>::num;
  EXPECT_EQ(3, static_cast<int>(ratio_num_reference));
}

// CONTRACT: cxx14:1
// CONTRACT: cxx14:2
// CONTRACT: cxx14:9 —— 只 include 伞头时，17 个模块代表性公开类型在
// const 对象/const 引用上的观察器均可用（跨模块 const 冒烟）。
TEST(UmbrellaConst, ConstObjectsAcrossAggregatedModules)
{
  // cstddef / cstdint：const 类型别名对象。
  const cxx14::size_t size_value = 0;
  const cxx14::ptrdiff_t difference_value = 0;
  const cxx14::int32_t int32_value = 0;
  const cxx14::uint64_t uint64_value = 0;
  EXPECT_EQ(0u, static_cast<unsigned>(size_value));
  EXPECT_EQ(0, static_cast<int>(difference_value));
  EXPECT_EQ(0, static_cast<int>(int32_value));
  EXPECT_EQ(0u, static_cast<unsigned>(uint64_value));

  // move：const 左值降级为 const T&（消费端拷贝）。
  const move_const_probe move_source(4);
  const move_const_probe &move_reference = cxx14::move(move_source);
  EXPECT_TRUE(&move_reference == &move_source);
  move_const_probe move_copy(cxx14::move(move_source));
  EXPECT_EQ(4, move_copy.value);

  // variadic：typelist 的 const 静态值。
  typedef CXX14_TYPELIST_2(int, char) two_types;
  EXPECT_EQ(2u, (unsigned)(cxx14::tuple_size<two_types>::value));
  EXPECT_TRUE((bool)(cxx14::contains<two_types, char>::value));

  // atomic：const 对象上的 const 观察器。
  const cxx14::atomic<int> atomic_value(3);
  EXPECT_EQ(3, atomic_value.load());

  // error：const 观察器与布尔上下文。
  const cxx14::error_code error;
  EXPECT_EQ(0, error.value());
  EXPECT_FALSE(error ? true : false);
  const cxx14::exception_ptr exception;
  EXPECT_FALSE(exception ? true : false);

  // chrono：const 时间量。
  const cxx14::chrono::milliseconds span(1500);
  EXPECT_EQ(1500, static_cast<int>(span.count()));
  EXPECT_EQ(1, static_cast<int>(
                   cxx14::chrono::duration_cast<cxx14::chrono::seconds>(span)
                       .count()));

  // tuple / utility：const 元素访问。
  const cxx14::tuple<int, char> tuple_value(1, 'a');
  EXPECT_EQ(1, cxx14::get<0>(tuple_value));
  EXPECT_EQ('a', cxx14::get<1>(tuple_value));
  const cxx14::pair<int, long> pair_value(3, 4L);
  EXPECT_EQ(3, pair_value.first);
  EXPECT_EQ(4L, cxx14::get<1>(pair_value));

  // functional：const 函数对象。
  const cxx14::less<int> less_function = cxx14::less<int>();
  EXPECT_TRUE(less_function(1, 2));
  const cxx14::plus<int> plus_function = cxx14::plus<int>();
  EXPECT_EQ(5, plus_function(2, 3));
  const cxx14::hash<int *> hash_function = cxx14::hash<int *>();
  int hash_target = 0;
  EXPECT_EQ(hash_function(&hash_target), hash_function(&hash_target));

  // bitset：const 值语义。
  const cxx14::bitset<8> bits(3);
  EXPECT_EQ(2, static_cast<int>(bits.count()));
  EXPECT_TRUE(bits.test(0));
  EXPECT_TRUE((bool)(bits[0]));

  // typeindex：const 对象。
  const cxx14::type_index integer_type(typeid(int));
  const cxx14::type_index integer_type_again(typeid(int));
  EXPECT_TRUE(integer_type == integer_type_again);
  EXPECT_TRUE(integer_type.name() != 0);
  EXPECT_EQ(integer_type.hash_code(), integer_type_again.hash_code());

  // concurrency：const thread::id。
  const cxx14::thread::id no_thread_id;
  EXPECT_TRUE(no_thread_id == cxx14::thread::id());

  // iterator：const 反向迭代器。
  int numbers[3] = { 1, 2, 3 };
  const cxx14::reverse_iterator<int *> reverse_position(numbers + 3);
  EXPECT_EQ(3, *reverse_position);

  // container：const 容器观察器与 const_iterator。
  const cxx14::vector<int> const_vector(2, 7);
  EXPECT_EQ(2u, (unsigned)(const_vector.size()));
  EXPECT_FALSE(const_vector.empty());
  EXPECT_EQ(7, const_vector[0]);
  cxx14::vector<int>::const_iterator const_begin = const_vector.begin();
  EXPECT_EQ(7, *const_begin);
  const cxx14::map<int, int> const_map;
  EXPECT_TRUE(const_map.empty());

  // smart_ptr：const 对象观察器。
  const cxx14::shared_ptr<int> const_shared(new int(2));
  EXPECT_EQ(2, *const_shared);
  EXPECT_EQ(1L, const_shared.use_count());
  const cxx14::unique_ptr<int> const_unique(new int(3));
  EXPECT_EQ(3, *const_unique);

  // memory：const 分配器上的 allocator_traits 观察器。
  const cxx14::allocator<int> const_allocator;
  EXPECT_TRUE(cxx14::allocator_traits<cxx14::allocator<int> >::max_size(
                  const_allocator)
              > 0);

  // algorithm：const 容器 + const 比较器。
  cxx14::vector<int> search_values;
  search_values.push_back(1);
  search_values.push_back(2);
  const cxx14::vector<int> &const_search = search_values;
  EXPECT_TRUE(cxx14::find(const_search.begin(), const_search.end(), 2)
              != const_search.end());
  const cxx14::less<int> algorithm_less = cxx14::less<int>();
  EXPECT_TRUE(algorithm_less(const_search[0], const_search[1]));
}

// CONTRACT: cxx14:3 —— 伞头重复包含（本 TU 顶部已 include 两次 + version.hpp）
// 不改变版本常量/版本函数语义；const 对象使用仍可用。
TEST(UmbrellaConst, RepeatedUmbrellaIncludeKeepsConstSemantics)
{
  EXPECT_EQ(CXX14_VERSION, version_namespace_const);
  EXPECT_EQ(CXX14_VERSION, version_static_holder::value);
  const char *version = cxx14::smart_ptr_module_version();
  ASSERT_TRUE(version != 0);
  EXPECT_STREQ("cxx14::smart_ptr " CXX14_VERSION_STRING
               " (pure C++98, ported from GCC 6.4 libstdc++)",
               version);
  const cxx14::shared_ptr<const int> const_shared(new int(4));
  EXPECT_EQ(4, *const_shared);
}
