// 复现 7：make_shared 用 typeid(表达式)，-fno-rtti 不可用（typeid(类型)
// 才允许）
#include <cxx14/smart_ptr/smart_ptr.hpp>
int
main()
{
  cxx14::shared_ptr<int> p = cxx14::make_shared<int>(1);
  return *p == 1 ? 0 : 1;
}
