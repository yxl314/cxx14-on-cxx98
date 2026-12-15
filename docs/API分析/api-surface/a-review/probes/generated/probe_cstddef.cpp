// 自动生成（gen_cstddef）：cstddef 6 行 A 复审探针。
#include "probe_common.hpp"
#include <cxx14/cstddef.hpp>

struct cstddef_member_probe { int a; double b; };

int main()
{
  areview::report("cstddef:item:size_t", areview::same_type_v<cxx14::size_t, ::std::size_t>(), "size_t not same");
  areview::report("cstddef:item:ptrdiff_t", areview::same_type_v<cxx14::ptrdiff_t, ::std::ptrdiff_t>(), "ptrdiff_t not same");
#define AREVIEW_STR_RAW(x) #x
#define AREVIEW_STR(x) AREVIEW_STR_RAW(x)
#define AREVIEW_MACRO_DEFINED(x) (std::strcmp(#x, AREVIEW_STR(x)) != 0)
  areview::report("cstddef:item:NULL", AREVIEW_MACRO_DEFINED(NULL), "NULL not defined");
  areview::report("cstddef:item:offsetof", (size_t)offsetof(cstddef_member_probe, a) == 0u && (size_t)offsetof(cstddef_member_probe, b) > 0u, "offsetof wrong");
  areview::report("cstddef:item:max_align_t", __alignof__(cxx14::max_align_t) >= __alignof__(long double) && __alignof__(cxx14::max_align_t) >= __alignof__(void*) && __alignof__(cxx14::max_align_t) >= __alignof__(double), "alignment too small");
  return areview::finish();
}
