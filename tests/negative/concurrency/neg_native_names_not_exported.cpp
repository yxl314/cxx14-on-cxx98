/* 公开面收缩（1.0.3，extra-audit L3）：__gthread_* 适配名 native_* 只在
 * detail::concurrency 内可见，不重导出到 cxx14。 */
// NEG-EXPECT: no type named|no member named|is not a member|has not been declared|does not name a type
#include <cxx14/concurrency/concurrency.hpp>

void case_native_aliases_not_at_cxx14_scope()
{
	cxx14::native_t __handle; // NEG-LINE
	(void)__handle;
}
