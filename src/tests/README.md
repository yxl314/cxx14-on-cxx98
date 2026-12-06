# 测试布局与约定（测试重写 Phase 0 起）

本目录的运行时测试以 **GoogleTest 1.8.1**（`src/third_party/googletest`，最后一个支持
C++98 的版本）为主，由 CMake **GLOB 自动发现并注册**，CTest 逐文件驱动。

> 完整规范见 [`docs/test-spec.md`](../../docs/test-spec.md)；模块契约模板见
> [`docs/test-contract/_TEMPLATE.md`](../../docs/test-contract/_TEMPLATE.md)。
> 本文件只说明目录结构与本地命令。

```
src/tests/
├── unit/<模块>/*_test.cpp            公开模块契约测试（gtest，C++98 编译）
│   └── oracle/<name>_stdref.cpp      std:: 参考侧（C++14 编译，双标准差分；自动配对）
│   └── oracle/*.hpp|*.inc            共享用例表（纯 C++98 语法，自动加 include 路径）
├── negative/<模块>/*.cpp             必须编译失败的负向用例（NEG-EXPECT/NEG-LINE）
├── negative/<模块>/*.txt             期望文件/说明（不参与编译）
├── integration/composite/**          旧语料（Phase 2 重写，LABELS=cxx14_legacy_corpus）
├── gcc/fail_lib_repros/**            GCC 6.4 库差异最小回归（外部语料，legacy 标签）
├── win32/、msvc/                     Windows 平台专属独立测试/兼容层（不进 Linux CMake）
└── third_party/googletest/           gtest 1.8.1（vendored）
```

## 硬性约定

1. **黑盒铁律**：测试 TU 只允许
   `#include <cxx14/<模块>/<模块>.hpp>`（模块聚合头）或 `<cxx14/cxx14.hpp>`（伞头）；
   **禁止** `<cxx14/detail/...>`、`<cxx14/<模块>/detail/...>`、相对路径/绝对路径
   include。由 `src/tools/check_test_includes.py` 与 `src/tools/test_purity.py`
   机器校验，**禁止例外/白名单**。
2. **GLOB 自动注册**：`tests/unit/<模块>/<name>_test.cpp` 自动成为
   `cxx14_test_unit_<模块>_<name>_test`，标签 `cxx14_public;cxx14_module_<模块>`。
   **加测试不需要改 CMakeLists**（18 路并行零冲突）；新增文件后重新 `cmake` 即可。
3. **oracle 双标准差分**：`<name>_test.cpp` 与 `oracle/<name>_stdref.cpp` 按命名
   自动配对；参考侧用 **C++14** 独立编译成静态库再链接，被测侧用 **C++98**
   编译，运行期逐项比对。参考侧只允许 `std::` 与本 oracle 目录资产。
4. **负向用例**：`tests/negative/<模块>/*.cpp`，必须编译失败并命中
   `// NEG-EXPECT: <措辞无关正则>`（禁止绑定 gcc/clang/msvc 等编译器文案），
   用 `// NEG-LINE` 指出出错语句行；由 `src/tools/run_negative_tests.py` 驱动。
5. **不允许假绿**：禁恒真断言、空 TEST、自带 `main()`、运行时 `SKIP`/`DISABLED_`；
   每个 `*_test.cpp` 至少 1 条 `EXPECT_*`/`ASSERT_*`。
6. **先红后绿**：每条契约簇用 `src/tools/test_mutation_smoke.py` 注入一处实现变异，
   证明测试会 FAIL（证据写进 `docs/test-contract/<模块>.md`）。
7. **覆盖率**：公开接口 `line 100% + branch 100%`（`src/include/cxx14/<模块>/**`，
   排除 `detail/`；伞头不计分母）。命令：

```bash
cmake -S src -B build-cov -DCXX14_ENABLE_COVERAGE=ON && cmake --build build-cov -j
ctest --test-dir build-cov -L cxx14_module_<模块>
python3 src/tools/coverage_report.py --build-dir build-cov --module <模块> --gate
```

## 本地验证

```bash
mkdir -p build && cd build
cmake -S .. -B . -DCMAKE_BUILD_TYPE=Debug          # 空测试集/部分测试集均可配置
cmake --build . -j
ctest -L cxx14_public --output-on-failure          # 公开矩阵
ctest -L cxx14_module_<模块> --output-on-failure   # 单模块
ctest -L cxx14_legacy_corpus --output-on-failure   # 旧语料（需 -DCXX14_ENABLE_INFRA_TESTS=ON）
```

门禁（默认 infra 关闭时也可手工跑）：

```bash
python3 src/tools/test_scope_matrix.py --repo src --gate
python3 src/tools/test_purity.py --repo src --gate
python3 src/tools/run_negative_tests.py --repo src --cxx g++
```

## 标签说明

| 标签 | 含义 |
|---|---|
| `cxx14_public` | 17 个模块 + 伞头（18 个公开映射）矩阵（ctest -L cxx14_public） |
| `cxx14_module_<模块>` | 单模块测试（ctest -L cxx14_module_error） |
| `cxx14_legacy_corpus` | 旧语料（composite/cross/gcc；Phase 2 重写/外部语料，不计覆盖率与契约） |
| `cxx14_infra` | 非公开模块/infra 门禁（需 `-DCXX14_ENABLE_INFRA_TESTS=ON`） |
| `cxx14_coverage` | 覆盖率门禁（需 `-DCXX14_ENABLE_COVERAGE=ON`） |
| `cxx14_win32_emulation` | 仅 MSVC：测试专用 POSIX 兼容层用例，不计入公开矩阵 |
