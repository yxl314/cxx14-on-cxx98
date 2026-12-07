# task-21 修复验证证据（chrono）

> 分支 `fix/chrono`，基线 main `d86bb70`；工作树 `_wt/fix-build-chrono`。
> 修复提交：`f897cb6`（F-1/F-2/F-3/F-4）。**按 lead 指示不 push**。
> 原始日志：`_matrix/results/chrono-fix-*.txt`、`_hunt/chrono/results/`（均 gitignore）。

## 1. 逐项修复

| 发现 | 级别 | 处置 | 文件 |
|---|---|---|---|
| F-1 POSIX `system_clock` µs 精度 | P2 | 文档化（不改实现）：契约 #35/#36/#56 + README「平台时钟口径」表 | `docs/test-contract/chrono.md`、`README.md` |
| F-2 单调源失败静默 0 | P3 | fail-fast `abort()` + 故障注入钩子 + 回归用例（BUG-CHRONO-005） | `include/cxx14/detail/platform/os/posix/clock.hpp`、`tests/unit/chrono/clock_fail_test.cpp` |
| F-3 QPC 理论溢出 | P3 | 频率安全上界 + long double 防御分支 + `freq<=0` fail-fast | `include/cxx14/detail/platform/os/win32/clock.hpp` |
| F-4 32 位 `-Wlong-long` | P2 | 1e12 字面量 → `intmax_t(1000000)*intmax_t(1000000)` | `tests/unit/chrono/ratio_test.cpp:100,113` |

## 2. 本地全量回归（gcc 15.2，`-O2 -Wall -Wextra -pedantic`）

| 项 | 结果 |
|---|---|
| 构建 warning | **0** |
| `ctest`（全量，含新增 1 个故障注入 TU） | **336/336 PASS**（rc=0） |
| `run_all.py`（14 门禁） | **PASS 14 / FAIL 0**，违规 0 |
| UBSan（`-fsanitize=undefined -fno-sanitize-recover=all`）chrono | **15/15 PASS，0 报告** |
| ASan（`-static-libasan`）chrono | **15/15 PASS，0 报告** |
| `-m32` 全量构建 warning / chrono ctest | **0 warning / 15/15 PASS** |
| 头文件矩阵（gcc 15.2/clang 22 × C++98/11/14/17/20 × 64/32，`-Werror`） | 全 PASS |
| 故障注入手测（无 gtest） | hook 下 `steady_clock::now()` → SIGABRT(134)；无 hook 正常返回 |

## 3. 跨平台矩阵（`_matrix/run_matrix.sh`，git archive 快照）

| 平台 | 编译器 | 架构 | 全量 ctest | 构建 warning | 备注 |
|---|---|---|---|---|---|
| localhost | gcc 15.2 | 64 (O3) | **336/336 PASS** | **0** | rc=0 |
| localhost | gcc 15.2 | 32 (O2) | 335/336（`install_export_guard` 失败） | 0 | 32 位 install 包 `(32bit)` 架构标记与 64 位消费者不兼容 → **基线既有**（CMake 生成 config-version 的 ARCH 检查），与 chrono 无关 |
| ubuntu16 | gcc 5.4.0 | 64 (O2) | **312/312 PASS** | 17* | *既有基线告警（type_traits/variadic/concurrency），无 chrono |
| ubuntu16 | gcc 5.4.0 | 32 (O2) | **312/312 PASS** | 25* | 同上 |
| centos6 | gcc 4.4.7 | 64 (O2) | **276/276 PASS** | 22* | 同上（CMake 2.8.12 老写法） |
| centos6 | gcc 4.4.7 | 32 (O2) | **276/276 PASS** | 22* | 同上 |
| macOS | AppleClang 17 | 64 (O2) | chrono 专项 **15/15 PASS** | **0** | 全量 ctest 因主机 load≈14 超时未完成；chrono 专项（configure+build 15 目标+ctest+差分/时钟探针）全绿 |
| win11 | MSVC 19.51 | x64 (Release) | 331 用例 **326 PASS / 5 FAIL** | 16* | 5 项失败全为 `git archive` 快照下的既有 infra 项（cross_compile×2、module_guard、negative_tests、workspace_guard_selftest）；**chrono 15/15 PASS**；main 基线同机曾 10 FAIL/330 |
| win11 | MSVC 19.51 | Win32 (Release) | 331 用例 **322 PASS / 9 FAIL** | 15* | 同上 infra 类 + 3 个临时目录相关门禁；**chrono 15/15 PASS** |
| ubuntu22 | gcc 11.4 | 64 | **N/A（环境）** | — | 最终批次 ssh banner timeout（主机被并行矩阵占满），lead 统一矩阵补跑 |

> 矩阵脚本 `_matrix/run_matrix.sh` 使用裸 `ssh`，本机系统 ssh_config 权限问题需 `-F ~/.ssh/config`；
> 本任务用等价补丁副本 `_hunt/chrono/run_matrix_local.sh` / `run_win11_local.sh`（仅改 SSH 变量），
> 建议 lead 把 `-F` 作为可选环境变量合并进正式脚本。

## 4. 与 main 集成后的复验（lead 已把 f897cb6 合入 main：merge `8348968`）

本地 `git merge main`（main `80b8b25`，包含 fix/chrono 合并）后在合并头上复验：

| 项 | 结果 |
|---|---|
| 增量构建 warning | **0** |
| 全量 `ctest` | **343/343 PASS**（main 新增用例后计数增加） |
| `run_all.py` | **PASS 14 / FAIL 0** |
| 头文件矩阵（gcc/clang × 98/14/20 + `-m32`，`-Werror`） | 全 PASS |
| 本分支相对 main 差异 | 仅 `_hunt/` 证据与矩阵补丁副本（修复本体已在 main） |

> 本分支（`fix/chrono` @ `fb6cdeb`）保留 task-21 验证证据；修复本体 `f897cb6` 已由 lead
> 合入 main（`8348968`）。按 lead 指示未 push。

## 5. 结论

- F-1/F-2/F-3/F-4 全部闭环；无新增 P0/P1。
- 0 warning（本机全量 + macOS chrono 专项）；既有平台基线告警均不属 chrono。
- 6 平台：本机、ubuntu16、centos6、macOS、win11（x64+Win32）PASS；ubuntu22 环境 N/A。
- 未 push（按 lead 指示），待 lead 统一推送/矩阵补跑。
