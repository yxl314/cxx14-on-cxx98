/* 负向用例：cxx14::is_same_v<...> 不提供（C++17 变量模板）
 *
 * 契约：C++17 的 `_v` 变量模板在 C++98 无法表达；C++14 口径只提供 `::value`。
 * 做法：使用 `cxx14::is_same_v<int, int>`；若被提供则超出 C++14 口径。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: is not a member|no member named|does not name a template type|no template named
int tt_neg_use = cxx14::is_same_v<int, int>;  // NEG-LINE: _v 变量模板不提供
