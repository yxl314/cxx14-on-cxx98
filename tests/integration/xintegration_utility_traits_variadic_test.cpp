// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>

namespace
{

int g_live = 0;
int g_tag_moves = 0;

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

}

TEST(IntegrationUtilityTraitsVariadic, TypelistDrivesTagCarrierConstruction)
{
  g_live = 0;
  g_tag_moves = 0;

  typedef cxx14::typelist<cxx14::tag<Token> > tag_list;
  typedef cxx14::variadic::construct<Token, tag_list> construct_one;

  EXPECT_EQ(1, static_cast<int>(construct_one::arity));
  EXPECT_EQ(1u, static_cast<unsigned>(cxx14::tuple_size<tag_list>::value));
  EXPECT_TRUE((cxx14::is_same<Token, construct_one::value_type>::value));
  EXPECT_TRUE((cxx14::is_same<tag_list, construct_one::typelist_type>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tag<Token>,
               cxx14::tuple_element<0, tag_list>::type>::value));

  Token source(5);
  EXPECT_EQ(1, g_live);

  Token *made = construct_one::apply(cxx14::move(source));
  EXPECT_EQ(5, made->id());
  EXPECT_EQ(-1, source.id());
  EXPECT_EQ(2, g_live);
  EXPECT_EQ(1, g_tag_moves);

  delete made;
  EXPECT_EQ(1, g_live);

  {
    cxx14::rvalue<Token> carrier(new Token(9));
    EXPECT_FALSE(carrier.empty());
    EXPECT_EQ(9, carrier.get().id());
    EXPECT_EQ(2, g_live);
  }
  EXPECT_EQ(1, g_live);
}

TEST(IntegrationUtilityTraitsVariadic, PairTagConstructionAndExchange)
{
  g_live = 0;
  g_tag_moves = 0;
  {
    Token first(1);
    Token second(2);
    EXPECT_EQ(2, g_live);

    cxx14::pair<Token, Token> both(cxx14::move(first), cxx14::move(second));
    EXPECT_EQ(1, both.first.id());
    EXPECT_EQ(2, both.second.id());
    EXPECT_EQ(-1, first.id());
    EXPECT_EQ(-1, second.id());
    EXPECT_EQ(4, g_live);

    EXPECT_EQ(2u, (cxx14::tuple_size<cxx14::pair<Token, Token> >::value));
    EXPECT_TRUE((cxx14::is_same<Token,
                 cxx14::tuple_element<0, cxx14::pair<Token, Token> >::type>::value));
    EXPECT_TRUE((cxx14::is_same<Token,
                 cxx14::tuple_element<1, cxx14::pair<Token, Token> >::type>::value));
    EXPECT_EQ(1, cxx14::get<0>(both).id());
    EXPECT_EQ(2, cxx14::get<1>(both).id());

    Token third(3);
    cxx14::pair<Token, int> holder(cxx14::move(third), 30);
    EXPECT_EQ(3, holder.first.id());
    EXPECT_EQ(30, holder.second);
    EXPECT_EQ(-1, third.id());
    EXPECT_EQ(6, g_live);

    Token live_one(5);
    Token live_two(6);
    EXPECT_EQ(8, g_live);

    cxx14::rvalue<Token> carried =
      cxx14::exchange(live_one, cxx14::move(live_two));
    EXPECT_EQ(5, carried.get().id());
    EXPECT_EQ(6, live_one.id());
    EXPECT_EQ(-1, live_two.id());
    EXPECT_EQ(9, g_live);
  }
  EXPECT_EQ(0, g_live);
}

TEST(IntegrationUtilityTraitsVariadic, TypeTraitsTypelistAndIndexSequence)
{
  EXPECT_EQ(1, classify(42));
  EXPECT_EQ(2, classify(2.5));
  EXPECT_TRUE((cxx14::is_integral<int>::value));
  EXPECT_FALSE((cxx14::is_integral<double>::value));
  typedef cxx14::integral_constant<int, 3> three_constant;
  const three_constant three = three_constant();
  EXPECT_EQ(3, static_cast<int>(three));
  EXPECT_EQ(3, three());
  EXPECT_TRUE((cxx14::is_same<int, three_constant::value_type>::value));
  EXPECT_TRUE((cxx14::is_same<int, cxx14::decay<const int &>::type>::value));
  EXPECT_TRUE((cxx14::is_same<int,
               cxx14::conditional<true, int, double>::type>::value));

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
  EXPECT_TRUE((cxx14::index_of<two_types, char>::value == 2u));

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
