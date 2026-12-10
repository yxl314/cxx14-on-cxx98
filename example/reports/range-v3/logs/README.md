# 日志清单（run: g++ 15.2, -std=c++14, Release, 单核串行）

- `baseline-build.log` / `baseline-ctest.log`：未修改 worktree 树的基线（0 error / 5 warning / 255-255）。
- `build-full.log`：清空 build 目录后的最终全量移植构建（0 error / 5 warning，全部 variant.hpp:327）。
- `ctest.log`：最终 `ctest -j1`（100% tests passed, 0 failed out of 255）。
- `configure.log`：最终 CMake 配置。
- `replace-stats-phase1.json`：facility 级替换统计（脚本 `--dry-run` 口径）。
- `build-final-incremental.log`：最后一轮增量构建（0 error），保留供对照。

构建目录不在仓库内：`/home/wpx/桌面/tmp/.comment-clean/port-range-v3/build`。
全流程未使用系统 /tmp。
