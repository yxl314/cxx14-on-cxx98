/* 负向用例：cxx14::has_trivial_default_constructor<T> 不提供（D 类：has_trivial_* 族废弃）
 *
 * 契约：C++17 废弃 has_trivial_* 族；替代为 `is_trivially_default_constructible`。
 * 做法：使用该废弃名字；若被提供则违背 D 类口径。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: is not a member|no member named|does not name a template type|no template named
int tt_neg_use = cxx14::has_trivial_default_constructor<int>::value;  // NEG-LINE: has_trivial_*（D 类）不提供
