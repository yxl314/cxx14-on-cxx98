// A 类约束（[pointer.traits.types] rebind）：指针类既无嵌套 rebind 也不是
// 类模板实例化时，pointer_traits<P>::rebind<U> 必须无匹配（硬错），
// 不得静默给出错误类型。
// NEG-EXPECT: no class template named .rebind.|has no member named .rebind.|no member named .rebind.|rebind.*does not refer to a template
#include <cxx14/memory/memory.hpp>

struct NoRebindPtr
{
  typedef int element_type;
  int *raw;
};

typedef cxx14::pointer_traits<NoRebindPtr>::rebind<char>::other bad_ptr; // NEG-LINE
