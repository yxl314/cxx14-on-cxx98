// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 集成测试（daily 8）：元编程 / 配置组合。
//
// 场景：tuple + utility::pair + functional::bind + type_traits +
// variadic::typelist。由 typelist 生成配置结构（variadic::construct）、tuple
// 解包驱动调用、pair 作为 map 值、编译期断言（is_same / tuple_size /
// tuple_element / enable_if）组合。
//
// 确定性：全部编译期/单线程；无时钟、无线程。
//
// 黑盒：只 include 伞头 <cxx14/cxx14.hpp>；纯 C++98；无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>

namespace
{

// typelist 驱动的配置结构：三参构造，字段顺序即实参顺序。
struct config
{
  config(int width, int height, int depth)
    : width(width), height(height), depth(depth) { }

  int volume() const { return width * height * depth; }

  int width;
  int height;
  int depth;
};

typedef CXX14_TYPELIST_3(int, int, int) config_arg_types;
typedef cxx14::variadic::construct<config, config_arg_types> config_builder;

// 编译期断言组合：类型表元数/元素类型/构造器元数据/构造类型关系。
CXX14_STATIC_ASSERT(cxx14::tuple_size<config_arg_types>::value == 3u,
                    config_typelist_arity);
CXX14_STATIC_ASSERT((cxx14::is_same<
                     int, cxx14::tuple_element<0, config_arg_types>::type>::
                     value), config_typelist_element0);
CXX14_STATIC_ASSERT((cxx14::is_same<config,
                     config_builder::value_type>::value),
                    config_builder_value_type);
CXX14_STATIC_ASSERT((cxx14::is_same<config_arg_types,
                     config_builder::typelist_type>::value),
                    config_builder_typelist_type);
CXX14_STATIC_ASSERT(config_builder::arity == 3, config_builder_arity);
typedef CXX14_TYPELIST(int, int, int) config_alt_types;
CXX14_STATIC_ASSERT(cxx14::tuple_size<config_alt_types>::value == 3u,
                    config_alt_typelist);
CXX14_STATIC_ASSERT((cxx14::is_same<
                     cxx14::enable_if<config_builder::arity == 3, int>::type,
                     int>::value), config_enable_if);

int weighted_sum(int first, int second, int third)
{
  return first * 1 + second * 10 + third * 100;
}

typedef cxx14::pair<int, long>::first_type coordinate_safe_type;

template <typename T>
typename cxx14::enable_if<cxx14::is_integral<T>::value, int>::type
classify_meta(T)
{
  return 1;
}

template <typename T>
typename cxx14::enable_if<cxx14::is_floating_point<T>::value, int>::type
classify_meta(T)
{
  return 2;
}

} // namespace

// CONTRACT: cxx14:1 —— 伞头一次 include 组合全部模块
// CONTRACT: variadic:2 —— typelist<H, T=null_type> 类型表
// CONTRACT: variadic:3 —— tuple_size<typelist>
// CONTRACT: variadic:5 —— tuple_element<I, typelist>
// CONTRACT: variadic:16 —— construct<T, TL> 主模板按元数分派
// CONTRACT: variadic:18 —— construct::apply 1~8 元（实参顺序可观察）
// CONTRACT: variadic:19 —— construct::in_place 就地构造
// CONTRACT: variadic:20 —— value_type/typelist_type/arity 元数据
// CONTRACT: variadic:28 —— CXX14_TYPELIST_N 固定元数宏
// CONTRACT: variadic:29 —— CXX14_TYPELIST(...) 统一入口
// CONTRACT: type_traits:A27 —— is_same 编译期判定
// CONTRACT: type_traits:A29 —— integral_constant 类型
// CONTRACT: type_traits:A48 —— enable_if 变换族
// CONTRACT: type_traits:B31 —— aligned_storage 就地存储
// CONTRACT: type_traits:B33 —— alignment_of 对齐值
// CONTRACT: tuple:12 —— tuple_size<tuple>
// CONTRACT: tuple:13 —— tuple_element<I, tuple>
// CONTRACT: tuple:14 —— make_tuple
// CONTRACT: tuple:15 —— tie 解构
// CONTRACT: tuple:10 —— get<I> 取元素
TEST(DailyMetaConfig, TypelistDrivenConfigAndTupleUnpack)
{
  // apply：按类型表元数构造（堆），实参顺序 -> 字段顺序。
  config *built = config_builder::apply(3, 4, 5);
  ASSERT_TRUE(built != 0);
  EXPECT_EQ(3, built->width);
  EXPECT_EQ(4, built->height);
  EXPECT_EQ(5, built->depth);
  EXPECT_EQ(60, built->volume());
  delete built;

  // in_place：同一构造器在调用方提供的对齐存储上就地构造。
  typedef cxx14::aligned_storage<
    sizeof(config), cxx14::alignment_of<config>::value>::type storage_type;
  storage_type storage;
  CXX14_STATIC_ASSERT(sizeof(storage_type) >= sizeof(config), config_storage);
  config *inplace = config_builder::in_place(&storage, 6, 7, 8);
  ASSERT_TRUE(inplace != 0);
  EXPECT_EQ(6, inplace->width);
  EXPECT_EQ(8, inplace->depth);
  EXPECT_EQ(336, inplace->volume());
  inplace->~config();

  // tuple 解包：get<I> / tie 把 tuple 元素喂给配置结构与普通函数调用。
  cxx14::tuple<int, int, int> arguments = cxx14::make_tuple(2, 3, 4);
  EXPECT_EQ(3u, (cxx14::tuple_size<cxx14::tuple<int, int, int> >::value));
  EXPECT_TRUE((cxx14::is_same<int,
               cxx14::tuple_element<1, cxx14::tuple<int, int, int> >::type>::value));

  config unpacked(cxx14::get<0>(arguments), cxx14::get<1>(arguments),
                  cxx14::get<2>(arguments));
  EXPECT_EQ(2, unpacked.width);
  EXPECT_EQ(3, unpacked.height);
  EXPECT_EQ(4, unpacked.depth);
  EXPECT_EQ(24, unpacked.volume());

  int first = 0;
  int second = 0;
  int third = 0;
  cxx14::tie(first, second, third) = arguments;
  EXPECT_EQ(2, first);
  EXPECT_EQ(3, second);
  EXPECT_EQ(4, third);
  EXPECT_EQ(weighted_sum(cxx14::get<0>(arguments), cxx14::get<1>(arguments),
                         cxx14::get<2>(arguments)),
            weighted_sum(first, second, third));
  EXPECT_EQ(432, weighted_sum(first, second, third));
}

// CONTRACT: cxx14:1 —— 伞头组合容器与 pair/tuple
// CONTRACT: utility:1 —— pair 的 first_type/second_type/first/second
// CONTRACT: utility:15 —— tuple_size<pair> == 2
// CONTRACT: utility:16 —— tuple_element<0/1, pair>
// CONTRACT: utility:17 —— get<I>(pair&)
// CONTRACT: utility:18 —— get<I>(const pair&)
// CONTRACT: utility:20 —— pair 六个比较运算
// CONTRACT: utility:21 —— make_pair
// CONTRACT: tuple:27 —— pair 的 tuple 接口（tuple_size/tuple_element/get）
// CONTRACT: tuple:21 —— tuple 比较六件套（字典序）
// CONTRACT: container-associative:6 —— map insert 插入 pair 值
// CONTRACT: container-associative:9 —— map::at 与 operator[]
// CONTRACT: container-associative:17 —— unordered_map 插入修改
// CONTRACT: container-associative:18 —— unordered_map find 查找
TEST(DailyMetaConfig, PairValuesInsideOrderedAndUnorderedMaps)
{
  typedef cxx14::pair<int, int> coordinate;

  coordinate origin = cxx14::make_pair(0, 0);
  EXPECT_EQ(0, origin.first);
  EXPECT_EQ(0, origin.second);
  EXPECT_EQ(2u, (cxx14::tuple_size<coordinate>::value));
  EXPECT_TRUE((cxx14::is_same<int,
               cxx14::tuple_element<0, coordinate>::type>::value));
  EXPECT_EQ(0, (cxx14::get<0>(origin)));
  EXPECT_EQ(0, (cxx14::get<1>(origin)));

  coordinate moved = cxx14::make_pair(3, 4);
  EXPECT_TRUE(origin < moved);
  EXPECT_TRUE(origin != moved);
  EXPECT_TRUE(moved == cxx14::make_pair(3, 4));

  // pair 作为有序 map 的值：原子坐标表。
  cxx14::map<int, coordinate> ordered;
  ordered.insert(cxx14::make_pair(1, cxx14::make_pair(10, 20)));
  ordered.insert(cxx14::make_pair(2, cxx14::make_pair(30, 40)));
  ASSERT_EQ(2u, ordered.size());
  cxx14::map<int, coordinate>::iterator found = ordered.find(2);
  ASSERT_TRUE(found != ordered.end());
  EXPECT_EQ(2, found->first);
  EXPECT_EQ(30, cxx14::get<0>(found->second));
  EXPECT_EQ(40, cxx14::get<1>(found->second));

  ordered[3] = cxx14::make_pair(50, 60);
  EXPECT_EQ(3u, ordered.size());
  EXPECT_EQ(cxx14::make_pair(50, 60), ordered.at(3));

  // pair 作为无序 map 的值：同一 tuple 接口可直接取元素。
  cxx14::unordered_map<int, coordinate> hashed;
  hashed.insert(cxx14::make_pair(7, cxx14::make_pair(70, 80)));
  cxx14::unordered_map<int, coordinate>::const_iterator hashed_found =
    hashed.find(7);
  ASSERT_TRUE(hashed_found != hashed.end());
  EXPECT_EQ(7, (cxx14::get<0>(hashed_found->second)) / 10);
  EXPECT_EQ(8, (cxx14::get<1>(hashed_found->second)) / 10);

  // tuple 默认构造 / 逐元素显式构造 / 成员 swap。
  cxx14::tuple<int, int> defaulted;
  EXPECT_EQ(0, (cxx14::get<0>(defaulted)));
  EXPECT_EQ(0, (cxx14::get<1>(defaulted)));
  cxx14::tuple<int, int> explicit_tuple(7, 8);
  EXPECT_EQ(7, (cxx14::get<0>(explicit_tuple)));
  EXPECT_EQ(8, (cxx14::get<1>(explicit_tuple)));
  cxx14::tuple<int, int> swapped_left = cxx14::make_tuple(5, 6);
  cxx14::tuple<int, int> swapped_right = cxx14::make_tuple(1, 2);
  swapped_left.swap(swapped_right);
  EXPECT_EQ(1, (cxx14::get<0>(swapped_left)));
  EXPECT_EQ(5, (cxx14::get<0>(swapped_right)));

  // tuple 比较：字典序短路；tuple 与 pair 的 get 接口一致。
  cxx14::tuple<int, int> tuple_a = cxx14::make_tuple(1, 2);
  cxx14::tuple<int, int> tuple_b = cxx14::make_tuple(1, 3);
  EXPECT_TRUE(tuple_a < tuple_b);
  EXPECT_TRUE(tuple_a == cxx14::make_tuple(1, 2));
  EXPECT_FALSE(tuple_a > tuple_b);
}

// CONTRACT: cxx14:1 —— 伞头组合 functional 与 type_traits
// CONTRACT: functional:24 —— placeholders::_N 取第 N 个调用实参
// CONTRACT: functional:28 —— bind 绑定实参 + 占位符重排
// CONTRACT: functional:33 —— function<R(Args...)> 类型擦除
// CONTRACT: functional:44 —— function::operator() 调用保存目标
// CONTRACT: utility:34 —— index_sequence 序列编码（与 typelist 同一 tuple 接口）
// CONTRACT: utility:35 —— make_index_sequence<N>
// CONTRACT: type_traits:A27 —— is_same
// CONTRACT: type_traits:A46 —— decay
// CONTRACT: type_traits:A48 —— enable_if 重载分派
// CONTRACT: type_traits:B30 —— is_convertible
TEST(DailyMetaConfig, BindCompositionAndCompileTimeRelationChecks)
{
  // bind 占位符重排：weighted_sum(_2, _1, _3) -> 第二个实参乘 1、第一个乘 10。
  cxx14::function<int(int, int, int)> reordered = cxx14::bind(
    &weighted_sum, cxx14::placeholders::_2, cxx14::placeholders::_1,
    cxx14::placeholders::_3);
  EXPECT_EQ(344, reordered(1, 34, 3));

  cxx14::function<int(int, int, int)> direct = cxx14::bind(
    &weighted_sum, cxx14::placeholders::_1, cxx14::placeholders::_2,
    cxx14::placeholders::_3);
  EXPECT_EQ(321, direct(1, 2, 3));

  // 嵌套 binder：config 体积经 bind 调用 + 占位符转发。
  config unpacked(2, 3, 4);
  cxx14::function<int()> volume = cxx14::bind(&config::volume, &unpacked);
  EXPECT_EQ(24, volume());

  // 编译期类型关系：decay / is_convertible / is_same 组合。
  EXPECT_TRUE((cxx14::is_same<int,
               cxx14::decay<const int &>::type>::value));
  EXPECT_TRUE((cxx14::is_convertible<int, long>::value));
  EXPECT_FALSE((cxx14::is_convertible<int *, long>::value));
  EXPECT_TRUE((cxx14::is_same<coordinate_safe_type, int>::value));

  // index_sequence 与 typelist 共用同一 tuple_size/tuple_element 公开面。
  typedef cxx14::make_index_sequence<3>::type indices;
  EXPECT_EQ(3u, (cxx14::tuple_size<indices>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::integral_constant<std::size_t, 2u>,
               cxx14::tuple_element<2, indices>::type>::value));

  // enable_if 选择重载：整型走一条、浮点走另一条（同 xintegration 的日常用法）。
  EXPECT_EQ(1, classify_meta(7));
  EXPECT_EQ(2, classify_meta(2.5));
}
