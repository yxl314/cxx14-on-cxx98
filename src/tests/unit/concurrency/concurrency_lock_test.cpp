/* oracle 双标准差分：unique_lock/lock_guard/锁标签语义（cxx14 侧，-std=c++98）。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include "concurrency_lock_cases.hpp"

namespace
{

struct Scenarios
{
  int default_not_owns;
  int direct_owns;
  int defer_not_owns;
  int try_to_lock_owns;
  int adopt_owns;
  int release_returns_mutex;
  int after_release_not_owns;
  int move_tag_transfers;
  int move_tag_source_empty;
  int swap_transfers;
  int lock_guard_adopt_ok;
  int try_lock_while_free;
};

Scenarios evaluate()
{
  Scenarios s;
  cxx14::mutex m;
  cxx14::unique_lock<cxx14::mutex> empty;
  s.default_not_owns = !empty.owns_lock();
  cxx14::unique_lock<cxx14::mutex> direct(m);
  s.direct_owns = direct.owns_lock();
  direct.unlock();
  cxx14::unique_lock<cxx14::mutex> deferred(m, cxx14::defer_lock);
  s.defer_not_owns = !deferred.owns_lock();
  cxx14::unique_lock<cxx14::mutex> tried(m, cxx14::try_to_lock);
  s.try_to_lock_owns = tried.owns_lock();
  tried.unlock();
  m.lock();
  cxx14::unique_lock<cxx14::mutex> adopted(m, cxx14::adopt_lock);
  s.adopt_owns = adopted.owns_lock();
  cxx14::mutex *raw = adopted.release();
  s.release_returns_mutex = raw == &m;
  s.after_release_not_owns = !adopted.owns_lock();
  m.unlock();
  {
    cxx14::mutex mm;
    cxx14::unique_lock<cxx14::mutex> a(mm);
    cxx14::unique_lock<cxx14::mutex> b(cxx14::move(a));
    s.move_tag_transfers = b.owns_lock();
    s.move_tag_source_empty = !a.owns_lock();
  }
  {
    cxx14::mutex m1;
    cxx14::mutex m2;
    cxx14::unique_lock<cxx14::mutex> a(m1);
    cxx14::unique_lock<cxx14::mutex> b(m2);
    a.swap(b);
    s.swap_transfers = (a.mutex() == &m2 && b.mutex() == &m1);
  }
  {
    cxx14::mutex mm;
    mm.lock();
    {
      cxx14::lock_guard<cxx14::mutex> g(mm, cxx14::adopt_lock);
      s.lock_guard_adopt_ok = 1;
    } /* lock_guard 析构 unlock；不能再手动 unlock */
  }
  cxx14::mutex free_mutex;
  s.try_lock_while_free = free_mutex.try_lock() ? 1 : 0;
  free_mutex.unlock();
  return s;
}

#define CC_CASE(name, expr) { #name, (int)(expr) },
static const Cxx14OracleCase local_cases[] = {
  CC_CASE(default_not_owns, evaluate().default_not_owns)
  CC_CASE(direct_owns, evaluate().direct_owns)
  CC_CASE(defer_not_owns, evaluate().defer_not_owns)
  CC_CASE(try_to_lock_owns, evaluate().try_to_lock_owns)
  CC_CASE(adopt_owns, evaluate().adopt_owns)
  CC_CASE(release_returns_mutex, evaluate().release_returns_mutex)
  CC_CASE(after_release_not_owns, evaluate().after_release_not_owns)
  CC_CASE(move_tag_transfers, evaluate().move_tag_transfers)
  CC_CASE(move_tag_source_empty, evaluate().move_tag_source_empty)
  CC_CASE(swap_transfers, evaluate().swap_transfers)
  CC_CASE(lock_guard_adopt_ok, evaluate().lock_guard_adopt_ok)
  CC_CASE(try_lock_while_free, evaluate().try_lock_while_free)
};
#undef CC_CASE

const int local_count = (int)(sizeof(local_cases) / sizeof(local_cases[0]));

} // namespace

TEST(OracleLock, MatchesStd)
{
  const Cxx14OracleCase *std_cases = cxx14_oracle_lock_cases();
  const int std_count = cxx14_oracle_lock_count();
  ASSERT_EQ(local_count, std_count);
  for (int i = 0; i < std_count; ++i)
    {
      EXPECT_STREQ(local_cases[i].name, std_cases[i].name) << "case #" << i;
      EXPECT_EQ(local_cases[i].value, std_cases[i].value) << local_cases[i].name;
    }
}
