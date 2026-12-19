# tests/ —— 测试规范（单元 / 集成 / 回归 / 负向 / C++14 标准模式）

本仓库对标 C++14 `std`，跨平台、跨编译器。测试分两类（**单元测试、集成测试**），
外加**回归测试目录**（防已修复缺陷回退）、**独立存放的负向用例目录**（不参与
单元/集成分类）与 **C++14 标准模式测试目录**（仅 type_traits 的标准版本分支，
见 `tests/cxx14/README.md`）。

```text
tests/
├── unit/<module>/<topic>_test.cpp    单元测试：一个模块的公开行为（gtest）
├── integration/<topic>_test.cpp      集成测试：跨模块组合行为（gtest）
├── regression/<module>/hunt_r*_<bugid>_test.cpp
│                                     回归测试：已修复 bug 的防回退用例（gtest）
├── cxx14/<module>/<module>_cxx14_<topic>_test.cpp
│                                     C++14 标准模式测试（gtest，仅 type_traits；
│                                     源文件级 -std=c++14，旧编译器自动不注册）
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
   提前 `return`）。**唯一例外**是 `tests/cxx14/`：以 C++14 标准模式编译（源文件级
   `-std=c++14`），因此允许 C++11/14 语言设施；但其源码仍遵守 1–6 与 R1–R8 全部
   纪律（标准档自检由 CMake 注入宏完成，测试源码不写探测宏/预处理分支）。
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
- 当前共 **354 条有效锚点**（2026-12 例外审计收口时为 321 条：423 → 321，删除 102 条 =
  88 条已被测试覆盖的 stale 条目 + 4 条无效果条目 + 9 条重复登记 + 1 条新增用例覆盖后删除；
  此后随 R1–R3 修复与覆盖率补测新增 33 条；另有 memory 的 `module-zero-executable-lines`
  模块级指令 1 条。逐条见 `docs/test-contract/*.coverage-exceptions`）。
  条数以 `python3 tools/coverage_report.py --build-dir <cov> --gate` 的输出为准，随代码/测试变化更新
  （2026-12-11 于 main `519a21bf` 用 `tools/coverage_report.py` 的例外加载器实测：354 条、锚点失效率 0）。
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
- C++14 标准模式：`tests/cxx14/<module>/<module>_cxx14_<topic>_test.cpp` → 目标
  `cxx14_test_cxx14_<module>_<...>`，标签
  `cxx14_public;cxx14_std14;cxx14_module_<module>`（`cxx14_public` 让覆盖率构建
  收进这些 TU；仅在 C++14 支持时注册，见 `tests/cxx14/README.md`）；
- 一个文件对应一个 CTest 用例（GLOB 自动注册：新增 `*_test.cpp` 后重新 `cmake` 即可）。

## 常用命令

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build -L cxx14_public          # 单元
ctest --test-dir build -L cxx14_integration     # 集成
ctest --test-dir build -L cxx14_regression      # 回归（防回退）
ctest --test-dir build -L cxx14_std14           # C++14 标准模式（仅支持的编译器）
ctest --test-dir build -L cxx14_infra           # 门禁（含负向用例）
# 并行验证口径（多机/高负载必用；见「时序敏感用例与验证口径」）：
ctest --test-dir build -j3 -LE cxx14_timing     # 默认并行（222 项，不含时序用例）
ctest --test-dir build -j1 -L cxx14_timing      # 时序用例单独串行（4 项）
python3 tools/test_purity.py --repo . --gate    # 本规范的自查门禁
```

> `ctest -L <label>` 在 CMake 2.8.12+ 上均可用（2.8.12 的 ctest 已支持
> `LABELS` 测试属性；顶层 CMakeLists 覆盖了兼容层里“旧 CMake 不设标签”的
> 旧实现）。老 CMake 用 `mkdir build && cd build && cmake ..` 时同样生效。

## 时序敏感用例与验证口径（标签 `cxx14_timing`）

**为什么分类**：以下用例内部依赖真实线程调度/睡眠/CPU 时钟（极值等待由另一
线程唤醒、1ms 级 sleep、CPU 忙等窗口检测）。`ctest -j3` 的机器负载会放大调度
延迟：旧版 `hunt_r2_d_01_test.cpp` 的手势「先创建通知线程、再让等待方取锁」在
通知方先抢到互斥量时会丢失唤醒（notify 发生在等待方进入 wait 之前），等待方以
`time_point::max()`（≈146 年）阻塞，整机 `ctest -j3` 偶发 299s TIMEOUT
（`TIMEOUT=300`）；`-j1` 单跑 3/3 通过（0.6s）。这是测试自身竞态，不是库缺陷
（同一手势换成已知正确的 `std::condition_variable` 同样偶发挂死；库侧同一等待在
确定性手势下 300/300 通过）。

这两个回归用例是本文件「回归测试」一节「确定性」纪律的**登记例外**：判据仍是
公开语义（`no_timeout`/`ready`/取得锁 + 有界耗时），确定性握手把线程调度依赖
收敛为「有界等待 + 有界兜底」，不再用 sleep 猜时序。其余回归用例仍必须完全
确定性、不依赖时钟/线程调度。

**标签清单**（`tests/CMakeLists.txt` 的 `CXX14_TIMING_SENSITIVE_TESTS`，按实测
sleep/clock/时间窗口断言确定；保留既有标签，仅追加 `cxx14_timing`）：

| 目标 | 时序依赖 |
|---|---|
| `cxx14_test_unit_concurrency_thread_test` | `this_thread::sleep_for/sleep_until` 正/负向路径（1ms 级） |
| `cxx14_test_integration_chrono_thread_test` | chrono + 线程 1/2/5ms 睡眠与 cv/future 等待链 |
| `cxx14_test_regression_concurrency_hunt_r2_d_01_test` | 极值截止时刻 wait/try_lock 由另一线程唤醒（146 年有效等待） |
| `cxx14_test_regression_concurrency_hunt_r2_d_02_test` | 极值相对量 future 等待 + CPU 忙等窗口检测 |

**确定性化做法**（`tests/support/timing_handshake.hpp`，不削弱被测语义）：

1. 等待方在独立工作线程中先发布「即将阻塞」状态（互斥量保护）；
2. 通知方确认该状态后才执行唤醒动作（`notify_all` / `set_value` / 放行持锁线程）；
3. 通知方在有界窗口内重复通知（CV 形态每 10ms，持续到完成或有界兜底），消除
   「确认 ⇄ 真正阻塞」的调度间隙；
4. 通知方用有界轮询兜底等待方返回（确认上限 5s，完成兜底 15s）：超界即判红，
   不再把进程挂到 ctest `TIMEOUT=300`；超界路径 detach 等待方并故意泄漏共享
   状态（等待方可能仍在使用，只在失败路径发生）。

**断言强度**：`wait_until(time_point::max())` / `wait_for(nanoseconds::max())`
仍断言「不会立即超时且能被 notify 唤醒」（`cv_status::no_timeout`（且仍持锁）/
`future_status::ready` / `try_lock` 成功），并断言 `0 < 耗时 < 2s`（future 形态
含 100ms 置值检测窗口，上限 5s）——区分「立即超时」（耗时≈0、状态错）与「146 年」
（完成兜底判红）两级缺陷，不是恒真弱断言。d_02 的 CPU 忙等检测保留：先探测
`std::clock()` 是否 CPU 时间（Windows 的 `clock()` 是墙钟 → 只做语义断言，平台
能力分档不写平台分支），可测时用 300ms 观察窗口、阈值取窗口一半（`CLOCKS_PER_SEC`）
——忙等缺陷 ≈ 占满窗口，正常阻塞 ≈ 0，两侧各留 2x 以上余量。

**验证口径**（多机/并行验证协议固化）：

```bash
cmake --build build -j3
ctest --test-dir build -j3 -LE cxx14_timing     # 默认并行：222/222
ctest --test-dir build -j1 -L cxx14_timing      # 时序用例串行：4/4
ctest --test-dir build                          # 全量计数不变：237/237
```

标签只改变**调度口径**，不改全量计数：默认构建 `ctest -N` 为 **237**
（233 + 4 个时序用例也在其中），INFRA 构建为 **249**（237 + 12 门禁）。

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
- **运行**：`ctest -L cxx14_regression`；回归用例与单元/集成/门禁一起计数。
  当前默认构建 **237 项** = 228（单元 170 + 集成 17 + 回归 41）+ 9 个 C++14
  标准模式 TU（编译器支持 C++14 时；不支持则回落 228）；infra 构建
  **249 项** = 237 + 12 个门禁用例（负向/布局/include/purity/契约引用/反假绿/
  平台/分层/标准库依赖/安装导出/tools 审计/API 清单）。新增回归/C++14 标准模式用例后数量按 +N 同步增长。
  （2026-12-14 实测：单元 170 / 集成 17 / 回归 41 / C++14 标准模式 9 个 TU，
  默认 `ctest` 237/237、infra `ctest` 249/249 全绿。）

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

## C++14 标准模式测试（`tests/cxx14/`）

- **用途**：本库主体是纯 C++98 实现，unit/integration/regression 都在 C++98 单一口径
  验证；`type_traits` 模块额外实现**标准版本分支**（platform 层
  `#if __cplusplus >= 201103L`；旧 MSVC 配合 `_MSVC_LANG`），只有在 **C++14 标准模式**
  下才与 `std` 精确一致。`tests/cxx14/` 专门承载这类以 `-std=c++14`
  编译、用 `static_assert` 与 `std` 对拍的测试；当前覆盖 A1（右值引用形态）、
  A2（char16_t/char32_t）、A3（析构族）、A4（move 族）、B5（integral_constant
  constexpr）与既有精确项（composite_property / transform_other / infra），共 **8 个 TU**
  （5 个 A1–A4/B5 专项 + 3 个既有/基础项），清单见 `tests/cxx14/README.md`。
- **编译标准**：`tests/CMakeLists.txt` 在**源文件级**追加
  `COMPILE_FLAGS "-std=c++14"`，排在全局 `-std=c++98` 之后（实测 GCC/Clang 覆盖成功），
  严格告警旗标保持不变；MSVC 无 `-std` 旗标（顶层 `/std:c++14` 或默认 C++14 模式）。
- **注册开关**：`CXX14_ENABLE_CXX14_TESTS`（`AUTO` 默认 / `ON` / `OFF`）。`AUTO` 用
  `check_cxx_source_compiles` 真编译探测，不支持 C++14 标准模式的旧编译器
  （CentOS6 g++ 4.4 / clang 3.4 等）**自动不注册**，默认构建与 ctest 保持基线全绿；
  注册结果写入构建目录内部 cache `CXX14_STD14_TESTS_ENABLED`，供反假绿门禁做
  **条件对账**。
- **精确路径能力探针**：configure 期 include 公开聚合头真编译探测 A3/A4 所需的
  编译器内建路径，注入 `CXX14_TEST_TT_A3_EXACT` / `_A4_MOVE_EXACT` /
  `_A4_NOTHROW_EXACT`（0/1）；测试用常量表达式分档，1 时与 `std` 逐值对拍、
  0 时按契约边界降级（不硬编码近似值，不写 `#if` 分支）。
- **标签**：`cxx14_public;cxx14_std14;cxx14_module_<module>`。
- **与其它目录的区别**：unit/integration/regression 从 C++98 语义出发；本目录只验证
  C++14 标准模式下的标准版本分支行为，不重复 C++98 口径、不参与契约行覆盖统计。
- 完整规范（探测矩阵、标准档自检、待补 A1–A4/B5 对拍清单）见
  `tests/cxx14/README.md`。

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
`unit/move/rvalue_test.cpp`、`unit/smart_ptr/shared_ptr_test.cpp`。注册数按清单
减少 3 项（当前默认构建 226 → 223；infra 门禁不受影响）；`fake_green_guard` 通过 `--exclude` 同步该清单，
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

## Clang `-Wc++11-long-long` 严格档的测试侧边界（LLP64，编译器配置层例外）

`cstdint` 公开面的测试（`unit/cxx14/cstdint_test.cpp` +
`cstdint_test_host_first.cpp`/`cstdint_test_lib_first.cpp` 辅助 TU、
`unit/cxx14/umbrella_export_test.cpp` 的 MIN/MAX 段、
`regression/cxx14/hunt_ex_b13_test.cpp`）**必须直接展开 C99 定宽 64 位宏**来
验证宏值/类型语义（`UINTPTR_MAX`/`INTPTR_MIN/MAX`/`SIZE_MAX`/
`PTRDIFF_MIN/MAX`/`INT64_MAX`/`UINT64_MAX`/`INTMAX_MAX`/`UINTMAX_MAX` 等）。

在 **LLP64** 目标（win11 `x86_64-w64-windows-gnu`：`long` 32 位、`long long`
64 位，`int64_t`/`uintptr_t`/`size_t`/`ptrdiff_t` 都是 `long long`）上，这些
宏展开必然带 `LL`/`ULL` 记号；clang 在 `-std=c++98 -pedantic-errors -Werror`
严格档下报 **`-Wc++11-long-long`**（“'long long' is a C++11 extension”）并
升级为错误。Linux LP64 / macOS（arm64、LP64）上同宏是 `L`/`UL`，故不触发。

这是测试侧 C99 64 位宏在 C++98 严格档下的**固有语言扩展**（库实现本身不含
`long long` 拼写、0 告警），不是测试缺陷。处理方式**只改编译器配置层**：
`tests/CMakeLists.txt` 的 `cxx14_add_test_exe()` 中，当
`CMAKE_CXX_COMPILER_ID MATCHES "Clang"` 且 `rel` 属于上述「刻意验证 C99 64 位
宏」的 cxx14 测试目标时，给该**测试目标**追加 `-Wno-c++11-long-long`（与 MSVC
`/wd4290` 同级的窄范围先例）；测试源码保持单一口径、不加 `#if`/`#pragma`
平台分支，库代码不引入平台分支，其余告警不受影响。

> 注意：GCC 的同一告警名是 `-Wlong-long`（GCC + mingw 交叉编译才会遇到；
> 当前五机矩阵无 GCC-mingw 机，若未来加入需在**同一处分**按编译器族扩展）。

## 类类型 trait 能力探针与旧编译器精确性边界（`CXX14_TEST_TT_TRAIT_EXACT`）

C++98 档在缺少 `__is_constructible`/`__is_assignable` 等内建、且访问控制违规
不走 SFINAE 的老编译器（GCC 4.4–4.9、Clang 3.x）上，类类型的构造/赋值/默认构造/
布局等 trait 只能走近似路径（契约 `docs/test-contract/type_traits.md` §7 的
B 类边界；如私有拷贝构造被 `is_copy_constructible` 误判为 `true`、非聚合默认
构造被 `is_default_constructible` 误判为 `false`、显式/多参构造被
`is_constructible` 误判为 `false`）。这些近似不是 1.1.x 新引入的缺陷，但
1.1.1–1.1.4 新增的单元测试对类类型 trait 做了精确值断言，在旧编译器上会出现
成片假红。

处理口径（**测试侧**，不改库语义、不把近似值硬编码成期望）：

- `tests/CMakeLists.txt` 在 configure 期用**当前编译器**真编译探测一组已知真值的
  类类型 trait 断言（私有拷贝/私有赋值/私有转换、显式构造、多参构造、非聚合
  默认构造、标准布局；结果缓存 `CXX14_TEST_TT_TRAIT_EXACT_CAP`），再把
  `-DCXX14_TEST_TT_TRAIT_EXACT=0/1` 注入全部测试目标（与 A3/A4 能力探针同机制，
  不写编译器名/版本号分支）。
- `tests/support/cxx14_trait_exact.hpp` 提供三个宏：
  - `CXX14_EXPECT_TRAIT_TRUE(expr)` / `CXX14_EXPECT_TRAIT_FALSE(expr)`：
    精确档（1）等价于 `EXPECT_TRUE/FALSE`；近似档（0）跳过断言；
  - `CXX14_TT_EXACT_OR(expr)`：精确档取 `expr`，近似档恒为 `true`（用于
    `static_check` 等编译期断言）。
- 旧编译器上的近似行为仍由 `tests/regression/` 的 C++98 回归用例锁定；现代编译器
  （精确档）断言逐值不放宽。`tests/cxx14/`（C++14 标准模式）不受影响（旧编译器
  不注册）。
- 新增/修改单元测试时，凡是对**类类型**的构造/赋值/转换/默认构造/布局/nothrow
  族 trait 做精确值断言，应使用上述宏；内建标量类型/基础 relation（如
  `is_same`、`is_integral`）仍用普通 `EXPECT_*`。
- 档位以各机 configure 日志 `CXX14_TEST_TT_TRAIT_EXACT=` 为准：CentOS6
  g++ 4.4.7/clang 3.4.2 实测为 `0`；现代编译器（本机 GCC 13/Clang 18 等）为 `1`。

另：GCC 4.4/4.5 在 `-O2` 下把 `std::list` 节点指针强转与本库算法内联后误报
strict-aliasing（1.1.4 新增 `unit/algorithm/const_cv_test.cpp` 的
`HostStdConstIteratorInterop` 用例，GCC 4.4.7 实测编译失败）；`tests/CMakeLists.txt`
仅对 GNU < 4.6 的**测试目标**追加 `-fno-strict-aliasing`（与 MSVC `/wd4290`、
Clang `-Wno-c++11-long-long` 同级的编译器配置层边界），库源码不改、其它告警不放宽。

## Clang 16+ `-Wdeprecated-copy-with-user-provided-copy` 的测试侧边界（编译器配置层例外）

`bind` 等 C++98 档以「私有未定义拷贝赋值 + 隐式拷贝构造」近似 C++11 `=delete`
（1.1.3 登记的特殊成员近似形态）。Clang 16+（实测 AppleClang 17、Ubuntu Clang 21、
pad Clang 18、win11 Clang 23）在 `-Werror` 下对隐式拷贝构造定义报
`-Wdeprecated-copy-with-user-provided-copy`；由 `tests/cxx14/functional/
functional_noexcept_test.cpp` 的 `bind` 返回值使用触发（`bind.hpp` 的 `_Bind`）。
这是 C++98 近似 C++11 语义的编译器告警，不是库缺陷；处理方式只改编译器配置层：
`tests/CMakeLists.txt` 的 `cxx14_add_test_exe()` 对 Clang ≥ 16 的**测试目标**追加
`-Wno-deprecated-copy-with-user-provided-copy`；Clang 3.4/3.8 旧机不追加；库源码
与测试源码不写编译器分支，其它告警不受影响。
