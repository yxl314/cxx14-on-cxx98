/* 负向用例：cxx14::bool_constant<B> 不提供（C++17 设施）。
 * 契约：C++17 [meta.help] 引入 `bool_constant`；本库口径为 C++14，且 C++98 无变量模板/别名模板，故不提供。 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: does not name a template type|is not a member|no member named|expected initializer before|no template named
typedef cxx14::bool_constant<true> tt_neg_use;  // NEG-LINE: bool_constant（C++17）不提供
