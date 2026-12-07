#ifndef CXX14_TESTS_CONTAINER_UNORDERED_CONTRACT_CASES_HPP
#define CXX14_TESTS_CONTAINER_UNORDERED_CONTRACT_CASES_HPP 1

/* ===========================================================================
 * 无序关联容器 oracle 双标准差分共享声明（纯 C++98 语法）。
 *
 * 被测侧：unordered_contract_test.cpp（-std=c++98，cxx14:: 容器）
 * 参考侧：oracle/unordered_contract_stdref.cpp（-std=c++14，std:: 容器）
 *
 * 场景只取标准规定的可观察量（size/count/find/equal_range/比较/负载因子
 * 不变式/局部迭代器求和），不比较 raw bucket_count（实现定义）。
 * =========================================================================== */

struct TT_UNORDERED_CASE
{
  const char *name;
  int value;
};

extern "C" const TT_UNORDERED_CASE *tt_unordered_std_cases(void);
extern "C" int tt_unordered_std_count(void);

#endif /* CXX14_TESTS_CONTAINER_UNORDERED_CONTRACT_CASES_HPP */
