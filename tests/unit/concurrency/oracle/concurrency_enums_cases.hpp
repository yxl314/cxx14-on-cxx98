/* oracle 差分共享用例表：future_errc / future_status / launch / cv_status /
 * future_category / error message / future_error::what 前缀。
 * 纯 C++98 语法；两侧各自求值后运行期逐项比对（test-spec §3）。 */
#ifndef CXX14_TESTS_CONCURRENCY_ENUMS_CASES_HPP
#define CXX14_TESTS_CONCURRENCY_ENUMS_CASES_HPP 1

struct Cxx14OracleCase
{
  const char *name;
  int value;
};

extern "C" const Cxx14OracleCase *cxx14_oracle_enums_cases(void);
extern "C" int cxx14_oracle_enums_count(void);

#endif
