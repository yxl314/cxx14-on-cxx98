#ifndef CXX14_TESTS_CONCURRENCY_THREAD_ID_CASES_HPP
#define CXX14_TESTS_CONCURRENCY_THREAD_ID_CASES_HPP 1
struct Cxx14OracleCase
{
  const char *name;
  int value;
};
extern "C" const Cxx14OracleCase *cxx14_oracle_thread_id_cases(void);
extern "C" int cxx14_oracle_thread_id_count(void);
#endif
