/* oracle 双标准差分参考侧：unique_lock/lock_guard/标签语义（-std=c++14）。 */
#include <mutex>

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
  std::mutex m;
  std::unique_lock<std::mutex> empty;
  s.default_not_owns = !empty.owns_lock();
  std::unique_lock<std::mutex> direct(m);
  s.direct_owns = direct.owns_lock();
  direct.unlock();
  std::unique_lock<std::mutex> deferred(m, std::defer_lock);
  s.defer_not_owns = !deferred.owns_lock();
  std::unique_lock<std::mutex> tried(m, std::try_to_lock);
  s.try_to_lock_owns = tried.owns_lock();
  tried.unlock();
  m.lock();
  std::unique_lock<std::mutex> adopted(m, std::adopt_lock);
  s.adopt_owns = adopted.owns_lock();
  std::mutex *raw = adopted.release();
  s.release_returns_mutex = raw == &m;
  s.after_release_not_owns = !adopted.owns_lock();
  m.unlock();
  {
    std::mutex mm;
    std::unique_lock<std::mutex> a(mm);
    std::unique_lock<std::mutex> b(std::move(a));
    s.move_tag_transfers = b.owns_lock();
    s.move_tag_source_empty = !a.owns_lock();
  }
  {
    std::mutex m1;
    std::mutex m2;
    std::unique_lock<std::mutex> a(m1);
    std::unique_lock<std::mutex> b(m2);
    a.swap(b);
    s.swap_transfers = (a.mutex() == &m2 && b.mutex() == &m1);
  }
  {
    std::mutex mm;
    mm.lock();
    {
      std::lock_guard<std::mutex> g(mm, std::adopt_lock);
      s.lock_guard_adopt_ok = 1;
    } /* lock_guard 析构 unlock；不能再手动 unlock */
  }
  std::mutex free_mutex;
  s.try_lock_while_free = free_mutex.try_lock() ? 1 : 0;
  free_mutex.unlock();
  return s;
}

#define CC_CASE(name, expr) { #name, (int)(expr) },
static const Cxx14OracleCase std_cases[] = {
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

} // namespace

extern "C" const Cxx14OracleCase *cxx14_oracle_lock_cases(void)
{
  return std_cases;
}

extern "C" int cxx14_oracle_lock_count(void)
{
  return (int)(sizeof(std_cases) / sizeof(std_cases[0]));
}
