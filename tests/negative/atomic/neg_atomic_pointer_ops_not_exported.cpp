/* 公开面收缩（1.0.3，extra-audit L2）：atomic_pointer_ops 是
 * CXX14_ATOMIC_BASE<T*> 的后端分派实现，只在 detail::atomic 内可见。 */
// NEG-EXPECT: no template named|no member named|is not a member|has not been declared
#include <cxx14/atomic/atomic.hpp>

void case_atomic_pointer_ops_not_at_cxx14_scope()
{
	(void)sizeof(cxx14::atomic_pointer_ops<int, 0>); // NEG-LINE
}
