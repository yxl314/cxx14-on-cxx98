/* 负向用例：aligned_union_t 不提供（C 类：C++98 无 alias template）
 * 契约：C++14 的 23 个 `_t` 别名模板是 C 类（不可诚实模拟）；等价写法是 `typename X<T>::type`。
 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: does not name a template type|is not a member|no member named|expected initializer before|no template named
typedef cxx14::aligned_union_t<1, int> tt_neg_use;  // NEG-LINE: aligned_union_t 别名不提供
