// ===========================================================================
// src/tests/unit/bitset/bitset_hash_macro_test.cpp
//
// 契约簇：hash<bitset>（C++11 容器哈希设施，经容器支撑层提供）+ 宏卫生
//   * hash<bitset<N>> 对相等对象给相同值；bitset<0> 特化恒 0；
//   * 头内部宏 CXX14_BITSET_* 在 include 后必须已 #undef（BUG-BITSET-003
//     回归，宏泄漏探针）。
// ===========================================================================

#include <cxx14/bitset/bitset.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstring>

#include "bitset_test_util.hpp"

// BUG-BITSET-003 回归：头末尾 #undef 后这 3 个内部宏不得泄漏到用户 TU。
#ifdef CXX14_BITSET_WORDS
#error "BUG-BITSET-003 回归：CXX14_BITSET_WORDS 泄漏"
#endif
#ifdef CXX14_BITSET_BITS_PER_WORD
#error "BUG-BITSET-003 回归：CXX14_BITSET_BITS_PER_WORD 泄漏"
#endif
#ifdef CXX14_BITSET_BITS_PER_ULL
#error "BUG-BITSET-003 回归：CXX14_BITSET_BITS_PER_ULL 泄漏"
#endif

TEST(BitsetHashMacro, Hash)
{
  cxx14::hash< ::cxx14::bitset<8> > __h8;
  ::cxx14::bitset<8> __a(bstest::u64_t(0xA5));
  ::cxx14::bitset<8> __b(bstest::u64_t(0xA5));
  ::cxx14::bitset<8> __c(bstest::u64_t(0x5A));
  EXPECT_EQ(__h8(__a), __h8(__b)); // 相等对象 → 相同 hash
  (void)__h8(__c);                 // 不同对象只要求"可计算"（标准不保证不同值）

  // const 调用
  const cxx14::hash< ::cxx14::bitset<8> > &__ch = __h8;
  EXPECT_EQ(__h8(__a), __ch(__b));

  // 跨字 100/128 位
  cxx14::hash< ::cxx14::bitset<100> > __h100;
  ::cxx14::bitset<100> __d;
  __d.set(0);
  __d.set(99);
  ::cxx14::bitset<100> __e(__d);
  EXPECT_EQ(__h100(__d), __h100(__e));

  // bitset<0> 特化：恒 0
  cxx14::hash< ::cxx14::bitset<0> > __h0;
  EXPECT_EQ(0u, __h0(::cxx14::bitset<0>()));

  // hash 结果类型为 size_t
  EXPECT_EQ(sizeof(std::size_t), sizeof(__h8(__a)));
}

TEST(BitsetHashMacro, MacroHygiene)
{
  // 编译期 #ifdef 检查已在文件头；这里给运行时占位断言，保证 TEST 非空。
  ::cxx14::bitset<4> __b;
  EXPECT_EQ(4u, __b.size());
}
