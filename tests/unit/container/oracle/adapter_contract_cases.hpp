#ifndef CXX14_TESTS_CONTAINER_ADAPTER_CONTRACT_CASES_HPP
#define CXX14_TESTS_CONTAINER_ADAPTER_CONTRACT_CASES_HPP 1

/* ===========================================================================
 * 容器适配器 oracle 双标准差分共享声明（纯 C++98 语法）。
 *
 * 被测侧：adapter_contract_test.cpp（-std=c++98，cxx14:: 适配器）
 * 参考侧：oracle/adapter_contract_stdref.cpp（-std=c++14，std:: 适配器）
 * =========================================================================== */

struct TT_ADAPTER_CASE
{
  const char *name;
  int value;
};

extern "C" const TT_ADAPTER_CASE *tt_adapter_std_cases(void);
extern "C" int tt_adapter_std_count(void);

#endif /* CXX14_TESTS_CONTAINER_ADAPTER_CONTRACT_CASES_HPP */
