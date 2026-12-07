# MATRIX-FINAL-R4-LINUX-A —— 最终矩阵 Linux 半区 A（ubuntu22 + centos6，32 组）

- 执行：**matrix-lin-a**（agent，task-27）；执行窗口 2026-12-07 11:52–12:51 CST（最终冻结口径重跑窗口 **12:21:16–12:50:01 CST**）
- 冻结 commit：**`ac0080c2c70c280bfffc5c145b2c9ba440354e2f`**（`feat/r2-integration` HEAD；merge `fix/r2-atomic-msvc` / R2-WIN-001，Linux 侧不进入该 MSVC 分支，但为六机同 commit 重跑）
- 源码树 tar：`/tmp/cxx14-final-ac0080c.tar.gz`，sha256 = **`d30b2526b792b89b2aaa6ec7b309487bcb000f72fe804ab40e34edbd7d5de435`**
  （工作树 `tar`，含 vendored googletest，排除 `.git` 与 `src/third_party/gcc-6.4`）
- 树内容 sha256（`find src -type f -print0 | sort -z | xargs -0 sha256sum | sha256sum`）= **`b380d544dc98203433e5fbb466a280d4d9a31f9602c4b00fd2e6d247f696c5ac`**（ubuntu22、centos6 两机解包后独立计算，结果一致；1090 个文件 / 300 个 `*_test.cpp`）
- runner：`run_group_matrix.py`（R3 oracle 双标准差分补丁版，与 R3 冒烟同款），sha256 = **`f85e089c6557d51376881f8661b4a26e35d04024ecffda7ee585362e9484dd5d`**
- 驱动：`run_matrix_final4A.sh`，sha256 = **`6153118edcc7b96869c88ec07484b76d2009c1002b825859956d201e892275b2`**
  （= `run_matrix_r3.sh` + 2 行执行口径适配：centos6 32 位 `--stdref-cxx=/usr/local/bin/g++-9`；ubuntu22 走「同组编译器」stdref 分支。差异全文见 §6）
- 验收口径（lead 最终确认）：每组 **pass=279 / fail=0 / skip=0 / total=279**；2 机 × 16 组 = **32 组**，共 **8,928 个用例格**。

> 口径沿革说明：任务书初版写 277（对应 5e0eab7 前的树）。冻结过程中 SHA 两次前移
> （`5e0eab7` → `8789f7c` → **`ac0080c`**），R2 回归测试从 2 个增至 4 个
> （deque / shared_ptr / tuple / pair 四个 P1 修复），故最终单组 total = **279**
> （275 基线 + 4 R2 回归）。**本报告只含 `ac0080c` 数据**；前两批（5e0eab7、8789f7c）整批作废、
> 进程已停止、本地证据已清除，未混入任何旧数据。

## 1. 结论（TL;DR）

**32/32 组全部 PASS，每组 279/279 PASS、FAIL=0、SKIP=0 → 8,928 格全 PASS，0 FAIL / 0 SKIP。**
树/runner 均带 sha256 可复现；无失败组、无环境降级、无 OOM、无 `SKIP-ENV`；`fail.log` 全部为 `(no failures)`。

## 2. 结果摘要

| 机器 | 组数 | 组 PASS | 单组口径 | 用例格 PASS/FAIL/SKIP | warnings | 驱动墙钟 |
|---|---|---|---|---|---|---|
| ubuntu22 | 16 | **16/16** | 279 | **4464 / 0 / 0** | 454 | 1723 s（28.7 min） |
| centos6 | 16 | **16/16** | 279 | **4464 / 0 / 0** | 4232 | 799 s（13.3 min） |
| **合计** | **32** | **32/32** | — | **8928 / 0 / 0** | 4686 | 两机并行，矩阵总墙钟 28.7 min |

- 每机 `MATRIX_PAR=4`（4 组并发，组内 runner 单进程串行）；两机并行执行。
- 驱动汇总（远端原样）：`ubuntu22 wall=1723s par_final=4 downgrades=0 reruns=0 attempts=16`；
  `centos6 wall=799s par_final=4 downgrades=0 reruns=0 attempts=16`。

## 3. 环境

| 项 | ubuntu22 | centos6 |
|---|---|---|
| OS | Ubuntu 22.04.5 LTS | CentOS release 6.10 (Final) |
| kernel | 6.8.0-136-generic x86_64 | 2.6.32-754.35.1.el6.x86_64 |
| CPU / 内存 | 4 vCPU / 3.8 GB | 4 vCPU / 3.8 GB |
| 主编译器 | g++ 11.4.0 / clang++ 14.0.0 | g++ 4.4.7 / clang++ 3.4.2 |
| stdref 参考侧 | 同组编译器（`g++` / `clang++`，C++14 模式） | `/usr/local/bin/g++-9`（GCC 9.1.1 devtoolset-9；**32 位已由 task-23 修复**） |
| runner python | python3 3.10.12 | `/usr/local/bin/python3.11`（3.11.18） |
| TMPDIR | `$HOME/tmp`（已 `mkdir -p`） | `$HOME/tmp`（已 `mkdir -p`） |
| host（runner 记录） | wpx | localhost.localdomain |

## 4. 逐组结果（32 组）

### 4.1 ubuntu22（16 组）

| # | 组 tag | 编译器 | 位 | 优化 | pass | fail | skip | total | warnings | elapsed(s) | wall(s) | stdref | 判定 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | ubuntu22-gcc64-Debug | g++ | 64 | Debug | 279 | 0 | 0 | 279 | 17 | 418.4 | 420 | `g++` | PASS |
| 2 | ubuntu22-gcc64-O1 | g++ | 64 | O1 | 279 | 0 | 0 | 279 | 40 | 418.6 | 419 | `g++` | PASS |
| 3 | ubuntu22-gcc64-O2 | g++ | 64 | O2 | 279 | 0 | 0 | 279 | 42 | 471.5 | 473 | `g++` | PASS |
| 4 | ubuntu22-gcc64-O3 | g++ | 64 | O3 | 279 | 0 | 0 | 279 | 48 | 489.1 | 490 | `g++` | PASS |
| 5 | ubuntu22-gcc32-Debug | g++ | 32 | Debug | 279 | 0 | 0 | 279 | 27 | 336.9 | 343 | `g++` | PASS |
| 6 | ubuntu22-gcc32-O1 | g++ | 32 | O1 | 279 | 0 | 0 | 279 | 50 | 362.9 | 369 | `g++` | PASS |
| 7 | ubuntu22-gcc32-O2 | g++ | 32 | O2 | 279 | 0 | 0 | 279 | 52 | 433.9 | 440 | `g++` | PASS |
| 8 | ubuntu22-gcc32-O3 | g++ | 32 | O3 | 279 | 0 | 0 | 279 | 58 | 462.3 | 469 | `g++` | PASS |
| 9 | ubuntu22-clang64-Debug | clang++ | 64 | Debug | 279 | 0 | 0 | 279 | 2 | 321.3 | 330 | `clang++` | PASS |
| 10 | ubuntu22-clang64-O1 | clang++ | 64 | O1 | 279 | 0 | 0 | 279 | 2 | 395.4 | 404 | `clang++` | PASS |
| 11 | ubuntu22-clang64-O2 | clang++ | 64 | O2 | 279 | 0 | 0 | 279 | 2 | 418.9 | 428 | `clang++` | PASS |
| 12 | ubuntu22-clang64-O3 | clang++ | 64 | O3 | 279 | 0 | 0 | 279 | 2 | 424.1 | 433 | `clang++` | PASS |
| 13 | ubuntu22-clang32-Debug | clang++ | 32 | Debug | 279 | 0 | 0 | 279 | 28 | 255.5 | 256 | `clang++` | PASS |
| 14 | ubuntu22-clang32-O1 | clang++ | 32 | O1 | 279 | 0 | 0 | 279 | 28 | 314.8 | 315 | `clang++` | PASS |
| 15 | ubuntu22-clang32-O2 | clang++ | 32 | O2 | 279 | 0 | 0 | 279 | 28 | 328.5 | 329 | `clang++` | PASS |
| 16 | ubuntu22-clang32-O3 | clang++ | 32 | O3 | 279 | 0 | 0 | 279 | 28 | 330.1 | 330 | `clang++` | PASS |

- ubuntu22：**16/16 组 PASS=279/fail=0/skip=0**；组 elapsed 合计 6182s，warnings 合计 454。

### 4.2 centos6（16 组）

| # | 组 tag | 编译器 | 位 | 优化 | pass | fail | skip | total | warnings | elapsed(s) | wall(s) | stdref | 判定 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | centos6-gcc64-Debug | g++ | 64 | Debug | 279 | 0 | 0 | 279 | 0 | 74.7 | 75 | `/usr/local/bin/g++-9` | PASS |
| 2 | centos6-gcc64-O1 | g++ | 64 | O1 | 279 | 0 | 0 | 279 | 0 | 60.9 | 61 | `/usr/local/bin/g++-9` | PASS |
| 3 | centos6-gcc64-O2 | g++ | 64 | O2 | 279 | 0 | 0 | 279 | 0 | 62.5 | 63 | `/usr/local/bin/g++-9` | PASS |
| 4 | centos6-gcc64-O3 | g++ | 64 | O3 | 279 | 0 | 0 | 279 | 0 | 62.6 | 63 | `/usr/local/bin/g++-9` | PASS |
| 5 | centos6-gcc32-Debug | g++ | 32 | Debug | 279 | 0 | 0 | 279 | 0 | 105.2 | 105 | `/usr/local/bin/g++-9` | PASS |
| 6 | centos6-gcc32-O1 | g++ | 32 | O1 | 279 | 0 | 0 | 279 | 0 | 116.2 | 116 | `/usr/local/bin/g++-9` | PASS |
| 7 | centos6-gcc32-O2 | g++ | 32 | O2 | 279 | 0 | 0 | 279 | 0 | 138.0 | 138 | `/usr/local/bin/g++-9` | PASS |
| 8 | centos6-gcc32-O3 | g++ | 32 | O3 | 279 | 0 | 0 | 279 | 0 | 167.6 | 168 | `/usr/local/bin/g++-9` | PASS |
| 9 | centos6-clang64-Debug | clang++ | 64 | Debug | 279 | 0 | 0 | 279 | 529 | 187.5 | 188 | `/usr/local/bin/g++-9` | PASS |
| 10 | centos6-clang64-O1 | clang++ | 64 | O1 | 279 | 0 | 0 | 279 | 529 | 200.1 | 200 | `/usr/local/bin/g++-9` | PASS |
| 11 | centos6-clang64-O2 | clang++ | 64 | O2 | 279 | 0 | 0 | 279 | 529 | 245.7 | 246 | `/usr/local/bin/g++-9` | PASS |
| 12 | centos6-clang64-O3 | clang++ | 64 | O3 | 279 | 0 | 0 | 279 | 529 | 249.0 | 249 | `/usr/local/bin/g++-9` | PASS |
| 13 | centos6-clang32-Debug | clang++ | 32 | Debug | 279 | 0 | 0 | 279 | 529 | 229.4 | 230 | `/usr/local/bin/g++-9` | PASS |
| 14 | centos6-clang32-O1 | clang++ | 32 | O1 | 279 | 0 | 0 | 279 | 529 | 240.3 | 241 | `/usr/local/bin/g++-9` | PASS |
| 15 | centos6-clang32-O2 | clang++ | 32 | O2 | 279 | 0 | 0 | 279 | 529 | 299.2 | 300 | `/usr/local/bin/g++-9` | PASS |
| 16 | centos6-clang32-O3 | clang++ | 32 | O3 | 279 | 0 | 0 | 279 | 529 | 304.6 | 305 | `/usr/local/bin/g++-9` | PASS |

- centos6：**16/16 组 PASS=279/fail=0/skip=0**；组 elapsed 合计 2744s，warnings 合计 4232。

### 4.3 总计

- 组数：**32/32 PASS**（ubuntu22 16/16，centos6 16/16）
- 用例格：每组 279 → 32×279 = **8928 格**；PASS 8928 / FAIL 0 / SKIP 0（按实际组数计）。
- warnings：ubuntu22 454，centos6 4232。
- 组 elapsed 合计：ubuntu22 6182s，centos6 2744s。
- ubuntu22 驱动汇总：`MATRIX-SUMMARY alias=ubuntu22 tsv_rows=16 expected=16 wall=1723s par_final=4 downgrades=0 reruns=0 attempts=16 disk_avail=26447MB`
- ubuntu22 结束：`[2026-12-07T04:50:01Z] MATRIX-DONE alias=ubuntu22 wall=1723s`
- centos6 驱动汇总：`MATRIX-SUMMARY alias=centos6 tsv_rows=16 expected=16 wall=799s par_final=4 downgrades=0 reruns=0 attempts=16 disk_avail=64%MB`
- centos6 结束：`[2026-12-07T04:34:50Z] MATRIX-DONE alias=centos6 wall=799s`

## 5. warnings 分析（仅为编译诊断，不影响 PASS 判定）

runner 的 PASS 判定只看 279 个用例的编译/链接/运行结果；warnings 单独计数、不参与 FAIL。分布（按机器×编译器，跨 8 组采样聚合）：

| 机器/编译器 | 每组合计 | 主要类别（采样次数） | 来源与性质 |
|---|---|---|---|
| ubuntu22 / g++11 | 17–58 | `-Wmismatched-new-delete`(22)、`-Wlong-long`(24)、`-Wvariadic-macros`(16)、`-Warray-bounds`(9) 等 | 测试 TU 的历史基线（`-pedantic` 下 long long / 变参宏；`free` 对 placement-new 指针的误判），非库头 failure |
| ubuntu22 / clang++14 (64 位) | 2 | `-Wself-assign-overloaded`、`-Wgnu-zero-variadic-macro-arguments` | 测试 TU 历史基线 |
| ubuntu22 / clang++14 (32 位) | 28 | `-Watomic-alignment`(40)，另有 self-assign / unused-const / variadic | **32 位预期告警**：`atomic.hpp` 在 32 位下 8 字节原子操作对齐不足（性能提示），60/80 为 32 位目标既有现象，非正确性问题 |
| centos6 / g++4.4.7 | **0** | — | 老 g++ 无该组诊断 |
| centos6 / clang++3.4.2 | 529 | `-Wconstant-logical-operand`(每机 1376 次采样)、`-Wunknown-pragmas`、`-Wgnu-zero-variadic-macro-arguments` | **老 clang 3.4 基线误报**：`cache_line.hpp` 的 `enum` 常量布尔表达式 `(CXX14_ARCH_X86 \|\| CXX14_ARCH_X86_64 \|\| ...)` 在常量折叠后触发；plus 新诊断 pragma 老 clang 不认识。仅诊断，279 用例全 PASS |

> 与 R3 冒烟报告「warnings 均为测试 TU 基线」的差异：centos6 clang 组新增了上述**库头 `cache_line.hpp` 的老 clang 3.4 误报**
> （冒烟只跑了 gcc 组，未暴露）；ubuntu22 clang32 组有 32 位 `-Watomic-alignment` 预期告警。**均非失败**，如实记录。

## 6. 执行口径与硬性注意事项（均已遵守）

1. **runner 路径一律绝对**：`--repo/--out/--json/--fail-log` 均为 `$HOME/cxx14-matrix-final4A/...` 绝对路径
   （避免 stdref 探测错位 → 36 个 oracle 配对被误记 SKIP-ENV）。每组 JSON 中 `oracle_pairs=36`，实测 36/36 参与且全 PASS。
2. **树用工作树 tar**（非 `git archive`，否则 `.gitattributes` export-ignore 会漏 vendored googletest）；
   两机解包树 sha256 一致（`b380d544…`）。
3. **TMPDIR**：两机均先 `mkdir -p ~/tmp` 并 `TMPDIR=$HOME/tmp`（否则 clang stdref probe 无法建临时文件）。
4. **centos6 runner python** = `/usr/local/bin/python3.11`（系统 python3=3.4 无 `glob(recursive=)`）。
5. **centos6 32 位 stdref** = `/usr/local/bin/g++-9`（task-23 修复口径）；驱动已把 `centos6:32` 从旧的
   `--no-stdref` 改为该路径，32 位 8 组均 36/36 oracle 配对全 PASS、无 SKIP。
6. **每机并发 4**、机器级 flock；无 OOM/降级（`downgrades=0 reruns=0`）。
7. **ubuntu22 驱动适配**：`run_matrix_r3.sh` 的 `stdref_arg()` 无 ubuntu22 分支，会走空 stdref 回退；
   已复制为 `run_matrix_final4A.sh` 并加 `ubuntu22:*` 分支（与 ubuntu16 同口径），diff 全文：

```diff
--- run_matrix_r3.sh
+++ run_matrix_final4A.sh
@@ stdref_arg()
-    centos6:32) echo "--no-stdref" ;;
+    centos6:32) echo "--stdref-cxx=/usr/local/bin/g++-9" ;;
-    ubuntu16:*|ubuntu26:*)
+    ubuntu16:*|ubuntu22:*|ubuntu26:*)
```
   除上述 2 行外驱动与 `run_matrix_r3.sh` 逐字节一致；runner 语义零改动、产品/测试源码零改动。

## 7. 失败与异常

- **失败组：0**；**skip：0**；**OOM/降级：0**；**未执行组：0**。
- 16+16 个 `*.fail.log` 内容均为 `# (no failures)`（逐组核对 16/16、16/16）。
- 每组 JSON 内部一致性已校验：`results` 中 279 条全部 `status=PASS`、`oracle=true` 恰 36 条、
  `failures=[]`、`skip_reasons={}`。
- 过程异常（不影响最终结论，如实记录）：
  1. **两次冻结 SHA 切换**：5e0eab7（total 277）→ 8789f7c（total 279）→ **ac0080c（total 279，最终）**。
     前两批共 3 次开跑均在得到新 SHA 后**整批 kill 作废、清空证据、重新同步树重跑**；最终报告仅含 ac0080c 数据。
  2. centos6 首次 8789f7c 批实测 gcc 组 240–346 s/组，ac0080c 最终批 61–168 s/组——机器冷/热缓存与上一批残留负载差异，
     与正确性无关（最终批 `wall=799s`）。
  3. ubuntu22 是本半区唯一无 R3 全量历史的机器（冒烟只跑过 gcc64-O1）；本批 16 组一次通过，含 clang 32 位组。

## 8. 证据路径

本地（`~/桌面/tmp/cxx14-local/honor-all/MATRIX-FINAL-R4/`）：

| 路径 | 内容 |
|---|---|
| `ubuntu22/` | `ubuntu22-<cxx><bits>-<opt>.json` ×16、`.fail.log` ×16、`.stdout.log` ×16、`matrix-ubuntu22.log`、`matrix-ubuntu22.tsv`、`driver3-ubuntu22.out` |
| `centos6/` | 同上 ×16：`centos6-*.{json,fail.log,stdout.log}`、`matrix-centos6.log`、`matrix-centos6.tsv`、`driver3-centos6.out` |
| `matrix-linux-a.tsv` | 32 组汇总（host/tag/cxx/bits/opt/pass/fail/skip/total/warnings/elapsed/stdref/flags/oracle_pairs） |
| `run_matrix_final4A.sh`、`summarize_final4A.py`、`gen_report.py`、`monitor_fetch.sh` | 执行/汇总脚本（可复现） |

远端（两机）：`~/cxx14-matrix-final4A/{tree,run_group_matrix.py,run_matrix_final4A.sh,results/<alias>/}`；
树 tar 源 `/tmp/cxx14-final-ac0080c.tar.gz`（sha256 见首部）。

## 9. 复现（单组 / 单机 16 组）

```bash
# 树同步（本地工作树，repo=ac0080c 工作树）
tar czf - --exclude=.git --exclude=src/third_party/gcc-6.4 src | \
  ssh <host> 'rm -rf ~/cxx14-matrix-final4A/tree && mkdir -p ~/cxx14-matrix-final4A/tree && tar xzf - -C ~/cxx14-matrix-final4A/tree'

# 单组（ubuntu22 示例；centos6 把 python3 换成 /usr/local/bin/python3.11，stdref 换成 /usr/local/bin/g++-9）
ssh ubuntu22 'mkdir -p ~/tmp'
ssh ubuntu22 'cd ~/cxx14-matrix-final4A && TMPDIR=$HOME/tmp python3 run_group_matrix.py \
  --repo $HOME/cxx14-matrix-final4A/tree --cxx g++ --opt O2 --stdref-cxx=g++ \
  --label ubuntu22-gcc64-O2 --out $HOME/cxx14-matrix-final4A/work/ubuntu22-gcc64-O2 \
  --json $HOME/cxx14-matrix-final4A/results/ubuntu22/ubuntu22-gcc64-O2.json \
  --fail-log $HOME/cxx14-matrix-final4A/results/ubuntu22/ubuntu22-gcc64-O2.fail.log'

# 单机 16 组（4 并发，驱动已含两机 stdref 适配）
ssh <host> 'cd ~/cxx14-matrix-final4A && TMPDIR=$HOME/tmp MATRIX_BASE=$HOME/cxx14-matrix-final4A MATRIX_PAR=4 \
  setsid nohup bash run_matrix_final4A.sh <ubuntu22|centos6> <python3|/usr/local/bin/python3.11> \
  $HOME/cxx14-matrix-final4A/tree $HOME/cxx14-matrix-final4A/run_group_matrix.py > driver.out 2>&1 < /dev/null &'

# 32 组汇总
python3 honor-all/MATRIX-FINAL-R4/summarize_final4A.py honor-all/MATRIX-FINAL-R4
```

## 10. 判定

- 冻结 commit `ac0080c`、树 tar `d30b2526…`、树内容 `b380d544…`、runner `f85e089c…` 上，
  **ubuntu22 16/16 + centos6 16/16 = 32/32 组全部满足 pass=279 / fail=0 / skip=0**，8,928 用例格 100% PASS。
- **Linux 半区 A 验收通过**；无失败组、无 SKIP、无环境例外。
