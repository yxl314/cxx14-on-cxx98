// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// umbrella/version · 1.1.10 类型 / 成员 / 模板属性审查（C++14 标准模式）
//
// 1.1.10 审查维度 C「类型 / 成员 / 模板属性」在 umbrella/version 模块的落点：
// 本模块没有自己的类或类模板（唯一公开函数在 src/libs.cpp），审计面是
// 「版本宏 / 版本函数的类型与成员属性」+「伞头聚合面暴露的类型、默认模板实参
// 与显式实例化行为」。本 TU 从用户视角锁定（契约 `docs/test-contract/cxx14.md`
// §1 #27）：
//   * CXX14_VERSION* 宏的表达式类型：整数常量表达式（`int`）/字符串字面量
//     （`const char[N]`）/布尔常量表达式（`bool`）；`CXX14_VERSION_ATLEAST`
//     恰为 3 参函数式宏；三者与 `CXX14_VERSION_STRING` 运行时一致；宏不是
//     `cxx14::` 命名空间实体（负向用例锁定）。
//   * `cxx14::smart_ptr_module_version` 的函数类型 `const char* ()`、返回
//     `const char*`（只读）、非 `noexcept`、非成员函数、无默认实参（负向
//     锁定 const 丢失/多参调用）；与 `CXX14_VERSION_STRING` 单一事实源一致。
//   * 伞头本身不定义类型/成员/模板；经伞头可见的代表性公开类型保持各模块
//     契约锁定的类型属性（标准布局/平凡可拷贝/可构造性/非 final 等），不因
//     聚合包含顺序而漂移（与前面 1.1.6–1.1.9 各模块审计互补）。
//   * 默认模板实参与显式模板实参经伞头可用：array 非类型参数与聚合初始化、
//     pair/tuple/bitset/duration/shared_ptr/unique_ptr/function/vector/map/
//     queue/priority_queue 缺省参数族均按公开头声明工作。
//   * 显式实例化：8 个代表性类模板在主 TU `extern template` + 辅助 TU 显式
//     实例化定义，混链后对象/成员调用正常（helper `_tu2.cpp` 自动链接）。
// 边界（诚实登记，均由对应模块契约与既有 B 行锁定，不在本模块重开）：
//   * `cxx14::unique_ptr`/`thread` 的移动构造为 C++98 载体 `tag`/`cxx14::move`
//     形态，C++14 档无 `&&` 构造签名，`std::is_move_constructible` 与宿主
//     C++17 语义不同（smart_ptr B-1、concurrency thread 移动 B；见各契约）。
//   * 类型属性中标准未强制、由实现定义的布局/平凡性（`map` 标准布局、
//     `duration`/`atomic` 平凡性等）以 GCC 6.4 参考实现为口径，宿主 std
//     仅作强制可观察语义补充；本 TU 只断言跨 1.1.10 两编译器稳定的代表项。
//   * 负向用例（`tests/negative/cxx14/neg_version_*.cpp`、`neg_umbrella_*.cpp`、
//     `NEG-STD: c++14`）锁定宏不可作命名空间实体、ATLEAST 不可当函数名、
//     版本函数只读返回/拒多参/不在全局命名空间等边界。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstring>
#include <string>
#include <type_traits>

extern template struct cxx14::array<int, 3>;
extern template class cxx14::bitset<65>;
extern template struct cxx14::pair<int, long>;
extern template class cxx14::tuple<int, char>;
extern template struct cxx14::chrono::duration<int>;
extern template class cxx14::shared_ptr<int>;
extern template class cxx14::unique_ptr<int>;
extern template class cxx14::function<int(int)>;

#define UMBRELLA_ATTR_STR_IMPL_(x) #x
#define UMBRELLA_ATTR_STR_(x) UMBRELLA_ATTR_STR_IMPL_(x)
#define UMBRELLA_ATTR_VERSION_TEXT_                       \
  UMBRELLA_ATTR_STR_(CXX14_VERSION_MAJOR) "."            \
  UMBRELLA_ATTR_STR_(CXX14_VERSION_MINOR) "."            \
  UMBRELLA_ATTR_STR_(CXX14_VERSION_PATCH)

namespace
{

typedef cxx14::array<int, 3> Arr;
typedef cxx14::bitset<65> Bits;
typedef cxx14::pair<int, long> Pair;
typedef cxx14::tuple<int, char> Tup;
typedef cxx14::error_code ErrorCode;
typedef cxx14::chrono::duration<int> Dur;
typedef cxx14::shared_ptr<int> SPtr;
typedef cxx14::unique_ptr<int> UPtr;
typedef cxx14::function<int(int)> Fn;
typedef cxx14::vector<int> Vec;
typedef cxx14::map<int, int> Map;
typedef cxx14::mutex Mutex;
typedef cxx14::atomic<int> Atomic;
typedef cxx14::allocator<int> Alloc;
typedef cxx14::exception_ptr EPtr;

} // namespace

// CONTRACT: cxx14:27 —— 版本宏表达式类型、字符串单一事实源、版本函数函数型属性。
TEST(UmbrellaCxx14TypeMemberTemplate, VersionMacroTypesAndFunctionAttributes)
{
  // 整数常量表达式：类型 int，可用于 #if 与常量表达式。
  static_assert(std::is_same<decltype(CXX14_VERSION), int>::value,
                "CXX14_VERSION 为 int 常量表达式");
  static_assert(std::is_same<decltype(CXX14_VERSION_MAJOR), int>::value,
                "CXX14_VERSION_MAJOR 为 int 常量表达式");
  static_assert(std::is_same<decltype(CXX14_VERSION_MINOR), int>::value,
                "CXX14_VERSION_MINOR 为 int 常量表达式");
  static_assert(std::is_same<decltype(CXX14_VERSION_PATCH), int>::value,
                "CXX14_VERSION_PATCH 为 int 常量表达式");
  static_assert(std::is_same<decltype(CXX14_VERSION_ENCODE(1, 2, 3)), int>::value,
                "CXX14_VERSION_ENCODE 结果为 int");
  static_assert(std::is_same<decltype(CXX14_VERSION_ATLEAST(1, 1, 9)), bool>::value,
                "CXX14_VERSION_ATLEAST 结果为 bool");

  // 字符串字面量：const char[N]，长度与三元组文本严格一致。
  static_assert(
      std::is_same<decltype(CXX14_VERSION_STRING),
                   const char (&)[sizeof(UMBRELLA_ATTR_VERSION_TEXT_)]>::value,
      "CXX14_VERSION_STRING 为 const char[N] 字面量");
  static_assert(sizeof(CXX14_VERSION_STRING) ==
                    sizeof(UMBRELLA_ATTR_VERSION_TEXT_),
                "版本串长度与三元组拼接一致");

  // 编码/比较语义与边界：当前版本 >= 自身；未来主版本为假。
  static_assert(CXX14_VERSION_ENCODE(1, 2, 3) == 10203,
                "ENCODE 公式 (major*10000 + minor*100 + patch)");
  static_assert(CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR,
                                      CXX14_VERSION_MINOR,
                                      CXX14_VERSION_PATCH),
                "版本至少等于自身");
  static_assert(!CXX14_VERSION_ATLEAST(CXX14_VERSION_MAJOR + 1, 0, 0),
                "未来主版本不满足 ATLEAST");
  static_assert(CXX14_VERSION_ENCODE(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR,
                                     CXX14_VERSION_PATCH) == CXX14_VERSION,
                "三元组与 CXX14_VERSION 编码一致");

  // 1.1.10 基线：ATLEAST 常量判定为真（不使用条件编译，铁面 R2）。
  static_assert(CXX14_VERSION_ATLEAST(1, 1, 10),
                "1.1.10 baseline must satisfy CXX14_VERSION_ATLEAST(1, 1, 10)");

  // 版本函数：const char* ()、只读返回、非 noexcept、非成员函数。
  static_assert(std::is_same<decltype(&::cxx14::smart_ptr_module_version),
                             const char* (*)()>::value,
                "smart_ptr_module_version 函数型为 const char* ()");
  static_assert(std::is_same<decltype(::cxx14::smart_ptr_module_version()),
                             const char*>::value,
                "smart_ptr_module_version 返回 const char*");
  static_assert(!std::is_member_function_pointer<
                    decltype(&::cxx14::smart_ptr_module_version)>::value,
                "smart_ptr_module_version 是自由函数");
  static_assert(!noexcept(::cxx14::smart_ptr_module_version()),
                "smart_ptr_module_version 未声明 noexcept");

  const char* version = ::cxx14::smart_ptr_module_version();
  ASSERT_TRUE(version != 0);
  EXPECT_EQ(std::string(UMBRELLA_ATTR_VERSION_TEXT_),
            std::string(CXX14_VERSION_STRING));
  EXPECT_NE(std::string::npos, std::string(version).find(CXX14_VERSION_STRING));
  EXPECT_EQ(version, ::cxx14::smart_ptr_module_version());
  EXPECT_EQ(10203, CXX14_VERSION_ENCODE(1, 2, 3));
  EXPECT_TRUE(CXX14_VERSION_ATLEAST(1, 1, 9));
  EXPECT_TRUE(CXX14_VERSION == CXX14_VERSION_ENCODE(
                                  CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR,
                                  CXX14_VERSION_PATCH));
  (void)std::strlen(CXX14_VERSION_STRING);
}

// CONTRACT: cxx14:27 —— 伞头暴露的代表性公开类型保持模块契约锁定的类型属性。
TEST(UmbrellaCxx14TypeMemberTemplate, UmbrellaExposedTypesKeepModuleTypeTraits)
{
  static_assert(std::is_standard_layout<Arr>::value, "array 标准布局");
  static_assert(std::is_trivially_copyable<Arr>::value, "array 平凡可拷贝");
  static_assert(std::is_default_constructible<Arr>::value, "array 可默认构造");
  static_assert(!std::is_empty<Arr>::value, "array 非空");
  static_assert(!std::is_final<Arr>::value, "array 非 final");

  static_assert(std::is_standard_layout<Bits>::value, "bitset 标准布局");
  static_assert(std::is_trivially_copyable<Bits>::value, "bitset 平凡可拷贝");
  static_assert(std::is_default_constructible<Bits>::value, "bitset 可默认构造");
  static_assert(!std::is_final<Bits>::value, "bitset 非 final");
  static_assert(!std::is_empty<Bits>::value, "bitset 非空");

  static_assert(std::is_standard_layout<ErrorCode>::value, "error_code 标准布局");
  static_assert(std::is_trivially_copyable<ErrorCode>::value, "error_code 平凡可拷贝");
  static_assert(std::is_default_constructible<ErrorCode>::value, "error_code 可默认构造");

  static_assert(std::is_standard_layout<Pair>::value, "pair 标准布局");
  static_assert(std::is_trivially_destructible<Pair>::value, "pair 平凡析构");
  static_assert(std::is_default_constructible<Pair>::value, "pair 可默认构造");
  static_assert(!std::is_empty<Pair>::value, "pair 非空");

  static_assert(std::is_trivially_destructible<Tup>::value, "tuple 平凡析构");
  static_assert(std::is_default_constructible<Tup>::value, "tuple 可默认构造");
  static_assert(!std::is_empty<Tup>::value, "tuple 非空");

  static_assert(std::is_standard_layout<Dur>::value, "duration 标准布局");
  static_assert(std::is_trivially_copyable<Dur>::value, "duration 平凡可拷贝");
  static_assert(std::is_default_constructible<Dur>::value, "duration 可默认构造");
  static_assert(!std::is_final<Dur>::value, "duration 非 final");

  static_assert(std::is_standard_layout<SPtr>::value, "shared_ptr 标准布局");
  static_assert(std::is_default_constructible<SPtr>::value, "shared_ptr 可默认构造");
  static_assert(std::is_copy_constructible<SPtr>::value, "shared_ptr 可拷贝");
  static_assert(!std::is_empty<SPtr>::value, "shared_ptr 非空");

  static_assert(!std::is_copy_constructible<UPtr>::value, "unique_ptr 不可拷贝");
  static_assert(!std::is_copy_assignable<UPtr>::value, "unique_ptr 不可拷贝赋值");
  static_assert(std::is_default_constructible<UPtr>::value, "unique_ptr 可默认构造");
  static_assert(!std::is_final<UPtr>::value, "unique_ptr 非 final");

  static_assert(std::is_default_constructible<Fn>::value, "function 可默认构造");
  static_assert(std::is_copy_constructible<Fn>::value, "function 可拷贝");
  static_assert(!std::is_final<Fn>::value, "function 非 final");
  static_assert(std::is_standard_layout<Vec>::value, "vector 标准布局");
  static_assert(std::is_copy_constructible<Vec>::value, "vector 可拷贝");
  static_assert(std::is_default_constructible<Map>::value, "map 可默认构造");
  static_assert(std::is_copy_constructible<Map>::value, "map 可拷贝");
  static_assert(!std::is_final<Map>::value, "map 非 final");

  static_assert(std::is_default_constructible<Mutex>::value, "mutex 可默认构造");
  static_assert(!std::is_copy_constructible<Mutex>::value, "mutex 不可拷贝");
  static_assert(!std::is_copy_assignable<Mutex>::value, "mutex 不可拷贝赋值");
  static_assert(!std::is_final<Mutex>::value, "mutex 非 final");
  static_assert(!std::is_copy_constructible<Atomic>::value, "atomic 不可拷贝");
  static_assert(!std::is_copy_assignable<Atomic>::value, "atomic 不可拷贝赋值");
  static_assert(std::is_standard_layout<Atomic>::value, "atomic 标准布局");
  static_assert(std::is_empty<Alloc>::value, "allocator 空类");
  static_assert(std::is_standard_layout<Alloc>::value, "allocator 标准布局");
  static_assert(std::is_default_constructible<EPtr>::value, "exception_ptr 可默认构造");
  static_assert(std::is_copy_constructible<EPtr>::value, "exception_ptr 可拷贝");
  static_assert(!std::is_empty<EPtr>::value, "exception_ptr 非空");

  // 运行期最小证据（避免仅编译期、同时证明类型可构造）。
  Arr arr = {1, 2, 3};
  Bits bits;
  bits.set(64);
  ErrorCode ec;
  Pair p(2, 3L);
  Tup tup(1, 'a');
  Dur dur(5);
  SPtr sp(new int(4));
  UPtr up(new int(5));
  Fn fn = [](int x) { return x + 1; };
  Vec v;
  v.push_back(7);
  Map m;
  m[1] = 9;
  Mutex mx;
  Atomic at;
  at.store(11);
  Alloc al;
  EPtr ep;
  EXPECT_EQ(2, arr[1]);
  EXPECT_TRUE(bits.test(64));
  EXPECT_EQ(0, ec.value());
  EXPECT_EQ(2, p.first);
  EXPECT_EQ(1, cxx14::get<0>(tup));
  EXPECT_EQ(5, dur.count());
  EXPECT_EQ(4, *sp);
  EXPECT_EQ(5, *up);
  EXPECT_EQ(6, fn(5));
  EXPECT_EQ(7, v[0]);
  EXPECT_EQ(9, m[1]);
  EXPECT_EQ(11, at.load());
  EXPECT_TRUE(!ep);
  (void)mx;
  (void)al;
}

// CONTRACT: cxx14:27 —— 默认模板实参与显式模板实参经伞头可用。
TEST(UmbrellaCxx14TypeMemberTemplate, TemplateDefaultsAndAggregateInitThroughUmbrella)
{
  // array：非类型模板参数 + 聚合初始化（单花括号，C++14 聚合语义）。
  Arr arr = {4, 5, 6};
  EXPECT_EQ(3u, arr.size());
  EXPECT_EQ(5, arr[1]);
  EXPECT_EQ(6, arr.back());

  // pair / tuple：显式模板实参与默认构造/取值。
  Pair pr(2, 3L);
  EXPECT_EQ(2, pr.first);
  EXPECT_EQ(3L, pr.second);
  Tup tp(1, 'a');
  EXPECT_EQ(1, cxx14::get<0>(tp));
  EXPECT_EQ('a', cxx14::get<1>(tp));

  // bitset：非类型模板参数 65 跨字边界。
  Bits bs;
  bs.set(64);
  EXPECT_TRUE(bs.test(64));
  EXPECT_EQ(1u, bs.count());

  // duration：默认 ratio<1> 模板实参。
  static_assert(std::is_same<Dur::period, cxx14::ratio<1, 1> >::value,
                "duration 默认 period 为 ratio<1,1>");
  Dur dur(7);
  EXPECT_EQ(7, dur.count());

  // 容器默认分配器/比较器/容器实参族。
  Vec v;
  v.push_back(1);
  v.push_back(2);
  EXPECT_EQ(2u, v.size());
  Map m;
  m[3] = 4;
  EXPECT_EQ(4, m[3]);
  cxx14::stack<int> st;
  st.push(9);
  EXPECT_EQ(9, st.top());
  cxx14::queue<int> q;
  q.push(8);
  EXPECT_EQ(8, q.front());
  cxx14::priority_queue<int> pq;
  pq.push(1);
  pq.push(3);
  EXPECT_EQ(3, pq.top());

  // 智能指针/函数对象默认删除器与调用行为。
  SPtr sp(new int(10));
  EXPECT_EQ(10, *sp);
  UPtr up(new int(11));
  EXPECT_EQ(11, *up);
  Fn fn = [](int x) { return x * 2; };
  EXPECT_EQ(14, fn(7));

  // 函数对象/迭代器/萃取经伞头的默认实参与显式实参。
  cxx14::less<int> less;
  EXPECT_TRUE(less(1, 2));
  cxx14::hash<int> hasher;
  EXPECT_EQ(hasher(5), hasher(5));
  cxx14::reverse_iterator<int*> ri(arr.end());
  EXPECT_EQ(6, *ri);
  static_assert(std::is_same<cxx14::iterator_traits<int*>::value_type, int>::value,
                "iterator_traits 经伞头可用");
  static_assert(cxx14::integral_constant<int, 3>::value == 3,
                "integral_constant 非类型参数");
  static_assert(cxx14::is_same<cxx14::remove_const<const int>::type, int>::value,
                "type_traits 经伞头可用");
}

// CONTRACT: cxx14:27 —— 显式实例化：主 TU extern template + 辅助 TU 定义混链。
TEST(UmbrellaCxx14TypeMemberTemplate, ExplicitInstantiationDefinitionsShareAcrossTUs)
{
  Arr arr = {1, 2, 3};
  Bits bs;
  bs.set(64);
  Pair pr(2, 3L);
  Tup tp(3, 'x');
  Dur dur(4);
  SPtr sp(new int(5));
  UPtr up(new int(6));
  Fn fn = [](int x) { return x + 1; };

  EXPECT_EQ(2, arr[1]);
  EXPECT_TRUE(bs.test(64));
  EXPECT_EQ(2, pr.first);
  EXPECT_EQ(3L, pr.second);
  EXPECT_EQ(3, cxx14::get<0>(tp));
  EXPECT_EQ('x', cxx14::get<1>(tp));
  EXPECT_EQ(4, dur.count());
  EXPECT_EQ(5, *sp);
  EXPECT_EQ(6, *up);
  EXPECT_EQ(8, fn(7));
}
