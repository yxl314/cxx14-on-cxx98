# src/tests/cross —— 跨模块 adversarial 探针源码

本目录由 `src/tools/probe/*.py` 使用，**不参与 ctest 自动发现**
（`src/CMakeLists.txt` 只 glob `tests/*.cpp` 根层，本子目录安全）。

| 文件 | 用途 |
|---|---|
| `odr_common.hpp` + `odr_tu{1,2,3}.cpp` + `odr_main*.cpp` | 多 TU ODR/内联函数/静态局部变量探针 |
| `repro_ext_shim_first.cpp.in` | 最小复现：先单独 include `detail/ext_shim.hpp` 再 include 公开头 → 编译失败（含预期错误；`*.cpp.in` 不会被 layout_guard 当消费者扫描） |
| `repro_new_delete_elision.cpp` | 最小复现：GCC 15.2 `-O1/-Os` 把可替换 `operator new/delete` 成对消除，导致「替换 new/delete 计数」类测试失效（与库无关） |
| `repro_void_neg.cpp` | 最小复现：`shared_ptr<void> p((void*)0)` 在 cxx14 下编译通过（GCC libstdc++ 对此为 dg-error）→ 负向约束缺口候选 |
| `probe_false_skip_dr1401.cpp` | 证据：`shared_ptr`/`unique_ptr` 与 `nullptr` 的关系比较在 cxx14 C++98 下可编译（当前运行器却按 test-cxx11-nullptr-t 跳过） |
| `probe_macro_scope.cpp` | 证据：伞头包含后 `CXX14_EXT_SHIM_ACTIVE` 未泄漏、宿主/标准宏状态与对照组一致 |

编译示例（头文件自足，需 `-I src/include`）：

    g++ -std=c++98 -Wall -Wextra -pedantic -I src/include src/tests/cross/odr_main.cpp \
        src/tests/cross/odr_tu1.cpp src/tests/cross/odr_tu2.cpp src/tests/cross/odr_tu3.cpp -pthread

## F8 边界探针（修复后）

`repro_ext_shim_first.cpp.in` 现在应得到明确的 `#error`（ext_shim 未成对），而不是
「expected unqualified-id」；成对使用（`ext_shim.hpp` + `ext_shim_end.hpp` + 公开头）应通过。
el6 验证命令：

    g++ -std=c++98 -I src/include -fsyntax-only src/tests/cross/repro_ext_shim_first.cpp.in
