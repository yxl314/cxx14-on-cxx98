/* 负向用例：cxx14::has_trivial_copy_assign<T> 不提供（D 类）
 * 契约：C++17 废弃 has_trivial_* 族；替代为 `is_trivially_copy_assignable`。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: is not a member|no member named|does not name a template type
int tt_neg_use = cxx14::has_trivial_copy_assign<int>::value;  // NEG-LINE: has_trivial_*（D 类）不提供
