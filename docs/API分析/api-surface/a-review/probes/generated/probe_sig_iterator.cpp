// 自动生成（review_core.py）：iterator 成员函数签名显式类型探针（C++98）。
#include "probe_common.hpp"
#include <cxx14/iterator/iterator.hpp>

int main()
{
  { // row 381: std::ostreambuf_iterator::failed
    typedef cxx14::ostreambuf_iterator<char> C;
    typedef bool (C::*F)() const;
    F f = static_cast<F>(&C::failed); (void)f;
    areview::report("sig:381", true, "");
  }
  return areview::finish();
}
