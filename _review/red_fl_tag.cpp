#include <cxx14/container/container.hpp>
typedef cxx14::tag<int> T;
typedef cxx14::forward_list<int> FL;
void f() {
  typedef FL::iterator (FL::*ins_t)(FL::const_iterator, const T&);
  ins_t p = static_cast<ins_t>(&FL::insert_after);
  typedef void (FL::*pf_t)(const T&);
  pf_t q = static_cast<pf_t>(&FL::push_front);
  (void)p; (void)q;
}
