# main@0d52628c win11 MSVC 补验报告

> 基线：本地 main **`0d52628c`**（提交说明 `docs(verify): 九机报告配置列改为 Debug/O1/O2/O3`；
> C++ 代码树与 **`9e06f512`** 完全一致 —— `git diff 9e06f512..0d52628c -- include src tests CMakeLists.txt cmake third_party` 为空）。
> 版本号（`include/cxx14/version.hpp` 单一事实源）：**1.0.8**。
> 验证机：**win11**（Windows 11 Pro，x86_64）。验证日期：2026-12-16。
> 任务：team task-50 —— 在 win11 补 **MSVC** 验证（此前九机报告 Windows 行只覆盖 MSYS2 GCC/Clang）。
> 矩阵阶段只验证、不修改代码/测试/契约；修复后轻量复验按 lead 指定同步 `1345001f` 的测试/契约两个文件（见 §6.6）。
> 不跑门禁；只使用 win11 桌面 tmp；指令严格串行、每指令 ≤ 6 核。

---

## 1. 结论摘要

| 项 | 结果 |
|---|---|
| 源码同步 | **PASS**：8383 个常规文件 sha256 **8383/8383** 与本地 `git archive HEAD` 清单一致 |
| 8 配置 configure | **8/8 rc=0**（每配置注册 **247** 项测试） |
| 8 配置 build（`/W4 /WX` 严格档） | **0/8 PASS；8/8 FAIL**（同一处测试代码告警被 `/WX` 升级为错误，8 配置同型） |
| 8 配置 ctest | **0/8 执行**（build 未完成，无可执行文件；不计 PASS） |
| 初始失败根因 | `tests/unit/chrono/duration_test.cpp:445` 的 `converted %= operand;`（`operand` 为 `double`，实参转换到 `const int`）：**warning C4244** → **error C2220**（`/WX`） |
| 诊断补证（`-k 0`） | 两架构各全量继续编译：**唯一失败**就是该 TU，其余 **486/487** 步全部成功；除该告警外 **0 个其它 MSVC 编译诊断** |
| 诊断补证（ctest） | x64/x86-Debug 在 `-k 0` 后全量 ctest：**246/247 PASS**，唯一 FAIL 是缺 exe 的 `duration_test`（Not Run） |
| 修复 | main **`1345001f`**（`converted %= static_cast<int>(operand)`，只改测试+契约文档，**库 `include/`/`src/` 未变**） |
| 修复后全量复验（`1345001f`） | **6/8 PASS**：8 配置全量 `cmake --build -j6` + 全量 `ctest -j6`，**1974/1976 测试通过**（2 failed / 0 skipped / 0 timeout），0 warning / 0 error（见 §6.7） |
| 本轮代码/配置改动 | **无**（验证本身不改代码；失败不修、不单点重跑） |

**判定：**
1. **初始严格全量矩阵（main `0d52628c`）：0/8 PASS（8/8 build FAIL）。** 阻塞点唯一、可复现（1 处测试源码告警），
   不是 configure/工具链/测试基础设施问题；诊断性 `-k 0` 全量编译与诊断性 ctest 证明除该告警外 MSVC 侧无其它问题
   （246/247 测试可运行并全部通过）。
2. **修复 `1345001f` 后完成全量复验：6/8 配置 PASS，1974/1976 测试通过，2 failed / 0 skipped / 0 timeout，0 warning / 0 error**（沿用现有 8 个 build 目录，逐配置全量 `cmake --build -j6` + 全量 `ctest -j6`，见 §6.7）；2 failed 均为 x86 的 `/O2`、`/Ox` 配置中 `cxx14_test_unit_algorithm_hunt_round2_edges_test` 以 `0xC0000374`（堆损坏）崩溃。
3. 基线与 1.0.5 时记录的 MSVC 额外记录（同一 `duration_test.cpp(445)` 的 C4244）一致，说明该 MSVC 阻塞在 1.0.5→1.0.8 之间一直未消除，
   现已由 `1345001f` 修复。

---

## 2. 机器与工具链

| 项 | 值 |
|---|---|
| 操作系统 | Microsoft Windows 11 Pro，版本 `10.0.26300`，Build `26300`，OSArchitecture x86_64 |
| CPU | Intel(R) Core(TM) Ultra 7 265K（20 物理核 / 20 逻辑处理器） |
| 内存 | 33,664,225,280 字节（约 32 GiB） |
| 磁盘 | C: 953G，验证前剩余 156G（仅使用 `C:/Users/wpx/Desktop/tmp`） |
| Visual Studio | **Visual Studio 2026 18.11.2**，安装目录 `D:\Program Files\Microsoft Visual Studio` |
| MSVC 工具集 | `14.51.36231`（`VC\Tools\MSVC\14.51.36231`） |
| cl（x64） | `Microsoft (R) C/C++ Optimizing Compiler Version 19.51.36260 for x64` |
| cl（x86） | `Microsoft (R) C/C++ Optimizing Compiler Version 19.51.36260 for x86` |
| Windows SDK | `10.0.26100.0`（`C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0`） |
| 环境脚本 | `D:\Program Files\Microsoft Visual Studio\VC\Auxiliary\Build\vcvars64.bat` / `vcvars32.bat`（每配置在 cmd 子进程内显式调用；不改系统设置） |
| CMake | **4.5.1**（MSYS2 `/mingw64/bin/cmake.exe`，`cmd` 内解析为 `D:\Program Files\msys2\mingw64\bin\cmake.exe`） |
| 生成器 | **Ninja 1.13.2**（MSYS2） |
| CTest | 4.5.1（MSYS2） |
| 源码路径 | `C:/Users/wpx/Desktop/tmp/cxx14-main-0d52628c-msvc/repo` |
| 构建路径 | `C:/Users/wpx/Desktop/tmp/cxx14-main-0d52628c-msvc/build/<arch>-<opt>` |
| 日志路径 | `C:/Users/wpx/Desktop/tmp/cxx14-main-0d52628c-msvc/logs` |

> 注：win11 的 sshd 默认 shell 是 `cmd.exe`；本次所有 `vcvars*.bat` 均在 ssh 会话中启动的 **cmd 子进程内**调用，
> 环境变量只影响该子进程及其 build/ctest 子进程，未修改系统/用户环境设置。

---

## 3. 源码同步与身份核对

同步方式：本地 worktree `cxx14-worktrees/108-msvc-win11`（HEAD=`0d52628c`，工作区干净）执行
`git archive --format=tar HEAD` → `tar -czf` → `ssh` 管道上传到 win11 桌面 tmp → MSYS2 `tar` 解包。
`git archive` 只含提交树，天然排除 `.git`、`build*`、`data` 等未跟踪目录。

| 校验项 | 结果 |
|---|---|
| 基线提交（本地） | `0d52628cf4c284544dc9f14ce7066a2aa6434acc` |
| 同步包 sha256 | `9c2db589408ada5a0179af4cc27ceb0fd708647308a69abae8fd082e06d0ce36`（本地=远端） |
| 文件清单 sha256 | `a68742c1db69c3a0ddb3df3c89b0c4212d0e948c0cbf6303c45c5d51bfb8c4f0`（本地=远端） |
| 清单逐文件校验 | **8383/8383 OK**（`sha256sum -c`，0 FAILED） |
| 远端常规文件数 | 8383（另有 git 树中 2 个符号链接：`third_party/gcc-6.4/include/6.4.0`、`.../aarch64-linux-gnu/c++/6.4.0`，Windows 解包时物化为真实目录副本（`Get-Item` 的 `LinkType` 为空，非 junction/reparse），不参与 sha 清单，也不参与构建/测试） |

关键文件双端 sha256 对照：

| 文件 | sha256 |
|---|---|
| `include/cxx14/version.hpp` | `59dc7b38a122a242842e497f3840452ca7c0e6263e7976c54719e98badebe4d5` |
| `CMakeLists.txt` | `414acbea3567e0c7e8b2ca66929d93cb48938eaf036fce4ab174f765d8c51c90` |
| `tests/CMakeLists.txt` | `f59f5e65e74ecd36e2671736ce81255690481371db754c1af94dc3c5c300ecb1` |
| `cmake/cxx14_cmake_compat.cmake` | `9647087d6b34f7506aa2bdacb8f3f33f0f71d32ebf30758ae6d2f4e8dcf47db6` |
| `src/libs.cpp` | `b02447bddd0bc2f0fc9abeda600c5e24fae94a16c399d91f8212c499466b93d5` |
| `include/cxx14/cxx14.hpp` | `c078c0f22db793c110b9c7c5e1fe99a6da6cbbc6a7ec3a8762df4e02d2d4585c` |

`version.hpp` 版本三元组：`CXX14_VERSION_MAJOR 1` / `MINOR 0` / `PATCH 8` / `STRING "1.0.8"`。

---

## 4. 验证口径（8 配置矩阵）

- **架构 × 优化 = 8 配置**：`x64-Debug`、`x64-O1`、`x64-O2`、`x64-Ox`、`x86-Debug`、`x86-O1`、`x86-O2`、`x86-Ox`。
  - x64 配置调用 `vcvars64.bat`；x86 配置调用 `vcvars32.bat`。
  - `Debug` = `/Od /Zi`；`O1` = `/O1`；`O2` = `/O2`；`Ox` = `/Ox`。
- **严格旗标**（注入 `CMAKE_CXX_FLAGS`）：`/std:c++14 /utf-8 /EHsc /W4 /WX <优化旗标>`；
  `CMAKE_C_FLAGS`（C 编译器，本仓无 C 源参与构建）为 `/utf-8 /W4 /WX <优化旗标>`。
- **`CMAKE_BUILD_TYPE=` 空**（单配置 Ninja，优化档只由显式旗标决定）。
- CMake 只用于生成：`cmake -S repo -B build/<cfg> -G Ninja -DCMAKE_BUILD_TYPE= -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl -DCMAKE_C_FLAGS=... -DCMAKE_CXX_FLAGS=...`。
- 每配置严格串行：`configure` → `cmake --build <build> -j6` → `ctest --test-dir <build> -N` → `ctest --test-dir <build> -j6 --output-on-failure --timeout 600`（**全量 ctest**）。
- 每指令最多 6 核（build/ctest 均 `-j6`），8 个配置之间严格串行，无并行构建/测试。
- 项目自身在 MSVC 下的既有口径（不是本轮新增）：顶层 CMakeLists 对 MSVC 追加 `/utf-8 /EHsc /std:c++14`；
  `tests/CMakeLists.txt` 对测试目标追加 `/wd4290`（C++98 动态异常规范在 `/std:c++14` 下的 C4290 平台边界）。
  实际编译命令行示例（x64-Debug，`duration_test.cpp`）：
  `/std:c++14 /utf-8 /EHsc /W4 /WX /Od /Zi /utf-8 /EHsc /std:c++14 /wd4290 /utf-8 ...`。
- 不跑门禁（INFRA/coverage/api 等），不跑 sanitizer；只跑 C++ ctest。

---

## 5. 结果总表

| 配置 | 架构/优化旗标 | cl 版本(首个) | configure | 注册测试 | build | ctest | warning | error | 结果 |
|---|---|---|---|---|---:|---|---|---|---|
| `x64-Debug` | x64 / `/Od /Zi` | 19.51.36260 x64 | rc=0（154s） | 247 | **rc=2 FAIL**（11s） | 未执行 | 1 | 1 | **FAIL_BUILD** |
| `x64-O1` | x64 / `/O1` | 19.51.36260 x64 | rc=0（150s） | 247 | **rc=2 FAIL**（16s） | 未执行 | 1 | 1 | **FAIL_BUILD**（重跑） |
| `x64-O2` | x64 / `/O2` | 19.51.36260 x64 | rc=0（145s） | 247 | **rc=2 FAIL**（14s） | 未执行 | 1 | 1 | **FAIL_BUILD** |
| `x64-Ox` | x64 / `/Ox` | 19.51.36260 x64 | rc=0（144s） | 247 | **rc=2 FAIL**（15s） | 未执行 | 1 | 1 | **FAIL_BUILD** |
| `x86-Debug` | x86 / `/Od /Zi` | 19.51.36260 x86 | rc=0（149s） | 247 | **rc=2 FAIL**（11s） | 未执行 | 1 | 1 | **FAIL_BUILD** |
| `x86-O1` | x86 / `/O1` | 19.51.36260 x86 | rc=0（145s） | 247 | **rc=2 FAIL**（11s） | 未执行 | 1 | 1 | **FAIL_BUILD** |
| `x86-O2` | x86 / `/O2` | 19.51.36260 x86 | rc=0（144s） | 247 | **rc=2 FAIL**（12s） | 未执行 | 1 | 1 | **FAIL_BUILD** |
| `x86-Ox` | x86 / `/Ox` | 19.51.36260 x86 | rc=0（145s） | 247 | **rc=2 FAIL**（13s） | 未执行 | 1 | 1 | **FAIL_BUILD** |

> 汇总：**configure 8/8 rc=0；build 0/8 PASS（8/8 rc=2）；ctest 0/8 执行**。
> 每个配置的 build 只有 **1 warning + 1 error**，且均来自同一文件同一行（§6.2）。
> `x64-O1` 首次运行因 ssh 会话结束瞬间启动 cmake 失败（`0xC0000142` DLL 初始化失败，非编译问题），
> 作为**执行环境瞬态**在矩阵结束后单独重跑，结果见该行与 §9。

---

## 6. 失败明细

### 6.1 configure（8/8 通过）

每个配置 configure 均 `rc=0`，注册 **247** 项测试（单元 176 + 集成 17 + 回归 41 + C++14 标准模式 13），
configure 期 C++14 标准模式精确性探针 `A3=1 A4_move=1 A4_nothrow=1`，MSVC 下 C++14 标准模式 13 TU 正常启用。

### 6.2 build（0/8 通过，同一处失败）

8/8 配置的 build 均在**同一个测试翻译单元**上失败（`rc=2`，Ninja 默认 `-k1` 遇错停止；每次约 40~50/535 步后被中止）。
唯一诊断（原文为 GBK 中文，此处转 UTF-8；路径前缀 `C:\Users\wpx\Desktop\tmp\cxx14-main-0d52628c-msvc\repo\`）：

```text
C:\...\repo\tests\unit\chrono\duration_test.cpp(445): error C2220: 以下警告被视为错误
C:\...\repo\tests\unit\chrono\duration_test.cpp(445): warning C4244: “参数”: 从“double”转换到“const int”，可能丢失数据
```

英文语义：`error C2220: warning treated as error`；`warning C4244: 'argument': conversion from 'double' to 'const int', possible loss of data`。

对应源码（`tests/unit/chrono/duration_test.cpp`，`TEST(ChronoDuration, ModAssignRepBoundary)`）：

```cpp
  // 整型 rep 的 %=(rep) 实参按 rep 做隐式转换（与 GCC 6.4 的
  // `operator%=(const rep&)` 一致）：10 % int(3.7) == 1。
  // 用 double 变量而非字面量，避免 Clang -Wliteral-conversion 在 -Werror 下误报。
  duration<int> converted(10);
  double operand = 3.7;
  converted %= operand;              // ← 第 445 行：double 实参隐式转换到 const int
  EXPECT_EQ(1, converted.count());
```

**根因**：C++14 的 `duration<int>::operator%=(const rep&)`（`rep = int`）要求 `double` 实参隐式转换到 `int`；
MSVC `/W4` 对该隐式窄化实参报 **C4244**；本矩阵按任务要求使用严格 `/WX`，警告被升为 **C2220** 错误。
项目在 MSVC 下只对测试目标定点关闭了 **C4290**（C++98 动态异常规范，见 `tests/CMakeLists.txt`），
**没有**关闭 C4244；该行在 GCC/Clang 严格档下不告警（九机报告全绿），因此此前只有 MSVC 会暴露。

- 8 个配置的 build 日志中 `warning C`/`error C` 计数均为 **1/1**，无其它 MSVC 诊断；
  x64/x86、Debug/O1/O2/Ox 之间表现一致（与优化档无关）。
- 编译命令（x64-Debug 摘录）：`cl.exe /nologo /TP -I...repo\tests -I...repo\include -external:I...googletest ... /std:c++14 /utf-8 /EHsc /W4 /WX /Od /Zi /utf-8 /EHsc /std:c++14 /wd4290 /utf-8 /showIncludes ... -c ...duration_test.cpp`。
- 失败不修：本轮未修改该测试源码，也未加 `/wd4244` 或其它抑制（按任务「失败不修」口径）。

### 6.3 ctest

每配置在 build 之后执行了 `ctest -N`：8/8 均列出 **247** 项测试
（单元 176 + 集成 17 + 回归 41 + C++14 标准模式 13），说明测试注册正常。
但由于 build 未完成，测试可执行文件缺失，`ctest -N` 的前几行即报
`Could not find executable ...`；因此**没有执行 `ctest -j6` 全量运行**（ctest_rc 以 255 哨兵记录，不计 PASS）。
**本轮 8 配置的 ctest 通过数 = 0，不存在「SKIP 当 PASS」的记录。**

失败路径与测试无关；若修复 §6.2 唯一编译错误，则需重跑矩阵才能取得 ctest 结果。

### 6.4 诊断性全量编译（`-k 0`，非矩阵口径）

为区分「唯一告警」与「其它 MSVC 兼容性问题」，在矩阵结束后对两个 Debug 配置做了**诊断性全量编译**
（`cmake --build <build> -j6 -- -k 0`，即在矩阵中已失败的同一 build 目录上继续编译剩余目标；不属于矩阵 PASS 口径，
也不修改任何源码）：`x64-Debug`（16:47:53→16:51:18，约 205s）、`x86-Debug`（16:51:18→16:54:47，约 209s）。

结果：两个架构都**只**有 `duration_test.cpp` 这 1 个 TU 失败，其余全部目标（剩余 **486/487** 步，含链接所有测试可执行文件）**全部成功编译链接**。

| 诊断项（x64-Debug / x86-Debug） | 结果 |
|---|---|
| 编译诊断总数 | warning **1** / error **1**（两者各 1，均为 `duration_test.cpp(445)` 的 C4244→C2220） |
| 其它 C 告警/错误 | **0** |
| 完成度 | 486/487 步成功（唯一未完成的 `duration_test.cpp.obj` → 其 exe 未链接） |
| 日志 | `logs/x64-Debug-diagbuild.log`、`logs/x86-Debug-diagbuild.log`（含完整 cl 诊断；GBK 原文转 UTF-8 后一致） |

即：**MSVC 严格档 `/W4 /WX` 下的唯一编译阻塞点就是该测试文件的一行 double→int 隐式转换**，
不存在其它 MSVC 编译兼容性问题。

### 6.5 诊断性 ctest（`-k 0` 之后，非矩阵口径）

在 §6.4 诊断性全量编译之后（两架构除 `duration_test.exe` 外全部测试可执行文件已生成），
对 `x64-Debug`、`x86-Debug` 各跑一次全量 `ctest -j6 --output-on-failure --timeout 600`，
用于探明「若只剩该编译阻塞，其余测试是否通过」：

| 配置 | ctest 结果 | 说明 |
|---|---|---|
| x64-Debug | **246/247 PASS**；1 FAIL(Not Run) | 唯一失败 `cxx14_test_unit_chrono_duration_test`：`Unable to find executable`（该 exe 因 §6.2 未链接）；`99% tests passed, 1 tests failed out of 247`，Total Test time 52.55s |
| x86-Debug | **246/247 PASS**；1 FAIL(Not Run) | 同上，`99% tests passed, 1 tests failed out of 247` |

除该缺失可执行文件外，两架构其余 246 项测试（含 4 个时序用例、13 个 C++14 标准模式用例）全部通过，
无其它 MSVC 运行期问题。诊断日志：`logs/x64-Debug-diagctest.log`、`logs/x86-Debug-diagctest.log`。
**该结果仅作诊断补证，不计入 §5 矩阵 PASS 计数**（矩阵口径 ctest 未执行）。

### 6.6 修复后轻量复验（历史口径；已被 §6.7 全量复验取代）

上游 main 在 2026-12-16 16:58:59 提交 **`1345001f`**（`test(chrono): 消除 MSVC C4244 的 %=(rep) 测试告警`）：

```diff
-  converted %= operand;                 // 第 445 行（0d52628c 时）
+  converted %= static_cast<int>(operand);   // 修复后（行号变为 444）
```

该提交只改 `tests/unit/chrono/duration_test.cpp` 与 `docs/test-contract/chrono.md`（契约锚点说明），
**库 `include/`、`src/` 未变**。按 lead 指定的**轻量复验**（不重建全部 8 配置）：

1. 将 `1345001f` 的 `tests/unit/chrono/duration_test.cpp`（sha256 `5de00f68…`）与
   `docs/test-contract/chrono.md`（sha256 `527281a1…`）同步到远端同一 repo（sha256 双端一致）；
2. 对**已存在的 8 个 build 目录**分别执行
   `cmake --build build/<cfg> --target cxx14_test_unit_chrono_duration_test -j6`，
   然后 `ctest --test-dir build/<cfg> -R cxx14_test_unit_chrono_duration_test --output-on-failure`；
3. 不重新 configure、不重建其它目标、不改任何源码。

| 配置 | vcvars | 目标重建 | `ctest -R` | 编译 warning/error | 结果 |
|---|---|---|---:|---|---|
| `x64-Debug` | rc=0 | rc=0（`[1/2]` 编译 + `[2/2]` 链接） | **1/1 Passed**（1.26s） | 0/0 | **PASS** |
| `x64-O1` | rc=0 | rc=0（同上） | **1/1 Passed**（1.24s） | 0/0 | **PASS** |
| `x64-O2` | rc=0 | rc=0（同上） | **1/1 Passed**（1.24s） | 0/0 | **PASS** |
| `x64-Ox` | rc=0 | rc=0（同上） | **1/1 Passed**（1.25s） | 0/0 | **PASS** |
| `x86-Debug` | rc=0 | rc=0（同上） | **1/1 Passed**（1.26s） | 0/0 | **PASS** |
| `x86-O1` | rc=0 | rc=0（同上） | **1/1 Passed**（1.25s） | 0/0 | **PASS** |
| `x86-O2` | rc=0 | rc=0（同上） | **1/1 Passed**（1.25s） | 0/0 | **PASS** |
| `x86-Ox` | rc=0 | rc=0（同上） | **1/1 Passed**（1.32s） | 0/0 | **PASS** |
| **汇总** | **8/8** | **8/8** | **8/8（`100% tests passed out of 1`）** | **0/0** | **8/8 PASS** |

- 每配置重建只有 2 步：重新编译 `duration_test.cpp.obj` + 链接 `cxx14_test_unit_chrono_duration_test.exe`；
  `ctest -R cxx14_test_unit_chrono_duration_test` 8/8 输出 `100% tests passed out of 1`（1.24~1.32s）。
- `x64-O1` 使用其重跑后的有效 build 目录（configure rc=0），目标重建与 ctest 均 PASS。
- 轻量复验耗时约 66s/配置（主要消耗在 `vcvars*.bat` 启动），8 配置严格串行、`-j6`。
- 原始记录：`lightweight-reverify.tsv`（sha256 `65fc8d7b…`）、`logs/<cfg>-reverify-{vcvars,build,ctest,cmdout}.log`。
- 口径说明：这是按 lead 指定的**轻量复验**，只证明「原阻塞目标在修复后可编译并通过运行」；
  **未做** 8 配置全量重建、未重新执行记分矩阵 —— 记分矩阵结果仍以 §5 的初始 8/8 FAIL_BUILD 为准，
  §6.6 的 8/8 PASS 不冒充全量矩阵 PASS。

### 6.7 修复后全量复验（8 配置全量 build + 全量 ctest；最终结论）

按 lead 追加要求（main 已含 **`1345001f`** 修复），在**现有 8 个 build 目录**上做全量复验（不重新 configure）：

- 源码：远端 repo 已含 `1345001f` 的 `tests/unit/chrono/duration_test.cpp`（sha256 `5de00f68…`）；
- 逐配置串行执行：`cmake --build build/<cfg> -j6`（完整构建）→
  `ctest --test-dir build/<cfg> -j6 --output-on-failure --timeout 600`（全量 **247** 项，含 4 个时序用例与 13 个 C++14 标准模式用例）；
- 严格串行、只 win11 桌面 tmp、不跑门禁、不改代码；每指令 `-j6`（≤6 核）。

每配置结果（`full-matrix.tsv`）：

| 配置 | 架构 | vcvars | build | warning/error | ctest 通过/失败/超时/未运行/跳过 | ctest 耗时 | ctest rc | 结果 |
|---|---|---|---|---|---|---|---|---|
| `x64-Debug` | x64 | rc=0 | **rc=0**（1s） | 0 / 0 | 247 / 0 / 0 / 0 / 0 | 56s | rc=0 | **PASS** |
| `x64-O1` | x64 | rc=0 | **rc=0**（177s） | 0 / 0 | 247 / 0 / 0 / 0 / 0 | 56s | rc=0 | **PASS** |
| `x64-O2` | x64 | rc=0 | **rc=0**（184s） | 0 / 0 | 247 / 0 / 0 / 0 / 0 | 56s | rc=0 | **PASS** |
| `x64-Ox` | x64 | rc=0 | **rc=0**（189s） | 0 / 0 | 247 / 0 / 0 / 0 / 0 | 55s | rc=0 | **PASS** |
| `x86-Debug` | x86 | rc=0 | **rc=0**（1s） | 0 / 0 | 247 / 0 / 0 / 0 / 0 | 56s | rc=0 | **PASS** |
| `x86-O1` | x86 | rc=0 | **rc=0**（160s） | 0 / 0 | 247 / 0 / 0 / 0 / 0 | 56s | rc=0 | **PASS** |
| `x86-O2` | x86 | rc=0 | **rc=0**（166s） | 0 / 0 | 246 / 1 / 0 / 0 / 0 | 56s | rc=8 | **FAIL_CTEST** |
| `x86-Ox` | x86 | rc=0 | **rc=0**（166s） | 0 / 0 | 246 / 1 / 0 / 0 / 0 | 57s | rc=8 | **FAIL_CTEST** |

**全量汇总：6/8 配置 PASS；测试合计 1974/1976 通过，2 failed、0 timeout、0 notrun、0 skipped；编译告警/错误合计 0/0（`/WX` 下 build rc=0 即无告警）。** **注意：存在非 PASS 配置，详见上表。**

- 逐配置 `cmake --build build/<cfg> -j6` + `ctest --test-dir build/<cfg> -j6 --output-on-failure --timeout 600`，严格串行；
  全部 **247** 项（单元 176 + 集成 17 + 回归 41 + C++14 标准模式 13）真实执行；6 个配置为 `100% tests passed out of 247`，`x86-O2`/`x86-Ox` 为 `99% tests passed, 1 tests failed out of 247`。
- 每配置 build 仅编译此前未成目标的缺口（Debug 两配置为缺 1 个 TU/链接；release 配置为矩阵首轮失败后剩余目标），
  这**不是**重新 configure，也没有删除 build 目录（沿用 `0d52628c` 首轮矩阵的 8 个 build 目录，源码已打上 `1345001f` 修复）。
- 原始日志：`logs/<cfg>-fullbuild.log`、`logs/<cfg>-fullctest.log`、`logs/<cfg>-full-vcvars.log`、`logs/<cfg>-full-cmdout.log`；
  汇总 `full-matrix.tsv`（sha256 见 §8）。

**失败明细（如实记录，未修代码、未单点重跑）：**

- **`x86-O2`**：build rc=0、ctest rc=8，246/247 通过；失败项：8 - cxx14_test_unit_algorithm_hunt_round2_edges_test (Exit code 0xc0000374) cxx14_module_algorithm cxx14_public
- **`x86-Ox`**：build rc=0、ctest rc=8，246/247 通过；失败项：8 - cxx14_test_unit_algorithm_hunt_round2_edges_test (Exit code 0xc0000374) cxx14_module_algorithm cxx14_public
- 两配置（x86 的 `/O2`、`/Ox`）在两个独立 build 目录/两次独立运行中复现同一测试崩溃，说明是稳定可复现问题（非随机 flaky）：测试进程以 **0xC0000374（STATUS_HEAP_CORRUPTION，堆损坏）** 退出；同一测试在 `x86-Debug`、`x64-O2`、`x64-Ox` 等其余 6 配置均通过。
- 测试文件：`tests/unit/algorithm/hunt_round2_edges_test.cpp`（目标 `cxx14_test_unit_algorithm_hunt_round2_edges_test`）。原始证据（`logs/x86-O2-fullctest.log` / `logs/x86-Ox-fullctest.log`）：
  `7/247 Test #8: ... Exit code 0xc0000374***Exception: 0.23 sec` 与 `The following tests FAILED: 8 - ... (Exit code 0xc0000374)`。
- 按任务纪律**未修改任何代码/测试、未单点重跑**；该失败是否属于库实现缺陷（MSVC x86 优化档下堆损坏）留待后续独立定位。

---

## 7. 与历史验证记录对照

- 1.0.5 的 win11 报告（`docs/验证/1.0.5-win11.md` §4）已记录：MSVC x64 `/W4 /WX /Od` 在
  `tests/unit/chrono/duration_test.cpp(445)` 触发 **C4244**（当时任务口径 MSVC 非阻塞，未继续矩阵）。
- 本轮在 1.0.8 代码树（`9e06f512`/`0d52628c`）上复现同一阻塞点：8 个配置全部 build FAIL、无 ctest 执行。
- 说明：该问题属于**测试代码在 MSVC `/W4` 下新增告警**，与库实现无关；GCC/Clang 严格档（九机报告）不受影响。
- 修复后全量复验（§6.7）：8 配置全量 build 均 rc=0、0 warning/0 error；ctest 6/8 PASS（1974/1976 测试通过），x86 的 `/O2`、`/Ox` 两配置各有 1 项算法测试堆损坏崩溃（0xC0000374），其余 6 配置 247/247 全通过。
- 修复：main **`1345001f`**（`test(chrono): 消除 MSVC C4244 的 %=(rep) 测试告警`）把该行改为
  `converted %= static_cast<int>(operand);`，只改测试与契约文档，**库 `include/`、`src/` 未变**；
  本报告 §6.6 的轻量复验证明修复后 8 配置该测试目标全部可编译并通过运行。

---

## 8. 证据与日志路径

远端（win11 桌面 tmp，不入库）：

- `C:/Users/wpx/Desktop/tmp/cxx14-main-0d52628c-msvc/`
  - `repo/`：同步源码（`git archive` of `0d52628c`）
  - `logs/<cfg>-{vcvars,flags,configure,build,ctestN,cmdout}.log`：8 配置原始日志；另含 `-diagbuild`/`-diagctest`（诊断补证）、
    `-reverify-*`（修复后轻量复验）、`matrix-run.log`、`sync-verify.log`、`final-state.log2`
  - `results.tsv`：8 配置汇总（sha256 见 §8 表）
  - `108msvc-manifest.sha256` / `108msvc-repo.tar.gz` / `108msvc-base.txt`：同步与基线身份证据
  - `scripts/`：本轮驱动脚本（`.bat`/`.sh`，含 sha256）

| 证据 | sha256 |
|---|---|
| `results.tsv`（初始 8 配置矩阵汇总，§5） | `26a3605887637ec12c9f18df3b482cd475caf320ddc1bb17781b28dac5af079d` |
| `full-matrix.tsv`（修复后全量 8 配置 build+ctest，§6.7） | `eb741763e8d5ef9b27d3133a03856b49b56c6bacba27beb96087ede3342d4174` |
| `lightweight-reverify.tsv`（`1345001f` 后轻量复验，§6.6） | `65fc8d7b83eef8d740326b7c070f7ac2a799fd1a7d3cb83aaa19a2d5bc53b135` |
| `logs.tar.gz`（128 个日志文件打包，326133 字节） | `28a721f707d7fc3cb2c6cadf193862b965a3f7532f1995c871b3c918530c2874` |
| `logs/sync-verify.log`（清单 8383/8383 OK） | `cd5fddbe007f8d6322052092ee84f80e921a1c97fa37467a5c70a7986556dbc1` |
| `logs/matrix-run.log`（8 配置串行执行记录） | `e6a97324a5558f24fa50a5bcd28f0f11755a4eef0756d66dd8463b35a02c8360` |
| `logs/x64-Debug-configure.log` | `61d6b191fab44097dcccdb1c96011ea8cb06d9d041572e5296845251a1498902` |
| `logs/x64-Debug-build.log`（失败 build，C4244/C2220 原文） | `1ce9fea7e6c2eb82c8006500c928f90efe652cd4b3ae714857e75cb26f2c88e7` |
| `logs/x64-Debug-ctestN.log`（247 项注册） | `09ac8043a6bbb6707521a6d444ef0e07cae267d4be0fd262274e29f77c0e721a` |
| `logs/x64-Debug-diagbuild.log`（`-k 0` 全量编译，486/487） | `7621df1d7961e3f5cba93bb8c30eab3260420a0a4f3257869afb1c29cad83588` |
| `logs/x64-Debug-diagctest.log`（诊断 ctest，246/247） | `0347176812d8759648243f03c02ee2080b751c8dd3bfddeaf79e76c63b8fc333` |
| `logs/x86-Debug-diagbuild.log` | `9b09119656c08ee9165cebf258467349948731fffb331fefbb1e8429884f1ed3` |
| `logs/x86-Debug-diagctest.log`（诊断 ctest，246/247） | `3daeb0770beb458f33369a53a7ff50c57d67fa57790b77dd74321a5ebe7c04f0` |
| `logs/x64-Debug-fullbuild.log`（全量复验 build） | `71aa391ec7d7e291b419a7f40fba91919e14ac2394ab4e8b66ed126e267d70f6` |
| `logs/x64-Debug-fullctest.log`（全量复验 ctest 247/247） | `2e3d21ce082028a30f0d8e7a67f8a5ccc6b7ece520407bb32ed0a012ae4ee2a2` |
| `logs/x86-O2-fullctest.log`（全量复验 ctest，246/247，含崩溃失败） | `be90cc70e918944e6cfe0405d4b1d0128ff7df960928a0509662bd259720c7b8` |
| `logs/x86-Ox-fullctest.log`（全量复验 ctest，246/247，含崩溃失败） | `21a161948e01d1a4b976e11fa0e2c2dfcd6802f6232422dc0c531c108a4acc40` |
| `logs/final-state.log2`（最终环境/树/磁盘状态） | `83601b43dcae56a70c13ab0323f008811fe4b6ae32f301fb9afbd9ee85e98cd8` |

- 同步证据（§3）：同步包 `9c2db589…`、清单 `a68742c1…`、清单逐文件 **8383/8383 OK**。
- 修复后同步的两个文件（远端 repo sha 与 `1345001f` 的 git blob 一致）：
  `tests/unit/chrono/duration_test.cpp` = `5de00f68413639845c345ebca8c1980647c187216760438e0bc8ad5509869901`；
  `docs/test-contract/chrono.md` = `527281a16e87d0aa07e6e1fb55151c4d5298818285483a663c0cbc81b1d3ca7b`。
- 驱动脚本 sha256（远端 `scripts/` 与本地一致）：`run-config.bat` `7717e136…`、`run-config.sh` `df3f9ff2…`、
  `summarize.sh` `eb2731eb…`、`diag-build.bat` `75e72aa2…`、`diag-build.sh` `898bc782…`、`reverify-target.bat` `963e185f…`、
  `lightweight-reverify.sh` `a368aa94…`、`reverify-summarize.sh` `aaab2653…`、`final-state.sh` `663a864d…`、
  `collect-logs.sh` `eccf6776…`、`final-collect.sh` `b4cd7ec9…`。
- 本地留档（不入库）：`/home/wpx/桌面/tmp/108msvc-evidence/`（`logs.tar.gz`（=全量最新）与 `logs-full.tar.gz`（128 文件全量复验日志）+ 解包 `logs/`、`logs-full/`、`results.tsv`、`full-matrix.tsv`、
  `lightweight-reverify.tsv`、`final-state.log2`、两份诊断日志）；`/home/wpx/桌面/tmp/108msvc-scripts/`（驱动脚本原件）。
- 远端磁盘：验证期桌面 tmp 占用约 1.8G（8 个 build 目录），C: 剩 152G（85% 使用）；验证后未清理（保留证据）。

---

## 9. 纪律声明

- 仅使用 win11 桌面 tmp（`C:/Users/wpx/Desktop/tmp/cxx14-main-0d52628c-msvc`），未写系统目录、未改系统/用户环境设置；
  `vcvars64.bat`/`vcvars32.bat` 只在 ssh 会话内的 cmd 子进程中调用。
- 指令严格串行：8 个配置按 configure→build→ctest 顺序逐个执行；每指令最多 6 核（build/ctest `-j6`）。
- 不跑门禁；矩阵阶段不改仓库代码/测试/契约/构建配置（验证只读源码树）；修复后轻量复验只按 lead 指定同步 `1345001f` 的
  `tests/unit/chrono/duration_test.cpp` 与 `docs/test-contract/chrono.md` 两个文件（见 §6.6），未做任何其它修改。日志与脚本只写在桌面 tmp。
- 失败不修、不单点重跑：8 个配置各跑一次，结果为最终记录；报告只汇总问题与日志。
  - **唯一一次「重跑」说明**：`x64-O1` 第一次运行在 ssh 启动会话结束的瞬间启动 cmake 失败
  （`configure_rc=-1073741502` = `0xC0000142` DLL 初始化失败，耗时 3s，无任何编译输出），属于**执行环境瞬态**，
  不是构建/代码结果。矩阵结束后在同一脚本流程内对 `x64-O1` 重跑一次，得到 `configure rc=0 / build rc=2 / 247 测试注册`，
  与其余 7 配置完全同型（见 §5 该行）。除此之外没有任何配置被重跑。
- 诊断性 `-k 0` 全量编译与诊断性 ctest（见 §6.4/§6.5）是**补证**，不与矩阵 PASS 计数混算。
- 轻量复验（§6.6）按 lead 指定执行：只同步 `1345001f` 的测试/契约两个文件（sha 双端一致）、
  只重建 `cxx14_test_unit_chrono_duration_test` 目标并 `ctest -R`，不重新 configure、不重建其它目标；
  8 配置严格串行、每指令 `-j6`；未做全量重建。
- 全量复验（§6.7）在现有 8 个 build 目录上执行完整 `cmake --build -j6` + 全量 `ctest -j6`，严格串行；
  未重新 configure、未跑门禁、未改代码；§6.7 为修复后的最终全量结论。
