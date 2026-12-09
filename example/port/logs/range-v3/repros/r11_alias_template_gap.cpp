// C 类（缺 API）：C++98 语法无法提供 alias 模板/变量模板，cxx14 没有
// enable_if_t / decay_t / is_same_v 等拼写。C++14 消费方需改写为
// `typename cxx14::enable_if<X>::type` / `cxx14::is_same<A,B>::value`
// （本次 range-v3 移植对 bool 谓词做了 `::value` 化的源码级改写）。
// 实测：g++ 15.2 -std=c++14 -> 'enable_if_t' is not a member of 'cxx14'
#include <cxx14/cxx14.hpp>
template <typename T>
cxx14::enable_if_t<sizeof(T) >= 1, int> f(); // FAIL
int main() { return 0; }
