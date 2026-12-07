/* oracle 双标准差分：thread::id 基础语义（cxx14 侧，-std=c++98）。
 * 另有动态部分（跨线程 id 不等、hash 一致）在 thread_test.cpp 覆盖。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include "concurrency_thread_id_cases.hpp"

namespace
{

struct Hash
{
  int operator()() const
  {
    cxx14::hash<cxx14::thread::id> h;
    cxx14::thread::id a;
    return h(a) == h(a) ? 1 : 0;
  }
};

/* 老 g++4.4 在局部声明/初始化列表里把 `Hash()()` 解析成"函数返回函数类型"，
 * 用命名辅助函数表达同一语义。 */
inline int self_hash_stable()
{
  Hash h;
  return h();
}

#define CC_CASE(name, expr) { #name, (int)(expr) },
static const Cxx14OracleCase local_cases[] = {
  CC_CASE(default_eq, cxx14::thread::id() == cxx14::thread::id())
  CC_CASE(default_ne, cxx14::thread::id() != cxx14::thread::id())
  CC_CASE(default_lt, cxx14::thread::id() < cxx14::thread::id())
  CC_CASE(default_le, cxx14::thread::id() <= cxx14::thread::id())
  CC_CASE(default_gt, cxx14::thread::id() > cxx14::thread::id())
  CC_CASE(default_ge, cxx14::thread::id() >= cxx14::thread::id())
  CC_CASE(self_eq, cxx14::this_thread::get_id() == cxx14::this_thread::get_id())
  CC_CASE(self_hash_stable, self_hash_stable())
  CC_CASE(self_not_default,
          cxx14::this_thread::get_id() != cxx14::thread::id())
  CC_CASE(self_lt_self,
          cxx14::this_thread::get_id() < cxx14::this_thread::get_id())
};
#undef CC_CASE

const int local_count = (int)(sizeof(local_cases) / sizeof(local_cases[0]));

} // namespace

TEST(OracleThreadId, MatchesStd)
{
  const Cxx14OracleCase *std_cases = cxx14_oracle_thread_id_cases();
  const int std_count = cxx14_oracle_thread_id_count();
  ASSERT_EQ(local_count, std_count);
  for (int i = 0; i < std_count; ++i)
    {
      EXPECT_STREQ(local_cases[i].name, std_cases[i].name) << "case #" << i;
      EXPECT_EQ(local_cases[i].value, std_cases[i].value) << local_cases[i].name;
    }
}
