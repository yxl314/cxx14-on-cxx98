// algorithm 单元测试：异常路径与临时缓冲区分配失败回退（docs/test-contract/
// algorithm.md 第 51/56/67 行 + 各行「异常保证」承诺）。
//
// 为确定性触发「临时缓冲区分配失败」契约（stable_sort/stable_partition/
// inplace_merge 承诺失败时回退原地分治、不抛 bad_alloc），本 TU 临时替换全局
// operator new：仅在 RAII 守卫作用域内让分配抛 std::bad_alloc，作用域外立即
// 恢复，不依赖平台/编译器分支。
#include <gtest/gtest.h>

#include <cstdlib>
#include <new>

#include "unit/algorithm/support_algorithm_fixtures.hpp"

namespace
{

bool g_fail_allocations = false;
std::size_t g_fail_min_bytes = 0;   // 0 = 所有分配都失败；否则只让 >= 该字节数的分配失败

struct allocation_failure_guard
{
  explicit allocation_failure_guard(std::size_t min_bytes = 0)
    : previous_flag(g_fail_allocations), previous_min(g_fail_min_bytes)
  {
    g_fail_allocations = true;
    g_fail_min_bytes = min_bytes;
  }
  ~allocation_failure_guard()
  {
    g_fail_allocations = previous_flag;
    g_fail_min_bytes = previous_min;
  }
  bool previous_flag;
  std::size_t previous_min;
};

} // namespace

// 全局分配器替换（C++98 标准签名）：守卫关闭时等价于 ::operator new/delete。
void* operator new(std::size_t size) throw(std::bad_alloc)
{
  if (g_fail_allocations && size >= g_fail_min_bytes) throw std::bad_alloc();
  void* memory = std::malloc(size == 0 ? 1 : size);
  if (memory == 0) throw std::bad_alloc();
  return memory;
}

void operator delete(void* memory) throw()
{
  std::free(memory);
}

void* operator new[](std::size_t size) throw(std::bad_alloc)
{
  if (g_fail_allocations && size >= g_fail_min_bytes) throw std::bad_alloc();
  void* memory = std::malloc(size == 0 ? 1 : size);
  if (memory == 0) throw std::bad_alloc();
  return memory;
}

void operator delete[](void* memory) throw()
{
  std::free(memory);
}

namespace
{

using algorithm_test_support::copy_failure;
using algorithm_test_support::is_even;
using algorithm_test_support::throwing_copy;

struct throwing_copy_even
{
  bool operator()(const throwing_copy& value) const
  { return value.value() % 2 == 0; }
};

// 确定性输入：0..n-1 的伪随机置换（LCG，跨编译器一致）。
void fill_pseudo_random(int* values, int count, unsigned long seed)
{
  unsigned long state = seed;
  for (int i = 0; i < count; ++i)
    {
      state = state * 1103515245u + 12345u;
      values[i] = static_cast<int>((state >> 16) % 1000);
    }
}

bool is_ascending(const int* values, int count)
{
  for (int i = 1; i < count; ++i)
    if (values[i - 1] > values[i]) return false;
  return true;
}

int checksum(const int* values, int count)
{
  int sum = 0;
  int square_sum = 0;
  for (int i = 0; i < count; ++i)
    {
      sum += values[i];
      square_sum += values[i] * values[i];
    }
  return sum * 100003 + square_sum;
}

void fill_throwing_copy(throwing_copy* values, int count, int* budget,
                        int start)
{
  for (int i = 0; i < count; ++i)
    {
      throwing_copy value(start + i, budget);
      values[i] = value;
    }
}

} // namespace

// CONTRACT: algorithm:56
TEST(AlgorithmExceptionFallback, StableSortFallsBackWithoutBufferAllocation)
{
  const int n = 64;
  int values[64];
  fill_pseudo_random(values, n, 20240301u);
  int checksum_before = checksum(values, n);

  {
    allocation_failure_guard guard;
    cxx14::stable_sort(values, values + n);
  }

  // 回退路径不抛 bad_alloc，且语义不变：有序 + 多重集不变。
  EXPECT_TRUE(is_ascending(values, n));
  EXPECT_EQ(checksum_before, checksum(values, n));
}

// CONTRACT: algorithm:56
TEST(AlgorithmExceptionFallback, StableSortWithComparatorFallsBack)
{
  const int n = 48;
  int values[48];
  fill_pseudo_random(values, n, 20240302u);

  {
    allocation_failure_guard guard;
    cxx14::stable_sort(values, values + n,
                       algorithm_test_support::counting_greater());
  }

  bool descending = true;
  for (int i = 1; i < n; ++i)
    if (values[i - 1] < values[i]) descending = false;
  EXPECT_TRUE(descending);
}

// CONTRACT: algorithm:51
TEST(AlgorithmExceptionFallback, StablePartitionFallsBackWithoutBuffer)
{
  // 稳定性可观察量：奇偶各自保持原相对顺序（用 0..n-1 的递增身份值）。
  const int n = 64;
  int values[64];
  for (int i = 0; i < n; ++i) values[i] = i;

  int* point = 0;
  {
    allocation_failure_guard guard;
    point = cxx14::stable_partition(values, values + n, is_even());
  }

  EXPECT_EQ(values + 32, point);
  for (int i = 0; i < 32; ++i)
    {
      EXPECT_EQ(2 * i, values[i]);              // 偶数保持 0,2,4,...
      EXPECT_EQ(2 * i + 1, values[32 + i]);     // 奇数保持 1,3,5,...
    }
}

// CONTRACT: algorithm:67
TEST(AlgorithmExceptionFallback, InplaceMergeFallsBackWithoutBuffer)
{
  // 两个已排序半区（长度相等），分配失败 → __merge_without_buffer。
  const int n = 64;
  int values[64];
  for (int i = 0; i < n / 2; ++i)
    {
      values[i] = 2 * i;
      values[n / 2 + i] = 2 * i + 1;
    }

  {
    allocation_failure_guard guard;
    cxx14::inplace_merge(values, values + n / 2, values + n);
  }

  EXPECT_TRUE(is_ascending(values, n));
  EXPECT_EQ(0, values[0]);
  EXPECT_EQ(n - 1, values[n - 1]);
}

// CONTRACT: algorithm:67
TEST(AlgorithmExceptionFallback, InplaceMergeUnequalHalvesWithoutBuffer)
{
  // len1 > len2 与 len2 > len1 两种半区长度（分配失败回退）。
  int longer_values[] = { 1, 3, 5, 7, 2, 4 };
  {
    allocation_failure_guard guard;
    cxx14::inplace_merge(longer_values, longer_values + 4, longer_values + 6);
  }
  EXPECT_TRUE(is_ascending(longer_values, 6));

  int shorter_values[] = { 1, 2, 4, 6, 8 };
  {
    allocation_failure_guard guard;
    cxx14::inplace_merge(shorter_values, shorter_values + 2,
                         shorter_values + 5);
  }
  EXPECT_TRUE(is_ascending(shorter_values, 5));
}

// CONTRACT: algorithm:56
TEST(AlgorithmExceptionFallback, StableSortCleansUpWhenElementCopyThrows)
{
  const int n = 32;
  int budget = 1000;
  throwing_copy values[32];
  fill_throwing_copy(values, n, &budget, 0);
  budget = 0;   // 缓冲区构造的第一个元素拷贝即抛

  EXPECT_THROW(cxx14::stable_sort(values, values + n), copy_failure);
}

// CONTRACT: algorithm:51
TEST(AlgorithmExceptionFallback, StablePartitionPropagatesElementCopyFailure)
{
  const int n = 32;
  int budget = 1000;
  throwing_copy values[32];
  fill_throwing_copy(values, n, &budget, 0);
  budget = 0;

  EXPECT_THROW(cxx14::stable_partition(values, values + n,
                                       throwing_copy_even()),
               copy_failure);
}

// CONTRACT: algorithm:67
TEST(AlgorithmExceptionFallback, InplaceMergePropagatesElementCopyFailure)
{
  const int n = 32;
  int budget = 1000;
  throwing_copy values[32];
  fill_throwing_copy(values, n, &budget, 0);
  // 前 16 个已排序、后 16 个已排序（值为 0..15 与 16..31，本身有序）。
  budget = 0;

  EXPECT_THROW(cxx14::inplace_merge(values, values + 16, values + 32),
               copy_failure);
}

// CONTRACT: algorithm:55
TEST(AlgorithmExceptionFallback, SortPropagatesComparatorFailure)
{
  int values[] = { 3, 1, 2, 4 };
  EXPECT_THROW(cxx14::sort(values, values + 4,
                           algorithm_test_support::throwing_less()),
               algorithm_test_support::comparison_failure);
}

// CONTRACT: algorithm:56
TEST(AlgorithmExceptionFallback, StableSortUsesSmallerBufferWhenLargeOneFails)
{
  // 只让「整段/半段」的大分配失败：_Temporary_buffer 折半得到更小的缓冲区，
  // 走 __stable_sort_adaptive 递归分支与 buffer 不足的 merge 回退。
  const int n = 64;
  int values[64];
  fill_pseudo_random(values, n, 20240305u);
  int checksum_before = checksum(values, n);

  {
    allocation_failure_guard guard(128);   // >= 128 字节的分配失败，16 个 int 可成功
    cxx14::stable_sort(values, values + n);
  }

  EXPECT_TRUE(is_ascending(values, n));
  EXPECT_EQ(checksum_before, checksum(values, n));
}

// CONTRACT: algorithm:67
TEST(AlgorithmExceptionFallback, InplaceMergeUsesSmallerBufferWhenLargeOneFails)
{
  const int n = 64;
  int values[64];
  for (int i = 0; i < n / 2; ++i)
    {
      values[i] = 2 * i;
      values[n / 2 + i] = 2 * i + 1;
    }

  {
    allocation_failure_guard guard(128);
    cxx14::inplace_merge(values, values + n / 2, values + n);
  }

  EXPECT_TRUE(is_ascending(values, n));
}

// CONTRACT: algorithm:51
TEST(AlgorithmExceptionFallback, StablePartitionForwardRangeFallsBack)
{
  // 非随机访问迭代器（list）上的缓冲区分配失败回退（递归分治路径）。
  const int n = 24;
  cxx14::list<int> sequence;
  for (int i = 0; i < n; ++i) sequence.push_back(i);

  cxx14::list<int>::iterator point;
  {
    allocation_failure_guard guard;
    point = cxx14::stable_partition(sequence.begin(), sequence.end(),
                                     is_even());
  }

  EXPECT_EQ(12, static_cast<int>(cxx14::distance(sequence.begin(), point)));
  cxx14::list<int>::const_iterator it = sequence.begin();
  for (int i = 0; i < 12; ++i, ++it) EXPECT_EQ(2 * i, *it);
  for (int i = 0; i < 12; ++i, ++it) EXPECT_EQ(2 * i + 1, *it);
}

// CONTRACT: algorithm:51
TEST(AlgorithmExceptionFallback, StablePartitionForwardAllTrueFallsBack)
{
  const int n = 8;
  cxx14::forward_list<int> sequence;
  for (int i = 0; i < n; ++i) sequence.push_front(2 * i);
  {
    allocation_failure_guard guard;
    EXPECT_TRUE(cxx14::stable_partition(sequence.begin(), sequence.end(),
                                        is_even())
                == sequence.end());
  }
}

// CONTRACT: algorithm:56
TEST(AlgorithmExceptionFallback, StableSortCopyThrowsAfterFirstBufferElement)
{
  // 允许第一次拷贝，第二次抛 → 缓冲区清理循环销毁已构造元素（异常清理）。
  const int n = 32;
  int budget = 1000;
  throwing_copy values[32];
  fill_throwing_copy(values, n, &budget, 0);
  budget = 1;

  EXPECT_THROW(cxx14::stable_sort(values, values + n), copy_failure);
}
