# 全设备矩阵 dry-run 总检（task-56）

> **历史证据（非当前基线，不得作为豁免依据）**：本文是 `main = 7f1853b` 时点的全设备矩阵
> **dry-run 工具自检快照**：只校验矩阵组表/命令模板/机器锁口径，**未编译库、未跑测试、未启动矩阵**。
> 文中 PASS 均指 dry-run 校验脚本通过，不代表库或矩阵通过；当前基线/代码已变化，本文数字
> **不得引用为“已通过/可放行”依据**，也不构成 allowlist/baseline/skip 豁免口径。
> 历史快照统一索引见 [历史文档索引](历史文档索引.md)。

- 基线：`main = 7f1853b`（P41 修复、P44/P49/P53 工具/计数更新后）
- 工作树：`/tmp/platform-team/p56`（分支 `platform/p56`）；**只做 dry-run，不跑库测试、不启动矩阵**
- 证据目录：`/tmp/p56-evidence/`（dry-run 原始日志、7 台生成脚本、校验器输出、run_group/MSVC 探针）
- 环境：Bash 5、Python 3.14、g++ 15.2（仅用于脚本自身 dry-run，未编译库测试）

## 1. 全设备 dry-run 真实数字（92 组）

命令（真实执行，未联网/未打包）：

```bash
tools/cross_matrix/drive_matrix.sh --dry-run --results /tmp/p56-evidence/dry-all-final
```

真实输出（`/tmp/p56-evidence/drive-dry-all-final.log`）：

| # | 设备 | style | root | python | 组合数 |
|---|---|---|---|---|---|
| 1 | ubuntu26 | local | `/tmp/platform-team/p56`（= $REPO） | `python3` | **16** |
| 2 | ubuntu22 | remote | `/home/wpx/cxx14-p7-matrix` | `python3` | **16** |
| 3 | ubuntu16 | remote | `/home/wpx/cxx14-p7-matrix` | `python3` | **16** |
| 4 | centos6 | remote | `/home/wpx/cxx14-p7-matrix` | `/usr/local/bin/python3.11` | **16** |
| 5 | win11 | win | `/c/Users/wpx/p7-matrix` | `/ucrt64/bin/python3` | **12** |
| 6 | macos | remote | `/Users/wpx/cxx14-p7-matrix` | `python3` | **8** |
| 7 | honor | remote | `/tmp/cxx14-p7-matrix` | `python3` | **8** |
| | **合计** | | | | **92** |

```text
== dry-run：理论 112，组表有效 92，P28 排除 0，组表未列 20
   （未列项=组表未声明的结构性排除，口径见 matrix_plan.json；不在执行器伪造 UNSUPPORTED）
```

### 1.1 理论 112 / 有效 92 / 排除 20 对账

- 理论 = 7 设备 × {gcc,clang} × {64,32} × {Debug,O1,O2,O3} = **112**；
- `matrix_plan.json`（P28 预检固化）：`effective_combos=92`、`excluded_combos=20`、`msvc_combos=2`；
- 组表未列 **20 = P28 排除 20**，逐项一致：
  - win11 clang32 × 4（mingw32 无 clang++；ucrt64 clang++ 无 32 位目标库）；
  - macos gcc32/clang32 × 8（macOS 15 SDK 无 i386 slice，-m32 链接失败）；
  - honor gcc32/clang32 × 8（aarch64 无 -m32；clang++ 缺 32 位 ARM crt）；
- 逐设备理论：ubuntu26/22/16/centos6/win11/macos/honor 各 16；有效 = 16/16/16/16/12/8/8；
- **不伪造 UNSUPPORTED**：`matrix_plan.json` 中 `UNSUPPORTED` 0 处；7 台生成脚本 0 处；
  组表只列真实存在的工具链，不存在的 32 位组不生成假结果、不计入有效数；
- 校验器：`python3 tools/cross_matrix/validate_matrix_plan.py` → **4873 项校验，失败 0，PASS**
  （92+20=112 自洽、92 组 run_group 命令模板、锁/串行/honor -j2/MSVC 单列口径）。

## 2. 每台机器生成脚本静态检查（dry-run 打印、未执行）

对 7 台分别执行 `drive_matrix.sh --only <host> --dry-run`，提取“将执行的脚本”后做
`bash -n`/占位符/内容检查；原始脚本与日志在 `/tmp/p56-evidence/scripts/<host>.sh`、
`/tmp/p56-evidence/hosts/<host>.log`。

| 检查项 | 结果（7 台全 PASS） |
|---|---|
| `bash -n` | 7/7 OK（driver 自身亦 `bash -n` OK） |
| 机器锁 | 均 `/tmp/cxx14-matrix-<host>.lock`；`flock -w "$LOCK_TIMEOUT" 9`，无 flock 退化 `mkdir "$LOCK.d"`；`LOCK_TIMEOUT=21600`，超时 `exit 75` |
| 锁/串行证据 | `LOCK-WAIT/LOCK-ACQUIRED/LOCK-RELEASE/GROUP-START/GROUP-END/HOST-DONE` 均带 `date -u` UTC 时间戳；`set -uo pipefail` + `trap` 释放 |
| 测试串行 | `JOBS=1`；run_group 调用 `--jobs "$JOBS"`；run_group 单进程逐用例（不使用 ctest -jN） |
| 优化档 | 脚本 `OPTS=Debug O1 O2 O3` 显式循环；每组传 `--opt "$opt"`；真实 flags 写入 JSON |
| 位宽 flags | Linux 组表含 `gcc32|g++|-m32`、`clang32|clang++|-m32`；win 32 位用 `mingw-gcc32` 工具链（无需 -m32）；mac/honor 仅 64 位 |
| 构建/结果路径 | 本机 `$REPO`；远端常量根、honor `/tmp`、win `/c/Users/wpx/p7-matrix`；每组 `--out /tmp/cxx14-grp-<tag>`、`--json "$OUT/$tag.json"`、`--fail-log "$OUT/$tag.fail.log"` |
| 失败日志 | 每组合固定 `<results>/<host>/<host>-<label>-<opt>.{json,log,fail.log}` |
| 退出码 | 逐组 `PIPESTATUS[0]` 判 rc、失败置 `FAIL=1`，脚本 `exit $FAIL`；driver 汇总失败 exit 1 |
| 占位符 | 7 台脚本均无未替换 `<...>`、`$REPO`/`$HONOR_*`/`$CXX14_*` 残留（honor 的 HONOR_PY 已展开为实际值） |

### 2.1 每台特别项核对

| 设备 | 生成脚本核对项 | 结果 |
|---|---|---|
| ubuntu26 | `ROOT=/tmp/platform-team/p56`（本机 REPO）、local 直跑 | PASS |
| ubuntu22/16 | remote root `/home/wpx/cxx14-p7-matrix`、`python3` | PASS |
| centos6 | 老系统 python `/usr/local/bin/python3.11` | PASS |
| macos | `clang64` 用 `/usr/bin/clang++` + `-lc++abi`；`gnu-gcc14-64` 用 `/usr/local/bin/g++-14`；root `/Users/wpx/...` | PASS |
| win11 | MinGW `ucrt64/g++.exe`、`mingw32/g++.exe`、`ucrt64/clang++.exe`；root `/c/Users/wpx/p7-matrix`；脚本内 `export PATH=/ucrt64/bin:/mingw32/bin:...` | PASS |
| honor | root `/tmp/cxx14-p7-matrix`（只写 /tmp）；组表仅 `gcc64`/`clang64`（8 组）；导出 `CMAKE_BUILD_PARALLEL_LEVEL=2`、`MAKEFLAGS=-j2`；`python3` | PASS |

组表/优化档展开核对（脚本内 here-doc 组表 × 4 档）：ubuntu26/22/16/centos6 = 4 组×4=16；
win11 = 3 组×4=12；macos = 2 组×4=8；honor = 2 组×4=8，与 §1 完全一致。

`run_group.py` 单组探针（真实 dry-run，不编译）：

```text
--opt Debug --extra-flags=-m32 → flags=-std=c++98 -pthread -Wall -Wextra -pedantic -O0 -g -m32，TU=84
--opt O3                       → flags=... -O3，TU=84
--jobs 1                       → 单进程串行，TU=84（--jobs 为兼容参数，不并发）
```

## 3. MSVC 19.51 单列 2 组（独立 harness）dry-run

`tools/msvc/run_matrix.sh --arch "x64 x86" --dry-run --out /tmp/p56-evidence/msvc-dry` 真实输出：
archs x64/x86、host win11、机器锁 `/tmp/cxx14-matrix-win11-msvc.lock`、两条 `run_one.bat` 计划、
串行说明；**未 ssh**。但 dry-run 打印 `tests: 93`，而实际选择逻辑（`PUBLIC_TEST_DIRS` 过滤后）
为 **84**（当前公开模块运行时用例数，与 `CANONICAL_TESTS=84` 一致）。见 §5 缺口 2（tools/msvc，
不在本任务 write scope，未改）。

## 4. 本轮最小修正（tools/cross_matrix，不改执行行为）

1. `drive_matrix.sh` dry-run/最终汇总措辞：原“组表未列项须写入 P28 排除清单”改为
   “未列项=组表未声明的结构性排除，口径见 matrix_plan.json；不在执行器伪造 UNSUPPORTED”，
   与实际行为一致（`--exclude` 只匹配组表内组合，见 §5 缺口 1）。
2. `README.md` §6 / `matrix_plan.md` §5：明确 P28 结构性 20 组以 `matrix_plan.json` 的
   `excluded` 为权威清单，`--exclude` 仅用于组表内“工具链存在但预检失败”的组合。
3. `matrix_plan.json` / `matrix_plan.md` 的基线元数据由 `20bfe13` 同步为当前 `7f1853b`
   （清单内容已按 P44/P49/P53 更新，原基线字段过期）。
4. 未改测试/源码/库语义；`validate_matrix_plan.py` 在修正后仍 **4873 项失败 0 PASS**。

## 5. 缺口与剩余风险（如实列出）

1. **`--exclude` 无法消费结构性 20 组（已文档澄清，未改行为）**：用 20 组 canonical label 生成
   `host|label|opt|reason` 文件后 dry-run 仍报 `P28 排除 0 / 组表未列 20`，`exclusions.tsv` 为空；
   而组表内组合（如实测 `honor|clang64|O3`）可正常剔除并写 `exclusions.tsv`
   （honor 有效 16→7、排除 1）。最终矩阵报告应以 `matrix_plan.json` 的 `excluded` 记录这 20 组；
   若要求执行器自动写入 `exclusions.tsv`，需另做执行器增强（本任务只做 dry-run，未改）。
2. **MSVC dry-run 计数显示 93 ≠ 实际选择 84**：`tools/msvc/run_matrix.sh` dry-run 的 `NUM_DRY`
   用未过滤的 `find`（含 integration/composite、numeric、smoke 等 9 个非公开目录），实际运行用
   `PUBLIC_TEST_DIRS` 过滤后 84；`CANONICAL_TESTS=84` 与实际一致。属 dry-run 显示缺陷，
   tools/msvc 不在本任务 write scope，未修，建议后续把 `NUM_DRY` 对齐 `PUBLIC_TEST_DIRS`。
3. **文档陈旧引用（未改动，供后续统一）**：`docs/底层穿透与重复造轮子收敛报告.md` 第 44/262 行仍写
   `组表有效 100 / 组表未列 12`（P37 期旧数），当前为 `92/20`；本任务按范围只记录不改。
4. **未验证项（dry-run 天然不覆盖）**：win11 MSYS2 `flock` 可用性（脚本有 `mkdir` 退化路径，逻辑审查通过，
   未真机执行）；honor 默认为**密码登录** `honor@192.168.5.30`，正式矩阵前需配置免密 key 或等价封装
   （否则 `BatchMode=yes` 会 Permission denied）；三台远端（ubuntu22/16、centos6、macos、honor）本次未做 ssh
   连通性探测（dry-run 不联网），正式执行前需确认可达与磁盘空间。
5. **P28 排除原因来自预检快照**：本轮只核对清单与执行器一致性，未重新探测工具链（dry-run 不编译）；
   正式矩阵若设备环境变化，需先重跑 P28 预检并更新 `matrix_plan.json`。

## 6. 历史结论（dry-run 工具自检，非当前基线）

- **7 台设备 / 92 组有效组合的 dry-run 数字真实成立**：16+16+16+16+12+8+8 = 92，
  理论 112、P28 排除 20、92+20=112 自洽，`validate_matrix_plan.py` 4873 项 PASS；
- 每台机器锁、串行（`--jobs 1`/run_group 单进程）、四档 `--opt`、位宽 flags、路径、失败日志、
  `bash -n`/占位符全部通过静态核对；
- 组表未列 20 组与 P28 排除 20 组逐项一致，**无伪造 UNSUPPORTED**；
- 未跑库测试/全量/矩阵；本轮只改 tools/cross_matrix 的措辞/清单元数据，不改执行行为。

**建议**：正式矩阵前处理 §5 缺口 1/2/4（MSVC 计数显示修复、远端免密/可达性、exclusions 记录口径），
再按 `tools/cross_matrix/matrix_plan.md` 逐台执行。
