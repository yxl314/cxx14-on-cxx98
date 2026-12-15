/* 公开面收缩（1.0.3，extra-audit L6）：unique_ptr 存储 helper 只在
 * detail::smart_ptr 内可见，不再以 cxx14 顶层命名空间公开。 */
// NEG-EXPECT: no template named|no member named|is not a member|has not been declared
#include <cxx14/smart_ptr/smart_ptr.hpp>

void case_unique_ptr_detail_not_at_cxx14_scope()
{
	(void)sizeof(cxx14::unique_ptr_detail::_Ref_tuple<int, int>); // NEG-LINE
}
