/* 公开面收缩（1.0.3，extra-audit L10 / H1）：C++98 不提供 cxx14::nullptr_t
 * （cstddef 契约 #20）；smart_ptr 的空指针 marker 已收进 detail::smart_ptr。
 * shared_ptr/unique_ptr 的空指针构造语义不变（0/NULL 仍可构造）。 */
// NEG-EXPECT: no member named|is not a member|has not been declared|does not name a type
#include <cxx14/smart_ptr/smart_ptr.hpp>

void case_nullptr_t_not_at_cxx14_scope()
{
	cxx14::nullptr_t __p = 0; // NEG-LINE
	(void)__p;
}
