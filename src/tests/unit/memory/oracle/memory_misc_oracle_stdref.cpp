/* ===========================================================================
 * memory 模块 oracle 组 2 —— **std:: 参考侧（C++14 编译）**。
 * 与 memory_misc_oracle_test.cpp 配对；只 include 标准库头与本目录资产。
 * =========================================================================== */
#include <cstddef>
#include <memory>
#include <new>
#include <type_traits>

#include "memory_misc_cases.hpp"

namespace
{

// C++14 alias-template rebind 形式的花式指针（std 侧约定）
struct StdMiscFancyPtr
{
  typedef int element_type;
  typedef short difference_type;
  int *raw;
  template <typename U>
  using rebind = StdMiscFancyPtr;
  static StdMiscFancyPtr pointer_to(element_type &r)
  {
    StdMiscFancyPtr p;
    p.raw = &r;
    return p;
  }
};

// 只提供 element_type 的指针类：difference_type 回退 ptrdiff_t
struct StdElemOnlyPtr
{
  typedef long element_type;
  long *raw;
};

// 未初始化算法异常安全计数类型（每侧独立静态计数）
struct StdTrack
{
  static int attempts;
  static int constructed;
  static int destroyed;
  static int throw_at;
  static void reset(int ta)
  {
    attempts = 0;
    constructed = 0;
    destroyed = 0;
    throw_at = ta;
  }
  int value;
  StdTrack() : value(0)
  {
    ++attempts;
    if (throw_at != 0 && attempts == throw_at)
      throw 42;
    ++constructed;
  }
  explicit StdTrack(int v) : value(v)
  {
    ++attempts;
    if (throw_at != 0 && attempts == throw_at)
      throw 42;
    ++constructed;
  }
  StdTrack(const StdTrack &o) : value(o.value)
  {
    ++attempts;
    if (throw_at != 0 && attempts == throw_at)
      throw 42;
    ++constructed;
  }
  ~StdTrack()
  {
    ++destroyed;
  }

private:
  StdTrack &operator=(const StdTrack &);
};
int StdTrack::attempts = 0;
int StdTrack::constructed = 0;
int StdTrack::destroyed = 0;
int StdTrack::throw_at = 0;

union StdRawTrack
{
  double force_align;
  char bytes[sizeof(StdTrack) * 8];
};

int align_already_aligned_same_ptr()
{
  MemAlignBuffer b;
  void *p = b.bytes;
  void *const before = p;
  std::size_t space = sizeof(b.bytes);
  void *r = std::align(1, 1, p, space);
  return r == before && p == before;
}

int align_result_mod16()
{
  MemAlignBuffer b;
  void *p = b.bytes;
  std::size_t space = sizeof(b.bytes);
  void *r = std::align(16, 8, p, space);
  return r != 0 && reinterpret_cast<std::size_t>(r) % 16 == 0;
}

int align_size_not_subtracted()
{
  MemAlignBuffer b;
  void *p = b.bytes; // union 至少 8 对齐 → align 8 开销 0
  std::size_t space = 100;
  void *r = std::align(8, 64, p, space);
  return r != 0 && space == 100;
}

int align_insufficient_returns_null()
{
  MemAlignBuffer b;
  void *p = b.bytes + 8;
  std::size_t space = 8;
  return std::align(64, 8, p, space) == 0;
}

int align_size_too_big_returns_null()
{
  MemAlignBuffer b;
  void *p = b.bytes;
  std::size_t space = 64;
  return std::align(1, 65, p, space) == 0;
}

int align_args_unchanged_on_failure()
{
  MemAlignBuffer b;
  void *p = b.bytes + 8;
  void *const p_before = p;
  std::size_t space = 8;
  std::size_t const space_before = space;
  std::align(64, 8, p, space);
  return p == p_before && space == space_before;
}

int align_large_alignment_null()
{
  MemAlignBuffer b;
  void *p = b.bytes + 1;
  std::size_t space = 32;
  return std::align(1024, 1, p, space) == 0;
}

int align_grid_delta()
{
  MemAlignBuffer b;
  void *p = b.bytes + 3;
  std::size_t space = sizeof(b.bytes) - 3;
  std::size_t const space_before = space;
  std::size_t const base = reinterpret_cast<std::size_t>(p);
  void *r = std::align(16, 1, p, space);
  if (r == 0)
    return 0;
  std::size_t const delta = reinterpret_cast<std::size_t>(r) - base;
  return delta < 16 && space == space_before - delta && p == r;
}

int uninit_copy_constructed_after_throw()
{
  StdTrack::reset(0);
  StdTrack src[5];
  StdTrack::reset(3);
  StdRawTrack raw;
  StdTrack *out = reinterpret_cast<StdTrack *>(raw.bytes);
  try
  {
    std::uninitialized_copy(src, src + 5, out);
  }
  catch (int)
  {
    return StdTrack::constructed;
  }
  return -1;
}

int uninit_copy_destroyed_after_throw()
{
  return StdTrack::destroyed;
}

int uninit_copy_attempts()
{
  return StdTrack::attempts;
}

int uninit_copy_n_constructed_after_throw()
{
  StdTrack::reset(0);
  StdTrack src[4];
  StdTrack::reset(2);
  StdRawTrack raw;
  StdTrack *out = reinterpret_cast<StdTrack *>(raw.bytes);
  try
  {
    std::uninitialized_copy_n(src, 4, out);
  }
  catch (int)
  {
    return StdTrack::constructed;
  }
  return -1;
}

int uninit_copy_n_destroyed_after_throw()
{
  return StdTrack::destroyed;
}

int uninit_fill_constructed_after_throw()
{
  StdTrack::reset(0);
  StdTrack proto(7);
  StdRawTrack raw;
  StdTrack *out = reinterpret_cast<StdTrack *>(raw.bytes);
  StdTrack::reset(2);
  try
  {
    std::uninitialized_fill(out, out + 4, proto);
  }
  catch (int)
  {
    return StdTrack::constructed;
  }
  return -1;
}

int uninit_fill_destroyed_after_throw()
{
  return StdTrack::destroyed;
}

int uninit_fill_n_constructed_after_throw()
{
  StdTrack::reset(0);
  StdTrack proto(8);
  StdRawTrack raw;
  StdTrack *out = reinterpret_cast<StdTrack *>(raw.bytes);
  StdTrack::reset(3);
  try
  {
    std::uninitialized_fill_n(out, 5, proto);
  }
  catch (int)
  {
    return StdTrack::constructed;
  }
  return -1;
}

int uninit_fill_n_destroyed_after_throw()
{
  return StdTrack::destroyed;
}

int uninit_copy_values()
{
  int src[3] = {1, 2, 3};
  double raw[sizeof(int) * 3 / sizeof(double) + 1];
  int *out = reinterpret_cast<int *>(raw);
  std::uninitialized_copy(src, src + 3, out);
  return out[0] + out[1] + out[2];
}

int uninit_fill_n_return()
{
  double raw[sizeof(int) * 3 / sizeof(double) + 1];
  int *out = reinterpret_cast<int *>(raw);
  int *last = std::uninitialized_fill_n(out, 3, 5);
  return last == out + 3 && out[0] == 5 && out[2] == 5;
}

int pt_pointer_to_returns_address()
{
  int x = 5;
  return std::pointer_traits<int *>::pointer_to(x) == &x;
}

int pt_fancy_pointer_to_raw()
{
  int x = 9;
  StdMiscFancyPtr p = std::pointer_traits<StdMiscFancyPtr>::pointer_to(x);
  return p.raw == &x;
}

int pt_hijack_pointer_to_real()
{
  MemHijack arr[2];
  MemHijack *real = arr;
  return std::pointer_traits<MemHijack *>::pointer_to(arr[0]) == real;
}

int addressof_plain()
{
  MemPlain x;
  return std::addressof(x) == &x;
}

int addressof_hijack_real()
{
  MemHijack arr[2];
  MemHijack *real = arr;
  return std::addressof(arr[0]) == real;
}

int addressof_const_plain()
{
  const MemPlain x = MemPlain();
  return std::addressof(x) == &x;
}

#define MEM_MISC_CASE(name, expr) { #name, (int)(expr) },
static const MEM_MISC_CASE kCases[] = {
    MEM_MISC_CASE(pt_builtin_pointer,
                  (std::is_same<std::pointer_traits<int *>::pointer, int *>::value))
    MEM_MISC_CASE(pt_builtin_element,
                  (std::is_same<std::pointer_traits<int *>::element_type, int>::value))
    MEM_MISC_CASE(pt_builtin_difference,
                  (std::is_same<std::pointer_traits<int *>::difference_type,
                                std::ptrdiff_t>::value))
    MEM_MISC_CASE(pt_builtin_rebind,
                  (std::is_same<std::pointer_traits<int *>::rebind<const int>,
                                const int *>::value))
    MEM_MISC_CASE(pt_pointer_to_returns_address, (pt_pointer_to_returns_address()))
    MEM_MISC_CASE(pt_const_element,
                  (std::is_same<std::pointer_traits<const int *>::element_type,
                                const int>::value))
    MEM_MISC_CASE(pt_fancy_element,
                  (std::is_same<std::pointer_traits<StdMiscFancyPtr>::element_type,
                                int>::value))
    MEM_MISC_CASE(pt_fancy_difference,
                  (std::is_same<std::pointer_traits<StdMiscFancyPtr>::difference_type,
                                short>::value))
    MEM_MISC_CASE(pt_fancy_rebind_self,
                  (std::is_same<std::pointer_traits<StdMiscFancyPtr>::rebind<char>,
                                StdMiscFancyPtr>::value))
    MEM_MISC_CASE(pt_fancy_pointer_to_raw, (pt_fancy_pointer_to_raw()))
    MEM_MISC_CASE(pt_elem_only_difference,
                  (std::is_same<std::pointer_traits<StdElemOnlyPtr>::difference_type,
                                std::ptrdiff_t>::value))
    MEM_MISC_CASE(pt_hijack_pointer_to_real, (pt_hijack_pointer_to_real()))
    MEM_MISC_CASE(addressof_plain, (addressof_plain()))
    MEM_MISC_CASE(addressof_hijack_real, (addressof_hijack_real()))
    MEM_MISC_CASE(addressof_const_plain, (addressof_const_plain()))
    MEM_MISC_CASE(align_already_aligned_same_ptr, (align_already_aligned_same_ptr()))
    MEM_MISC_CASE(align_result_mod16, (align_result_mod16()))
    MEM_MISC_CASE(align_size_not_subtracted, (align_size_not_subtracted()))
    MEM_MISC_CASE(align_insufficient_returns_null, (align_insufficient_returns_null()))
    MEM_MISC_CASE(align_size_too_big_returns_null, (align_size_too_big_returns_null()))
    MEM_MISC_CASE(align_args_unchanged_on_failure, (align_args_unchanged_on_failure()))
    MEM_MISC_CASE(align_large_alignment_null, (align_large_alignment_null()))
    MEM_MISC_CASE(align_grid_delta, (align_grid_delta()))
    MEM_MISC_CASE(uninit_copy_constructed, (uninit_copy_constructed_after_throw()))
    MEM_MISC_CASE(uninit_copy_destroyed, (uninit_copy_destroyed_after_throw()))
    MEM_MISC_CASE(uninit_copy_attempts, (uninit_copy_attempts()))
    MEM_MISC_CASE(uninit_copy_n_constructed,
                  (uninit_copy_n_constructed_after_throw()))
    MEM_MISC_CASE(uninit_copy_n_destroyed, (uninit_copy_n_destroyed_after_throw()))
    MEM_MISC_CASE(uninit_fill_constructed, (uninit_fill_constructed_after_throw()))
    MEM_MISC_CASE(uninit_fill_destroyed, (uninit_fill_destroyed_after_throw()))
    MEM_MISC_CASE(uninit_fill_n_constructed,
                  (uninit_fill_n_constructed_after_throw()))
    MEM_MISC_CASE(uninit_fill_n_destroyed, (uninit_fill_n_destroyed_after_throw()))
    MEM_MISC_CASE(uninit_copy_values, (uninit_copy_values()))
    MEM_MISC_CASE(uninit_fill_n_return, (uninit_fill_n_return()))
};
#undef MEM_MISC_CASE

} // namespace

extern "C" const MEM_MISC_CASE *mem_misc_std_cases(void)
{
  return kCases;
}

extern "C" int mem_misc_std_count(void)
{
  return (int)(sizeof(kCases) / sizeof(kCases[0]));
}
