/* 负向用例：conditional_t 不提供（C 类：C++98 无 alias template）——C++14 的 23 个 `_t` 别名
 * 模板不可诚实模拟；等价写法是 typename X<T>::type，若被静默提供则约束失效。 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: does not name a template type|is not a member|no member named|expected initializer before|no template named
typedef cxx14::conditional_t<true, int, long> tt_neg_use;  // NEG-LINE: conditional_t 别名不提供
