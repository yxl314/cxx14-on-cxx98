// 自动生成（review_core.py）：typeindex 成员函数签名显式类型探针（C++98）。
#include "probe_common.hpp"
#include <cxx14/typeindex/typeindex.hpp>

int main()
{
  { // row 693: std::hash::operator()
    typedef cxx14::hash<cxx14::type_index> C;
    typedef ::std::size_t (C::*F)(const cxx14::type_index& __ti) const;
    F f = static_cast<F>(&C::operator()); (void)f;
    areview::report("sig:693", true, "");
  }
  { // row 694: std::type_index::hash_code
    typedef cxx14::type_index C;
    typedef ::std::size_t (C::*F)() const;
    F f = static_cast<F>(&C::hash_code); (void)f;
    areview::report("sig:694", true, "");
  }
  { // row 695: std::type_index::name
    typedef cxx14::type_index C;
    typedef const char* (C::*F)() const;
    F f = static_cast<F>(&C::name); (void)f;
    areview::report("sig:695", true, "");
  }
  { // row 696: std::type_index::operator!=
    typedef cxx14::type_index C;
    typedef bool (C::*F)(const cxx14::type_index& __rhs) const;
    F f = static_cast<F>(&C::operator!=); (void)f;
    areview::report("sig:696", true, "");
  }
  { // row 697: std::type_index::operator<
    typedef cxx14::type_index C;
    typedef bool (C::*F)(const cxx14::type_index& __rhs) const;
    F f = static_cast<F>(&C::operator<); (void)f;
    areview::report("sig:697", true, "");
  }
  { // row 698: std::type_index::operator<=
    typedef cxx14::type_index C;
    typedef bool (C::*F)(const cxx14::type_index& __rhs) const;
    F f = static_cast<F>(&C::operator<=); (void)f;
    areview::report("sig:698", true, "");
  }
  { // row 699: std::type_index::operator==
    typedef cxx14::type_index C;
    typedef bool (C::*F)(const cxx14::type_index& __rhs) const;
    F f = static_cast<F>(&C::operator==); (void)f;
    areview::report("sig:699", true, "");
  }
  { // row 700: std::type_index::operator>
    typedef cxx14::type_index C;
    typedef bool (C::*F)(const cxx14::type_index& __rhs) const;
    F f = static_cast<F>(&C::operator>); (void)f;
    areview::report("sig:700", true, "");
  }
  { // row 701: std::type_index::operator>=
    typedef cxx14::type_index C;
    typedef bool (C::*F)(const cxx14::type_index& __rhs) const;
    F f = static_cast<F>(&C::operator>=); (void)f;
    areview::report("sig:701", true, "");
  }
  return areview::finish();
}
