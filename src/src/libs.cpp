// cxx14::smart_ptr 版本标识。库本体是 header-only，这个 TU 只提供一个常量，
// 让下游可以确认链接到的实现版本。
#include <cxx14/smart_ptr.h>

namespace cxx14 {

const char *smart_ptr_module_version()
{
	return "cxx14::smart_ptr 1.0.0 (pure C++98, ported from GCC 6.4 libstdc++)";
}

} // namespace cxx14
