/* 负向用例：cxx14::is_literal_type<T> 不提供（D 类：C++17 废弃/C++20 移除）
 * 契约：C++17 废弃、C++20 移除 `is_literal_type`；本库明确不模拟。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: is not a member|no member named|does not name a template type
int tt_neg_use = cxx14::is_literal_type<int>::value;  // NEG-LINE: is_literal_type（D 类）不提供
