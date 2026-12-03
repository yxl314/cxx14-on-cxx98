// 负向测试（D 类：[func.search] 默认搜索器是 C++17 设施 —— 本移植不提供）。
#include <cxx14/functional/functional.hpp>

int main()
{
  // NEG-EXPECT: default_searcher.*(not a member|no member|not declared)|no member named
  // NEG-LINE: cxx14 不提供 default_searcher（C++17 [func.search]）
  cxx14::default_searcher<const char *> __s("ab");
  (void)__s;
  return 0;
}
