// ===========================================================================
// platform_warn_error_probe.cpp —— 平台词汇头「零告警」回归探针
//
// 回归对象（基线红项 R2/R3；BUG-TT-011a / BUG-TT-011b）：
//   * R2：GCC ≤11.4 上 detail/platform/compiler/types.hpp 的
//         `__extension__ typedef long long ...` 在 -std=c++98 -pedantic 下
//         仍触发 -Wlong-long（GCC 15/Clang 才被 __extension__ 抑制）；
//   * R3：GCC 4.4.7 上 detail/platform/support/{variadic_pp,cxx98_vocab,
//         ext_shim_variadic}.hpp 的匿名变参宏定义触发 -Wvariadic-macros
//         （4.4 的 _Pragma("GCC system_header") 不生效，只有文件内直接写
//         #pragma GCC system_header 才压住）。
//
// 编译口径（CMake 注册为 `platform_warn_error_guard`，LABELS=cxx14_infra）：
//   <cxx> -std=c++98 -Wall -Wextra -pedantic -Werror -I include -fsyntax-only
// 即把「零告警」固化成编译失败门禁：任何一条告警都会让该 CTest FAIL。
// 包含链刻意只取三个公开聚合头（type_traits → variadic_pp/types；
// atomic → cxx98_vocab；smart_ptr → ext_shim_variadic），避免把无关模块的
// 平台噪声（如 macOS -fno-rtti 的 function.hpp -Wswitch）混进本回归。
// ===========================================================================

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/atomic/atomic.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

int main() { return 0; }
