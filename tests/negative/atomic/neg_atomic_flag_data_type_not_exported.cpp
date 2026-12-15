/* 公开面收缩（1.0.3，extra-audit L1）：CXX14_ATOMIC_FLAG_DATA_TYPE 是
 * CXX14_ATOMIC_FLAG_BASE 的内部存储类型，只在 detail::atomic 内可见。 */
// NEG-EXPECT: no member named|is not a member|has not been declared|does not name a type
#include <cxx14/atomic/atomic.hpp>

void case_atomic_flag_data_type_not_at_cxx14_scope()
{
	(void)sizeof(cxx14::CXX14_ATOMIC_FLAG_DATA_TYPE); // NEG-LINE
}
