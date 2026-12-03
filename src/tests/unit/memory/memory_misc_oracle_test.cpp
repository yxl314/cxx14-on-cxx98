// memory 模块 oracle 组 2（pointer_traits / align / addressof /
// uses_allocator / uninitialized_* 异常安全）—— 被测侧（C++98 / cxx14）。
//
// 与 oracle/memory_misc_oracle_stdref.cpp 的 std C++14 侧逐项比对。
#include <cxx14/memory/memory.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <new>

#include "memory_misc_cases.hpp"

namespace
{

// C++98 载体：花式指针的 rebind 约定为 rebind<U>::other
struct Cxx14MiscFancyPtr
{
  typedef int element_type;
  typedef short difference_type;
  int *raw;
  template <typename U>
  struct rebind
  {
    typedef Cxx14MiscFancyPtr other;
  };
  static Cxx14MiscFancyPtr pointer_to(element_type &r)
  {
    Cxx14MiscFancyPtr p;
    p.raw = &r;
    return p;
  }
};

// 只提供 element_type 的指针类
struct Cxx14ElemOnlyPtr
{
  typedef long element_type;
  long *raw;
};

// 未初始化算法异常安全计数类型
struct LocalTrack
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
  LocalTrack() : value(0)
  {
    ++attempts;
    if (throw_at != 0 && attempts == throw_at)
      throw 42;
    ++constructed;
  }
  explicit LocalTrack(int v) : value(v)
  {
    ++attempts;
    if (throw_at != 0 && attempts == throw_at)
      throw 42;
    ++constructed;
  }
  LocalTrack(const LocalTrack &o) : value(o.value)
  {
    ++attempts;
    if (throw_at != 0 && attempts == throw_at)
      throw 42;
    ++constructed;
  }
  ~LocalTrack()
  {
    ++destroyed;
  }

private:
  LocalTrack &operator=(const LocalTrack &);
};
int LocalTrack::attempts = 0;
int LocalTrack::constructed = 0;
int LocalTrack::destroyed = 0;
int LocalTrack::throw_at = 0;

union LocalRawTrack
{
  double force_align;
  char bytes[sizeof(LocalTrack) * 8];
};

int pt_pointer_to_returns_address()
{
  int x = 5;
  return cxx14::pointer_traits<int *>::pointer_to(x) == &x;
}

int pt_fancy_pointer_to_raw()
{
  int x = 9;
  Cxx14MiscFancyPtr p =
      cxx14::pointer_traits<Cxx14MiscFancyPtr>::pointer_to(x);
  return p.raw == &x;
}

int pt_hijack_pointer_to_real()
{
  MemHijack arr[2];
  MemHijack *real = arr;
  return cxx14::pointer_traits<MemHijack *>::pointer_to(arr[0]) == real;
}

int addressof_plain()
{
  MemPlain x;
  return cxx14::addressof(x) == &x;
}

int addressof_hijack_real()
{
  MemHijack arr[2];
  MemHijack *real = arr;
  return cxx14::addressof(arr[0]) == real;
}

int addressof_const_plain()
{
  const MemPlain x = MemPlain();
  return cxx14::addressof(x) == &x;
}

int align_already_aligned_same_ptr()
{
  MemAlignBuffer b;
  void *p = b.bytes;
  void *const before = p;
  std::size_t space = sizeof(b.bytes);
  void *r = cxx14::align(1, 1, p, space);
  return r == before && p == before;
}

int align_result_mod16()
{
  MemAlignBuffer b;
  void *p = b.bytes;
  std::size_t space = sizeof(b.bytes);
  void *r = cxx14::align(16, 8, p, space);
  return r != 0 && reinterpret_cast<std::size_t>(r) % 16 == 0;
}

int align_size_not_subtracted()
{
  MemAlignBuffer b;
  void *p = b.bytes;
  std::size_t space = 100;
  void *r = cxx14::align(8, 64, p, space);
  return r != 0 && space == 100;
}

int align_insufficient_returns_null()
{
  MemAlignBuffer b;
  void *p = b.bytes + 8;
  std::size_t space = 8;
  return cxx14::align(64, 8, p, space) == 0;
}

int align_size_too_big_returns_null()
{
  MemAlignBuffer b;
  void *p = b.bytes;
  std::size_t space = 64;
  return cxx14::align(1, 65, p, space) == 0;
}

int align_args_unchanged_on_failure()
{
  MemAlignBuffer b;
  void *p = b.bytes + 8;
  void *const p_before = p;
  std::size_t space = 8;
  std::size_t const space_before = space;
  cxx14::align(64, 8, p, space);
  return p == p_before && space == space_before;
}

int align_large_alignment_null()
{
  MemAlignBuffer b;
  void *p = b.bytes + 1;
  std::size_t space = 32;
  return cxx14::align(1024, 1, p, space) == 0;
}

int align_grid_delta()
{
  MemAlignBuffer b;
  void *p = b.bytes + 3;
  std::size_t space = sizeof(b.bytes) - 3;
  std::size_t const space_before = space;
  std::size_t const base = reinterpret_cast<std::size_t>(p);
  void *r = cxx14::align(16, 1, p, space);
  if (r == 0)
    return 0;
  std::size_t const delta = reinterpret_cast<std::size_t>(r) - base;
  return delta < 16 && space == space_before - delta && p == r;
}

int uninit_copy_constructed_after_throw()
{
  LocalTrack::reset(0);
  LocalTrack src[5];
  LocalTrack::reset(3);
  LocalRawTrack raw;
  LocalTrack *out = reinterpret_cast<LocalTrack *>(raw.bytes);
  try
  {
    cxx14::uninitialized_copy(src, src + 5, out);
  }
  catch (int)
  {
    return LocalTrack::constructed;
  }
  return -1;
}

int uninit_copy_destroyed_after_throw()
{
  return LocalTrack::destroyed;
}

int uninit_copy_attempts()
{
  return LocalTrack::attempts;
}

int uninit_copy_n_constructed_after_throw()
{
  LocalTrack::reset(0);
  LocalTrack src[4];
  LocalTrack::reset(2);
  LocalRawTrack raw;
  LocalTrack *out = reinterpret_cast<LocalTrack *>(raw.bytes);
  try
  {
    cxx14::uninitialized_copy_n(src, 4, out);
  }
  catch (int)
  {
    return LocalTrack::constructed;
  }
  return -1;
}

int uninit_copy_n_destroyed_after_throw()
{
  return LocalTrack::destroyed;
}

int uninit_fill_constructed_after_throw()
{
  LocalTrack::reset(0);
  LocalTrack proto(7);
  LocalRawTrack raw;
  LocalTrack *out = reinterpret_cast<LocalTrack *>(raw.bytes);
  LocalTrack::reset(2);
  try
  {
    cxx14::uninitialized_fill(out, out + 4, proto);
  }
  catch (int)
  {
    return LocalTrack::constructed;
  }
  return -1;
}

int uninit_fill_destroyed_after_throw()
{
  return LocalTrack::destroyed;
}

int uninit_fill_n_constructed_after_throw()
{
  LocalTrack::reset(0);
  LocalTrack proto(8);
  LocalRawTrack raw;
  LocalTrack *out = reinterpret_cast<LocalTrack *>(raw.bytes);
  LocalTrack::reset(3);
  try
  {
    cxx14::uninitialized_fill_n(out, 5, proto);
  }
  catch (int)
  {
    return LocalTrack::constructed;
  }
  return -1;
}

int uninit_fill_n_destroyed_after_throw()
{
  return LocalTrack::destroyed;
}

int uninit_copy_values()
{
  int src[3];
  src[0] = 1;
  src[1] = 2;
  src[2] = 3;
  double raw[sizeof(int) * 3 / sizeof(double) + 1];
  int *out = reinterpret_cast<int *>(raw);
  cxx14::uninitialized_copy(src, src + 3, out);
  int sum = out[0] + out[1] + out[2];
  cxx14::destroy(out, out + 3);
  return sum;
}

int uninit_fill_n_return()
{
  double raw[sizeof(int) * 3 / sizeof(double) + 1];
  int *out = reinterpret_cast<int *>(raw);
  int *last = cxx14::uninitialized_fill_n(out, 3, 5);
  int ok = last == out + 3 && out[0] == 5 && out[2] == 5;
  cxx14::destroy(out, out + 3);
  return ok;
}

#define MEM_MISC_CASE(name, expr) { #name, (int)(expr) },
static const MEM_MISC_CASE kLocalCases[] = {
    MEM_MISC_CASE(pt_builtin_pointer,
                  (cxx14::is_same<cxx14::pointer_traits<int *>::pointer, int *>::value))
    MEM_MISC_CASE(pt_builtin_element,
                  (cxx14::is_same<cxx14::pointer_traits<int *>::element_type, int>::value))
    MEM_MISC_CASE(pt_builtin_difference,
                  (cxx14::is_same<cxx14::pointer_traits<int *>::difference_type,
                                  std::ptrdiff_t>::value))
    MEM_MISC_CASE(pt_builtin_rebind,
                  (cxx14::is_same<cxx14::pointer_traits<int *>::rebind<const int>::other,
                                  const int *>::value))
    MEM_MISC_CASE(pt_pointer_to_returns_address, (pt_pointer_to_returns_address()))
    MEM_MISC_CASE(pt_const_element,
                  (cxx14::is_same<cxx14::pointer_traits<const int *>::element_type,
                                  const int>::value))
    MEM_MISC_CASE(pt_fancy_element,
                  (cxx14::is_same<cxx14::pointer_traits<Cxx14MiscFancyPtr>::element_type,
                                  int>::value))
    MEM_MISC_CASE(pt_fancy_difference,
                  (cxx14::is_same<cxx14::pointer_traits<Cxx14MiscFancyPtr>::difference_type,
                                  short>::value))
    MEM_MISC_CASE(pt_fancy_rebind_self,
                  (cxx14::is_same<cxx14::pointer_traits<Cxx14MiscFancyPtr>::rebind<char>::other,
                                  Cxx14MiscFancyPtr>::value))
    MEM_MISC_CASE(pt_fancy_pointer_to_raw, (pt_fancy_pointer_to_raw()))
    MEM_MISC_CASE(pt_elem_only_difference,
                  (cxx14::is_same<cxx14::pointer_traits<Cxx14ElemOnlyPtr>::difference_type,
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

const int kLocalCount = (int)(sizeof(kLocalCases) / sizeof(kLocalCases[0]));

} // namespace

TEST(MemoryMiscOracle, MatchesStdOracle)
{
  const MEM_MISC_CASE *std_cases = mem_misc_std_cases();
  const int std_count = mem_misc_std_count();
  ASSERT_TRUE(std_cases != 0);
  ASSERT_EQ(std_count, kLocalCount) << "两侧用例数不一致";
  for (int i = 0; i < std_count; ++i)
  {
    EXPECT_STREQ(kLocalCases[i].name, std_cases[i].name) << "case #" << i;
    EXPECT_EQ(kLocalCases[i].value, std_cases[i].value)
        << "case " << kLocalCases[i].name;
  }
}
