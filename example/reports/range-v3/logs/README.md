# 日志清单（复验：main `9b062289`；g++ 15.2 / clang++ 22.1，-std=c++14，Release，单核串行）

- `baseline-build.log` / `baseline-ctest.log`：未修改原版树（`third_party/example/range-v3`，
  宿主 std）的基线复验（0 error / 5 warning / 255-255，real 350.13s / 2.06s）。
- `build-full.log`：清空 build 目录后的最终全量移植构建（g++ 15.2；**compat 简化后**：
  0 error / 5 warning，全部 `variant.hpp:327`；`real 475.54s` @ `-j1`）。
- `ctest.log`：最终 `ctest -j1`（g++ 构建；100% tests passed, 0 failed out of 255；`real 3.01s`）。
- `configure.log`：最终 CMake 配置（g++ 15.2.0，CMake 4.2.3）。
- `clang-build-summary.txt` / `clang-configure.log` / `clang-ctest.log`：clang++ 22.1.2 全量
  构建摘要（0 error；告警 52297 条全部来自上游旧代码、cxx14 头 0 条；`real 664.29s`）与
  `ctest -j1`（255/255，`real 2.72s`）。clang 完整构建日志体积过大，仅存摘要。
- `replace-stats-phase1.json`：facility 级替换统计（transform `--dry-run` 口径；为 compat 简化
  前的旧统计，仅作历史对照）。
- `build-final-incremental.log`：旧轮（eaa82dc）最后一轮增量构建（0 error），保留供对照。

复验基线：main `9b062289`（R4 type_traits 内建化 + compat 简化；历史：`7fd6b228`、`fbe61649`、
`eaa82dc`）。构建目录不在仓库内：
`/home/wpx/桌面/tmp/.comment-clean/ex-rangev3/{build,build-clang,build-baseline}`。
全流程未使用系统 /tmp。
