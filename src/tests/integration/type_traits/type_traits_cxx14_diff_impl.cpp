/* ===========================================================================
 * BUG-TT-012 差分测试 —— **cxx14 实现侧**（本 TU 必须用 C++98 编译）。
 *
 * 只 include cxx14 类型萃取头，把被测实现在 C++98 语言模式下的求值结果导出
 * 成 {名字, 值} 数组；与 C++14 编译的 std 参考侧结果在运行期逐项比对。
 *
 * 注意：本 TU 的编译标准是差分测试的"被测口径"——若它被改成 C++14 编译，
 * 本测试就会重新退化成假通过（BUG-TT-012 的根因）。CMake 侧通过
 * cxx14_set_cxx_standard(<target> 98) 固定，standalone 构建见 CMakeLists 注释。
 * =========================================================================== */

#include <cxx14/type_traits/type_traits.hpp>

#define TT_DIFF_NS cxx14
#define TT_DIFF_ACC tt_diff_cxx14
#include "type_traits_cxx14_diff_cases.inc"
