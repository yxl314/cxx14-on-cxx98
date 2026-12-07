/* oracle 双标准差分参考侧：thread::id 基础语义（-std=c++14）。 */
#include <thread>

#include "concurrency_thread_id_cases.hpp"

namespace
{

struct Hash
{
  int operator()() const
  {
    std::hash<std::thread::id> h;
    std::thread::id a;
    return h(a) == h(a) ? 1 : 0;
  }
};

#define CC_CASE(name, expr) { #name, (int)(expr) },
static const Cxx14OracleCase std_cases[] = {
  CC_CASE(default_eq, std::thread::id() == std::thread::id())
  CC_CASE(default_ne, std::thread::id() != std::thread::id())
  CC_CASE(default_lt, std::thread::id() < std::thread::id())
  CC_CASE(default_le, std::thread::id() <= std::thread::id())
  CC_CASE(default_gt, std::thread::id() > std::thread::id())
  CC_CASE(default_ge, std::thread::id() >= std::thread::id())
  CC_CASE(self_eq, std::this_thread::get_id() == std::this_thread::get_id())
  CC_CASE(self_hash_stable, Hash()())
  CC_CASE(self_not_default, std::this_thread::get_id() != std::thread::id())
  CC_CASE(self_lt_self, std::this_thread::get_id() < std::this_thread::get_id())
};
#undef CC_CASE

} // namespace

extern "C" const Cxx14OracleCase *cxx14_oracle_thread_id_cases(void)
{
  return std_cases;
}

extern "C" int cxx14_oracle_thread_id_count(void)
{
  return (int)(sizeof(std_cases) / sizeof(std_cases[0]));
}
