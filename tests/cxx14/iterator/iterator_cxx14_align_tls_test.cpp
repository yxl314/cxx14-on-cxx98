// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/iterator/iterator.hpp>

#include <cstddef>
#include <istream>
#include <iterator>
#include <sstream>
#include <thread>
#include <type_traits>
#include <vector>

#include <gtest/gtest.h>

namespace
{

struct Pinned64
{
  alignas(64) int key;
  int serial;

  Pinned64() : key(0), serial(-1) {}
  Pinned64(int k, int s) : key(k), serial(s) {}
};

struct PinnedWide
{
  alignas(1024) int key;

  PinnedWide() : key(0) {}
  explicit PinnedWide(int k) : key(k) {}
};

struct PinnedNoAmp
{
  alignas(64) int key;

  constexpr PinnedNoAmp() : key(0) {}
  explicit PinnedNoAmp(int k) : key(k) {}
  const PinnedNoAmp* self() const { return this; }

private:
  PinnedNoAmp* operator&() const { return 0; }
};

struct PinnedRead
{
  alignas(64) int value;

  constexpr PinnedRead() : value(0) {}
  const PinnedRead* self() const { return this; }

private:
  PinnedRead* operator&() const { return 0; }
};

std::istream& operator>>(std::istream& in, PinnedNoAmp& value)
{
  return in >> value.key;
}

std::istream& operator>>(std::istream& in, PinnedRead& value)
{
  return in >> value.value;
}

struct PinnedTls
{
  alignas(64) int key;

  PinnedTls() : key(0) {}
};

struct PinnedSink
{
  typedef Pinned64 value_type;
  typedef Pinned64* iterator;

  alignas(64) Pinned64 storage[6];
  int used;

  PinnedSink() : used(0) {}

  void push_back(const Pinned64& v)
  {
    storage[used] = v;
    ++used;
  }

  void push_front(const Pinned64& v)
  {
    for (int i = used; i > 0; --i)
      storage[i] = storage[i - 1];
    storage[0] = v;
    ++used;
  }

  iterator insert(iterator pos, const Pinned64& v)
  {
    const int index = static_cast<int>(pos - storage);
    for (int i = used; i > index; --i)
      storage[i] = storage[i - 1];
    storage[index] = v;
    ++used;
    return storage + index;
  }

private:
  PinnedSink* operator&() const { return 0; }
};

struct HostDerivedTag : std::bidirectional_iterator_tag {};

static_assert(alignof(Pinned64) == 64, "Pinned64 对齐 64");
static_assert(sizeof(Pinned64) % 64 == 0, "Pinned64 大小为对齐整数倍");
static_assert(alignof(PinnedWide) == 1024, "PinnedWide 对齐 1024");
static_assert(sizeof(PinnedWide) % 1024 == 0, "PinnedWide 大小为对齐整数倍");
static_assert(alignof(PinnedNoAmp) == 64, "PinnedNoAmp 对齐 64");
static_assert(alignof(PinnedRead) == 64, "PinnedRead 对齐 64");
static_assert(alignof(PinnedTls) == 64, "PinnedTls 对齐 64");
static_assert(alignof(PinnedSink) == 64, "PinnedSink 对齐 64");

static_assert(alignof(cxx14::istream_iterator<PinnedRead>)
                  >= alignof(PinnedRead),
              "istream_iterator 成员 _Tp 对齐保持");

static_assert(std::is_trivially_copyable<PinnedRead>::value,
              "PinnedRead 平凡可拷贝");
static_assert(
    std::is_trivially_copy_constructible<cxx14::istream_iterator<PinnedRead> >::value,
    "istream_iterator 平凡拷贝构造不回退");
static_assert(
    std::is_trivially_destructible<cxx14::istream_iterator<PinnedRead> >::value,
    "istream_iterator 平凡析构不回退");
static_assert(
    std::is_nothrow_copy_constructible<cxx14::istream_iterator<PinnedRead> >::value,
    "istream_iterator 拷贝不抛不回退");

static_assert(
    std::is_same<cxx14::iterator_traits<Pinned64*>::iterator_category,
                 cxx14::random_access_iterator_tag>::value,
    "Pinned64* category");
static_assert(
    std::is_same<cxx14::iterator_traits<Pinned64*>::value_type,
                 Pinned64>::value,
    "Pinned64* value_type");
static_assert(
    std::is_same<cxx14::iterator_traits<Pinned64*>::difference_type,
                 std::ptrdiff_t>::value,
    "Pinned64* difference_type");
static_assert(
    std::is_same<cxx14::iterator_traits<Pinned64*>::pointer,
                 Pinned64*>::value,
    "Pinned64* pointer");
static_assert(
    std::is_same<cxx14::iterator_traits<Pinned64*>::reference,
                 Pinned64&>::value,
    "Pinned64* reference");
static_assert(
    std::is_same<cxx14::iterator_traits<const Pinned64*>::value_type,
                 Pinned64>::value,
    "const Pinned64* value_type 去 const");
static_assert(
    std::is_same<cxx14::iterator_traits<const Pinned64*>::pointer,
                 const Pinned64*>::value,
    "const Pinned64* pointer");
static_assert(
    std::is_same<cxx14::iterator_traits<const Pinned64*>::reference,
                 const Pinned64&>::value,
    "const Pinned64* reference");

static_assert(
    std::is_same<cxx14::reverse_iterator<Pinned64*>::value_type,
                 Pinned64>::value,
    "reverse_iterator value_type");
static_assert(
    std::is_same<cxx14::reverse_iterator<Pinned64*>::reference,
                 Pinned64&>::value,
    "reverse_iterator reference");
static_assert(
    std::is_same<cxx14::move_iterator<Pinned64*>::pointer,
                 Pinned64*>::value,
    "move_iterator pointer=底层迭代器");
static_assert(
    std::is_same<cxx14::move_iterator<Pinned64*>::reference,
                 cxx14::tag<Pinned64> >::value,
    "move_iterator 类元素 reference 为 tag<T> 载体（既有 B）");
static_assert(
    std::is_same<cxx14::back_insert_iterator<PinnedSink>::value_type,
                 void>::value,
    "back_insert_iterator value_type=void");
static_assert(
    std::is_same<cxx14::back_insert_iterator<PinnedSink>::iterator_category,
                 cxx14::output_iterator_tag>::value,
    "back_insert_iterator category=output");
static_assert(
    std::is_same<cxx14::front_insert_iterator<PinnedSink>::value_type,
                 void>::value,
    "front_insert_iterator value_type=void");
static_assert(
    std::is_same<cxx14::insert_iterator<PinnedSink>::iterator_category,
                 cxx14::output_iterator_tag>::value,
    "insert_iterator category=output");
static_assert(
    std::is_same<cxx14::istream_iterator<PinnedRead>::value_type,
                 PinnedRead>::value,
    "istream_iterator value_type");
static_assert(
    std::is_same<cxx14::istream_iterator<PinnedRead>::pointer,
                 const PinnedRead*>::value,
    "istream_iterator pointer");
static_assert(
    std::is_same<cxx14::istream_iterator<PinnedRead>::reference,
                 const PinnedRead&>::value,
    "istream_iterator reference");

static_assert(
    std::is_same<cxx14::iterator_traits<std::vector<int>::iterator>::
                     iterator_category,
                 std::random_access_iterator_tag>::value,
    "宿主 std 迭代器 category 原样转发（#36）");
static_assert(
    std::is_same<cxx14::iterator_category_t<std::vector<int>::iterator>::type,
                 cxx14::random_access_iterator_tag>::value,
    "iterator_category_t 归一宿主 std 迭代器（#40）");
static_assert(
    std::is_same<cxx14::normalize_iterator_tag<std::random_access_iterator_tag>::
                     type,
                 cxx14::random_access_iterator_tag>::value,
    "normalize_iterator_tag 归一宿主 std tag（#39）");
static_assert(
    std::is_same<cxx14::normalize_iterator_tag<HostDerivedTag>::type,
                 cxx14::bidirectional_iterator_tag>::value,
    "normalize_iterator_tag 按最派生类别归一派生 std tag（#39）");
static_assert(
    std::is_same<cxx14::iterator_category_t<Pinned64*>::type,
                 cxx14::random_access_iterator_tag>::value,
    "iterator_category_t 指针对齐 random_access（#40）");

thread_local PinnedTls g_tls_values[8];
thread_local int g_tls_sum = 0;

TEST(IteratorCxx14AlignTls, OverAlignedPointerRangeAccessKeepsAlignment)
{
  Pinned64 values[4];
  for (int i = 0; i < 4; ++i)
    {
      values[i].key = i + 1;
      values[i].serial = 10 + i;
    }

  EXPECT_EQ(cxx14::begin(values), values);
  EXPECT_EQ(cxx14::end(values), values + 4);
  EXPECT_EQ(cxx14::cbegin(values), values);
  EXPECT_EQ(cxx14::cend(values), values + 4);
  EXPECT_EQ(cxx14::distance(cxx14::begin(values), cxx14::end(values)), 4);
  EXPECT_EQ(reinterpret_cast<std::size_t>(cxx14::begin(values))
                % alignof(Pinned64),
            std::size_t(0));

  for (int i = 0; i < 4; ++i)
    {
      EXPECT_EQ(reinterpret_cast<std::size_t>(values + i) % alignof(Pinned64),
                std::size_t(0));
      EXPECT_EQ((values + i)->key, i + 1);
      EXPECT_EQ(values[i].serial, 10 + i);
    }

  Pinned64* cursor = cxx14::begin(values);
  cxx14::advance(cursor, 2);
  EXPECT_EQ(cursor, values + 2);
  EXPECT_EQ(reinterpret_cast<std::size_t>(cursor) % alignof(Pinned64),
            std::size_t(0));
  EXPECT_EQ(cxx14::next(values), values + 1);
  EXPECT_EQ(cxx14::next(values, 3), values + 3);
  EXPECT_EQ(cxx14::prev(values + 3), values + 2);
  EXPECT_EQ(cxx14::prev(values + 2, 2), values);
  EXPECT_EQ(cxx14::next(values + 1, 2)->key, 4);

  cxx14::reverse_iterator<Pinned64*> rb = cxx14::rbegin(values);
  EXPECT_EQ(rb.base(), values + 4);
  EXPECT_EQ(rb.operator->(), values + 3);
  EXPECT_EQ((*rb).key, 4);
  EXPECT_EQ(reinterpret_cast<std::size_t>(rb.operator->()) % alignof(Pinned64),
            std::size_t(0));
  EXPECT_EQ(cxx14::rend(values).base(), values);
  EXPECT_EQ(cxx14::crbegin(values).operator->(), values + 3);
  EXPECT_EQ((*cxx14::crbegin(values)).key, 4);
  EXPECT_EQ(cxx14::crend(values).base(), values);
  EXPECT_EQ(cxx14::distance(cxx14::rbegin(values), cxx14::rend(values)), 4);

  PinnedWide wide[3];
  for (int i = 0; i < 3; ++i)
    wide[i].key = i + 1;
  EXPECT_EQ(cxx14::begin(wide), wide);
  EXPECT_EQ(cxx14::end(wide), wide + 3);
  EXPECT_EQ(cxx14::distance(cxx14::begin(wide), cxx14::end(wide)), 3);
  for (int i = 0; i < 3; ++i)
    {
      EXPECT_EQ(reinterpret_cast<std::size_t>(wide + i) % alignof(PinnedWide),
                std::size_t(0));
      EXPECT_EQ(wide[i].key, i + 1);
    }
  cxx14::reverse_iterator<PinnedWide*> wr = cxx14::rbegin(wide);
  EXPECT_EQ(wr.operator->(), wide + 2);
  EXPECT_EQ(reinterpret_cast<std::size_t>(wr.operator->())
                % alignof(PinnedWide),
            std::size_t(0));
  EXPECT_EQ((*wr).key, 3);
}

TEST(IteratorCxx14AlignTls, OverAlignedReverseAndMoveIteratorsKeepAlignment)
{
  Pinned64 values[4];
  for (int i = 0; i < 4; ++i)
    {
      values[i].key = i + 1;
      values[i].serial = 20 + i;
    }

  cxx14::reverse_iterator<Pinned64*> rev(values + 4);
  for (int i = 3; i >= 0; --i)
    {
      Pinned64& ref = *rev;
      EXPECT_EQ(&ref, values + i);
      EXPECT_EQ(ref.key, i + 1);
      EXPECT_EQ(reinterpret_cast<std::size_t>(&ref) % alignof(Pinned64),
                std::size_t(0));
      EXPECT_EQ(rev.operator->(), values + i);
      EXPECT_EQ(reinterpret_cast<std::size_t>(rev.operator->())
                    % alignof(Pinned64),
                std::size_t(0));
      ++rev;
    }
  EXPECT_EQ(rev, cxx14::reverse_iterator<Pinned64*>(values));

  cxx14::reverse_iterator<Pinned64*> r2 =
      cxx14::make_reverse_iterator(values + 4);
  EXPECT_EQ((r2 + 2).base(), values + 2);
  EXPECT_EQ((r2 + 2).operator->(), values + 1);
  EXPECT_EQ(r2[0].key, 4);
  EXPECT_EQ(reinterpret_cast<std::size_t>(&r2[0]) % alignof(Pinned64),
            std::size_t(0));
  EXPECT_EQ(r2[2].key, 2);
  EXPECT_EQ(reinterpret_cast<std::size_t>(&r2[2]) % alignof(Pinned64),
            std::size_t(0));
  EXPECT_TRUE(r2 < cxx14::reverse_iterator<Pinned64*>(values + 2));
  EXPECT_FALSE(r2 > cxx14::reverse_iterator<Pinned64*>(values + 2));
  cxx14::reverse_iterator<Pinned64*> r3 =
      cxx14::make_reverse_iterator(values + 2);
  EXPECT_EQ((r3 - 2).base(), values + 4);
  EXPECT_EQ((r3 - 2).operator->(), values + 3);
  EXPECT_EQ(r2 - r3, -2);
  EXPECT_TRUE(r3 > r2);

  cxx14::move_iterator<Pinned64*> mit(values);
  for (int i = 0; i < 4; ++i)
    {
      EXPECT_EQ(mit.base(), values + i);
      EXPECT_EQ(mit.operator->(), values + i);
      EXPECT_EQ(&(*mit).get(), values + i);
      EXPECT_EQ(reinterpret_cast<std::size_t>(&(*mit).get())
                    % alignof(Pinned64),
                std::size_t(0));
      EXPECT_EQ((*mit).get().key, i + 1);
      EXPECT_EQ(reinterpret_cast<std::size_t>(mit.operator->())
                    % alignof(Pinned64),
                std::size_t(0));
      ++mit;
    }
  EXPECT_EQ(mit, cxx14::move_iterator<Pinned64*>(values + 4));

  cxx14::move_iterator<Pinned64*> m2 =
      cxx14::make_move_iterator(values);
  EXPECT_EQ(m2[0].get().key, 1);
  EXPECT_EQ(reinterpret_cast<std::size_t>(&m2[0].get()) % alignof(Pinned64),
            std::size_t(0));
  EXPECT_EQ(m2[2].get().key, 3);
  EXPECT_EQ(reinterpret_cast<std::size_t>(&m2[2].get()) % alignof(Pinned64),
            std::size_t(0));
  EXPECT_EQ((m2 + 2).operator->(), values + 2);
  cxx14::move_iterator<Pinned64*> m3 =
      cxx14::make_move_iterator(values + 2);
  EXPECT_EQ((m3 - 2).operator->(), values);
  EXPECT_EQ(m3 - m2, 2);
  EXPECT_TRUE(m3 > m2);
  EXPECT_EQ(m2 - cxx14::move_iterator<Pinned64*>(values + 4), -4);

  cxx14::move_iterator<const Pinned64*> cmit(values);
  EXPECT_EQ(&(*cmit), values);
  EXPECT_EQ(reinterpret_cast<std::size_t>(&(*cmit)) % alignof(Pinned64),
            std::size_t(0));
  EXPECT_EQ((*cmit).key, 1);
  EXPECT_EQ(cmit.operator->(), values);
  EXPECT_EQ(cmit[3].key, 4);

  PinnedWide wide[2];
  wide[0].key = 7;
  wide[1].key = 8;
  cxx14::move_iterator<PinnedWide*> wm(wide);
  EXPECT_EQ(&(*wm).get(), wide);
  EXPECT_EQ(reinterpret_cast<std::size_t>(&(*wm).get()) % alignof(PinnedWide),
            std::size_t(0));
  EXPECT_EQ(wm[1].get().key, 8);
  EXPECT_EQ(reinterpret_cast<std::size_t>(&wm[1].get()) % alignof(PinnedWide),
            std::size_t(0));
  cxx14::reverse_iterator<PinnedWide*> wrev(wide + 2);
  EXPECT_EQ(wrev.operator->(), wide + 1);
  EXPECT_EQ(reinterpret_cast<std::size_t>(wrev.operator->())
                % alignof(PinnedWide),
            std::size_t(0));
}

TEST(IteratorCxx14AlignTls, OverAlignedStreamIteratorKeepsMemberAlignment)
{
  std::istringstream in("11 22 33");
  cxx14::istream_iterator<PinnedRead> first(in);
  cxx14::istream_iterator<PinnedRead> last;

  int count = 0;
  int seen[3] = {0, 0, 0};
  while (first != last)
    {
      const PinnedRead& value = *first;
      EXPECT_EQ(first.operator->(), value.self());
      EXPECT_EQ(reinterpret_cast<std::size_t>(first.operator->())
                    % alignof(PinnedRead),
                std::size_t(0));
      EXPECT_EQ(reinterpret_cast<std::size_t>(value.self())
                    % alignof(PinnedRead),
                std::size_t(0));
      if (count < 3)
        seen[count] = value.value;
      ++count;
      ++first;
    }
  EXPECT_EQ(count, 3);
  EXPECT_EQ(seen[0], 11);
  EXPECT_EQ(seen[1], 22);
  EXPECT_EQ(seen[2], 33);
  EXPECT_EQ(first, last);

  EXPECT_EQ(last, cxx14::istream_iterator<PinnedRead>());

  std::istringstream in2("7 8");
  cxx14::istream_iterator<PinnedRead> it(in2);
  cxx14::istream_iterator<PinnedRead> end2;
  cxx14::istream_iterator<PinnedRead> old = it++;
  EXPECT_EQ((*old).value, 7);
  EXPECT_EQ(old.operator->(), (*old).self());
  EXPECT_EQ((*it).value, 8);
  EXPECT_EQ(it.operator->(), (*it).self());
  ++it;
  EXPECT_EQ(it, end2);

  std::istringstream in3("9");
  cxx14::istream_iterator<PinnedRead> single(in3);
  EXPECT_EQ(single->value, 9);
  EXPECT_EQ(single.operator->(), (*single).self());
  EXPECT_EQ(reinterpret_cast<std::size_t>(single.operator->())
                % alignof(PinnedRead),
            std::size_t(0));
  ++single;
  EXPECT_EQ(single, end2);
}

TEST(IteratorCxx14AlignTls, OverAlignedInsertersWriteAlignedElements)
{
  PinnedSink back_sink;
  cxx14::back_insert_iterator<PinnedSink> back_out =
      cxx14::back_inserter(back_sink);
  *back_out = Pinned64(1, 10);
  ++back_out;
  back_out = Pinned64(2, 20);
  EXPECT_EQ(back_sink.used, 2);
  EXPECT_EQ(back_sink.storage[0].key, 1);
  EXPECT_EQ(back_sink.storage[0].serial, 10);
  EXPECT_EQ(back_sink.storage[1].key, 2);
  EXPECT_EQ(back_sink.storage[1].serial, 20);
  for (int i = 0; i < 2; ++i)
    {
      EXPECT_EQ(&back_sink.storage[i], back_sink.storage + i);
      EXPECT_EQ(reinterpret_cast<std::size_t>(&back_sink.storage[i])
                    % alignof(Pinned64),
                std::size_t(0));
    }
  EXPECT_EQ(reinterpret_cast<std::size_t>(back_sink.storage) % alignof(Pinned64),
            std::size_t(0));

  PinnedSink front_sink;
  cxx14::front_insert_iterator<PinnedSink> front_out =
      cxx14::front_inserter(front_sink);
  *front_out = Pinned64(1, 10);
  ++front_out;
  front_out = Pinned64(2, 20);
  EXPECT_EQ(front_sink.used, 2);
  EXPECT_EQ(front_sink.storage[0].key, 2);
  EXPECT_EQ(front_sink.storage[1].key, 1);
  EXPECT_EQ(reinterpret_cast<std::size_t>(&front_sink.storage[0])
                % alignof(Pinned64),
            std::size_t(0));
  EXPECT_EQ(reinterpret_cast<std::size_t>(&front_sink.storage[1])
                % alignof(Pinned64),
            std::size_t(0));

  PinnedSink ins_sink;
  cxx14::insert_iterator<PinnedSink> ins_out =
      cxx14::inserter(ins_sink, ins_sink.storage);
  *ins_out = Pinned64(1, 10);
  ++ins_out;
  *ins_out = Pinned64(2, 20);
  EXPECT_EQ(ins_sink.used, 2);
  EXPECT_EQ(ins_sink.storage[0].key, 1);
  EXPECT_EQ(ins_sink.storage[1].key, 2);
  cxx14::insert_iterator<PinnedSink> mid_out =
      cxx14::inserter(ins_sink, ins_sink.storage + 1);
  *mid_out = Pinned64(9, 90);
  EXPECT_EQ(ins_sink.used, 3);
  EXPECT_EQ(ins_sink.storage[0].key, 1);
  EXPECT_EQ(ins_sink.storage[1].key, 9);
  EXPECT_EQ(ins_sink.storage[1].serial, 90);
  EXPECT_EQ(ins_sink.storage[2].key, 2);
  for (int i = 0; i < 3; ++i)
    EXPECT_EQ(reinterpret_cast<std::size_t>(&ins_sink.storage[i])
                  % alignof(Pinned64),
              std::size_t(0));
}

TEST(IteratorCxx14AlignTls, AddressofArrowBypassesPrivateOperatorAmp)
{
  PinnedNoAmp values[4];
  for (int i = 0; i < 4; ++i)
    values[i].key = i + 1;

  cxx14::reverse_iterator<PinnedNoAmp*> rev(values + 4);
  for (int i = 3; i >= 0; --i)
    {
      EXPECT_EQ(rev.operator->(), values + i);
      EXPECT_EQ((*rev).key, i + 1);
      EXPECT_EQ(reinterpret_cast<std::size_t>(rev.operator->())
                    % alignof(PinnedNoAmp),
                std::size_t(0));
      ++rev;
    }
  EXPECT_EQ(cxx14::rbegin(values).operator->(), values + 3);
  EXPECT_EQ((*cxx14::rbegin(values)).key, 4);
  EXPECT_EQ(cxx14::rbegin(values).operator->()->self(), values + 3);

  std::istringstream in("5 6");
  cxx14::istream_iterator<PinnedNoAmp> sit(in);
  cxx14::istream_iterator<PinnedNoAmp> send;
  EXPECT_EQ(sit.operator->(), (*sit).self());
  EXPECT_EQ(sit->key, 5);
  EXPECT_EQ(sit.operator->()->key, 5);
  EXPECT_EQ(reinterpret_cast<std::size_t>(sit.operator->())
                % alignof(PinnedNoAmp),
            std::size_t(0));
  ++sit;
  EXPECT_EQ(sit.operator->(), (*sit).self());
  EXPECT_EQ(sit->key, 6);
  ++sit;
  EXPECT_EQ(sit, send);
}

TEST(IteratorCxx14AlignTls, ThreadLocalOverAlignedIteratorsAreIsolated)
{
  const std::size_t main_addr =
      reinterpret_cast<std::size_t>(g_tls_values);

  g_tls_sum = 0;
  for (int i = 0; i < 8; ++i)
    {
      g_tls_values[i].key = i + 1;
      g_tls_sum += g_tls_values[i].key;
    }
  EXPECT_EQ(g_tls_sum, 36);

  bool ok = true;
  std::size_t worker_addr = 0;
  int worker_sum = 0;
  std::thread worker([&]() {
    worker_addr = reinterpret_cast<std::size_t>(g_tls_values);
    for (int i = 0; i < 8; ++i)
      g_tls_values[i].key = 101 + i;
    worker_sum = 0;
    cxx14::reverse_iterator<PinnedTls*> rev(g_tls_values + 8);
    for (int i = 7; i >= 0; --i)
      {
        if (rev.operator->() != g_tls_values + i)
          ok = false;
        worker_sum += (*rev).key;
        ++rev;
      }
    for (int i = 0; i < 8; ++i)
      if (g_tls_values[i].key != 101 + i)
        ok = false;
  });
  worker.join();

  EXPECT_TRUE(ok);
  EXPECT_EQ(worker_sum, 836);
  EXPECT_NE(worker_addr, main_addr);

  EXPECT_EQ(g_tls_sum, 36);
  for (int i = 0; i < 8; ++i)
    EXPECT_EQ(g_tls_values[i].key, i + 1);
  cxx14::reverse_iterator<PinnedTls*> main_rev(g_tls_values + 8);
  for (int i = 7; i >= 0; --i)
    {
      EXPECT_EQ(main_rev.operator->(), g_tls_values + i);
      EXPECT_EQ((*main_rev).key, i + 1);
      ++main_rev;
    }
  EXPECT_EQ(main_rev, cxx14::reverse_iterator<PinnedTls*>(g_tls_values));
}

TEST(IteratorCxx14AlignTls, PublicSurfaceSentinelCompilesUnderStrictWarnings)
{
  std::vector<int> host;
  host.push_back(3);
  host.push_back(1);
  host.push_back(2);

  EXPECT_EQ(cxx14::begin(host), host.begin());
  EXPECT_EQ(cxx14::end(host), host.end());
  EXPECT_EQ(cxx14::distance(host.begin(), host.end()), 3);

  std::vector<int>::iterator hit = host.begin();
  cxx14::advance(hit, 2);
  EXPECT_EQ(*hit, 2);
  EXPECT_EQ(*cxx14::next(host.begin()), 1);
  EXPECT_EQ(*cxx14::next(host.begin(), 2), 2);
  EXPECT_EQ(*cxx14::prev(host.end()), 2);
  EXPECT_EQ(*cxx14::prev(host.end(), 3), 3);

  EXPECT_TRUE((std::is_same<
               decltype(cxx14::normalize_iterator_category(host.begin())),
               cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((std::is_same<
               decltype(cxx14::normalize_iterator_category(
                   cxx14::begin(host))),
               cxx14::random_access_iterator_tag>::value));

  cxx14::reverse_iterator<std::vector<int>::iterator> rev(host.end());
  EXPECT_EQ(*rev, 2);
  EXPECT_EQ(rev.operator->(), &host[2]);
  EXPECT_EQ(rev.base(), host.end());
  EXPECT_EQ(rev[2], 3);
  EXPECT_EQ(cxx14::make_reverse_iterator(host.end()).operator->(), &host[2]);
}

}
