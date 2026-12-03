/* 负向用例：cxx14::bool_constant<B> 不提供（C++17 设施）
 *
 * 契约：C++17 [meta.help] 引入 `bool_constant`；本库口径为 C++14，且 C++98 无变量模板/别名模板，故不提供。
 * 做法：使用 `cxx14::bool_constant<true>`；若被提供则超出 C++14 口径。
 * 判据：本 TU 必须编译失败，且 error 诊断命中 NEG-EXPECT（措辞无关正则）。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: does not name a template type|is not a member|no member named|expected initializer before|no template named
typedef cxx14::bool_constant<true> tt_neg_use;  // NEG-LINE: bool_constant（C++17）不提供
