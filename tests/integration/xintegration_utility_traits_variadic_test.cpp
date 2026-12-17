// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 集成测试（第二部分）· 跨模块链路 5：utility + type_traits + variadic。
//
// 契约来源（docs/test-contract/，只从承诺出发）：
//   utility     #9（pair 的 tag+tag 转发构造）、#10（tag+值构造）、
//               #15/#16/#17（pair 的 tuple 接口：tuple_size/tuple_element/get）、
//               #25（exchange tag 入口：move-only 元素；pair 元素分支的
//                   include 顺序缺陷见下方 TEST 注释与交付报告）、
//               #34/#35（index_sequence / make_index_sequence）、
//               #37（seq_at 第 I 个元素值）；
//   type_traits A02（is_integral）、A27（is_same）、A29（integral_constant）、
//               A46（decay）、A47（conditional）、A48（enable_if）；
//   variadic    #3（typelist tuple_size）、#7/#8（contains）、#9（index_of，
//               未命中 = 表长）、#12（push_front）、#13（push_back）、
//               #14（concat）、#16/#18（construct 元数分派/apply）、
//               #20（value_type/typelist_type/arity 元数据）、
//               #27（tag<X> 元素透传）；
//   move        #11（非平凡左值 -> tag 载体）、#23（exchange tag 入口）、
//               #31（移动后源对象有效）。
//
// 黑盒：只 include 伞头 <cxx14/cxx14.hpp>；纯 C++98；无平台/编译器分支；
// 所有权计数配平在单线程内确定性可观察。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>

namespace
{

int g_live = 0;
int g_tag_moves = 0;

// move-only 载体：由 tag 移动构造/赋值，供 variadic::construct 的 tag 元素
// 透传与 utility::pair 的 tag 构造/交换共同消费。
class Token
{
public:
  explicit Token(int __id) : _M_id(__id) { ++g_live; }

  Token(const cxx14::tag<Token> &__other) : _M_id(__other.get()._M_id)
  {
    ++g_live;
    ++g_tag_moves;
    __other.get()._M_id = -1;
  }

  Token &operator=(const cxx14::tag<Token> &__other)
  {
    ++g_tag_moves;
    _M_id = __other.get()._M_id;
    __other.get()._M_id = -1;
    return *this;
  }

  ~Token() { --g_live; }

  int id() const { return _M_id; }

  bool operator<(const Token &__other) const { return _M_id < __other._M_id; }

private:
  Token(const Token &);
  Token &operator=(const Token &);

  int _M_id;
};

// enable_if 重载选择：整型/浮点各走一个实现（type_traits 日常用法）。
template <typename T>
typename cxx14::enable_if<cxx14::is_integral<T>::value, int>::type
classify(T)
{
  return 1;
}

template <typename T>
typename cxx14::enable_if<cxx14::is_floating_point<T>::value, int>::type
classify(T)
{
  return 2;
}

} // namespace

// CONTRACT: variadic:16 —— construct 主模板按 T + 类型表分派
// CONTRACT: variadic:18 —— construct::apply(a1) 等价 new T(arg)（tag 元素透传）
// CONTRACT: variadic:20 —— value_type/typelist_type/arity 元数据自查
// CONTRACT: variadic:27 —— tag<X> 元素原样透传，消费侧负责搬空
// CONTRACT: variadic:3 —— typelist 的 tuple_size
// CONTRACT: move:11 —— 非平凡左值经 move() 得到 tag 载体
// CONTRACT: move:31 —— 搬移后源对象有效（可析构、id 被置空）
// CONTRACT: type_traits:A27 —— is_same 判定元素/载体类型
TEST(IntegrationUtilityTraitsVariadic, TypelistDrivesTagCarrierConstruction)
{
  g_live = 0;
  g_tag_moves = 0;

  typedef cxx14::typelist<cxx14::tag<Token> > tag_list;
  typedef cxx14::variadic::construct<Token, tag_list> construct_one;

  EXPECT_EQ(1, static_cast<int>(construct_one::arity));
  // 库的 typelist::tuple_size/contains 只有类内 static const（C++98 无类外定义时
  // 不可 ODR-use）；按值取值，避免把成员绑定到 gtest 的 const& 形参（-O0/-m32
  // 下会退化为未定义引用）。
  EXPECT_EQ(1u, static_cast<unsigned>(cxx14::tuple_size<tag_list>::value));
  EXPECT_TRUE((cxx14::is_same<Token, construct_one::value_type>::value));
  EXPECT_TRUE((cxx14::is_same<tag_list, construct_one::typelist_type>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tag<Token>,
               cxx14::tuple_element<0, tag_list>::type>::value));

  Token source(5);
  EXPECT_EQ(1, g_live);

  // 调用点显式 move() 产生 tag<Token>，construct 原样透传，目标以 tag 构造。
  Token *made = construct_one::apply(cxx14::move(source));
  EXPECT_EQ(5, made->id());
  EXPECT_EQ(-1, source.id());             // 源被搬空但仍有效可析构
  EXPECT_EQ(2, g_live);
  EXPECT_EQ(1, g_tag_moves);

  delete made;
  EXPECT_EQ(1, g_live);

  // 未消费的载体析构也必须回收（不泄漏）。
  {
    cxx14::rvalue<Token> carrier(new Token(9));
    EXPECT_FALSE(carrier.empty());
    EXPECT_EQ(9, carrier.get().id());
    EXPECT_EQ(2, g_live);
  }
  EXPECT_EQ(1, g_live);
}

// CONTRACT: utility:9 —— pair(const tag<U1>&, const tag<U2>&)：逐元素 tag 移动
// CONTRACT: utility:10 —— pair(const tag<U1>&, param(T2))：tag + 值混合构造
// CONTRACT: utility:15 —— tuple_size<pair> == 2
// CONTRACT: utility:16 —— tuple_element<0/1, pair>
// CONTRACT: utility:17 —— get<I>(pair) 返回元素引用
// CONTRACT: move:23 —— exchange(T&, tag<T>)：旧值就地搬进 rvalue 载体
// CONTRACT: move:31 —— moved-from 元素保持有效
// CONTRACT: type_traits:A27 —— pair 元素类型精确
TEST(IntegrationUtilityTraitsVariadic, PairTagConstructionAndExchange)
{
  g_live = 0;
  g_tag_moves = 0;
  {
    Token first(1);
    Token second(2);
    EXPECT_EQ(2, g_live);

    // tag+tag 构造：两元素都走 tag 移动，源被搬空。
    cxx14::pair<Token, Token> both(cxx14::move(first), cxx14::move(second));
    EXPECT_EQ(1, both.first.id());
    EXPECT_EQ(2, both.second.id());
    EXPECT_EQ(-1, first.id());
    EXPECT_EQ(-1, second.id());
    EXPECT_EQ(4, g_live);

    // pair 的 tuple 接口。
    EXPECT_EQ(2u, (cxx14::tuple_size<cxx14::pair<Token, Token> >::value));
    EXPECT_TRUE((cxx14::is_same<Token,
                 cxx14::tuple_element<0, cxx14::pair<Token, Token> >::type>::value));
    EXPECT_TRUE((cxx14::is_same<Token,
                 cxx14::tuple_element<1, cxx14::pair<Token, Token> >::type>::value));
    EXPECT_EQ(1, cxx14::get<0>(both).id());
    EXPECT_EQ(2, cxx14::get<1>(both).id());

    // tag + 值混合构造：只移动首元素。
    Token third(3);
    cxx14::pair<Token, int> holder(cxx14::move(third), 30);
    EXPECT_EQ(3, holder.first.id());
    EXPECT_EQ(30, holder.second);
    EXPECT_EQ(-1, third.id());
    EXPECT_EQ(6, g_live);

    // exchange tag 入口（move #23）：旧值就地搬进 rvalue 载体，新值 tag 移动进对象。
    // 注：helper 发现 pair 元素的 tag 赋值分支在“伞头先 include atomic”的顺序下
    // 有实现侧类型不一致（__pair_has_tag_assign::type 与 __pair_tag_assign_tag
    // 的 true_type 不同一，仅在非伞头 include 顺序下可编译）；该缺陷已上报，
    // 本用例用非 pair 的 move-only 元素覆盖 exchange 的公开承诺。
    Token live_one(5);
    Token live_two(6);
    EXPECT_EQ(8, g_live);

    cxx14::rvalue<Token> carried =
      cxx14::exchange(live_one, cxx14::move(live_two));
    EXPECT_EQ(5, carried.get().id());       // 旧值由载体持有
    EXPECT_EQ(6, live_one.id());            // 新值已进入对象
    EXPECT_EQ(-1, live_two.id());           // 源被搬空
    EXPECT_EQ(9, g_live);                   // 载体持有一份旧值
  }
  EXPECT_EQ(0, g_live);
}

// CONTRACT: type_traits:A02 —— is_integral
// CONTRACT: type_traits:A27 —— is_same
// CONTRACT: type_traits:A29 —— integral_constant 的 value/类型
// CONTRACT: type_traits:A46 —— decay 变换
// CONTRACT: type_traits:A47 —— conditional 变换
// CONTRACT: type_traits:A48 —— enable_if 重载选择
// CONTRACT: variadic:7 —— contains 恒等匹配
// CONTRACT: variadic:8 —— cv 表的 contains 转发
// CONTRACT: variadic:9 —— index_of 首次出现下标（未命中 = 表长）
// CONTRACT: variadic:12 —— push_front
// CONTRACT: variadic:13 —— push_back
// CONTRACT: variadic:14 —— concat
// CONTRACT: utility:34 —— index_sequence 序列编码
// CONTRACT: utility:35 —— make_index_sequence 0..N-1
// CONTRACT: utility:37 —— seq_at 第 I 个元素值
TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)
{
  // enable_if 分派 + 类型谓词。
  EXPECT_EQ(1, classify(42));
  EXPECT_EQ(2, classify(2.5));
  EXPECT_TRUE((cxx14::is_integral<int>::value));
  EXPECT_FALSE((cxx14::is_integral<double>::value));
  // integral_constant 的类成员面：value_type 别名 + 转换算子 + operator()。
  // 显式值初始化：C++98 的 `const T x;` 在无用户提供默认构造时被老编译器
  // 判为 ill-formed（GCC 4.4 / Clang 3.4 的 uninitialized const 硬错误）。
  typedef cxx14::integral_constant<int, 3> three_constant;
  const three_constant three = three_constant();
  EXPECT_EQ(3, static_cast<int>(three));
  EXPECT_EQ(3, three());
  EXPECT_TRUE((cxx14::is_same<int, three_constant::value_type>::value));
  EXPECT_TRUE((cxx14::is_same<int, cxx14::decay<const int &>::type>::value));
  EXPECT_TRUE((cxx14::is_same<int,
               cxx14::conditional<true, int, double>::type>::value));

  // typelist 编译期序列：2 元表 + 变换。
  typedef cxx14::typelist<int, cxx14::typelist<double, cxx14::null_type> >
    two_types;
  EXPECT_EQ(2u, static_cast<unsigned>(cxx14::tuple_size<two_types>::value));
  EXPECT_EQ(2u, static_cast<unsigned>(
                    cxx14::tuple_size<const two_types>::value));
  EXPECT_TRUE(static_cast<bool>(cxx14::contains<two_types, int>::value));
  EXPECT_TRUE(static_cast<bool>(cxx14::contains<two_types, double>::value));
  EXPECT_FALSE(static_cast<bool>(cxx14::contains<two_types, char>::value));
  EXPECT_TRUE((cxx14::index_of<two_types, int>::value == 0u));
  EXPECT_TRUE((cxx14::index_of<two_types, double>::value == 1u));
  EXPECT_TRUE((cxx14::index_of<two_types, char>::value == 2u));  // 未命中哨兵 = 表长

  typedef cxx14::push_back<two_types, char>::type appended;
  typedef cxx14::push_front<two_types, char>::type prepended;
  typedef cxx14::concat<two_types, cxx14::typelist<char> >::type joined;
  EXPECT_EQ(3u, static_cast<unsigned>(cxx14::tuple_size<appended>::value));
  EXPECT_EQ(3u, static_cast<unsigned>(cxx14::tuple_size<prepended>::value));
  EXPECT_EQ(3u, static_cast<unsigned>(cxx14::tuple_size<joined>::value));
  EXPECT_TRUE((cxx14::is_same<char,
               cxx14::tuple_element<0, prepended>::type>::value));
  EXPECT_TRUE((cxx14::is_same<char,
               cxx14::tuple_element<2, appended>::type>::value));

  // index_sequence / make_index_sequence / seq_at。
  typedef cxx14::make_index_sequence<4>::type encoding;
  typedef cxx14::index_sequence<encoding> sequence;
  EXPECT_EQ(4u, static_cast<unsigned>(cxx14::tuple_size<encoding>::value));
  EXPECT_EQ(4u, sequence::size);
  EXPECT_EQ(0, (cxx14::seq_at<encoding, 0>::value));
  EXPECT_EQ(2, (cxx14::seq_at<encoding, 2>::value));
  EXPECT_EQ(3, (cxx14::seq_at<encoding, 3>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::integral_constant< ::std::size_t, 2>,
               cxx14::tuple_element<2, encoding>::type>::value));
}
