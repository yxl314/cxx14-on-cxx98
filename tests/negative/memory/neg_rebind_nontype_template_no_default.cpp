// A 类约束（[allocator.requirements] Note A）：allocator 是
// SomeAllocator<T, Args...> 且 Args 为**类型**时才有 rebind 默认；
// 第二模板形参是非类型且无嵌套 rebind 时不提供默认 → 必须硬错
// （不能悄悄产出错误类型/伪类型）。
// NEG-EXPECT: no type named .type.|no class template named .rebind.|invalid use of incomplete type|no member named
#include <cxx14/memory/memory.hpp>

template <typename T, int Bucket>
struct NonTypeAlloc
{
  typedef T value_type;
  T *allocate(std::size_t n)
  {
    return static_cast<T *>(::operator new(n * sizeof(T)));
  }
  void deallocate(T *p, std::size_t) { ::operator delete(p); }
};

typedef cxx14::allocator_traits<NonTypeAlloc<int, 3> >::rebind_traits<char>
    bad_rebind;
bad_rebind bad_instance; // NEG-LINE（实例化即要求完整类型，触发 Note A 无默认的硬错）
