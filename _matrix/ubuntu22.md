# ubuntu22 平台矩阵 · 工具链与环境探测（task-51）

> 主机：`ssh ubuntu22`（192.168.253.128，Ubuntu 22.04.5 LTS x86_64，内核 6.8.0-136-generic）
> 采集时间：2026-12-07 21:50–22:15（task-51）。本文件记录环境事实、ssh 可观测性与可复跑入口；
> **16 配置矩阵结果与归因见 `_matrix/ubuntu22-report.md`**。
> 本轮运行时该机被并行矩阵占满（load 23–36 / 4 vCPU、3GB RAM），sshd 会话大量 banner timeout。

## 1. 工具链事实

| 项 | 值 | 说明 |
|---|---|---|
| OS / 内核 | Ubuntu 22.04.5 LTS / 6.8.0-136-generic x86_64 | 22.04 LTS 基线 |
| CPU / 内存 | **4 vCPU** / **3 GiB**（实测 2GB used、0 free） | 并行矩阵下内存极紧，构建需 `-j1/-j2` |
| gcc / g++ | **11.4.0**（`11.4.0-1ubuntu1~22.04.3`） | 矩阵 gcc 组所用 |
| clang / clang++ | **14.x**（2026-12-07 早前探测 `clang version 14` 记录） | 矩阵 clang 组所用（本轮 ssh 拥塞未再取到 `--version` 全行） |
| CMake | **3.22.1** | 支持 `-S/-B`、`cmake --build`、`ctest --test-dir`（runner 走新路径） |
| Python | 3.10（早前探测） | 门禁脚本可用 |
| 32 位 multilib | 早前矩阵（smoke 轮）已用 32 位配置跑过；本轮因 ssh 拥塞**未再单独实测** | 主矩阵仍会尝试 32 位配置并记录结果 |
| git | 可用 | runner 用 `git archive HEAD` 传快照 |

## 2. ssh 可观测性（关键现象）

该机在 2026-12-07 21:50 之后长期处于被并行矩阵占满状态，表现为：

| 时间 | 探测 | 现象 |
|---|---|---|
| 21:52 | `_matrix/bin/ssh -o ConnectTimeout=15 ubuntu22 'echo OK; nproc; …'` | 无输出（40s 超时被杀） |
| 21:53:19 / 21:54:14 / 21:55:09 | 3 次 `ConnectTimeout=20` + `timeout 45` | 全部 rc=124（超时） |
| 21:55 | `ping -c2 192.168.253.128` | **0% 丢包**，RTT 155–838ms（网络可达，但抖动大） |
| 21:55 | `bash /dev/tcp/192.168.253.128/22` banner grab | **TCP_OK**（22 端口可连），banner 数据 8s 内未到 |
| 21:56 | `ssh -v` | TCP 建立 → 远端 banner `OpenSSH_8.9p1 Ubuntu-3ubuntu0.18` 正常 → kex/公钥认证成功 → **认证后会话分配卡住**（不是密钥/网络问题） |
| 21:57:55 | `timeout 300 ssh 'echo OK; uptime; nproc'` | **成功**（耗时约 36s）：`load average: 23.13, 24.91, 36.26`；`nproc=4` |
| 22:02 | 环境采集（部分成功） | `Ubuntu 22.04.5 LTS`、`6.8.0-136-generic`、`gcc/g++ 11.4.0`、`nproc=4`、`free -g`：total 3 / used 2 / free 0 |
| 22:04:28–22:08:35 | 6 次 `timeout 60 ssh 'echo OK'` | 全部 banner timeout |
| 22:00 | `_matrix/run_matrix.sh ubuntu22 ubuntu22-gcc-O2-64 …` | 快照传输阶段 banner timeout → 该配置未能开始 |

| 22:29–22:36 | `_matrix/ubuntu22_all.sh` 有界门（20 次探测） | **22:36:16 GATE=OK**（短暂窗口） |
| 22:36–22:47 | 矩阵快照传输（gcc-Debug-64 / gcc-O2-64） | 22:47 快照传输成功（远端 `~/cxx14-matrix/ubuntu22-gcc-O2-64` 建立） |
| 22:47–23:15 | 构建/ctest 结果汇总 + 单配置重试（900s） | 全部 banner timeout / rc=124，结果取不回 |
| 23:15 | 最终单配置尝试（`timeout 900`） | 停在传输/构建阶段，超时 |

**判定**：网络层与 sshd 认证层均正常；失败点是**主机资源耗尽时 sshd 会话/命令分叉被饿死**
（`load avg 36 / 4 cores`，300%+ 超载）。属 **INFRA 环境不可达/极不稳定，非代码失败**；
非 ubuntu22 平台缺陷证据（其早前 smoke 轮 `smoke-ubuntu22-v2` 为 **335/335 PASS**，见
`_matrix/results/smoke-ubuntu22-v2.txt`；而同一时段的矩阵负载由 8 个并行队友矩阵贡献）。

### 2.1 负载来源（可审计）

同期该机 `~/cxx14-matrix/` 下有 11 个并行队友矩阵工作目录（`fix-u22-gcc11-O0-64`、
`hunt-*`、`atomic-fix-*`、`util-ut-*` 等），叠加 8 个并行队友任务，4 vCPU 主机被
占满；不是 ubuntu22 的 sshd/OS 缺陷。

## 3. 可复跑入口

在冻结快照仓库根执行（本任务冻结于 main `4c8587f`，`_wt/u22-frozen`）：

```bash
export PATH="$PWD/_matrix/bin:$PATH"          # 绕过本机 ssh_config 权限问题（ssh 包装器）
export CXX14_REPO="$PWD"                       # 结果落 $PWD/_matrix/results/

# 单配置（16 个之一）
bash _matrix/run_matrix.sh ubuntu22 ubuntu22-gcc-O2-64 gcc g++ O2 64
bash _matrix/run_matrix.sh ubuntu22 ubuntu22-clang-O3-32 clang clang++ O3 32

# 全 16 配置（gcc11/clang14 × Debug/O1/O2/O3 × 64/32，带 ssh 重试与逐配置日志）
bash _matrix/ubuntu22_all.sh                   # 日志: _matrix/logs/ubuntu22-all.log
```

> `_matrix/ubuntu22_all.sh` 先做有界可达性门（20 次探测 ≈15 分钟；不可达则打印
> `GATE=UNREACHABLE` 并退出 2，**INFRA-N/A 而非代码失败**），可达后按优先级顺序
> （O2→O3→O1→Debug × gcc/clang × 64/32）逐配置执行，每个配置最多 3 次尝试；
> 结果文件 `_matrix/results/ubuntu22-*.txt`。

## 4. 与 lead 基线的对照

| 基线 | 结果 | 来源 |
|---|---|---|
| `smoke-ubuntu22-v2`（2026-12-07 17:42） | **335/335 PASS**，warns=48（既有基线告警，已按 lead-findings L-4~L-9 分派模块修复） | `_matrix/results/smoke-ubuntu22-v2.txt` |
| lead 口述 gcc11 O2-64 | 335/335 PASS | 本任务背景 |

## 5. 32 位 multilib 判定

- 早前 smoke 轮次已在该机跑过 32 位配置（`-m32`），矩阵命令可执行；
- 本轮因 ssh 拥塞未再单独执行 `-m32` ABI 探针，矩阵中的 32 位配置执行结果以
  `_matrix/results/ubuntu22-*.txt` 为准（能跑到 ctest 即证明 32 位工具链可用）。
