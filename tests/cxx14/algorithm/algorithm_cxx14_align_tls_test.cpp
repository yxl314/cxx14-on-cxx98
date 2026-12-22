// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm · C++14 标准模式对齐 / over-aligned 临时缓冲区 / thread_local 审查（1.1.8）
//
// 审查口径（C++14 标准 / GCC 6.4 参考实现 / 审查范围 §5）：
//   * 对齐：stable_sort / stable_partition / inplace_merge 的临时缓冲区在原始
//     存储上直接构造元素。C++14 全局 operator new 只保证基础对齐（long double
//     量级）；alignof(T) 更大的 over-aligned 元素必须由实现自行保证对齐。
//     1.1.8 P0 修复：over-aligned 类型改走手工对齐分配/释放，基础对齐类型仍
//     走 ::operator new/delete（失败折半重试与回退语义不变）。
//     本用例用 alignas(64)/alignas(128)/alignas(1024) 的带键元素记录每次
//     构造/赋值/析构地址：数组区间内的地址属于元素本体，区间外地址只可能来自
//     临时缓冲区；任何此类地址不满足 alignof(T) 即记为错位。
//   * 异常安全：缓冲区元素拷贝构造抛异常时，已构造的缓冲区元素须被销毁、原始
//     存储须按同一对齐路径释放、异常原样传播，输入区间保持原值。
//   * thread_local：C++14 标准存储期说明符；algorithm 公开面不提供 TLS API
//     （无 thread_local/__thread 载体，B/C 登记见 1.1.8 报告）。本用例验证
//     thread_local 对象作为算法输入时缓冲区仍按元素对齐，且 TLS 实例按线程
//     隔离（子线程排序不改变主线程 TLS 数组）。
//   * [[noreturn]] / [[deprecated]] / [[carries_dependency]]：algorithm 公开
//     面没有适用消费点（1.1.8 报告登记 B/C），本用例不伪造消费点。
// 不引用任何内部名；不写平台/编译器条件分支（tests/cxx14 目录规则：允许 std
// 对拍，禁测试侧宏）。
// 覆盖契约行见各 TEST 前的 // CONTRACT: algorithm:<row>。

#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <thread>

namespace
{

// ---- 地址追踪：只记录与元素类型对齐有关的事实 ----

thread_local int g_ops = 0;
thread_local int g_misaligned = 0;
thread_local int g_buffer_ops = 0;
thread_local std::size_t g_range_lo = 0;
thread_local std::size_t g_range_hi = 0;

void reset_tracking()
{
  g_ops = 0;
  g_misaligned = 0;
  g_buffer_ops = 0;
  g_range_lo = 0;
  g_range_hi = 0;
}

template<typename T>
void record(const T* self)
{
  const std::size_t addr = reinterpret_cast<std::size_t>(self);
  ++g_ops;
  if (addr % alignof(T) != 0)
    ++g_misaligned;
  if (g_range_lo != 0 && (addr < g_range_lo || addr >= g_range_hi))
    ++g_buffer_ops;
}

template<typename T, std::size_t N>
void track_range(const T (&values)[N])
{
  g_range_lo = reinterpret_cast<std::size_t>(&values[0]);
  g_range_hi = g_range_lo + sizeof(values);
}

template<typename T, std::size_t N>
bool array_is_aligned(const T (&values)[N])
{
  for (std::size_t i = 0; i < N; ++i)
    if (reinterpret_cast<std::size_t>(&values[i]) % alignof(T) != 0)
      return false;
  return true;
}

template<typename T, std::size_t N>
bool is_stable_sorted(const T (&values)[N])
{
  for (std::size_t i = 1; i < N; ++i)
    {
      if (values[i - 1].key > values[i].key)
        return false;
      if (values[i - 1].key == values[i].key
          && values[i - 1].serial > values[i].serial)
        return false;
    }
  return true;
}

template<typename T, std::size_t N>
bool matches(const T (&values)[N], const int* keys, const int* serials)
{
  for (std::size_t i = 0; i < N; ++i)
    if (values[i].key != keys[i] || values[i].serial != serials[i])
      return false;
  return true;
}

// ---- 带追踪的 over-aligned 元素类型 ----

// 对齐 64：可拷贝；构造/赋值/析构都记录自身地址。稳定排序用 key+serial。
struct PinnedOrder
{
  alignas(64) int key;
  int serial;

  PinnedOrder() : key(0), serial(-1) { record(this); }
  PinnedOrder(const PinnedOrder& other) : key(other.key), serial(other.serial)
  {
    record(this);
  }
  PinnedOrder& operator=(const PinnedOrder& other)
  {
    key = other.key;
    serial = other.serial;
    record(this);
    return *this;
  }
  ~PinnedOrder() { record(this); }
  bool operator<(const PinnedOrder& other) const { return key < other.key; }
};

// 对齐 1024：超过常用 256 字节对齐上限，验证没有硬编码上限。
struct PinnedWide
{
  alignas(1024) int key;
  int serial;

  PinnedWide() : key(0), serial(-1) { record(this); }
  PinnedWide(const PinnedWide& other) : key(other.key), serial(other.serial)
  {
    record(this);
  }
  PinnedWide& operator=(const PinnedWide& other)
  {
    key = other.key;
    serial = other.serial;
    record(this);
    return *this;
  }
  ~PinnedWide() { record(this); }
  bool operator<(const PinnedWide& other) const { return key < other.key; }
};

// 对齐 128：仅实现 tag 搬移（拷贝构造/赋值删除），验证对齐路径仍走
// placement-new 构造 + tag 搬移，不按字节拷贝。
struct PinnedTag
{
  alignas(128) int key;
  int serial;

  PinnedTag() : key(0), serial(-1) { record(this); }
  PinnedTag(const cxx14::tag<PinnedTag>& other)
    : key(other.get().key), serial(other.get().serial)
  {
    record(this);
  }
  PinnedTag& operator=(const cxx14::tag<PinnedTag>& other)
  {
    key = other.get().key;
    serial = other.get().serial;
    record(this);
    return *this;
  }
  PinnedTag(const PinnedTag&) = delete;
  PinnedTag& operator=(const PinnedTag&) = delete;
  ~PinnedTag() { record(this); }
  bool operator<(const PinnedTag& other) const { return key < other.key; }
};

// 对齐 64：拷贝构造按预算抛异常，用于验证 over-aligned 缓冲区的异常清理。
struct copy_failure
{
};

thread_local int g_copy_budget = 0;
thread_local int g_live = 0;

struct PinnedThrow
{
  alignas(64) int key;
  int serial;

  PinnedThrow() : key(0), serial(-1)
  {
    record(this);
    ++g_live;
  }
  PinnedThrow(const PinnedThrow& other) : key(other.key), serial(other.serial)
  {
    record(this);
    if (g_copy_budget == 0)
      throw copy_failure();
    --g_copy_budget;
    ++g_live;
  }
  PinnedThrow& operator=(const PinnedThrow& other)
  {
    key = other.key;
    serial = other.serial;
    record(this);
    return *this;
  }
  ~PinnedThrow()
  {
    record(this);
    --g_live;
  }
  bool operator<(const PinnedThrow& other) const { return key < other.key; }
};

// 对齐 64：thread_local 数组元素类型（可拷贝），用于 TLS 隔离用例。
struct PinnedTls
{
  alignas(64) int key;
  int serial;

  PinnedTls() : key(0), serial(-1) { record(this); }
  PinnedTls(const PinnedTls& other) : key(other.key), serial(other.serial)
  {
    record(this);
  }
  PinnedTls& operator=(const PinnedTls& other)
  {
    key = other.key;
    serial = other.serial;
    record(this);
    return *this;
  }
  ~PinnedTls() { record(this); }
  bool operator<(const PinnedTls& other) const { return key < other.key; }
};

thread_local PinnedTls g_tls_values[8];

struct TlsWorkerResult
{
  std::size_t misaligned;
  std::size_t buffer_ops;
  std::size_t address;
  bool sorted;
  bool aligned;
};

TlsWorkerResult run_tls_worker()
{
  reset_tracking();
  for (std::size_t i = 0; i < 8; ++i)
    {
      g_tls_values[i].key = static_cast<int>((i * 5 + 2) % 8);
      g_tls_values[i].serial = static_cast<int>(i);
    }
  track_range(g_tls_values);
  cxx14::stable_sort(g_tls_values, g_tls_values + 8);
  TlsWorkerResult result;
  result.misaligned = static_cast<std::size_t>(g_misaligned);
  result.buffer_ops = static_cast<std::size_t>(g_buffer_ops);
  result.address = reinterpret_cast<std::size_t>(&g_tls_values[0]);
  result.sorted = is_stable_sorted(g_tls_values);
  result.aligned = array_is_aligned(g_tls_values);
  return result;
}

// ---- 编译期对齐断言 ----

static_assert(alignof(PinnedOrder) == 64, "PinnedOrder 对齐 64");
static_assert(alignof(PinnedOrder) > alignof(long double),
              "PinnedOrder 超过基础对齐（C++14 operator new 只保证基础对齐）");
static_assert(alignof(PinnedWide) == 1024, "PinnedWide 对齐 1024");
static_assert(alignof(PinnedWide) > alignof(long double),
              "PinnedWide 超过基础对齐");
static_assert(alignof(PinnedTag) == 128, "PinnedTag 对齐 128");
static_assert(alignof(PinnedTag) > alignof(long double),
              "PinnedTag 超过基础对齐");
static_assert(alignof(PinnedThrow) == 64, "PinnedThrow 对齐 64");
static_assert(alignof(PinnedTls) == 64, "PinnedTls 对齐 64");
static_assert(sizeof(PinnedOrder) % 64 == 0, "PinnedOrder 大小为对齐整数倍");
static_assert(sizeof(PinnedWide) % 1024 == 0, "PinnedWide 大小为对齐整数倍");
static_assert(sizeof(PinnedTag) % 128 == 0, "PinnedTag 大小为对齐整数倍");

} // namespace

// ---------------------------------------------------------------------------
// stable_sort：over-aligned 元素的临时缓冲区按 alignof(T) 对齐（alignas(64)、
// 17 元素触发带缓冲归并 + adaptive 合并）；稳定性与元素内容不受影响。
// ---------------------------------------------------------------------------
// CONTRACT: algorithm:56
TEST(AlgorithmCxx14AlignTls, OverAlignedStableSortUsesAlignedBuffer)
{
  reset_tracking();
  alignas(64) PinnedOrder values[17];
  for (std::size_t i = 0; i < 17; ++i)
    {
      values[i].key = static_cast<int>((i * 7 + 3) % 6);
      values[i].serial = static_cast<int>(i);
    }
  track_range(values);

  cxx14::stable_sort(values, values + 17,
                     [](const PinnedOrder& a, const PinnedOrder& b) {
                       return a.key < b.key;
                     });

  EXPECT_EQ(0, g_misaligned);
  EXPECT_GT(g_buffer_ops, 0);
  EXPECT_GT(g_ops, 0);
  EXPECT_TRUE(array_is_aligned(values));
  EXPECT_TRUE(is_stable_sorted(values));
  EXPECT_LE(values[0].key, values[16].key);
}

// ---------------------------------------------------------------------------
// inplace_merge：16 元素（8+8）的 over-aligned 归并使用对齐临时缓冲区；
// 等价键按左半区在前保持稳定。
// ---------------------------------------------------------------------------
// CONTRACT: algorithm:67
TEST(AlgorithmCxx14AlignTls, OverAlignedInplaceMergeUsesAlignedBuffer)
{
  reset_tracking();
  alignas(64) PinnedOrder values[16];
  const int keys[16] = {1, 3, 3, 7, 9, 11, 13, 15,
                        2, 3, 4, 8, 10, 12, 14, 16};
  for (std::size_t i = 0; i < 16; ++i)
    {
      values[i].key = keys[i];
      values[i].serial = static_cast<int>(i);
    }
  track_range(values);

  cxx14::inplace_merge(values, values + 8, values + 16);

  const int expected_keys[16] = {1, 2, 3, 3, 3, 4, 7, 8,
                                 9, 10, 11, 12, 13, 14, 15, 16};
  const int expected_serials[16] = {0, 8, 1, 2, 9, 10, 3, 11,
                                    4, 12, 5, 13, 6, 14, 7, 15};
  EXPECT_EQ(0, g_misaligned);
  EXPECT_GT(g_buffer_ops, 0);
  EXPECT_TRUE(array_is_aligned(values));
  EXPECT_TRUE(matches(values, expected_keys, expected_serials));
  for (std::size_t i = 0; i < 16; ++i)
    {
      EXPECT_EQ(expected_keys[i], values[i].key);
      EXPECT_EQ(expected_serials[i], values[i].serial);
    }
}

// ---------------------------------------------------------------------------
// stable_partition：16 元素 over-aligned 稳定划分使用对齐临时缓冲区；
// 谓词为真的元素保持原相对顺序排在后面。
// ---------------------------------------------------------------------------
// CONTRACT: algorithm:51
TEST(AlgorithmCxx14AlignTls, OverAlignedStablePartitionUsesAlignedBuffer)
{
  reset_tracking();
  alignas(64) PinnedOrder values[16];
  const int keys[16] = {5, 2, 7, 4, 9, 6, 1, 8,
                        3, 0, 11, 10, 13, 12, 15, 14};
  int serial_by_key[16];
  for (std::size_t i = 0; i < 16; ++i)
    {
      values[i].key = keys[i];
      values[i].serial = static_cast<int>(i);
      serial_by_key[keys[i]] = static_cast<int>(i);
    }
  track_range(values);

  PinnedOrder* split = cxx14::stable_partition(
      values, values + 16,
      [](const PinnedOrder& value) { return value.key % 2 == 0; });

  // 标准语义：满足谓词（偶数）的元素在前，且相对顺序稳定。
  const int expected_keys[16] = {2, 4, 6, 8, 0, 10, 12, 14,
                                 5, 7, 9, 1, 3, 11, 13, 15};
  EXPECT_EQ(0, g_misaligned);
  EXPECT_GT(g_buffer_ops, 0);
  EXPECT_TRUE(array_is_aligned(values));
  EXPECT_EQ(values + 8, split);
  for (std::size_t i = 0; i < 16; ++i)
    {
      EXPECT_EQ(expected_keys[i], values[i].key);
      EXPECT_EQ(serial_by_key[expected_keys[i]], values[i].serial);
    }
}

// ---------------------------------------------------------------------------
// 对齐上限：alignas(1024) 的 over-aligned 元素（超过 256 字节）在 stable_sort
// 的缓冲区中仍满足 1024 对齐，不被硬编码上限截断。
// ---------------------------------------------------------------------------
// CONTRACT: algorithm:56
TEST(AlgorithmCxx14AlignTls, OverWideAlignmentHasNoCap)
{
  reset_tracking();
  alignas(1024) PinnedWide values[8];
  for (std::size_t i = 0; i < 8; ++i)
    {
      values[i].key = static_cast<int>(7 - i);
      values[i].serial = static_cast<int>(i);
    }
  track_range(values);

  cxx14::stable_sort(values, values + 8);

  EXPECT_EQ(0, g_misaligned);
  EXPECT_GT(g_buffer_ops, 0);
  EXPECT_TRUE(array_is_aligned(values));
  EXPECT_TRUE(is_stable_sorted(values));
  for (std::size_t i = 0; i < 8; ++i)
    EXPECT_EQ(static_cast<int>(i), values[i].key);
}

// ---------------------------------------------------------------------------
// tag 搬移 + 对齐：拷贝构造/赋值被删除的 over-aligned 类型可经 tag 搬移进入
// 临时缓冲区（对齐路径仍 placement-new 构造 + tag 搬移，而非字节拷贝）。
// ---------------------------------------------------------------------------
// CONTRACT: algorithm:56
TEST(AlgorithmCxx14AlignTls, OverAlignedTagMoveTypeThroughBuffer)
{
  reset_tracking();
  alignas(128) PinnedTag values[17];
  for (std::size_t i = 0; i < 17; ++i)
    {
      values[i].key = static_cast<int>((i * 5 + 4) % 7);
      values[i].serial = static_cast<int>(i);
    }
  track_range(values);

  cxx14::stable_sort(values, values + 17);

  EXPECT_EQ(0, g_misaligned);
  EXPECT_GT(g_buffer_ops, 0);
  EXPECT_TRUE(array_is_aligned(values));
  EXPECT_TRUE(is_stable_sorted(values));
}

// ---------------------------------------------------------------------------
// 异常安全：对齐缓冲区中第二个元素拷贝构造抛异常时，已构造元素被销毁
// （存活计数回到数组元素数）、输入数组保持原值、无错位地址、异常原样传播。
// ---------------------------------------------------------------------------
// CONTRACT: algorithm:56
TEST(AlgorithmCxx14AlignTls, OverAlignedBufferCleansUpOnCopyThrow)
{
  reset_tracking();
  g_live = 0;
  g_copy_budget = 1;
  {
    alignas(64) PinnedThrow values[12];
    int before_keys[12];
    for (std::size_t i = 0; i < 12; ++i)
      {
        values[i].key = static_cast<int>((i * 3 + 1) % 5);
        values[i].serial = static_cast<int>(i);
        before_keys[i] = values[i].key;
      }
    track_range(values);
    EXPECT_EQ(12, g_live);

    EXPECT_THROW(cxx14::stable_sort(values, values + 12), copy_failure);

    EXPECT_EQ(12, g_live);
    EXPECT_EQ(0, g_misaligned);
    EXPECT_GT(g_buffer_ops, 0);
    EXPECT_TRUE(array_is_aligned(values));
    for (std::size_t i = 0; i < 12; ++i)
      {
        EXPECT_EQ(before_keys[i], values[i].key);
        EXPECT_EQ(static_cast<int>(i), values[i].serial);
      }
  }
  EXPECT_EQ(0, g_live);
}

// ---------------------------------------------------------------------------
// thread_local：TLS 数组作为 stable_sort 输入时缓冲区按 alignof(T) 对齐；
// 子线程的 TLS 实例独立（地址不同、排序互不影响），主线程实例保持自己的值。
// ---------------------------------------------------------------------------
// CONTRACT: algorithm:56
TEST(AlgorithmCxx14AlignTls, ThreadLocalOverAlignedSortIsIsolated)
{
  reset_tracking();
  for (std::size_t i = 0; i < 8; ++i)
    {
      g_tls_values[i].key = static_cast<int>(7 - i);
      g_tls_values[i].serial = static_cast<int>(i);
    }
  track_range(g_tls_values);
  const std::size_t main_addr = reinterpret_cast<std::size_t>(&g_tls_values[0]);

  cxx14::stable_sort(g_tls_values, g_tls_values + 8);

  EXPECT_EQ(0, g_misaligned);
  EXPECT_TRUE(array_is_aligned(g_tls_values));
  EXPECT_TRUE(is_stable_sorted(g_tls_values));
  for (std::size_t i = 0; i < 8; ++i)
    {
      EXPECT_EQ(static_cast<int>(i), g_tls_values[i].key);
      EXPECT_EQ(static_cast<int>(7 - i), g_tls_values[i].serial);
    }
  const int main_keys[8] = {0, 1, 2, 3, 4, 5, 6, 7};
  const int main_serials[8] = {7, 6, 5, 4, 3, 2, 1, 0};
  EXPECT_TRUE(matches(g_tls_values, main_keys, main_serials));

  TlsWorkerResult worker_result = {0, 0, 0, false, false};
  std::thread worker([&worker_result]() {
    worker_result = run_tls_worker();
  });
  worker.join();

  EXPECT_NE(main_addr, worker_result.address);
  EXPECT_EQ(std::size_t(0), worker_result.misaligned);
  EXPECT_GT(worker_result.buffer_ops, std::size_t(0));
  EXPECT_TRUE(worker_result.sorted);
  EXPECT_TRUE(worker_result.aligned);

  // 主线程 TLS 实例未被工作线程改动。
  EXPECT_TRUE(matches(g_tls_values, main_keys, main_serials));
  EXPECT_TRUE(array_is_aligned(g_tls_values));
}
