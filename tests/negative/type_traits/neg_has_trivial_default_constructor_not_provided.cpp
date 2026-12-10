/* 负向用例：cxx14::has_trivial_default_constructor<T> 不提供（D 类：C++17 废弃 has_trivial_* 族，
 * 替代为 is_trivially_default_constructible<T>）；若被提供则违背 D 类口径。 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: is not a member|no member named|does not name a template type|no template named
int tt_neg_use = cxx14::has_trivial_default_constructor<int>::value;  // NEG-LINE: has_trivial_*（D 类）不提供
