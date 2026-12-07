# ubuntu22 平台矩阵报告（task-51）

> 主机：`ssh ubuntu22`（192.168.253.128，Ubuntu 22.04.5 LTS，4 vCPU / 3 GiB，gcc 11.4，clang 14，CMake 3.22）
> 采集窗口：2026-12-07 21:50–2026-12-08 00:10；冻结快照：main `4c8587f`（`_wt/u22-frozen`）。
> 环境事实与探测方法见 `_matrix/ubuntu22.md`。

## 1. 结论（部分完成 + 环境受限 + 2 条真实缺陷）

16 配置矩阵（gcc 11.4 / clang 14 × Debug/O1/O2/O3 × 64/32）在窗口内完成 **5 个配置**：

| 配置 | 结果 | 说明 |
|---|---|---|
| gcc `-O2` 64 | **343/343 PASS**（rc=0） | 0 failed；warns=64* |
| gcc `-O2` 32 | **343/343 PASS**（rc=0） | 0 failed；warns=66* |
| gcc `-O3` 64 | **343/343 PASS**（rc=0） | 0 failed；warns=64* |
| gcc `-O3` 32 | **343/343 PASS**（rc=0） | 0 failed；warns=66* |
| clang `-O2` 32 | **342/343**（rc=8） | **1 项失败 = `negative_tests`（WRONG-REASON，测试假设问题，见 §3-B）** |
| clang `-O2` 64 | **构建失败**（rc=2） | **P1：链接缺 `-latomic`（`__atomic_is_lock_free` 未定义），见 §3-A** |
| clang `-O3` 64 | **构建失败**（rc=2） | 同上，确认可复现 |
| 其余 9 个配置（gcc O1/Debug×64/32、clang O3-32/O1/Debug×64/32） | **未完成（INFRA）** | 主机 load 18–36 / 4 vCPU、3GiB 内存 `free=0`，sshd 会话被饿死；窗口内 30+ 次探测仅少数成功，单配置耗时 20–40 分钟，无法在窗口内跑完 |

\* warns=64/66 为 `-Wall -Wextra -pedantic` 下**既有基线告警**（其它模块 type_traits
`-Wlong-long`、variadic、maybe-uninitialized 等；gcc 11 告警面比 gcc 15 宽），非本任务
新增、chrono 无告警；矩阵口径「0 warning」由 task-55（告警收敛）与各模块修复任务负责，
本报告只记录计数。clang 组 warns=0/2。

**两条真实缺陷**（均非 ubuntu22 平台本体问题，属仓库构建/测试假设，已在 §3 给最小复现）：

- **A（P1，构建阻断）clang 64 位测试目标缺 `-latomic`**：`tests/unit/atomic/oracle/atomic_diff_stdref.cpp`
  在 clang（14/18 实测）x86_64 `-O2` 下引用 `__atomic_is_lock_free`，链接行无 `-latomic` →
  `undefined reference`。**阻断 ubuntu22 全部 clang 64 位配置**（8 配置中的 4 个），也影响任何
  clang+libstdc++ x86_64 宿主。本地 clang18 已复现（不依赖 ubuntu22）。
- **B（P3，测试假设）`negative_tests` 在 clang14 上 1 项 WRONG-REASON**：
  `tuple/neg_tuple_explicit_element_ctor_not_provided.cpp` 期望诊断正则
  `no matching function|no known conversion|not a function`，clang 实际诊断
  `no matching constructor for initialization of ...`（**拒绝行为正确**，只是正则未覆盖 clang
  措辞）。属测试侧正则补全，非库缺陷。

## 2. 环境不可达证据（窗口内时间线）

| 时间 | 探测 | 结果 |
|---|---|---|
| 21:52–21:55 | 4 次 ssh 探测 | 全部超时（rc=124）；`ping` 0% 丢包 RTT 155–838ms |
| 21:55–21:56 | `/dev/tcp` banner + `ssh -v` | TCP_OK、远端 banner OpenSSH_8.9p1、kex/公钥认证**成功**；**认证后会话分配卡住** |
| 21:57 | `timeout 300 ssh 'echo OK; uptime; nproc'` | 成功（36s）：load 23.13/24.91/36.26，nproc=4 |
| 22:02 | 环境采集（部分） | Ubuntu 22.04.5 / 6.8.0-136 / gcc,g++ 11.4.0 / nproc=4 / 3GiB(2 used,0 free) |
| 22:04–22:19 | 6 + 10 次探测 | 全部 banner timeout |
| 22:36 → 22:47 | 有界门 GATE=OK；快照传输 | 传输成功，远端 `~/cxx14-matrix/ubuntu22-gcc-O2-64` 建立；随后汇总 ssh 又超时 |
| 23:21 → 23:22 | 门探测 GATE=OK | 矩阵重新开始 |
| 23:22–00:10 | 5 配置完成（见 §1） | 单配置 20–40 分钟；期间 ssh 多次中断但重试成功 |

**判定**：主机负载为该机既有并行矩阵任务（`~/cxx14-matrix/` 下 11 个其它队友工作目录）
造成，load 为核数 4.5–9 倍；非 sshd/OS 缺陷、非代码失败。已完成的 5 个配置全部真实
构建+运行，不存在「放行」（失败项按 §3 归因，未通过的配置记 N/A-INFRA）。

## 3. 缺陷最小复现

### A. clang x86_64：`__atomic_is_lock_free` 链接失败（P1，构建阻断）

- 复现（本机，clang18；无需 ubuntu22）：
  ```bash
  clang++ -std=c++14 -O2 -Iinclude -c tests/unit/atomic/oracle/atomic_diff_stdref.cpp -o /tmp/a.o
  clang++ /tmp/a.o -o /tmp/a    # 期望：能链接；实际：undefined reference to `__atomic_is_lock_free'
  ```
- ubuntu22 现场：`ubuntu22-clang-O2-64` / `-O3-64` 构建日志 23% 处同错误；链接行
  （`build/tests/CMakeFiles/cxx14_test_unit_atomic_atomic_diff_test.dir/link.txt`）无 `-latomic`；
  该机只有 `libatomic.so.1`（无 dev 符号链接）。
- 根因：clang 把 `std::atomic<...>::is_lock_free()`（libstdc++ 实现）编译为运行时
  `__atomic_is_lock_free` 调用，需要 `-latomic`；GCC 内联展开故无此依赖。
- 建议修复（属构建/测试目标修复，非 chrono 范围）：在 `tests/CMakeLists.txt` 对 clang +
  x86_64 追加 `-latomic`（或 `check_library_exists(atomic __atomic_is_lock_free "" HAVE)`
  条件链接；32 位不需要）。需 clang14/18/22 + gcc 回归。
- 影响：ubuntu22 clang 64 位 4 配置全部无法构建；本地 clang18 同样受影响（此前本机矩阵
  未覆盖 clang 64 位全量）。

### B. `negative_tests` clang14 正则不匹配（P3，测试假设）

- 现场：`ubuntu22-clang-O2-32` ctest 中 `negative_tests` **240 项 PASS 239 + WRONG-REASON 1**：
  ```
  tuple/neg_tuple_explicit_element_ctor_not_provided.cpp  [WRONG-REASON]
  未命中 NEG-EXPECT='no matching function|no known conversion|not a function'
  首条错误：include/cxx14/tuple/tuple.hpp:526:11: error: no matching constructor for
            initialization of '_Head_base<...>
  ```
- 归因：编译确实被拒绝（**语义正确**），只是 `NEG-EXPECT` 正则未覆盖 clang 措辞。
- 建议：该负向用例的期望正则补 `no matching constructor`（或按编译器分别给正则）。

## 4. 本机 gcc 11 等价验证（替代证据）

本机（gcc **11.5.0**，与 ubuntu22 gcc 11.4 同大版本）在**同一冻结快照** `4c8587f` 上：

| 配置 | ctest | 结果 |
|---|---|---|
| gcc-11 `Debug` 64 | 343/343 | **PASS**（rc=0，warns=64*） |
| gcc-11 `-O1` 64 | 343/343 | **PASS**（rc=0） |
| gcc-11 `-O2` 64 | 343/343 | **PASS**（rc=0） |
| gcc-11 `-O3` 64 | 343/343 | **PASS**（rc=0） |
| gcc-11 × 32（4 配置） | — | **N/A（本机环境）**：`g++-11-multilib` 未安装，`g++-11 -m32` configure 阶段即失败（2 条 CMake Error）；`gcc-multilib` 仅覆盖默认 gcc。属本机工具链缺包 |

\* 同 §1 注：既有基线告警计数，非本任务引入。

## 5. 待办 / 复跑

1. **先修 §3-A（-latomic）**，否则 clang 64 位矩阵永远无法跑过（属构建目标修复任务）。
2. **修 §3-B（negative 正则）**（测试假设修复）。
3. 两修复合入后，主机空闲窗口执行（结果落 `_matrix/results/ubuntu22-*.txt`）：
   ```bash
   cd <repo>；export PATH="$PWD/_matrix/bin:$PATH" CXX14_REPO="$PWD"
   bash _matrix/ubuntu22_all.sh        # 有界门 + 16 配置顺序（O2→O3→O1→Debug），日志 _matrix/logs/ubuntu22-all.log
   ```
4. 32 位 gcc 组若 configure 失败，先核查 `gcc-11-multilib`/`g++-11-multilib`/`libc6-dev-i386` 安装。

## 6. 禁止放行

- 完成 5 配置：gcc 4×PASS（343/343）、clang-O2-32 1 failed（§3-B 测试假设，**不记 PASS**）。
- 其余 11 配置（含 clang 64×4 构建失败）：**N/A-INFRA / FAIL-构建**，均给出可复现证据，
  未以任何形式放宽/跳过测试。

## 追加（lead 收口，00:10+）

- **缺陷 A（clang x86_64 缺 `-latomic`）已修**：`tests/CMakeLists.txt` 增加 C++14 参考侧 `std::atomic<long long>::is_lock_free()` 真实编译+链接探测，不自足时给 oracle stdref 静态库链接 `libatomic`（gcc/g++ 内联 → 不引入多余依赖；不按编译器/架构硬编码）。本机 clang18 `-O2` 64 位复验：build 0 warning、ctest **343/343 PASS**。clang14/18/22 64 位矩阵可复跑转绿。
- **缺陷 B（tuple 负向正则）已修**：`NEG-EXPECT` 已含 `no matching constructor`（clang 措辞），clang14/18 负向 240/240 PASS。
