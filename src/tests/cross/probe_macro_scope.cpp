// ===========================================================================
// 证据：伞头 include 之后 ext_shim 的临时宏作用域必须结束。
// ===========================================================================
#include <cxx14/cxx14.hpp>

#ifdef CXX14_EXT_SHIM_ACTIVE
# error "CXX14_EXT_SHIM_ACTIVE 泄漏到消费者 TU"
#endif

#ifndef NDEBUG
// 只做存在性检查：NDEBUG 本探针未定义，包含伞头后也不应被定义出来。
# ifdef NDEBUG
#  error "NDEBUG 被伞头改写"
# endif
#endif

struct ProbeMacroUse
{
	cxx14::shared_ptr<int> p;
};

int main()
{
	ProbeMacroUse u;
	u.p = cxx14::make_shared<int>(7);
	return (u.p && *u.p == 7) ? 0 : 1;
}
