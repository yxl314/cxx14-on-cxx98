# tests/ —— 测试规范（单元 / 集成 / 回归 / 负向）

本仓库对标 C++14 `std`，跨平台、跨编译器。测试分两类（**单元测试、集成测试**），
外加**回归测试目录**（防已修复缺陷回退）与**独立存放的负向用例目录**（不参与
单元/集成分类）。

```text
tests/
├── unit/<module>/<topic>_test.cpp    单元测试：一个模块的公开行为（gtest）
├── integration/<topic>_test.cpp      集成测试：跨模块组合行为（gtest）
├── regression/<module>/hunt_r*_<bugid>_test.cpp
│                                     回归测试：已修复 bug 的防回退用例（gtest）
└── negative/<module>/*.cpp           「必须编译失败」负向用例（独立目录）
```

## 硬约束（提交前自查，机器门禁 `tools/test_purity.py` 校验）

1. **只用公开接口**：测试只允许 `#include <cxx14/<module>/<module>.hpp>`（模块聚合头）
   或伞头 `<cxx14/cxx14.hpp>`；**禁止**包含细头、`detail/`、`<bits/*>` 等实现头。
2. **只测公开接口**：断言对象必须是公开名称的行为；不以内部符号、内部布局、实现细节
   作为断言对象（除非契约文档明确把该可观察量列为公开承诺）。
3. **无平台/编译器分支**：测试代码内**禁止** `#if/#ifdef/#ifndef/#elif` 按平台/编译器/
   标准切换；禁止 `<pthread.h>`、`<windows.h>`、`_MSC_VER`、`__GNUC__`、`__clang__` 等
   平台/编译器探测；禁止 `#pragma` 按编译器抑制。同一份测试在 Linux/macOS/Windows、
   GCC/Clang/MSVC 上语义一致。
4. **纯 C++98 + googletest 1.8.1**：不使用 C++11 及以后语法；测试入口由 `gtest_main`
   提供，测试文件不得自带 `main()`；禁止运行时跳过（`GTEST_SKIP`/`DISABLED_`/打印后
   提前 `return`）。
5. **黑盒断言**：禁止恒真/恒假断言；每个用例都必须能在实现被破坏时失败。
6. **包含路径**：禁止相对路径 include（`"../.."`）、绝对路径 include；共享测试辅助头
   放 `tests/support/`，以 `"support/xxx.hpp"` 形式包含。

## 测试来源（从承诺出发，不从实现出发）

单元/集成用例的输入只有两处：

- `docs/test-contract/<module>.md`：逐条 A/B 契约行（承诺提供的接口、语义、边界）；
- `README.md` / `docs/cxx14兼容说明.md` / `docs/cxx14与std的能力对照表.md`：对外承诺。

**不要**读 `include/cxx14/detail/**` 去推导要测什么；公开头只用于确认**声明/签名**。
C/D 类「不提供」项不写运行时测试，由 `tests/negative/` 的编译失败用例固化。

回归用例（`tests/regression/`）来源不同：输入是**已修复 bug 的缺陷行为**（不是契约行），
用于防回退；不与契约行覆盖统计挂钩，详见下方「回归测试」小节。

## 覆盖率要求

- 单元测试对**公开接口**（`include/cxx14/<module>/` 下非 `detail/` 的头）达到
  **100% 行覆盖 + 100% 分支覆盖**（`tools/coverage_report.py --module <m> --gate`）。
- 例外口径（审计收口后）：只允许登记**真正不可达/平台限定/测量伪影**，逐条分类为
  `EH`（可抛函数签名行、收尾 landing-pad、调用点异常清理边等 gcov 记账伪影）、
  `defensive`（合法前置条件下不可达的防御分支）、`platform`（本平台未编译/未实例化的
  平台后端，或 OS 调用失败才可达的错误路径）、`UB`（违反公开前置条件才可达）、
  `measurement`（lcov 跨实例化块号合并、编译期常量臂、死亡测试子进程不写 gcda 等
  测量伪影）、`nondeterministic`（仅并发竞争可达、确定性用例无法构造的重试臂）。
  **可达未覆盖路径必须补测试，禁止用例外掩盖**。
- 例外登记在 `docs/test-contract/<module>.coverage-exceptions`
  （`<相对路径>:<行号> sha=<12hex> [分类] 理由`，锚点由
  `tools/coverage_report.py` 逐条校验，0 失效才允许合并）；禁止只改行号、禁止登记可达分支。
- 当前共 **321 条**（2026-12 例外审计收口：423 → 321；删除 102 条 = 88 条已被测试覆盖的
  stale 条目 + 4 条无效果条目 + 9 条重复登记 + 1 条新增用例覆盖后删除；逐条见
  `docs/test-contract/*.coverage-exceptions` 与 `.comment-clean/coverage-exception-audit.md`）。
  数字由 `tools/coverage_report.py --gate` 维护，随代码/测试变化更新。
- 覆盖率构建：`cmake -S . -B build-cov -DCXX14_ENABLE_COVERAGE=ON`，
  先跑对应模块测试产 `.gcda`，再跑 `ctest -L cxx14_coverage`。

## 命名

- 单元：`tests/unit/<module>/<topic>_test.cpp` → CTest 目标
  `cxx14_test_unit_<module>_<topic>_test`，标签 `cxx14_public;cxx14_module_<module>`；
- 集成：`tests/integration/<topic>_test.cpp` → 目标 `cxx14_test_integration_<topic>_test`，
  标签 `cxx14_integration`；
- 回归：`tests/regression/<module>/hunt_r1_<bugid>_test.cpp` → 目标
  `cxx14_test_regression_<module>_<name>`，标签
  `cxx14_public;cxx14_regression;cxx14_module_<module>`（与单元同属公开面）；
- 一个文件对应一个 CTest 用例（GLOB 自动注册：新增 `*_test.cpp` 后重新 `cmake` 即可）。

## 常用命令

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build -L cxx14_public          # 单元
ctest --test-dir build -L cxx14_integration     # 集成
ctest --test-dir build -L cxx14_regression      # 回归（防回退）
ctest --test-dir build -L cxx14_infra           # 门禁（含负向用例）
python3 tools/test_purity.py --repo . --gate    # 本规范的自查门禁
```

> `ctest -L <label>` 在 CMake 2.8.12+ 上均可用（2.8.12 的 ctest 已支持
> `LABELS` 测试属性；顶层 CMakeLists 覆盖了兼容层里“旧 CMake 不设标签”的
> 旧实现）。老 CMake 用 `mkdir build && cd build && cmake ..` 时同样生效。

## 回归测试（`tests/regression/`）

- **用途**：每个已修复 bug 在修复提交里补一条回归用例，把「修复前必然失败」的
  缺陷行为固化成断言；实现回退则该用例失败。与 `unit`、`integration`、`negative`
  **并列**，不改变三者既有语义。完整规范见 `tests/regression/README.md`。
- **命名**：`tests/regression/<module>/hunt_r1_<bugid>_test.cpp`（后续轮次
  `hunt_r2_`、`hunt_r3_`；`<module>` 取 17 个公开模块名之一，与 unit 目录一致）。
  一个文件一个 CTest 用例，GLOB 自动注册（新增后重新 `cmake` 即可）。
- **标记**：每个回归 `TEST()` 上方写 `// REGRESSION: HUNT-R1-C1-01`，**一行一个**；
  回归用例**不使用** `// CONTRACT:` 标记——契约覆盖对账
  （`tools/check_contract_refs.py`）仍只统计 unit/integration，回归不参与契约行覆盖。
- **硬约束**：与单元/集成完全相同（gtest + 纯 C++98、仅伞头/模块聚合头、无平台/
  编译器分支、无自带 main、无恒真断言、确定性）；辅助 TU `<stem>_*.cpp` 自动链入。
- **与其它目录的区别**：unit/integration 从契约承诺出发、证明「应当成立」；
  negative 固化「不提供」项；regression 固化「曾经坏过、现已修好」的缺陷行为。
- **运行**：`ctest -L cxx14_regression`；默认构建 171 项 = 169 + 2 回归（1 infra smoke + 1 宏白名单回归），
  infra 构建 182 项 = 180 + 2 回归。新增回归用例后数量按 +N 同步增长。

## 契约标记与辅助 TU（新增约定）

- **契约标记**：每个覆盖 A/B 契约行的 `TEST()` 上方写标记，**一行一个**：
  ```cpp
  // CONTRACT: <契约文件stem>:<行号>     // 例：// CONTRACT: utility:17
  ```
  一个 TEST 可对应多行标记；`check_contract_refs.py` 用它做「契约行 ↔ 用例」对账
  （每条 A/B 行必须至少被一个标记覆盖，且标记必须指向真实存在的契约行）。
- **辅助 TU**：`<stem>_test.cpp` 同目录下以 `<stem>_` 开头、且不以 `_test.cpp` 结尾的
  `.cpp` 会被自动链接进该测试目标（用于跨 TU / ODR / -fno-rtti 类契约），不会单独
  注册 CTest；共享声明放同目录 `*.hpp`（以 `"unit/<module>/xxx.hpp"` 形式包含）。

## Sanitizer 构建（`CXX14_SANITIZER_SAFE`，默认 OFF）

部分测试 TU 替换全局 `operator new/delete`（分配失败注入 / 堆计数），与 ASan/TSan
的 C++ runtime（`asan_new_delete.o`、`libclang_rt.{a,t}san_cxx`）强符号重复，链接期
必然失败。`CXX14_SANITIZER_SAFE=ON` 只在**目标注册层**排除这些 TU（不编译、不进
CTest），**不改测试源码**：

```bash
cmake -S . -B build-asan -DCXX14_SANITIZER_SAFE=ON \
      -DCMAKE_CXX_FLAGS="-fsanitize=address -fno-omit-frame-pointer -g"
```

排除清单（固定 3 个）：`unit/algorithm/exception_fallback_test.cpp`、
`unit/move/rvalue_test.cpp`、`unit/smart_ptr/shared_ptr_test.cpp`。注册数由 171
降为 168（infra 门禁不受影响）；`fake_green_guard` 通过 `--exclude` 同步该清单，
不会把“被显式排除”误报成“源未登记”。默认 OFF 时行为与数量完全不变。

## MSVC `/W4 /WX` 严格档的测试侧边界（C4290，编译器配置层例外）

3 个测试辅助 TU（`unit/move/rvalue_test_allocation.cpp`、
`unit/algorithm/exception_fallback_test_allocation.cpp`、
`unit/smart_ptr/shared_ptr_test_allocation.cpp`）按 C++98 标准以
`void* operator new(std::size_t) throw(std::bad_alloc)` 形态替换全局分配器。
`throw(...)` 动态异常规范是 C++98 标准语义的一部分（GCC/Clang 严格 C++98 档
零告警）；MSVC 不实现该 C++98 特性，`/std:c++14 /W4` 下报 **C4290**（“忽略
C++ 异常规范”），`/WX` 升级为 **C2220** 导致构建失败。

这是 **B 类平台边界**（对比 C++98 语义，属于编译器未实现项），不是测试代码缺陷。
处理方式**只改编译器配置层**：`tests/CMakeLists.txt` 的 `cxx14_add_test_exe()` 在
MSVC 下给测试目标追加 `/wd4290`；测试源码保持单一口径，不加 `#if`/`#pragma`
平台分支（见上方硬约束 3）。其余告警在 MSVC `/W4 /WX` 下仍按错误处理，GCC/Clang
严格档旗标不因此变化；`/wd4290` 不改变任何测试语义（该规格在 MSVC 上本就被忽略）。
