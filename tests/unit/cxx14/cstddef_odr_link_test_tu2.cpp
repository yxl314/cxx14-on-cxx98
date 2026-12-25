#include <cstddef>

#include <cxx14/cstddef.hpp>

namespace cstddef_odr98
{

namespace
{

struct align_probe
{
  char prefix;
  cxx14::max_align_t value;
};

struct offset_probe
{
  char first;
  int second;
  long third;
  double fourth;
};

}

cxx14::max_align_t *max_align_identity_tu2(cxx14::max_align_t *p)
{
  return p;
}

cxx14::size_t *size_identity_tu2(cxx14::size_t *p)
{
  return p;
}

cxx14::ptrdiff_t *diff_identity_tu2(cxx14::ptrdiff_t *p)
{
  return p;
}

::size_t *host_size_identity_tu2(::size_t *p)
{
  return p;
}

::ptrdiff_t *host_diff_identity_tu2(::ptrdiff_t *p)
{
  return p;
}

::size_t max_align_sizeof_tu2()
{
  return sizeof(cxx14::max_align_t);
}

::size_t max_align_member_offset_tu2()
{
  return offsetof(align_probe, value);
}

::size_t offsetof_second_tu2()
{
  return offsetof(offset_probe, second);
}

::size_t offsetof_third_tu2()
{
  return offsetof(offset_probe, third);
}

::size_t offsetof_fourth_tu2()
{
  return offsetof(offset_probe, fourth);
}

}
