// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator · C++14 标准模式对齐 / over-aligned 元素 / thread_local 审查（1.1.8）
//
// 审查口径（C++14 标准 / GCC 6.4 参考实现 / 审查范围 §5）：
//   * 对齐：iterator 模块自身不分配堆内存（无 new/malloc），也不使用
//     alignas/alignof/aligned_storage/max_align_t/operator new；对齐面集中在
//     「迭代器/适配器持有或解引用 over-aligned 元素」的地址保持：指针迭代器、
//     reverse_iterator、move_iterator、插入迭代器与 istream_iterator 成员
//     _Tp _M_value。本用例用 alignas(64)/alignas(1024) 元素与带私有
//     operator& 的元素验证：解引用/operator-> 返回元素真实地址且满足
//     alignof(T)；TLS 对象作为输入时同样成立。
//   * thread_local：C++14 标准存储期说明符；iterator 公开面不提供 TLS API，
//     也无 thread_local/__thread 载体（1.1.8 报告 B/C 登记）。本用例验证
//     thread_local over-aligned 数组作为迭代器输入时地址对齐、TLS 实例按线程
//     隔离，且迭代器不携带隐式跨线程状态。
//   * [[noreturn]] / [[deprecated]] / [[carries_dependency]]：iterator 公开面
//     没有适用消费点（1.1.8 报告 B/C 登记，grep 证据见报告）；本用例不伪造
//     消费点；严格档 -Werror -Wdeprecated-declarations 编译并调用公开面即哨兵。
// 不引用任何内部名；不写平台/编译器条件分支（tests/cxx14 目录规则：允许 std
// 对拍，禁测试侧宏）。
// 覆盖契约行见各 TEST 前的 // CONTRACT: iterator:<row>。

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

// ---- over-aligned 测试元素 ----

struct alignas(64) Pinned64
{
  int key;
  int serial;

  Pinned64() : key(0), serial(-1) {}
  Pinned64(int k, int s) : key(k), serial(s) {}
};

struct alignas(1024) PinnedWide
{
  int key;

  PinnedWide() : key(0) {}
  explicit PinnedWide(int k) : key(k) {}
};

// 私有 operator&：reverse_iterator/istream_iterator 的 operator-> 必须用
// addressof 绕过用户重载取真实地址（DR 2188 / 契约 #14、#24）。self() 返回
// 真实 this 而不经 operator&，作为期望地址对照。
struct alignas(64) PinnedNoAmp
{
  int key;

  constexpr PinnedNoAmp() : key(0) {}
  explicit PinnedNoAmp(int k) : key(k) {}
  const PinnedNoAmp* self() const { return this; }

private:
  PinnedNoAmp* operator&() const { return 0; }
};

// istream_iterator 的成员 _Tp _M_value 必须按 alignof(_Tp) 对齐；字面类型使
// 1.1.6 的 constexpr 默认构造可正常实例化。私有 operator& 验证 operator-> 走
// addressof（契约 #24）。
struct alignas(64) PinnedRead
{
  int value;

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

// TLS 用例元素：可默认构造/赋值即可。
struct alignas(64) PinnedTls
{
  int key;

  PinnedTls() : key(0) {}
};

// over-aligned 插入目标容器：固定存储、无动态分配；容器地址/元素地址均受控。
// 私有 operator& 验证插入器构造走 addressof（契约 #18–#20 的地址绕过备注）。
struct alignas(64) PinnedSink
{
  typedef Pinned64 value_type;
  typedef Pinned64* iterator;

  Pinned64 storage[6];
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

// 宿主 std tag 派生类型：用于验证 normalize_iterator_tag 的「最派生类别」归一。
struct HostDerivedTag : std::bidirectional_iterator_tag {};

// ---- 编译期断言：对齐与 traits（实现定义项锁 GCC 6.4 可观察形态） ----

static_assert(alignof(Pinned64) == 64, "Pinned64 对齐 64");
static_assert(sizeof(Pinned64) % 64 == 0, "Pinned64 大小为对齐整数倍");
static_assert(alignof(PinnedWide) == 1024, "PinnedWide 对齐 1024");
static_assert(sizeof(PinnedWide) % 1024 == 0, "PinnedWide 大小为对齐整数倍");
static_assert(alignof(PinnedNoAmp) == 64, "PinnedNoAmp 对齐 64");
static_assert(alignof(PinnedRead) == 64, "PinnedRead 对齐 64");
static_assert(alignof(PinnedTls) == 64, "PinnedTls 对齐 64");
static_assert(alignof(PinnedSink) == 64, "PinnedSink 对齐 64");

// istream_iterator 持有 _Tp _M_value 成员；成员对齐不得弱于元素对齐。
static_assert(alignof(cxx14::istream_iterator<PinnedRead>)
                  >= alignof(PinnedRead),
              "istream_iterator 成员 _Tp 对齐保持");

// 1.1.6 不回退：字面 T 的 istream_iterator 拷贝仍平凡/noexcept/平凡析构。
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

// 指针 traits（契约 #7/#8）。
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

// 适配器 traits（契约 #37）与非回归：move_iterator 的 B 载体 tag<T>、pointer=底层迭代器。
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

// 宿主 std 互操作断言（契约 #35/#36/#39/#40）。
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

// ---- TLS 载体（用户侧）：thread_local over-aligned 数组与计数器 ----
thread_local PinnedTls g_tls_values[8];
thread_local int g_tls_sum = 0;

// ---------------------------------------------------------------------------
// 指针/数组 range access：over-aligned 元素的地址保持与 begin/end/rbegin/rend。
// ---------------------------------------------------------------------------
// CONTRACT: iterator:7
// CONTRACT: iterator:8
// CONTRACT: iterator:9
// CONTRACT: iterator:10
// CONTRACT: iterator:11
// CONTRACT: iterator:28
// CONTRACT: iterator:29
// CONTRACT: iterator:30
// CONTRACT: iterator:31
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

  // advance/next/prev 只做指针算术，结果仍指向对齐的元素。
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

  // 数组反向 range access 走 reverse_iterator；解引用/operator-> 地址保持。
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

  // alignas(1024)：更大对齐档位在 range/反向路径上同样保持。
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

// ---------------------------------------------------------------------------
// reverse_iterator / move_iterator：over-aligned 元素的解引用与 operator->
// 地址保持（reverse 不缓存、move 的 pointer=底层迭代器）。
// ---------------------------------------------------------------------------
// CONTRACT: iterator:12
// CONTRACT: iterator:13
// CONTRACT: iterator:14
// CONTRACT: iterator:15
// CONTRACT: iterator:16
// CONTRACT: iterator:17
// CONTRACT: iterator:21
// CONTRACT: iterator:23
TEST(IteratorCxx14AlignTls, OverAlignedReverseAndMoveIteratorsKeepAlignment)
{
  Pinned64 values[4];
  for (int i = 0; i < 4; ++i)
    {
      values[i].key = i + 1;
      values[i].serial = 20 + i;
    }

  // reverse_iterator 解引用与 operator-> 均指向真实元素，地址满足 64 对齐。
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
  // reverse_iterator 的关系/差语义按标准反向：r2 指向 values[3]，r3 指向
  // values[1]，故 r2 < r3；r2 - r3 = r3.base() - r2.base() = -2。
  EXPECT_TRUE(r2 < cxx14::reverse_iterator<Pinned64*>(values + 2));
  EXPECT_FALSE(r2 > cxx14::reverse_iterator<Pinned64*>(values + 2));
  cxx14::reverse_iterator<Pinned64*> r3 =
      cxx14::make_reverse_iterator(values + 2);
  EXPECT_EQ((r3 - 2).base(), values + 4);
  EXPECT_EQ((r3 - 2).operator->(), values + 3);
  EXPECT_EQ(r2 - r3, -2);
  EXPECT_TRUE(r3 > r2);

  // move_iterator：解引用返回 tag<T> 载体（既有 B），载体所标对象地址保持对齐；
  // operator-> 返回底层指针；运算符保持指针语义。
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

  // move_iterator<const T*>：cv 类引用按 keep-ref 保留为 const T&（非 tag；
  // 1.1.1 B），地址仍满足 over-aligned 要求。
  cxx14::move_iterator<const Pinned64*> cmit(values);
  EXPECT_EQ(&(*cmit), values);
  EXPECT_EQ(reinterpret_cast<std::size_t>(&(*cmit)) % alignof(Pinned64),
            std::size_t(0));
  EXPECT_EQ((*cmit).key, 1);
  EXPECT_EQ(cmit.operator->(), values);
  EXPECT_EQ(cmit[3].key, 4);

  // alignas(1024)：更大对齐档位的反向/移动解引用。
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

// ---------------------------------------------------------------------------
// istream_iterator 的成员 _Tp _M_value 按 alignof(_Tp) 对齐；operator-> 走
// addressof；读取值/状态/后置自增语义不变。
// ---------------------------------------------------------------------------
// CONTRACT: iterator:24
// CONTRACT: iterator:37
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

  // 默认构造的 end 迭代器不读取；与值初始化实例相等。
  EXPECT_EQ(last, cxx14::istream_iterator<PinnedRead>());

  // 后置自增：旧副本保留已读值，迭代器前进到下一值。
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

  // istream_iterator<const PinnedRead> 式 const 读取路径：T 本身即 PinnedRead。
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

// ---------------------------------------------------------------------------
// 插入迭代器：写入 over-aligned 容器；构造经 addressof 绕过容器私有
// operator&；元素落在容器存储的真实对齐地址。
// ---------------------------------------------------------------------------
// CONTRACT: iterator:18
// CONTRACT: iterator:19
// CONTRACT: iterator:20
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
  // 尾插之后在中间位置插入：位于 storage[1] 的元素后移。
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

// ---------------------------------------------------------------------------
// addressof 绕过私有 operator&：reverse_iterator/istream_iterator 的
// operator-> 返回真实元素地址（DR 2188，契约 #14/#24）。
// ---------------------------------------------------------------------------
// CONTRACT: iterator:14
// CONTRACT: iterator:24
TEST(IteratorCxx14AlignTls, AddressofArrowBypassesPrivateOperatorAmp)
{
  PinnedNoAmp values[4];
  for (int i = 0; i < 4; ++i)
    values[i].key = i + 1;

  // 数组元素地址经 values+i 取得；operator-> 不得调用私有 operator&。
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

// ---------------------------------------------------------------------------
// thread_local：over-aligned TLS 数组作为迭代器输入时地址对齐、按线程隔离；
// 迭代器不携带隐式跨线程状态（主线程 TLS 数组不被子线程排序/修改污染）。
// ---------------------------------------------------------------------------
// CONTRACT: iterator:12
// CONTRACT: iterator:13
TEST(IteratorCxx14AlignTls, ThreadLocalOverAlignedIteratorsAreIsolated)
{
  const std::size_t main_addr =
      reinterpret_cast<std::size_t>(g_tls_values);
  EXPECT_EQ(main_addr % alignof(PinnedTls), std::size_t(0));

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
        if (reinterpret_cast<std::size_t>(rev.operator->())
                % alignof(PinnedTls)
            != 0)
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
  EXPECT_EQ(worker_addr % alignof(PinnedTls), std::size_t(0));
  EXPECT_EQ(worker_sum, 836);
  EXPECT_NE(worker_addr, main_addr);

  // 子线程已结束：主线程 TLS 实例保持原值，迭代器无跨线程残留状态。
  EXPECT_EQ(g_tls_sum, 36);
  for (int i = 0; i < 8; ++i)
    EXPECT_EQ(g_tls_values[i].key, i + 1);
  cxx14::reverse_iterator<PinnedTls*> main_rev(g_tls_values + 8);
  for (int i = 7; i >= 0; --i)
    {
      EXPECT_EQ(main_rev.operator->(), g_tls_values + i);
      EXPECT_EQ((*main_rev).key, i + 1);
      EXPECT_EQ(reinterpret_cast<std::size_t>(main_rev.operator->())
                    % alignof(PinnedTls),
                std::size_t(0));
      ++main_rev;
    }
  EXPECT_EQ(main_rev, cxx14::reverse_iterator<PinnedTls*>(g_tls_values));
}

// ---------------------------------------------------------------------------
// 公开面哨兵：宿主 std 迭代器互操作、normalize/category 辅助与反向适配在
// 严格警告（-Wall -Wextra -Werror -pedantic-errors）下全部可用；无
// [[noreturn]]/[[deprecated]]/[[carries_dependency]] 公开消费点。
// ---------------------------------------------------------------------------
// CONTRACT: iterator:35
// CONTRACT: iterator:36
// CONTRACT: iterator:37
// CONTRACT: iterator:39
// CONTRACT: iterator:40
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

} // namespace
