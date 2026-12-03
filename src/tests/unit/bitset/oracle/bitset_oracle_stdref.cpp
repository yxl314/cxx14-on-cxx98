// ===========================================================================
// src/tests/unit/bitset/oracle/bitset_oracle_stdref.cpp
//
// oracle 参考侧：-std=c++14 编译，ct = std::bitset（C++14 标准语义）。
// 与 bitset_oracle_test.cpp（C++98 + cxx14::bitset）导出同名 extern "C"
// 访问器，由测试侧逐项比较。
// ===========================================================================
#include <bitset>
#include <cstddef>
#include <sstream>
#include <stdexcept>
#include <string>

namespace ct = std;

#include "bitset_oracle_cases.hpp"

#define CXX14_BITSET_ORACLE_DEF(Name) \
  extern "C" unsigned long bso_std_##Name() { return ::bso::Name(); }

CXX14_BITSET_ORACLE_CASES(CXX14_BITSET_ORACLE_DEF)

#undef CXX14_BITSET_ORACLE_DEF
