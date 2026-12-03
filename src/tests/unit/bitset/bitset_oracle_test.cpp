// ===========================================================================
// src/tests/unit/bitset/bitset_oracle_test.cpp
//
// 双标准差分（oracle 组）：同一张用例表 / 同一份输入分别作用于
// cxx14::bitset（-std=c++98）与 std::bitset（参考侧 -std=c++14），
// 逐项比较可观察量 → 全部 SAME 即语义等价。
//
// 覆盖：构造（ulong/字符串/子串/自定义字符/char*/wstring）、查询（all/any/
// none/count/size）、位操作、operator[] 代理、位运算/比较、移位（含跨字）、
// to_ulong/to_ullong/to_string、流 I/O（含 BUG-BITSET-002 停止语义）、
// 越界/非法字符异常、N=0 边界。共 35 条用例。
// ===========================================================================

#include <cxx14/bitset/bitset.hpp>

#include <gtest/gtest.h>

#include <cstddef>

namespace ct = cxx14;

#include "bitset_oracle_cases.hpp"

#define CXX14_BITSET_ORACLE_DECL(Name) \
  extern "C" unsigned long bso_cxx14_##Name(); \
  extern "C" unsigned long bso_std_##Name();

CXX14_BITSET_ORACLE_CASES(CXX14_BITSET_ORACLE_DECL)

#undef CXX14_BITSET_ORACLE_DECL

// 被测侧包装：与参考侧同名映射（bso_cxx14_* 对应 bso_std_*）。
#define CXX14_BITSET_ORACLE_DEF(Name) \
  extern "C" unsigned long bso_cxx14_##Name() { return ::bso::Name(); }

CXX14_BITSET_ORACLE_CASES(CXX14_BITSET_ORACLE_DEF)

#undef CXX14_BITSET_ORACLE_DEF

namespace
{

#define CXX14_BITSET_ORACLE_CHECK(Name)                   \
  do                                                      \
    {                                                     \
      const unsigned long __c = bso_cxx14_##Name();       \
      const unsigned long __s = bso_std_##Name();         \
      EXPECT_EQ(__s, __c) << "oracle diff: " #Name;       \
    }                                                     \
  while (0);

} // namespace

TEST(BitsetOracle, SameAsStd)
{
  CXX14_BITSET_ORACLE_CASES(CXX14_BITSET_ORACLE_CHECK)
}
