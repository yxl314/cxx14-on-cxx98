# main@8d5f7070 本机（Ubuntu 26.04 x86_64）严格矩阵 + 门禁验证报告

> 报告日期：2026-12-16
> 验证对象：最新 `main@8d5f7070`（`test(type_traits): wchar_t make_signed 基线按平台条件化`，含 1.0.8 + 可移植性/门禁修复）
> 验证 worktree：`/home/wpx/桌面/tmp/cxx14-worktrees/108-final-local`（分支 `feat/108-final-local`，HEAD = 8d5f7070，工作区干净）
> 说明：按 lead 指示，`774ad10b` 上的旧构建/测试结果已全部作废并删除，本报告**只**基于 `8d5f7070`；本次验证未修改任何源码/测试/契约（`git status --porcelain` 为空）。
> **结论（非全绿，按实际结果）**：严格档矩阵 **8/8 配置全 PASS**（每配置 247/247，0 warning / 0 error / 0 failed / 0 skipped）；INFRA+coverage 配置 build 干净，但全量 ctest **259/261 PASS、2 FAIL**（`test_purity_guard`、`api_inventory_guard`，复跑一次结果一致，非 flake）。`coverage_gate` 全量内与单跑均 PASS；公开接口覆盖率 **line/branch 100%**（14535/14535、2603/2603，例外登记 366 条）。2 项失败按 lead 统一修复口径**未自行修复**，详见 §6，修复后需复跑 INFRA+coverage。

## 1. 方法与纪律

| 项 | 口径 |
|---|---|
| 严格旗标 | `-std=c++98 -pedantic-errors -Wall -Wextra -Werror -g -O*`（O0/O1/O2/O3 显式档） |
| 构建类型 | `-DCMAKE_BUILD_TYPE=`（空，优化档只由显式旗标控制） |
| 生成器 | Ninja（CMake 4.2.3） |
| 构建/测试 | `cmake --build build-<c>-<o> -j2`；`ctest --test-dir build-<c>-<o> -j2 --output-on-failure` |
| 配置数 | **9** = 8 严格档（GCC/Clang × O0/O1/O2/O3）+ 1 INFRA+coverage（GCC 严格档 -O0 + `-DCXX14_ENABLE_INFRA_TESTS=ON -DCXX14_ENABLE_COVERAGE=ON`） |
| 串行/核数 | 配置与命令严格串行；每条命令最多 2 核（configure 1 核 / build -j2 / ctest -j2） |
| 工作目录 | 仅本机桌面 tmp（worktree 内 `build-*` + `/home/wpx/桌面/tmp/108-final-local-logs` 日志）；未写系统目录 |
| 判定 | SKIP 不计 PASS；本轮所有配置 0 skipped |
| 权限边界 | 本次只跑验证与收集证据，**未修复任何代码/测试/契约**；仅新增本报告 |

## 2. 验证环境

| 项 | 值 |
|---|---|
| 机器 | `tipray`（本机即 ubuntu26） |
| 系统/内核 | Ubuntu 26.04.1 LTS / Linux 7.0.0-31-generic |
| 架构/CPU | x86_64 / Intel(R) Core(TM) Ultra 7 265K，8 核，内存 7 GB |
| 编译器 | `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`（`/usr/local/bin/clang++` → llvm-22） |
| 构建工具 | CMake 4.2.3、Ninja 1.13.2 |
| 门禁工具 | Python 3.14.4、pytest 9.1.1、lcov 2.0-1（`~/.local/lcov` 本地解包，工具自动注入 `PERL5LIB`）、libclang：pip 18.1.1 绑定 + 系统 libclang（22/21/18 均存在） |
| 源码身份 | `HEAD=8d5f7070ae83e63ecea0175498fbbebcab52ca83`；`include/cxx14/version.hpp` sha256 `59dc7b38…e4d5`（1.0.8）；涉事测试 `tests/cxx14/type_traits/type_traits_cxx14_a_review_test.cpp` sha256 `fd602f8b…e701`；`docs/API分析/api-inventory-report.md` sha256 `91250e8f…cc1c` |

## 3. 严格档矩阵（8/8 配置全部 PASS）

| 配置 | 编译器 | 优化档 | configure rc | build rc | warnings | errors | ctest | 判定 | 耗时 |
|---|---|---|---|---|---|---|---|---|---|
| gcc-O0 | g++ 15.2.0 | -O0 | 0 | 0 | 0 | 0 | **247/247 PASS** | **PASS** | 164s |
| gcc-O1 | g++ 15.2.0 | -O1 | 0 | 0 | 0 | 0 | **247/247 PASS** | **PASS** | 200s |
| gcc-O2 | g++ 15.2.0 | -O2 | 0 | 0 | 0 | 0 | **247/247 PASS** | **PASS** | 238s |
| gcc-O3 | g++ 15.2.0 | -O3 | 0 | 0 | 0 | 0 | **247/247 PASS** | **PASS** | 273s |
| clang-O0 | clang++ 22.1.2 | -O0 | 0 | 0 | 0 | 0 | **247/247 PASS** | **PASS** | 153s |
| clang-O1 | clang++ 22.1.2 | -O1 | 0 | 0 | 0 | 0 | **247/247 PASS** | **PASS** | 200s |
| clang-O2 | clang++ 22.1.2 | -O2 | 0 | 0 | 0 | 0 | **247/247 PASS** | **PASS** | 223s |
| clang-O3 | clang++ 22.1.2 | -O3 | 0 | 0 | 0 | 0 | **247/247 PASS** | **PASS** | 249s |

- 合计 8×247 = **1976 次测试执行全部 PASS**，0 failed、0 skipped、0 warning、0 error；8 次 configure 均 0 CMake warning。
- 注册 247 = 单元 176 TU + 集成 17 TU + 回归 41 TU + C++14 标准模式 13 TU（与时序敏感用例 `cxx14_timing` 4 项在 `-j2` 口径下均 PASS）。
- 配置命令（以 gcc-O2 为例；其余仅编译器/优化档不同）：
  ```bash
  cmake -S . -B build-gcc-O2 -G Ninja -DCMAKE_BUILD_TYPE= \
        -DCMAKE_CXX_COMPILER=/usr/bin/g++ \
        -DCMAKE_CXX_FLAGS="-std=c++98 -pedantic-errors -Wall -Wextra -Werror -g -O2"
  cmake --build build-gcc-O2 -j2
  ctest --test-dir build-gcc-O2 -j2 --output-on-failure
  ```
- 每配置证据：`<cfg>-configure.log`、`<cfg>-build.log`、`<cfg>-ctest.log`（路径见 §7）。

## 4. INFRA + coverage 配置（259/261，2 项门禁失败）

| 项 | 结果 |
|---|---|
| 配置 | `cmake -S . -B build-infra-cov -G Ninja -DCMAKE_BUILD_TYPE= -DCMAKE_CXX_COMPILER=/usr/bin/g++ -DCMAKE_CXX_FLAGS="-std=c++98 -pedantic-errors -Wall -Wextra -Werror -g -O0" -DCXX14_ENABLE_INFRA_TESTS=ON -DCXX14_ENABLE_COVERAGE=ON`（`--coverage` 由 CMake 追加，优化档压平为 -O0） |
| 注册测试 | **261** = 247 公开 + 13 infra 门禁 + 1 `coverage_gate` |
| 构建 | configure rc=0（0 CMake warning）、build rc=0、**0 warning / 0 error** |
| 全量 ctest -j2 | **259 passed, 2 failed out of 261**（首次全量 + 复跑一次结果一致，均 259/261） |
| 失败用例 | `#252 test_purity_guard`、`#261 api_inventory_guard`（见 §6） |
| `coverage_gate` | 全量 ctest 内 **Passed 101.99s**；按任务要求全量后单跑 `ctest -R '^coverage_gate$'` **1/1 PASS（98.85s）** |
| 覆盖率（lcov 2.0-1 后端） | **line 14535/14535 = 100%；branch 2603/2603 = 100%**；例外登记 366 条已从分母剔除（gate exit 0） |
| 覆盖率说明 | `memory` 为聚合头（0 可执行行，已登记）；`chrono`/`type_traits`/`utility`/`variadic` 的 branch 分母为 0（无编译分支，line 均 100%） |

13 项 infra 门禁 + coverage_gate 明细：

| 门禁 | 结果 | 耗时 |
|---|---|---|
| coverage_gate | **Passed** | 101.99s |
| negative_tests | Passed | 33.48s |
| std_deps_guard | Passed | 31.50s |
| layout_guard | Passed | 0.34s |
| test_include_guard | Passed | 0.12s |
| **test_purity_guard** | **Failed** | 0.39s |
| contract_refs | Passed | 0.19s |
| fake_green_guard | Passed | 0.09s |
| platform_guard | Passed | 0.38s |
| layer_guard | Passed | 0.11s |
| install_export_guard | Passed | 3.14s |
| tools_audit_guard | Passed | 0.50s |
| tools_tests_audit_guard | Passed | 0.63s |
| **api_inventory_guard** | **Failed** | 19.77s |

## 5. 覆盖率（逐模块，来自 `tools/coverage_report.py`）

| 模块 | line | branch |
|---|---|---|
| algorithm | 1094/1094 = 100% | 741/741 = 100% |
| atomic | 238/238 = 100% | 2/2 = 100% |
| bitset | 484/484 = 100% | 116/116 = 100% |
| chrono | 146/146 = 100% | 0/0（本平台无编译分支） |
| concurrency | 2058/2058 = 100% | 269/269 = 100% |
| container | 6597/6597 = 100% | 1033/1033 = 100% |
| error | 236/236 = 100% | 49/49 = 100% |
| functional | 1228/1228 = 100% | 245/245 = 100% |
| iterator | 386/386 = 100% | 39/39 = 100% |
| memory | 0/0（聚合头，已登记） | 0/0 |
| move | 175/175 = 100% | 23/23 = 100% |
| smart_ptr | 1079/1079 = 100% | 82/82 = 100% |
| tuple | 720/720 = 100% | 2/2 = 100% |
| typeindex | 24/24 = 100% | 2/2 = 100% |
| type_traits | 4/4 = 100% | 0/0 |
| utility | 30/30 = 100% | 0/0 |
| variadic | 36/36 = 100% | 0/0 |
| **合计** | **14535/14535 = 100%** | **2603/2603 = 100%** |

## 6. 失败分析（2 项，均未自行修复）

### 6.1 `test_purity_guard` FAIL —— 真实违规（A 类，静态扫描，与平台无关）

- 输出：`R2 禁平台/编译器/标准分支（#if 族/探测宏/#pragma；能力宏守卫除外） FAIL[A]`，**违规 1 处**：
  - `tests/cxx14/type_traits/type_traits_cxx14_a_review_test.cpp:260`
  - 违规代码（最新提交 8d5f7070 新增）：
    ```cpp
    #if defined(_WIN32) || (defined(__SIZEOF_WCHAR_T__) && __SIZEOF_WCHAR_T__ == 2)
    CXX14_CHECK_SIGN_BASELINE(make_signed, wchar_t, short)
    CXX14_CHECK_SIGN_BASELINE(make_unsigned, wchar_t, unsigned short)
    #else
    CXX14_CHECK_SIGN_BASELINE(make_signed, wchar_t, int)
    CXX14_CHECK_SIGN_BASELINE(make_unsigned, wchar_t, unsigned int)
    #endif
    ```
- 规则口径（`tools/test_purity.py`/tests、`docs` 既有纪律）：测试内禁止平台/编译器/标准分支，**仅允许** `#if defined(<能力宏>) && <能力宏>` 形态的公开能力守卫；`_WIN32`、`__SIZEOF_WCHAR_T__` 属平台/探测宏，因此判 A 类真实违规。
- 根因：提交 `8d5f7070`（wchar_t make_signed 基线按平台条件化）为适配 Windows 16-bit `wchar_t` 在测试源码中加入平台条件编译，未走能力宏/测试架构既有机制；该文件 `tests/cxx14/` 也是纯净度门禁扫描范围（13 个 C++14 标准模式 TU 之一），故本机（及所有平台）该门禁必 FAIL。
- 影响面：仅门禁失败，不影响 8 个严格档构建/测试（严格档不注册 infra 门禁）。
- 复现：`ctest --test-dir build-infra-cov -R '^test_purity_guard$' --output-on-failure`。

### 6.2 `api_inventory_guard` FAIL —— 报告校验受本机 libclang 版本影响（实质门禁 PASS）

- 输出：`REPORT CHECK FAIL: docs/API分析/api-inventory-report.md 与当前清单不一致；重新运行 api_diff.py --report 刷新` → `API INVENTORY GATE FAIL`（退出 1）。
- 关键事实：仅 `--check-report`（报告逐字节一致性）失败；**实质 `--gate` 通过**——工具打印的模块表中所有模块**顶层 `miss=0`**，无未登记顶层缺失（表中 atomic=6、chrono=9、concurrency=36 等数字为成员级缺失；v1 门禁口径类成员级仅报告、不判失败）。
- 差异性质：**纯模板参数拼写差异**，非符号/语义变化。只读复算（不改仓库）把当前清单重新渲染后与已提交报告 diff，差异集中在 `clang_getTypeSpelling` 对模板参数的拼写，例如：
  - 已提交报告（基线 libclang 18.1.1）：`future<type-parameter-0-0 &>`、`packaged_task<type-parameter-0-0 (type-parameter-0-1...)>`
  - 本机重算（libclang 22.1.2）：`future<_Res &>`、`packaged_task<_Res (_ArgTypes...)>`
  - 另有 `__atomic_base<_IntTp>` vs `__atomic_base<_ITp>`、`vector<bool, type-parameter-0-0>` vs `vector<bool, _Alloc>`、`unique_ptr<type-parameter-0-0[], …>` vs `unique_ptr<_Tp[], …>` 等同类型。
- 根因链（已用只读实验确认）：
  1. `tools/api_inventory.py` 的 `_LIBCLANG_CANDIDATES` 硬编码优先序：`/usr/lib/x86_64-linux-gnu/libclang-22.so.22` → 21 → `/usr/lib/llvm-21/...` → 18；本机存在 libclang-22，故门禁实际加载 **libclang 22.1.2**（`clang_getClangVersion` 实测），而非 pip `libclang==18.1.1` 绑定自带库。
  2. 已提交 `docs/API分析/api-inventory-report.md` 按 `345ab1fa` 提交说明与 `tools/README.md` 口径，基线由 **libclang 18.1.1** 生成（README 明确记录：`clang_getTypeSpelling` 模板参数拼写随 libclang 版本变化，换版本后 `--check-report` 会因纯拼写差异报陈旧；"实质门禁 `--gate` 不受影响"）。
  3. 强制使用 `libclang-18.so.18` 重跑同一门禁（只读，输出到 `/tmp/api-inv-18`，不改仓库）：**`report check PASS` + `GATE PASS` + `API INVENTORY GATE PASS`（rc=0）**。
- 结论：该项在本机（Ubuntu 26.04，系统 libclang-22 存在）是**环境/工具选择 + 报告基线版本绑定**导致的报告陈旧误报，非 8d5f7070 语义回归；在只有 libclang 18.1.1 的门禁机（如 345ab1fa 所用 pad/macOS）会 PASS。
- 可选修复方向（供 lead 决策，本次未实施）：
  - 让 libclang 选择尊重环境变量/`pip` 绑定版本（如 `CXX14_LIBCLANG`），或按报告基线锁定 18.1.1 优先；
  - 或对 `--check-report` 只比较语义符号、把模板参数拼写归一化；或按 libclang 版本维护分版本报告基线（345ab1fa 已验证同版本跨机逐字节一致）；
  - 修复后重生成 `api-inventory-report.md` 并在本机复跑 `api_inventory_guard`。
- 复现：`ctest --test-dir build-infra-cov -R '^api_inventory_guard$' --output-on-failure`；只读定位方法见 §7（内存渲染 `api_diff._report_markdown` 对比 + 强制 `libclang-18.so.18` 重跑，均未改仓库）。

## 7. 证据与日志路径

日志目录：`/home/wpx/桌面/tmp/108-final-local-logs/`（构建目录在 worktree 内 `build-<cfg>/`，均被 `.gitignore` 忽略）

| 内容 | 路径 |
|---|---|
| 汇总状态（9 配置 RESULT/SUMMARY/DONE） | `status.txt` |
| 严格档逐配置日志 | `<cfg>-configure.log`、`<cfg>-build.log`、`<cfg>-ctest.log`（cfg = gcc-O0…gcc-O3、clang-O0…clang-O3） |
| INFRA+coverage 配置/构建/全量测试 | `infra-cov-configure.log`、`infra-cov-build.log`、`infra-cov-ctest.log` |
| INFRA 复跑（第二次全量，结果一致） | `infra-cov-ctest-retry.log` |
| `coverage_gate` 单跑 | `infra-cov-coverage-gate-standalone.log` |
| 覆盖率报表 | `infra-cov-coverage-report.log` |
| 纯拼写差异 diff（只读复算） | 内存调用 `api_diff._report_markdown` 渲染并与已提交报告逐行 diff（未落仓，见 §6.2） |
| 强制 libclang 18.1.1 重跑门禁（只读） | `/tmp/api-inv-18/`（JSON 清单） |
| 驱动脚本（串行、≤2 核） | `/home/wpx/桌面/tmp/108-final-local-logs/run_matrix.sh` |

## 8. 与 774ad10b 的关系

- 按 lead 指示：`774ad10b` 上的构建与测试结果**全部作废**（旧矩阵任务已终止、旧 build 目录已删除，旧日志已清理），本报告不引用其任何结果。
- 774ad10b → 8d5f7070 的唯一差异为 `tests/cxx14/type_traits/type_traits_cxx14_a_review_test.cpp` +5 行（即 §6.1 的 `#if` 条件化）。

## 9. 结论与待办

- **严格档矩阵：8/8 配置 PASS**，共 1976 次测试执行全绿，0 warning / 0 error / 0 skip，可在本机稳定复现（GCC 15.2.0、Clang 22.1.2 × O0–O3，严格旗标 + `CMAKE_BUILD_TYPE=` 空）。
- **INFRA+coverage：不能判 PASS**（259/261）：`test_purity_guard` 为 8d5f7070 引入的真实门禁违规；`api_inventory_guard` 为本机 libclang 22 vs 报告基线 18.1.1 的拼写/报告陈旧问题（实质 `--gate` PASS，强制 18.1.1 时整体 PASS）。两者均**未修复**（按 lead 统一修复口径）。
- 覆盖率门禁本身 **PASS**：line/branch 100%（14535/14535、2603/2603），`coverage_gate` 全量内 + 单跑均 PASS；`install_export_guard`、`negative_tests`、`std_deps_guard`、`platform_guard` 等其余 12 项门禁 PASS。
- 待办：lead 统一修复上述两项（或裁决 api_inventory 的 libclang 版本策略）后，复跑本机 INFRA+coverage 全量（261 项）并确认 261/261；严格档 8 配置无需改动即可复跑。
- 本次验证未 push、未打 tag、未修改源码/测试/契约。
