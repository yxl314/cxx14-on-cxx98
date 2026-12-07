// MSVC /GR- 下静态 typeid 探针：验证 B3 文档"TU 内使用会在编译层明确报错"是否成立
#include <typeinfo>
#include <cstdio>
int main()
{
  const std::type_info& t = typeid(int);
  std::printf("MSVC /GR- static typeid works: name=%s\n", t.name());
  return 0;
}
