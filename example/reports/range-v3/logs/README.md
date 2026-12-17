# 日志清单（1.1.0 预发布快照；range-v3 移植验证）

> **快照元数据**
> - **适用版本**：`cxx14_on_cxx98` **1.1.0 预发布**
> - **库代码基线**：**`5c2cfafe`**（HEAD `2430298d` 清理提交；`include/` 树一致；`version.hpp` 常量仍 1.0.8 未 bump）
> - **快照日期**：**2026-12-17**
> - **证据基线**：本目录日志为 **port-v5（`9b062289`，2026-12-11）** 的 g++/clang++ 全量证据；本快照在 `5c2cfafe` 上的干净目录 g++ 重跑日志在仓库外 `/home/wpx/桌面/tmp/cxx14-110-reports-run/logs/`（`rv3-configure.log` / `rv3-build.log` / `rv3-ctest.log`；0 error / 5 warning / 255-255），未补入本目录（任务约束 reports 只改 Markdown）。详见 `../PORTING.md` §1/§4/§11。

- `baseline-build.log` / `baseline-ctest.log`：未修改原版树（`third_party/example/range-v3`，
  宿主 std）的基线复验（0 error / 5 warning / 255-255，real 350.13 s / 2.06 s）。**port-v5 证据**。
- `build-full.log`：清空 build 目录后的最终全量移植构建（g++ 15.2；**compat 简化后**：
  0 error / 5 warning，全部 `variant.hpp:327`；`real 475.54 s` @ `-j1`）。**port-v5 证据**。
- `ctest.log`：最终 `ctest -j1`（g++ 构建；100% tests passed, 0 failed out of 255；`real 3.01 s`）。**port-v5 证据**。
- `configure.log`：最终 CMake 配置（g++ 15.2.0，CMake 4.2.3）。**port-v5 证据**。
- `clang-build-summary.txt` / `clang-configure.log` / `clang-ctest.log`：clang++ 22.1.2 全量
  构建摘要（0 error；告警 52297 条全部来自上游旧代码、cxx14 头 0 条；`real 664.29 s`）与
  `ctest -j1`（255/255，`real 2.72 s`）。**port-v5 证据**；1.1.0 快照未重跑 clang 全量。clang 完整构建日志体积过大，仅存摘要。
- `replace-stats-phase1.json`：facility 级替换统计（transform `--dry-run` 口径；为 compat 简化
  前的旧统计，仅作历史对照）。
- `build-final-incremental.log`：更早轮次（`eaa82dc`）的增量构建（0 error），保留供对照，**不代表当前基线**。

**当前快照重跑摘要（`5c2cfafe`，g++ 15.2，干净构建目录 `.../cxx14-110-reports-run/rv3-build`）**：
配置 rc=0；构建 rc=0、0 error / 5 warning（`range/v3/detail/variant.hpp:327`）；`ctest -j2`
**255/255 通过、0 failed**（real 0.99 s）；`-j2` 配置+构建墙钟 236.7 s。clang++ 全量构建、
宿主 std 基线、trait 矩阵为 port-v5（`9b062289`）证据，本快照未重跑。

历史基线（供追溯，不再是当前口径）：`eaa82dc` → `fbe61649` → `7fd6b228` → port-v5 `9b062289`
→ 1.1.0 快照 `5c2cfafe`。构建目录不在仓库内：
`/home/wpx/桌面/tmp/.comment-clean/ex-rangev3/{build,build-clang,build-baseline}`（port-v5 旧目录；
1.1.0 重跑目录见上）。全流程未使用系统 /tmp。
