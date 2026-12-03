#ifndef CXX14_TESTS_CONTAINER_ASSOC_CONTRACT_CASES_HPP
#define CXX14_TESTS_CONTAINER_ASSOC_CONTRACT_CASES_HPP 1

/* ===========================================================================
 * 关联容器 oracle 双标准差分的共享声明（纯 C++98 语法）。
 *
 * 被测侧：assoc_contract_test.cpp（-std=c++98，cxx14:: 容器）
 * 参考侧：oracle/assoc_contract_stdref.cpp（-std=c++14，std:: 容器）
 *
 * 两侧用**同一张场景表**（名字相同、求值表达式各自实现），运行期逐项比对
 * {name, value}；场景只包含标准规定、与实现无关的可观察量。
 * =========================================================================== */

struct TT_ASSOC_CASE
{
  const char *name;
  int value;
};

extern "C" const TT_ASSOC_CASE *tt_assoc_std_cases(void);
extern "C" int tt_assoc_std_count(void);

#endif /* CXX14_TESTS_CONTAINER_ASSOC_CONTRACT_CASES_HPP */
