// C 类（C++14 提供、C++98 不可诚实模拟）：allocator_traits<A>::rebind_alloc<U>
// 在 C++14 是 alias template（N4140 [allocator.traits.types]/9），C++98 无法
// 诚实模拟为“同名类型”；本库不提供该名字，替代公开设施为
// allocator_traits<A>::rebind_traits<U> 与 cxx14::__alloc_rebind<A,U>::type。
// 本用例证明 std 形态确实不可用（诚实失败，而不是悄悄给出错误类型）。
// NEG-EXPECT: does not name a (template )?type|is not a member|has no member|no type named|no member named|too few template-parameter-lists|no template named
#include <cxx14/memory/memory.hpp>

typedef cxx14::allocator_traits<cxx14::allocator<int> >::rebind_alloc<char>
    bad_rebind_alloc; // NEG-LINE
