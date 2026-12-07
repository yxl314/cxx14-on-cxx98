/* 负向用例：cxx14::is_literal_type<T> 不提供（D 类：C++17 废弃/C++20 移除）
 *
 * 契约：C++17 废弃、C++20 移除 `is_literal_type`；本库明确不模拟。
 * 做法：使用该废弃名字；若被提供则违背 D 类口径。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: is not a member|no member named|does not name a template type
int tt_neg_use = cxx14::is_literal_type<int>::value;  // NEG-LINE: is_literal_type（D 类）不提供
