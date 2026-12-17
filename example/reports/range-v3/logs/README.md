# 日志清单（range-v3 移植验证，1.1.0 快照）

- **适用版本**：`cxx14_on_cxx98` **1.1.0**
- **快照日期**：**2026-12-17**
- **项目**：range-v3 0.12.0（header-only，上游 pin `a81477931a8aa2ad025c6bda0609f38e09e4d7ec`）
- **说明**：本目录为构建/测试过程日志归档（文件名为采集时的输出名称）；报告数字以 `../PORTING.md` §4/§11 的命令与当前结果为准。

- `baseline-build.log` / `baseline-ctest.log` / `baseline-configure.log`：原版树（`third_party/example/range-v3`，宿主 std）基线对照的构建/测试/配置记录（0 error / 5 warning / 255-255）。
- `build-full.log`：移植树全量构建记录（g++ 15.2；0 error / 5 warning，全部 `range/v3/detail/variant.hpp:327`）。
- `ctest.log`：移植树 `ctest` 记录（100% tests passed, 0 failed out of 255）。
- `configure.log`：移植树 CMake 配置记录（g++ 15.2.0，CMake 4.2.3）。
- `clang-build-summary.txt` / `clang-configure.log` / `clang-ctest.log`：clang++ 22.1.2 全量构建摘要与 ctest 记录（0 error；告警来自上游旧代码、cxx14 头 0；255/255）。clang 完整构建日志体积过大，仅存摘要。
- `build-final-incremental.log`：一次增量构建记录（0 error），保留供对照。
- `replace-stats-phase1.json`：facility 级替换统计（transform `--dry-run` 口径）。

构建目录（仓库外）：`/home/wpx/桌面/tmp/cxx14-110-reports-run/{rv3-build,rv3-baseline}`；本次验证日志同目录 `logs/`。全流程未使用系统 /tmp。
