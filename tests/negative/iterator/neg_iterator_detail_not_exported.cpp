/* 公开面收缩（1.0.3，extra-audit L7）：iterator 内部设施只在
 * detail::iterator 内可见，不再以 cxx14 顶层命名空间公开。 */
// NEG-EXPECT: no template named|no member named|is not a member|has not been declared
#include <cxx14/iterator/iterator.hpp>

void case_iterator_detail_not_at_cxx14_scope()
{
	(void)sizeof(cxx14::iterator_detail::__move_iterator_ref<int>); // NEG-LINE
}
