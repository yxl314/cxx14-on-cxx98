# src/tests/integration/composite/cross —— 跨模块 adversarial 探针源码

本目录是跨模块对抗性探针的源码/证据集合，**不是普通单元测试**：其语义依赖多 TU
链接、编译成功/失败、宏作用域等编译期行为，因此不改成 gtest `TEST()`。
原 `src/tests/cross/` 已迁入本目录；注册方式是 `src/CMakeLists.txt` 里的显式
CTest 门禁（见下表），同时仍被 `src/tools/probe/probe_odr.py` 直接编译调用，
可脱离 CMake 复跑。

| 文件 | 用途 | CMake/CTest 门禁（统一 TIMEOUT 300s） |
|---|---|---|
| `odr_common.hpp` + `odr_tu{1,2,3}.cpp` + `odr_main*.cpp` | 多 TU ODR/内联函数/静态局部变量探针 | `cxx14_cross_odr_4tu`：`odr_main.cpp` + 3 个 TU 链接、`-pthread`、运行断言退出码 0 且 `counter=4`<br>`cxx14_cross_odr_2tu`：`odr_main_min.cpp` + `odr_tu1.cpp`，断言 `counter=2` |
| `odr_exception_ptr_common.hpp` + `odr_exception_ptr_tu{1,2}.cpp` + `odr_exception_ptr_main.cpp` | exception_ptr「唯一公开类型 / 跨 TU ODR」：两 TU 以不同 include 顺序包含公开头，链接后断言 `sizeof`/inline 函数地址/成员函数指针/函数内 static 局部变量一致或共享，且 exception_ptr 可跨 TU 传递、拷贝、重抛（锁住 P17 唯一公共壳与 `exception_ptr_ops` 分发） | `cxx14_cross_odr_exception_ptr`：main + tu1 + tu2 链接、运行断言 21 项，退出码 0 |
| `probe_macro_scope.cpp` | 证据：伞头包含后 `CXX14_EXT_SHIM_ACTIVE` 未泄漏、宿主/标准宏状态与对照组一致 | `cxx14_cross_probe_macro_scope`：编译为可执行并运行，断言退出码 0 |
| `probe_false_skip_dr1401.cpp` | 证据：`shared_ptr`/`unique_ptr` 与 `nullptr` 的关系比较在 cxx14 C++98 下可编译（当前运行器却按 test-cxx11-nullptr-t 跳过） | `cxx14_cross_compile_probe_false_skip_dr1401`：**编译成功**门禁。注意该证据文件 main 对两个空指针做 `null < null` 等比较，结果必然为 false → 运行退出码为 1，这不是失败语义，故只做编译门禁 |
| `repro_ext_shim_first.cpp.in` | 最小复现：先单独 include `detail/ext_shim.hpp` 再 include 公开头 → 必须编译失败，并命中明确的 `#error`（ext_shim 未成对；`*.cpp.in` 不会被 layout_guard 当消费者扫描） | `cxx14_cross_compile_fail_repro_ext_shim_first`：`configure_file` 生成 `.cpp` 后编译，**必须失败**且输出含 `ext_shim` |
| `repro_new_delete_elision.cpp` | 最小复现：GCC 15.2 `-O1/-Os` 把可替换 `operator new/delete` 成对消除，导致「替换 new/delete 计数」类测试失效（与库无关） | `cxx14_cross_compile_repro_new_delete_elision`：**编译成功**门禁（复现程序只打印 delta，不做稳定运行断言） |
| `repro_void_neg.cpp` | 负向约束复现：`shared_ptr<void> p((void*)0)` 必须编译失败（GCC libstdc++ 为 dg-error；本库已恢复编译期拒绝） | `cxx14_cross_compile_fail_repro_void_neg`：**必须失败**且输出含 `static_assertion` |

## 手工复跑

多 TU ODR（头文件自足，需 `-I src/include`）：

    g++ -std=c++98 -Wall -Wextra -pedantic -I src/include \
        src/tests/integration/composite/cross/odr_main.cpp \
        src/tests/integration/composite/cross/odr_tu1.cpp \
        src/tests/integration/composite/cross/odr_tu2.cpp \
        src/tests/integration/composite/cross/odr_tu3.cpp -pthread

exception_ptr 单类型 / 跨 TU ODR（两 TU include 顺序不同）：

    g++ -std=c++98 -Wall -Wextra -pedantic -I src/include -pthread \
        src/tests/integration/composite/cross/odr_exception_ptr_main.cpp \
        src/tests/integration/composite/cross/odr_exception_ptr_tu1.cpp \
        src/tests/integration/composite/cross/odr_exception_ptr_tu2.cpp

CMake/CTest（只需构建 cross 相关目标）：

    cmake -S src -B build-agent
    cmake --build build-agent --target cxx14_cross_odr_4tu cxx14_cross_odr_2tu \
        cxx14_cross_probe_macro_scope
    ctest --test-dir build-agent -R cxx14_cross_ --output-on-failure

## F8 边界探针（修复后）

`repro_ext_shim_first.cpp.in` 现在得到明确的 `#error`（ext_shim 未成对），而不是
「expected unqualified-id」；成对使用（`ext_shim.hpp` + `ext_shim_end.hpp` + 公开头）应通过。
el6 手工验证（`.cpp.in` 需先复制为 `.cpp` 再编译）：

    cp src/tests/integration/composite/cross/repro_ext_shim_first.cpp.in /tmp/repro.cpp
    g++ -std=c++98 -I src/include -fsyntax-only /tmp/repro.cpp
