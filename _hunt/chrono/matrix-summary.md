# chrono 狩猎矩阵结果汇总（task-20，证据索引）

> 原始日志：`_hunt/chrono/results/<label>.txt`（本地生成，`.gitignore` 不入库；
> 由 `_hunt/chrono/run_remote2.sh` / `run_win11_chrono.sh` 重跑可复现）。
> 计数口径：`ctest -R chrono` 为 14 个 chrono 相关用例（12 单元 + selfsuff + phase2 集成）。
> 差分计数：`hunt_diff` = 191,583 次比较（64 位）/ 153,697 次（32 位）；
> `hunt_extra` = 186,972 次比较（64/32 位相同）。

| 平台 | 编译器 | 架构 | chrono ctest | hunt_diff | hunt_extra | hunt_clock | hunt_ratio | 备注 |
|---|---|---|---|---|---|---|---|---|
| 本机 Ubuntu | gcc 15.2 | 64 | 14/14 | 191,583 / 0 | 186,972 / 0 | 35 / 0 | 0 | -O2，0 warning |
| 本机 Ubuntu | gcc 15.2 | 32 | 14/14 | 153,697 / 0 | 186,972 / 0 | 35 / 0 | 0 | `-m32`，0 warning（F-4 修复后） |
| 本机 Ubuntu | gcc-11.5 | 64 | 14/14 | 191,583 / 0 | 186,972 / 0 | 35 / 0 | 0 | -O2 |
| 本机 Ubuntu | clang 22 | 64 | 14/14 | 191,583 / 0 | 186,972 / 0 | 35 / 0 | 0 | -O3 |
| ubuntu16 | gcc 5.4.0 | 64 | 14/14 | 191,583 / 0 | 186,972 / 0 | 35 / 0 | 0 | -O2 |
| ubuntu16 | gcc 5.4.0 | 32 | 14/14 | 191,583 / 0 | 186,972 / 0 | 35 / 0 | 0 | `-m32` |
| ubuntu16 | clang 3.8.0 | 64 | 14/14 | 191,583 / 0 | 186,972 / 0 | 35 / 0 | 0 | -O2 |
| centos6 | gcc 4.4.7 | 64 | 14/14 | SKIP | SKIP | 35 / 0 | SKIP | 旧 libstdc++ 无 C++14 参照（明确 SKIP） |
| centos6 | gcc 4.4.7 | 32 | 14/14 | SKIP | SKIP | 35 / 0 | SKIP | 同上 |
| macOS | AppleClang 17 | 64 | 14/14 | 191,583 / 0 | 编译 OK / **运行被 SIGKILL** | 35 / 0 | 0 | extra 运行被系统 killer 终止（见 findings R-3） |
| win11 | MSVC 19.51 | x64 | 14/14 | 191,583 / 0 | 186,972 / 0 | 35 / 0 | — | `/W4 /utf-8`，0 warning |
| win11 | MSVC 19.51 | Win32(x86) | — | 153,697 / 0 | 186,972 / 0 | 35 / 0 | — | vcvars32 探针 |
| 退化 SINGLE 后端 | gcc 15.2 | 64 | — | — | — | 31 / 0（steady 缺失=预期） | — | `-DCXX14_GTHREAD_SINGLE` |
| 退化 gettimeofday-only | gcc 15.2 | 64 | — | — | — | 31 / 0（steady 缺失=预期） | — | `-DCXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY` |
| ubuntu22 | gcc 11 / clang 14 | 64 | **环境阻塞** | — | — | — | — | ssh `Connection reset`（主机被并行矩阵占满）；实现与本机同 POSIX 分支，复跑命令见 findings R-2 |

补充证据（本机）：
- UBSan 全量 chrono 构建（`-fsanitize=undefined -fno-sanitize-recover=all`）→ 14/14 PASS，0 报告。
- ASan（`-static-libasan`）`hunt_diff` 191,583/0、`hunt_clock` 35/0，0 报告。
- `__clz` 元编程 3,260 个值（含 2^n、2^n±1、INT64 极值）与 `__builtin_clzll` 逐值一致。
- 32 位（`-m32`）chrono 14/14 PASS，0 warning；F-4 修复前 `ratio_test.cpp:100,113` 报
  `-Wlong-long`（复现见 findings F-4）。
