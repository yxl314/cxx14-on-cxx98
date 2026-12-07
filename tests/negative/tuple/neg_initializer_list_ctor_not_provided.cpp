// D 类（initializer_list 是 C++11 设施，C++98 侧不提供；[tuple.cnstr] 的
// initializer_list 构造函数不存在）。
// NEG-EXPECT: must be initialized by constructor|no matching function|no viable|expected primary-expression|cannot be initialized with an initializer list
#include <cxx14/tuple/tuple.hpp>

void case_init_list()
{
  cxx14::tuple<int> t = {1}; // NEG-LINE
  (void)t;
}
