# ubuntu22 平台矩阵报告（task-51）

> 主机：`ssh ubuntu22`（192.168.253.128，Ubuntu 22.04.5 LTS，4 vCPU / 3 GiB，gcc 11.4，clang 14，CMake 3.22）
> 采集窗口：2026-12-07 21:50–23:15；冻结快照：main `4c8587f`（`_wt/u22-frozen`）。
> 环境事实与探测方法见 `_matrix/ubuntu22.md`。

## 1. 结论：**INFRA-N/A（环境不可达，非代码失败）**

16 配置矩阵（gcc 11.4 / clang 14 × Debug/O1/O2/O3 × 64/32）在本窗口内**未能取得任何完整
配置结果**：主机被 8 个并行队友矩阵占满（`load average 23–36 / 4 vCPU`、3 GiB 内存
`free=0`），sshd 在**认证完成后**的会话/命令分叉阶段被饿死，表现为 `banner exchange
timeout`、`Connection reset`、命令永不返回。网络层与 sshd 认证层均正常（见 §2），
**没有任何配置进入构建/测试阶段并失败**，因此不构成代码缺陷证据。

- 探测次数：**30+ 次 ssh 探测**（21:52–23:15），其中仅 1 次成功（21:57，耗时 36s；
  load 23/25/36）。
- 矩阵尝试：3 轮（含 1 轮有界门 + 每配置重试脚本），均卡在**快照传输或结果汇总**阶段；
  远端工作目录 `~/cxx14-matrix/ubuntu22-gcc-O2-64` 曾成功建立（22:47 快照传输成功），
  但构建/ctest 结果始终无法取回（后续 ssh 全部 banner timeout）。
- 配置结果文件：`_matrix/results/ubuntu22-*.txt` **0 个**（唯一一次 tee 产出为空文件，
  已删除，避免把「传输失败」记作「测试失败」）。
- 复跑入口：`_matrix/ubuntu22_all.sh`（有界可达性门 + 16 配置顺序执行 + 逐配置重试）；
  主机空闲时直接执行即可产出 `_matrix/results/ubuntu22-*.txt`。

## 2. 环境不可达证据（时间线）

| 时间 | 探测 | 结果 |
|---|---|---|
| 21:52 | `ssh ubuntu22 'echo OK; nproc; gcc --version…'` | 无输出，40s 超时 |
| 21:53–21:55 | 3 次 `ConnectTimeout=20` + `timeout 45` | 全部 rc=124（超时） |
| 21:55 | `ping -c2 192.168.253.128` | **0% 丢包**，RTT 155–838ms |
| 21:55 | `/dev/tcp/…/22` banner grab | **TCP_OK**；banner 8s 内未到 |
| 21:56 | `ssh -v` | TCP→banner（OpenSSH_8.9p1）→kex→公钥认证**全部成功**；**认证后会话分配卡住** |
| 21:57:55 | `timeout 300 ssh 'echo OK; uptime; nproc'` | **成功**（36s）：load 23.13/24.91/36.26，nproc=4 |
| 22:02 | 环境采集（部分） | Ubuntu 22.04.5 / 6.8.0-136 / gcc,g++ 11.4.0 / nproc=4 / 3GiB(2 used,0 free) |
| 22:04–22:08 | 6 次 `ssh 'echo OK'` | 全部 banner timeout |
| 22:10–22:19 | 有界重试探测 ×10 | 全部失败 |
| 22:29–22:36 | 有界门探测（20 次） | **22:36:16 GATE=OK** |
| 22:36–22:40 | gcc-Debug-64 / gcc-O2-64 快照传输 | 22:47 快照传输成功（远端目录建立） |
| 22:47–23:15 | 构建/ctest 结果汇总 + 单配置重试（900s） | 全部 banner timeout / rc=124，结果取不回 |

**根因判定**：主机资源耗尽（load 为核数 4–9 倍、内存 0 可用、swap 压力），导致 sshd
子进程调度饥饿；**非 ubuntu22 平台缺陷、非本项目代码失败**。同期主机上并存 11 个
其它队友矩阵工作目录（`~/cxx14-matrix/*`），负载来源可审计。

## 3. 本机 gcc 11 等价验证（替代证据）

本机（8 核，Ubuntu，gcc **11.5.0** —— 与 ubuntu22 的 gcc 11.4 同大版本）在**同一冻结
快照** `4c8587f` 上跑 gcc-11 矩阵（`_matrix/run_matrix.sh localhost … gcc-11 g++-11`）：

| 配置 | ctest | 结果 | 备注 |
|---|---|---|---|
| gcc-11 11.5.0 `Debug` 64 | 343/343 | **PASS**（rc=0） | warns=64* |
| gcc-11 11.5.0 `-O1` 64 | 343/343 | **PASS**（rc=0） | warns=64* |
| gcc-11 11.5.0 `-O2` 64 | 343/343 | **PASS**（rc=0） | warns=64* |
| gcc-11 11.5.0 `-O3` 64 | 343/343 | **PASS**（rc=0） | warns=64* |
| gcc-11 × 32（4 配置） | — | **N/A（本机环境）** | `g++-11-multilib` 未安装（`gcc-multilib` 仅覆盖默认 gcc）；`g++-11 -m32` 连 CMake 简单测试程序都无法编译（configure 阶段 2 条 CMake Error），属**本机工具链缺包**，非代码 |

\* warns=64 为 `-Wall -Wextra -pedantic` 下**既有基线告警**（其它模块：type_traits
`-Wlong-long`、variadic 宏、maybe-uninitialized 等；gcc-11 的告警面比 gcc-15 宽），
非本任务新增；`chrono` 相关无告警。基线参照：lead 的 `smoke-ubuntu22-v2`（17:42，
gcc 11.4 / O2-64）为 **335/335 PASS**（`_matrix/results/smoke-ubuntu22-v2.txt`）。

> 说明：本机与 ubuntu22 的 ctest 计数差异（343 vs 335）来自 main 在两次基线之间的
> 新增用例（task 修复轮次），非平台差异。

## 4. 待办（主机空闲时）

1. 在 ubuntu22 空闲窗口执行：
   ```bash
   cd <repo>   # main 或冻结快照
   export PATH="$PWD/_matrix/bin:$PATH"
   export CXX14_REPO="$PWD"
   bash _matrix/ubuntu22_all.sh        # 16 配置 + 有界重试；日志 _matrix/logs/ubuntu22-all.log
   ```
2. 若 32 位 gcc 组 configure 失败，先确认 `gcc-11-multilib`/`g++-11-multilib` 与
   `libc6-dev-i386` 是否安装（本机 gcc-11 即缺 multilib，ubuntu22 需同样核查）。
3. 填充 `_matrix/results/ubuntu22-*.txt` 后按 §3 表格格式回填本报告即可。

## 5. 禁止放行说明

本报告**没有**把任何「ssh 传输失败/超时/环境缺包」计为 PASS：16 配置全部记为
**N/A-INFRA**（0 通过、0 失败），仅提供可审计的复跑入口与替代验证，符合任务
「禁止放行」要求。
