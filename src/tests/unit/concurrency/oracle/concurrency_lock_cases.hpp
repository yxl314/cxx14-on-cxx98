#ifndef CXX14_TESTS_CONCURRENCY_LOCK_CASES_HPP
#define CXX14_TESTS_CONCURRENCY_LOCK_CASES_HPP 1
struct Cxx14OracleCase
{
  const char *name;
  int value;
};
extern "C" const Cxx14OracleCase *cxx14_oracle_lock_cases(void);
extern "C" int cxx14_oracle_lock_count(void);
#endif
