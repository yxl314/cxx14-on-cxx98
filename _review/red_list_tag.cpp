#include <cxx14/container/container.hpp>
typedef cxx14::tag<int> T;
typedef cxx14::list<int> L;
void f() {
  typedef L::iterator (L::*ins_t)(L::const_iterator, const T&);
  ins_t p = static_cast<ins_t>(&L::insert);
  typedef void (L::*pf_t)(const T&);
  pf_t a = static_cast<pf_t>(&L::push_back);
  pf_t b = static_cast<pf_t>(&L::push_front);
  (void)p; (void)a; (void)b;
}
