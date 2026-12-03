# honor 最终矩阵执行报告（8 组，jobs=4 编译并发）

> **当前有效结果**：本文是 `main = 04707b3`（库含 B6 `36fe541`、工具为 jobs=4 编译并发）
> 在 honor 真机上的**最终 8 组真实矩阵结果**，不是历史快照。此前 SIGSEGV/连接中断/
> 串行旧轮次均为 invalid partial，已归档到 `final-matrix-invalidated/`，不得与本文混用。

- 日期：2026-12-03（UTC 07:24:38–07:43:35；本地 +0800 15:24:38–15:43:35）
- 基线：`main = 04707b3`；库/测试基线 `36fe541`（B6：AArch64 sret 返回类型修复）
- 工作树：`/home/wpx/桌面/tmp/platform-team/m130`（`platform/m130`）
- 执行机：honor `honor@192.168.5.30`，Ubuntu 24.04.5 LTS PRoot aarch64，
  8 核 / 约 15 GB（本轮按 4 核编译并发），g++ 13.3.0、clang++ 18.1.3、python3 3.12.3
- 范围：`gcc64` / `clang64` × `Debug/O1/O2/O3` = **8 组**；aarch64 无 32 位，8 个 32 位组合
  为组表未列的结构性缺失（不执行、不伪造 UNSUPPORTED、不计入通过）
- 执行器：`tools/cross_matrix/drive_matrix.sh --jobs 4`：**仅编译 TU 并发 4**；链接与测试
  仍单进程串行（`run_group.py` 的 `--jobs 4` 只作用于编译阶段，JSON 记录
  `compile_jobs=4, serial=true`）
- 结果：**8/8 组 PASS，688/688 用例 PASS，0 fail**；`EXIT=0`，无 allowlist/skip

## 1. 执行命令与配置

```bash
cd /home/wpx/桌面/tmp/platform-team/m130
HONOR_ROOT=/home/honor/cxx14-matrix-work-j4b \
  tools/cross_matrix/drive_matrix.sh --only honor --jobs 4 \
  --results /home/wpx/桌面/tmp/final-matrix/honor
```

- 本轮使用全新远程 root `/home/honor/cxx14-matrix-work-j4b`（不使用旧 j4，避免旧 JSON/
  旧目录残留）；本地结果目录 `/home/wpx/桌面/tmp/final-matrix/honor`（桌面持久磁盘，未写 `/tmp`）。
- 机器锁：`/home/honor/cxx14-matrix-work-j4b.honor.lock`，`flock -w 21600` 获取成功；
  honor 上仅一个 `run_groups.sh` + 一个 `run_group.py --jobs 4`，无同机并发矩阵。
- 8 组按 `GROUP-START`/`GROUP-END` UTC 时间戳串行；每组完成后再启动下一组。

## 2. 真实 8 组结果（summary.tsv）

| host | label | opt | pass | fail | total | warnings | elapsed(s) | status |
|---|---|---|---|---:|---:|---:|---:|---:|---|
| honor | gcc64 | Debug | 86 | 0 | 86 | 173 | 128.2 | PASS |
| honor | gcc64 | O1 | 86 | 0 | 86 | 181 | 202.7 | PASS |
| honor | gcc64 | O2 | 86 | 0 | 86 | 173 | 114.5 | PASS |
| honor | gcc64 | O3 | 86 | 0 | 86 | 173 | 108.3 | PASS |
| honor | clang64 | Debug | 86 | 0 | 86 | 0 | 49.3 | PASS |
| honor | clang64 | O1 | 86 | 0 | 86 | 0 | 57.0 | PASS |
| honor | clang64 | O2 | 86 | 0 | 86 | 0 | 125.5 | PASS |
| honor | clang64 | O3 | 86 | 0 | 86 | 0 | 348.2 | PASS |
| **合计** | | | **688** | **0** | **688** | | **1133.7** | **8/8 PASS** |

- gcc 组 warning 173/181/173/173 来自 `types.hpp` 既有的 C++98 `long long` 扩展告警
  （`-Wlong-long`），不是失败；clang 组 0 warning。
- 每组 JSON 均有 `compile_jobs=4`、`serial=true`，`results` 数组 86 项，`failures=[]`。

## 3. 真实耗时

- 驱动侧墙钟：`2026-12-03T07:24:38Z` → `07:43:35Z` = **18 分 57 秒**（1137 s）。
- 8 组组内 elapsed 合计 **18 分 53.7 秒**（1133.7 s）；首组 gcc Debug 128.2 s，
  末组 clang O3 348.2 s。
- 与旧串行（`--jobs 1`）试跑对比：旧轮单组约 12–25 分钟；本轮 8 组总墙钟不到 19 分钟。
  提速来自编译 TU 并发 4，**测试仍严格单进程串行**，不改变用例执行语义。

## 4. B6：AArch64 `Future.promise_future` SIGSEGV 已修复

- 问题：aarch64 AAPCS64 的间接返回值（sret）指针在 x8；`itanium.hpp` 用
  `void(void*)` 声明宿主 `std::current_exception()`，把返回缓冲区错放到 x0，
  导致 `Future.promise_future` 在 honor 上直接 SIGSEGV（rc=139）。
- 修复：`36fe541` 新增 AArch64 sret 返回类型分支，其他架构分支保持不变。
- 本矩阵验证：8 组全部包含 `unit_concurrency_future_test`，结果均 **PASS**；
  各组 86/86 全绿，未出现 SIGSEGV。旧 SIGSEGV/中断 partial 已全部归档为
  `final-matrix-invalidated/honor-sigsegv-round`、`honor-connreset-partial`、
  `honor-slow-partial` 等，**不得作为有效结果**。

## 5. 汇总重建与完整性核对

```bash
# 驱动自然退出已写 EXIT=0；再跑一次只重建汇总，不执行测试
tools/cross_matrix/drive_matrix.sh --only honor \
  --results /home/wpx/桌面/tmp/final-matrix/honor --summarize-only
# rc=0；summary 仍 8 行 PASS；EXIT 仍 0
```

核对结果：

- `summary.tsv`：8 行 host/label/opt 全覆盖，全部 `status=PASS`，`fail=0`；
- `EXIT`：**0**；
- JSON：8 个（`honor-gcc64-*` / `honor-clang64-*`），每个 `pass=86 fail=0 total=86`；
- `serial.log`：`LAUNCH`（07:24:38Z）→ `DONE remote rc=0`（07:43:35Z）；
- `honor.log`：`HOST-START` → 8×`GROUP-START/END` → `HOST-DONE combos=8 fail=0` → `LOCK-RELEASE`；
- `exclusions.tsv`：0 项（32 位 8 组是组表未声明的结构性排除，不是 `--exclude` 放行）。

## 6. 证据路径（桌面磁盘）

```text
/home/wpx/桌面/tmp/final-matrix/honor/
├── EXIT                         # 0
├── summary.tsv                  # 8 行真实 PASS
├── serial.log                   # LAUNCH/DONE + UTC
├── honor.log                    # 锁/8 组起止/HOST-DONE
├── honor.console.log
├── plan/honor.tsv               # 8 组计划
├── exclusions.tsv               # 0 项
└── honor/honor-{gcc64,clang64}-{Debug,O1,O2,O3}.{json,log,fail.log}
```

- 汇总重建日志：`/home/wpx/桌面/tmp/honor4b.summarize.log`
- 驱动控制台日志：`/home/wpx/桌面/tmp/honor4b.drive.log`
- 旧无效轮次归档：`/home/wpx/桌面/tmp/final-matrix-invalidated/honor-*`

## 7. 边界

- 只执行 honor 8 组；未重跑其他设备，未跑 MSVC；本轮无库代码/测试修改（B6 已在
  `36fe541` 合入，本报告只记录结果）。
- 无 allowlist/baseline/skip；失败项为 0，若出现失败会按真实 fail 计数记录，不以任何
  方式转为通过。
