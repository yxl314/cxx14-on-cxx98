# honor 矩阵执行前参数与锁冒烟（预检记录）

> **历史证据（非当前基线，不得作为豁免依据）**：本文是 `main = 46657a5` 时点的 honor
> **dry-run / 锁冒烟**记录：未编译库、未跑测试、未启动矩阵。文中 PASS 均指 dry-run 校验脚本/
> 环境探测通过，不代表库或矩阵通过；当前基线/环境可能已变化，本文数字
> **不得引用为“已通过/可放行”依据**，也不构成 allowlist/baseline/skip 豁免口径。
> 历史快照统一索引见 [历史文档索引](历史文档索引.md)。

> 基线：`main = 46657a5`；工作树 `/tmp/platform-team/p53`（分支 `platform/p53`）。
> 范围：**只做 dry-run 与锁冒烟**；未跑库测试、未跑 ctest、未启动矩阵、未编译库代码。
> 历史结论：honor 默认参数已按 P28 预检修正，`--only honor --opts "" --dry-run` 真实输出 **8 组**；
> 机器锁在 honor 真机上验证了“持锁期间第二进程被阻塞、释放后可获取”；工具链路径/版本均可用。
> 未确认项见 §7（其中 **ssh 免密未配置** 是最终矩阵执行前必须解决的前置条件）。

## 1. 修正前后的 dry-run（真实输出摘要）

修正前（默认参数不符合 honor 实际）：

```text
$ tools/cross_matrix/drive_matrix.sh --only honor --opts "" --dry-run
== dry-run：opts=[] hosts=[honor] jobs=1 lock_timeout=21600s
-- [honor] style=remote root=/home/wpx/cxx14-p7-matrix python=python3 combos=0
== dry-run：理论 0，组表有效 0，P28 排除 0，组表未列 0
```

问题：`--opts ""` 被当成“零个优化档”（0 组）；`HONOR_GROUPS` 沿用 Linux 四组（含 32 位）；
`HONOR_SSH=honor` 只解析到无密码登录的别名；`HONOR_ROOT=/home/wpx/...` 不是 honor 可写路径。

修正后（本任务改动见 §6）：

```text
$ tools/cross_matrix/drive_matrix.sh --only honor --opts "" --dry-run
== dry-run：opts=[Debug O1 O2 O3] hosts=[honor] jobs=1 lock_timeout=21600s
-- [honor] style=remote root=/tmp/cxx14-p7-matrix python=python3 combos=8
     combo: gcc64	Debug
     combo: gcc64	O1
     combo: gcc64	O2
     combo: gcc64	O3
     combo: clang64	Debug
     combo: clang64	O1
     combo: clang64	O2
     combo: clang64	O3
== dry-run：理论 16，组表有效 8，P28 排除 0，组表未列 8（未列项须写入 P28 排除清单，不在执行器伪造 UNSUPPORTED）
```

- **honor 有效组合 = 8**：aarch64 仅 64 位 → `gcc64`/`clang64` × `Debug/O1/O2/O3`。
- “组表未列 8”即 `gcc32`/`clang32` × 4 档（aarch64 无 32 位工具链/运行库），对应 P28 排除口径；
  执行器不生成假结果、不伪造 UNSUPPORTED。
- 生成脚本（dry-run 打印，未执行）静态检查通过：`bash -n` OK；无未替换占位符 `<...>`；
  `GROUP-START` 循环体 1 处（按 8 组展开执行）。

## 2. honor 参数核对（生成脚本真实内容）

| 项 | 值 | 证据（生成脚本/环境） |
|---|---|---|
| `HONOR_SSH` 默认 | `honor@192.168.5.30` | `drive_matrix.sh` 默认值 |
| `HONOR_ROOT` 默认 | `/tmp/cxx14-p7-matrix` | 生成脚本 `ROOT=/tmp/cxx14-p7-matrix`；`cd "$ROOT"` 失败会 exit 9 |
| `HONOR_PY` 默认 | `python3` | 生成脚本 `PY=python3` |
| `HONOR_GROUPS` 默认 | `gcc64`/`clang64`（仅 64 位） | 生成脚本 here-doc 组表两行 |
| 构建/结果位置 | honor `/tmp`（不写仓库） | `ROOT`/`OUT` 均在 `/tmp` |
| 构建并发策略 | `CMAKE_BUILD_PARALLEL_LEVEL=2`；`MAKEFLAGS=-j2` | 生成脚本 export 行 |
| 测试串行 | `--jobs 1`（run_group 单进程逐用例） | 生成脚本 `JOBS=1` 与 run_group 调用 `--jobs "$JOBS"` |
| 机器锁 | `/tmp/cxx14-matrix-honor.lock`，`flock -w 21600`（无 flock 退化 `mkdir` 原子锁） | 生成脚本 `LOCK=...` + lock_acquire |
| 时间戳证据 | 锁等待/获取/释放、GROUP-START/END、HOST-DONE 均 UTC | 生成脚本 `ts()` 与各处 echo |
| 优化档传递 | `--opt Debug/O1/O2/O3` 显式传 run_group，真实 flags 写入 JSON | 生成脚本 run_group 调用 |

## 3. honor 真机轻量确认（未编译库、未跑测试）

```text
WHO=honor          UNAME=Linux aarch64       NPROC=8
TMP=452G total, 233G avail                   /tmp writable
python3=/usr/bin/python3  Python 3.12.3
cmake=/usr/bin/cmake      cmake version 3.28.3
ninja=/usr/bin/ninja      1.11.1
g++=/usr/bin/g++          g++ (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0
clang++=/usr/bin/clang++  Ubuntu clang version 18.1.3 (1ubuntu1)
flock=/usr/bin/flock      util-linux 2.39.3
git=/usr/bin/git          git version 2.43.0
```

- `nproc=8` 为硬件核数；矩阵策略仍按 **2 核** 约束（构建 -j2、测试 -j1），此策略在驱动脚本中固定。
- honor 为 PRoot aarch64（Android 上 Ubuntu 24.04.5 环境），`/tmp` 可写且空间充足（233G 可用）。

## 4. 机器锁冒烟（honor 真机，真实输出）

方式：会话 A 对 `/tmp/cxx14-matrix-honor.lock` 持 `flock` 4 秒；会话 B 在 A 持锁期间尝试
`flock -n`（预期阻塞失败），A 释放后再次尝试（预期成功）。

```text
B-TRY 2026-12-03T01:44:55Z
B-RESULT=blocked(expected while held)
--- A log:
A-LOCK-ACQUIRED 2026-12-03T01:44:55Z mode=flock pid=28221
A-LOCK-RELEASE 2026-12-03T01:45:06Z
B-AFTER 2026-12-03T01:45:05Z
B-ACQUIRED
B-RESULT=acquired(after release)
```

结论：honor 真机 `flock` 可用；同一台机器同一时间只允许一个矩阵进程的口径成立。

## 5. 与 matrix_plan 的一致性

- `tools/cross_matrix/matrix_plan.json` 中 honor 为 **8 组**（`honor-gcc-64-*` / `honor-clang-64-*`），
  与 dry-run 8 组一致；执行方式 `run_group.py`、`--jobs 1`、锁 `/tmp/cxx14-matrix-honor.lock` 一致。
- `tools/cross_matrix/validate_matrix_plan.py` 校验：**4873 项，失败 0，PASS**（92 组/20 排除/2 MSVC 单列、
  命令模板与执行器参数一致、honor 仅 64 位/2 核口径完整）。
- matrix_plan 中 honor 远端根已从 `/home/wpx/...` 修正为 `/tmp/cxx14-p7-matrix`；hosts 元数据
  `honor.groups` 收敛为 `gcc64`/`clang64` 两组。

## 6. 本任务改动（最小修正，均在 tools/cross_matrix/ 与 docs/）

1. `tools/cross_matrix/drive_matrix.sh`
   - `HONOR_SSH` 默认 `honor@192.168.5.30`；
   - `HONOR_ROOT` 默认 `/tmp/cxx14-p7-matrix`（honor 只写 /tmp，不写仓库）；
   - `HONOR_GROUPS` 默认仅 `gcc64|g++|` 与 `clang64|clang++|`（aarch64 无 32 位，不再沿用 Linux 四组）；
   - `--opts ""` 显式空串视为默认四档 `Debug O1 O2 O3`（修正“0 组”）。
2. `tools/cross_matrix/matrix_plan.json` / `matrix_plan.md`
   - honor 远端根统一 `/tmp/cxx14-p7-matrix`（仅 honor 组；其它主机各自根不变）；
   - `hosts.honor` 的 `base/root` 同步、`groups` 收敛为 64 位两组、`cxx32` 置空。
3. `tools/cross_matrix/validate_matrix_plan.py`
   - `HOST_EXPECT.honor.root` 与 `HONOR_GROUPS`（仅 64 位）同步执行器事实，校验仍 PASS。
4. `tools/cross_matrix/README.md`
   - 环境变量默认表与 honor 已知边界更新：honor 目标/远端根/工具链版本/8 组 dry-run 口径、
     “组表未列 8”=P28 排除、`--opts ""` 语义、ssh 密码登录前置条件。

提交校验命令：

```bash
bash -n tools/cross_matrix/drive_matrix.sh
python3 tools/cross_matrix/validate_matrix_plan.py
tools/cross_matrix/drive_matrix.sh --only honor --opts "" --dry-run
```

## 7. 未确认项与执行前前置条件（如实列出）

1. **honor ssh 免密未配置**：`ssh -o BatchMode=yes honor@192.168.5.30` 返回
   `Permission denied (publickey,password)`；当前仅密码登录（`sshpass`）可用。
   `drive_matrix.sh` 使用 `BatchMode=yes` 且无密码通道 → **最终矩阵前需配置免密 key，
   或把 `HONOR_SSH` 换成等价的 ssh 封装**，否则 honor 的 8 组会因 ssh 不可达而失败/跳过——该跳过是**运行失败记录，不是豁免**，必须修复连通性后重跑。
2. **未验证 honor 上 run_group.py 的实际编译/运行**：本任务只做 dry-run/锁冒烟；
   库测试与矩阵未执行（符合任务边界）。honor 的 Python 3.12 / aarch64 编译器与 `run_group.py`
   兼容性、PRoot 下子进程/文件系统行为需在最终矩阵首次执行时观察。
3. **2 核策略的实际约束效果**：脚本导出 `CMAKE_BUILD_PARALLEL_LEVEL=2`/`MAKEFLAGS=-j2`；
   本矩阵走 `run_group.py` 单进程（不构建 CMake），实际为单进程编译+运行，满足“≤2 核”；
   但未在 honor 上实测 CPU 占用/并发，最终矩阵时需记录。
4. 首次测试中出现一次 ssh 连接被远端关闭（重试即正常），属偶发网络/会话因素，未影响结论；
   长矩阵执行时建议加重试/保持连接参数（驱动已用 `ServerAliveInterval` 未配置，可后续增强）。
5. “理论 16 / 组表有效 8 / 未列 8”的口径说明：驱动理论值按“4 组 × 4 档”通用公式计算；
   honor 实际仅 2 组（64 位），32 位 8 组为客观不存在（P28 排除）。最终矩阵报告口径应为
   “honor 有效 8 组，32 位 8 组排除”，不要写成 UNSUPPORTED 执行结果。
