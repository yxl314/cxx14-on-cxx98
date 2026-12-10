/* 负向用例：result_of_t 不提供（C 类：C++98 无 alias template）。
* C++14 的 23 个 `_t` 别名模板不可诚实模拟；等价写法是 `typename X<T>::type`。 */
#include <cxx14/type_traits/type_traits.hpp>

// NEG-EXPECT: does not name a template type|is not a member|no member named|no type named|expected initializer before|no template named
typedef cxx14::result_of_t<int(int)> tt_neg_use;  // NEG-LINE: result_of_t 别名不提供
