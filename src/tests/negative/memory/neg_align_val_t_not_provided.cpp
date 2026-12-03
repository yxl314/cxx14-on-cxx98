// D 类：C++17 std::align_val_t / 对齐重载 operator new 不提供
// （C++14 <memory> 无该类型；公开面只有 cxx14::align 函数）。
// NEG-EXPECT: does not name a type|is not a member|has not been declared|no member named|no matching|no type named
#include <cxx14/memory/memory.hpp>

cxx14::align_val_t bad_alignment; // NEG-LINE
