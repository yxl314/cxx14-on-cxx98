/* 公开面收缩（1.0.3，extra-audit L9）：aligned_union 标准公开成员只有
 * alignment_value/type；内部尺寸成员 size_value 降为 private。 */
// NEG-EXPECT: is private|within this context|is not a member|no member named
#include <cxx14/type_traits/type_traits.hpp>

void case_aligned_union_size_value_not_public()
{
	(void)cxx14::aligned_union<0, int>::size_value; // NEG-LINE
}
