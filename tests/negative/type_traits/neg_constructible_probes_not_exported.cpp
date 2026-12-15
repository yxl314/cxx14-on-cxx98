/* 公开面收缩（1.0.3，extra-audit L8）：构造/转换近似所需 SFINAE 探针只在
 * detail::type_traits 内可见，不在 cxx14 顶层公开。 */
// NEG-EXPECT: no template named|no member named|is not a member|has not been declared
#include <cxx14/type_traits/type_traits.hpp>

void case_constructible_probes_not_at_cxx14_scope()
{
	(void)sizeof(cxx14::constructible1_expr_id<int>); // NEG-LINE
}
