# MATRIX-FINAL-R4-LINUX-B — 最终矩阵 Linux 半区 B（ubuntu16 + ubuntu26 本机，32 组）

- 执行：agent `matrix-lin-b`（task-28），2026-12-07 11:54–13:0x CST
- 冻结 commit：**`ac0080c`**（feat/r2-integration 最终 HEAD：8789f7c + MSVC FORCE_LOCK 修复 0cb8805）
- 验收口径：**每组 pass=279 / fail=0 / skip=0（total=279）**，共 32 组
- **结论：32/32 组全部 PASS=279 / FAIL=0 / SKIP=0，无一失败、无一跳过。** 总 PASS 计数 = 32×279 = **8928**。

## 0. 结论速览

| 项 | 结果 |
|---|---|
| ubuntu16（192.168.253.135） | 16/16 组 **279/0/0**，总墙钟 1249 s（≈20.8 min），4 并发，无降并发无重跑 |
| ubuntu26 本机（192.168.253.129） | 16/16 组 **279/0/0**，总墙钟 1733 s（≈28.9 min），4 并发，无降并发无重跑 |
| 失败首错 | **无失败**（32 份 JSON 的 `failures` 均空、`skip_reasons` 均空） |
| oracle 配对 | 32/32 组 oracle_pairs=**36**（stdref 同款编译器，无 SKIP-ENV） |
| 32 位 | 全部 16 个 32 位组跑通（`--extra-flags=-m32`，stdref 同编译器 `-m32` 探测成功） |

## 1. 冻结制品与校验（SHA 链）

| 制品 | 值 |
|---|---|
| 冻结 commit | `ac0080c` = merge `8789f7c` + `0cb8805`（仅 `src/include/cxx14/detail/platform/compiler/atomic_backend.hpp` +20 行；Linux 侧编译不进该分支，但六机同 commit 必须重跑） |
| commit 内 `src` tree 对象 | `93a40cce9a1a8f078c9a47bb70c08c1c7bf7af60` |
| 树 tar | `/tmp/cxx14-final-ac0080c.tar.gz`，sha256 = `d30b2526b792b89b2aaa6ec7b309487bcb000f72fe804ab40e34edbd7d5de435` |
| 树内容指纹（两机一致） | `b380d544dc98203433e5fbb466a280d4d9a31f9602c4b00fd2e6d247f696c5ac`（`find src -type f \| sort \| xargs sha256sum \| sha256sum`） |
| 树文件数 / 测试 TU | 1090 files / 300 个 `*_test.cpp`；vendored `src/third_party/googletest` 存在（工作树 tar 方式，非 `git archive`） |
| runner | `run_group_matrix.py`，sha256 = `f85e089c6557d51376881f8661b4a26e35d04024ecffda7ee585362e9484dd5d`（与 R3/冒烟同版，未改语义） |
| 驱动 | `run_matrix_final4A.sh`，sha256 = `6153118edcc7b96869c88ec07484b76d2009c1002b825859956d201e892275b2` |
| 测试总数口径 | **279 = 275 基线 + 4 个 R2 回归**（deque ADL / shared_ptr make_shared 隐式转换 / tuple 嵌套引用 swap / pair 嵌套引用 swap）。冒烟报告中的 277 是只含前 2 个回归的旧口径；task 书原写 277 已由 lead 更正为 279 |

## 2. 被测环境

| 机器 | 访问 | OS / 内核 | gcc / clang | CPU / RAM | 磁盘（跑完余量） | python |
|---|---|---|---|---|---|---|
| ubuntu16 | `ssh ubuntu16` = 192.168.253.135（hostname 与本机同名 `tipray`，须按 IP/别名区分） | Ubuntu 16.04.7 / 4.15.0-142 | g++ 5.4.0（20160609）/ clang++ 3.8.0（RELEASE_380） | 4 vCPU / 3921 MB | `/` 89.3 G 余 | python3 3.5.2 |
| ubuntu26（本机） | 本地 | Ubuntu 26.04.1 / 7.0.0-31 | g++ 15.2.0 / clang++ 22.1.2 | 8 vCPU / 7376 MB | `/` 67.1 G 余；`/tmp`=3.7G tmpfs | python3 3.14.4 |

## 3. 执行方法与硬性事项遵守（冒烟教训全部生效）

1. **绝对路径**：`--repo/--out/--json/--fail-log` 一律传绝对路径（相对路径 → stdref 假失败 36 SKIP）。
2. **工作树 tar**：`tar czf - --exclude=.git --exclude=src/third_party/gcc-6.4 -C on_cxx98 src`（不 `git archive`，保留 vendored googletest），本机 `~/桌面/tmp/cxx14-local/matrix-final4B/tree`、ubuntu16 `~/cxx14-matrix-final4B/tree`，两机解包后校验树指纹一致。
3. **TMPDIR**：两机先 `mkdir -p ~/tmp` 并 `TMPDIR=$HOME/tmp`；本机 `/tmp` 仅 3.7G tmpfs，构建 scratch 全在 `$HOME`（`matrix-final4B/work` 组目录，组结束即删，峰值后磁盘余 67G/67G）。
4. **每机并发 4**（`MATRIX_PAR=4`，驱动内 flock 单机锁；未触发内存降并发，`downgrades=0`、`reruns=0`、`attempts=16`）。
5. **逐组 stdref**：gcc 组 `--stdref-cxx=g++`，clang 组 `--stdref-cxx=clang++`（同编译器跨版本/同版本探测）；32 位组额外 `--extra-flags=-m32`，runner 自动探测同编译器 `-m32 -std=c++14` 可用 → 36 oracle 配对全部真跑（非 SKIP-ENV）。
6. 组内 runner 单进程串行（不受并发影响）；每机 4 波（gcc64→gcc32→clang64→clang32）。

## 4. 32 组逐组结果

| 机器 | 编译器 | 组 | opt | PASS | FAIL | SKIP | total | warnings | 耗时 s | stdref |
|---|---|---|---|---|---|---|---|---|---|---|
| ubuntu16 | g++ | gcc64 | Debug | **279** | 0 | 0 | 279 | 17 | 251 | g++ |
| ubuntu16 | g++ | gcc64 | O1 | **279** | 0 | 0 | 279 | 17 | 259 | g++ |
| ubuntu16 | g++ | gcc64 | O2 | **279** | 0 | 0 | 279 | 17 | 312 | g++ |
| ubuntu16 | g++ | gcc64 | O3 | **279** | 0 | 0 | 279 | 17 | 328 | g++ |
| ubuntu16 | g++ | gcc32 | Debug | **279** | 0 | 0 | 279 | 27 | 204 | g++ |
| ubuntu16 | g++ | gcc32 | O1 | **279** | 0 | 0 | 279 | 27 | 217 | g++ |
| ubuntu16 | g++ | gcc32 | O2 | **279** | 0 | 0 | 279 | 27 | 262 | g++ |
| ubuntu16 | g++ | gcc32 | O3 | **279** | 0 | 0 | 279 | 27 | 270 | g++ |
| ubuntu16 | clang++ | clang64 | Debug | **279** | 0 | 0 | 279 | 13 | 233 | clang++ |
| ubuntu16 | clang++ | clang64 | O1 | **279** | 0 | 0 | 279 | 13 | 270 | clang++ |
| ubuntu16 | clang++ | clang64 | O2 | **279** | 0 | 0 | 279 | 13 | 326 | clang++ |
| ubuntu16 | clang++ | clang64 | O3 | **279** | 0 | 0 | 279 | 13 | 332 | clang++ |
| ubuntu16 | clang++ | clang32 | Debug | **279** | 0 | 0 | 279 | 14 | 234 | clang++ |
| ubuntu16 | clang++ | clang32 | O1 | **279** | 0 | 0 | 279 | 14 | 264 | clang++ |
| ubuntu16 | clang++ | clang32 | O2 | **279** | 0 | 0 | 279 | 14 | 311 | clang++ |
| ubuntu16 | clang++ | clang32 | O3 | **279** | 0 | 0 | 279 | 14 | 317 | clang++ |
| ubuntu26 | g++ | gcc64 | Debug | **279** | 0 | 0 | 279 | 0 | 353 | g++ |
| ubuntu26 | g++ | gcc64 | O1 | **279** | 0 | 0 | 279 | 34 | 376 | g++ |
| ubuntu26 | g++ | gcc64 | O2 | **279** | 0 | 0 | 279 | 24 | 449 | g++ |
| ubuntu26 | g++ | gcc64 | O3 | **279** | 0 | 0 | 279 | 0 | 478 | g++ |
| ubuntu26 | g++ | gcc32 | Debug | **279** | 0 | 0 | 279 | 2 | 315 | g++ |
| ubuntu26 | g++ | gcc32 | O1 | **279** | 0 | 0 | 279 | 36 | 358 | g++ |
| ubuntu26 | g++ | gcc32 | O2 | **279** | 0 | 0 | 279 | 26 | 447 | g++ |
| ubuntu26 | g++ | gcc32 | O3 | **279** | 0 | 0 | 279 | 2 | 473 | g++ |
| ubuntu26 | clang++ | clang64 | Debug | **279** | 0 | 0 | 279 | 0 | 336 | clang++ |
| ubuntu26 | clang++ | clang64 | O1 | **279** | 0 | 0 | 279 | 0 | 387 | clang++ |
| ubuntu26 | clang++ | clang64 | O2 | **279** | 0 | 0 | 279 | 0 | 408 | clang++ |
| ubuntu26 | clang++ | clang64 | O3 | **279** | 0 | 0 | 279 | 0 | 414 | clang++ |
| ubuntu26 | clang++ | clang32 | Debug | **279** | 0 | 0 | 279 | 28 | 296 | clang++ |
| ubuntu26 | clang++ | clang32 | O1 | **279** | 0 | 0 | 279 | 28 | 343 | clang++ |
| ubuntu26 | clang++ | clang32 | O2 | **279** | 0 | 0 | 279 | 28 | 360 | clang++ |
| ubuntu26 | clang++ | clang32 | O3 | **279** | 0 | 0 | 279 | 28 | 366 | clang++ |

> 说明：warnings 列是 runner 统计的非致命告警数（见 §6），不计入 FAIL；耗时=runner 单组 elapsed（组内串行编译+运行），因 4 组并发，墙钟为每波最慢组决定。

逐机组 tsv：
- `honor-all/MATRIX-FINAL-R4/ubuntu16/matrix-ubuntu16.tsv`（16 组）
- `honor-all/MATRIX-FINAL-R4/ubuntu26/matrix-ubuntu26.tsv`（16 组）
- 合并版 `honor-all/MATRIX-FINAL-R4/linux-b-32groups.tsv`（含 flags/stdref/oracle/pass/fail/skip/warnings/elapsed/first_fail）

## 5. 汇总与时间线

| 机器 | 组数 | PASS 合计 | FAIL | SKIP | 墙钟 | 波次（4/波） | 降并发/重跑 |
|---|---|---|---|---|---|---|---|
| ubuntu16 | 16 | 4464 | 0 | 0 | **1249 s**（20.8 min） | 5:19→24:34→29:04→34:37→39:54 收工 | 0 / 0 |
| ubuntu26 | 16 | 4464 | 0 | 0 | **1733 s**（28.9 min） | 18:58→26:57→34:51→41:45→47:51 收工 | 0 / 0 |
| **合计** | **32** | **8928** | **0** | **0** | 两机并行 | — | 0 / 0 |

- 两机实际开跑：**12:18:58 / 12:19:05 CST**（新冻结树解包后），最后一组收工：ubuntu16 **12:39:54**、本机 **12:47:51** CST。
- 每波时长（本机最慢组）：gcc64 478 s → gcc32 473 s → clang64 414 s → clang32 366 s；ubuntu16：gcc64 328 s → gcc32 270 s → clang64 332 s → clang32 317 s。
- 无 OOM、无 rc≥128、无 timeout、无 NOT-RUN。

## 6. warnings 说明（非 FAIL）

- 32 组合计 **520 条**（ubuntu16 284 / ubuntu26 236），全部为**测试 TU 的历史基线告警**，不含库头告警，也不影响任何用例 PASS；矩阵口径未开 `-Werror`。
- 按机器/编译器合计：u16 gcc64=68、gcc32=108、clang64=52、clang32=56；u26 gcc64=58、gcc32=66、clang64=0、clang32=112。
- 抽样到的告警类别（stdout 中 `[warn N]` 样例行）：
  - clang 3.8（ubuntu16）：`unknown warning group '-Wself-assign-overloaded', ignored`（88 行，来自测试 TU 的 clang 专属 pragma）、`unused variable 'k_near_max'`；
  - gcc 5.4（ubuntu16）：`unknown option after '#pragma GCC diagnostic' kind`、`anonymous variadic macros were introduced in C++11`、`ISO C++ 1998 does not support 'long long'`、`integer constant is too large for 'long' type`；
  - gcc 15.2（本机）：`integer constant is too large for 'long' type`、`'a' may be used uninitialized [-Wmaybe-uninitialized]`（仅 -O1/-O2 触发，故 Debug/O3 为 0/2 条）；
  - clang 22（本机）：`unused variable 'k_near_max'`、`'long long' is a C++11 extension`（-m32 组触发）。
- 对比冒烟：ubuntu16 clang 历史基线 13 条与本次 clang64=13 完全一致；gcc 组新增 17/27 条来自 gcc5.4 对测试代码的旧标准告警，非新问题。

## 7. 证据路径（本机）

- JSON（32 份，逐组 pass/fail/skip/total/warnings/elapsed/stdref/oracle/results 逐条）：`~/桌面/tmp/cxx14-local/honor-all/MATRIX-FINAL-R4/{ubuntu16,ubuntu26}/*.json`
- stdout（逐用例 PASS 行 + [warn N] 样例 + STDREF 探测行）：同目录 `*.stdout.log`
- fail.log（32 份，每份仅头部 + `# (no failures)`，全文 0 条 FAIL/ERROR 行，证明 0 失败）：同目录 `*.fail.log`
- 驱动总日志/tsv：`matrix-ubuntu16.log` / `matrix-ubuntu26.log` / `matrix-*.tsv`
- 合并 tsv：`honor-all/MATRIX-FINAL-R4/linux-b-32groups.tsv`
- 树与 runner 快照：本机 `~/桌面/tmp/cxx14-local/matrix-final4B/{tree,run_group_matrix.py,run_matrix_final4A.sh}`、ubuntu16 `~/cxx14-matrix-final4B/{tree,run_group_matrix.py,run_matrix_final4A.sh}`
- 旧 SHA 作废记录（仅审计，不进验收）：`matrix-final4B/obsolete-5e0eab7/`（u16 8 组 + 本机 4 组，均 278/0/0）、`matrix-final4B/obsolete-8789f7c/`（u16 4 组，均 279/0/0）

## 8. 异常与 SHA 变更史（如实记录）

| 时间 | 事件 | 处理 |
|---|---|---|
| 11:54 | 按 task 书冻结 SHA=5e0eab7 开跑 | 发现单组 total=278（5e0eab7 已含 tuple 回归），与 task 书 277 不符，上报 lead |
| 12:12 | lead 更正：冻结 SHA=8789f7c，total=279；旧树作废 | 停两机进程，重解包重跑；旧 12 组（278/0/0）留 obsolete |
| 12:19 | lead 最终冻结：SHA=ac0080c（MSVC FORCE_LOCK 修复），total=279 | 再次停进程、重解包、重跑全部 32 组；8789f7c 树已完成 4 组（279/0/0）作废留档 |

- 最终 32 个验收组全部在 **ac0080c 树**上完成，无跨 SHA 复用。
- 未改 runner 语义；未改产品源码；未执行任何"跳过/未跑"替代。

## 9. 复现命令

```bash
# 解包（两机相同；tar 内含 src/，树根即 tree）
mkdir -p ~/tmp ~/cxx14-matrix-final4B/tree
tar xzf cxx14-final-ac0080c.tar.gz -C ~/cxx14-matrix-final4B/tree
cp run_group_matrix.py run_matrix_final4A.sh ~/cxx14-matrix-final4B/
# 单机 16 组（4 并发；ubuntu26 本机同理，alias=ubuntu26）
cd ~/cxx14-matrix-final4B
TMPDIR=$HOME/tmp MATRIX_BASE=$PWD MATRIX_PAR=4 \
  bash run_matrix_final4A.sh ubuntu16 python3 "$PWD/tree" "$PWD/run_group_matrix.py"
# 单组（绝对路径！32 位加 --extra-flags=-m32）
python3 run_group_matrix.py --repo $HOME/cxx14-matrix-final4B/tree --cxx clang++ --opt O2 \
  --stdref-cxx=clang++ --label ubuntu16-clang64-O2 \
  --out $HOME/cxx14-matrix-final4B/work/g --json $HOME/cxx14-matrix-final4B/results/g.json \
  --fail-log $HOME/cxx14-matrix-final4B/results/g.fail.log
```

---
*本报告全部数字来自 32 份 runner JSON 与驱动日志/tsv 的机器解析（`matrix-final4B/collect_b.py`），未手工改写；FAIL/SKIP 为 0 有各机 16 份 fail.log 的 `# (no failures)` 与 JSON `failures`/`skip_reasons` 空数组双重佐证。*
