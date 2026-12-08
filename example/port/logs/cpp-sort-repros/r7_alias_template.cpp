// GAP-7: C++98 实现无 alias template：cxx14 不提供 *_t / *_v 别名/变量模板。
#include <cxx14/cxx14.hpp>
int main() { cxx14::decay_t<const int&> x = 0; (void)x; }
