// B 类边界（docs/cxx14差分-02-STL.md：变参上限 0~8）：9 元 tuple 必须硬错
// （模板形参只有 8 个，超限即编译失败）。
// NEG-EXPECT: wrong number of template arguments|too many template arguments|no type named
#include <cxx14/tuple/tuple.hpp>

typedef cxx14::tuple<int, int, int, int, int, int, int, int, int> bad9; // NEG-LINE
