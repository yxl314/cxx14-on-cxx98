# Ubuntu 26.04 本地全量验收报告（cxx14-on-cxx98 / task-3）

- 日期：2026-12-07（Asia/Shanghai）
- 执行机：`tipray`（Ubuntu 26.04.1 LTS，8 核 / 7GB RAM / 250G 盘，`/tmp` = 3.7G tmpfs）
- 仓库副本：`~/桌面/tmp/cxx14-local/on_cxx98`
- **HEAD：`caa4e3912d86b2a8e574cd2cb2a911c1fbbf3b7e`**（`docs(baseline): 补入 win11 Round-3 状态…`）
- 工作区改动：仅 `src/tools/probe_std_deps.py`（M，未 commit，交 lead 审核）；产品源码/测试零改动
- 工具链：g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0、Ubuntu clang 22.1.2 (1ubuntu1)、cmake 4.2.3、python3 3.14.4

## 结论（TL;DR）

| 项 | 结果 | 判定 |
|---|---|---|
| gcc **Debug**（-O0）构建 + 全量 ctest | 331/331 PASS（286 public+integration + 45 infra），**0 warning** | ✅ |
| gcc **Release** 构建 + 全量 ctest（门禁修复后复跑） | 331/331 PASS，0 warning | ✅ |
| clang **Release** 构建 + 全量 ctest | 331/331 PASS，0 warning | ✅ |
| `std_deps_guard` 门禁回归 | 已修复（probe_std_deps.py 最小例外，B 类登记），局部 6/6 + 自检 11/11 | ✅ |
| `ubuntu26-gcc32-O2` 矩阵重跑 | **275 PASS / FAIL=0 / SKIP=0**（基线 274/1 是 `/tmp` tmpfs 配额，非代码缺陷） | ✅ |

**结论：`caa4e39` 可作 Round-2 基线**，前提是 lead 审核并提交 `probe_std_deps.py` 这一处工具修复
（否则 `infra` 45 项中 `std_deps_guard` 会在任何配置下 FAIL）。

---

## 0. 环境核实

```text
$ hostname                                   -> tipray
$ nproc                                      -> 8
$ cat /etc/os-release | head -3              -> Ubuntu 26.04.1 LTS / VERSION_ID=26.04
$ free -g | head -2                          -> total 7GB / available ~3-4GB
$ df -h /tmp | tail -1                       -> tmpfs 3.7G used 45M
$ df -h $HOME | tail -1                      -> /dev/sda2 250G, avail 68G
$ g++ --version | head -1                    -> g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0
$ clang++ --version | head -1                -> Ubuntu clang version 22.1.2 (1ubuntu1)
$ cmake --version | head -1                  -> cmake version 4.2.3
```

仓库状态（验收前）：`git rev-parse HEAD` = `caa4e39…`，`git status --short` 为空（干净）。
代码基线核对：`git rev-list --count 8ed1021..HEAD` = **4**，且 4 个提交全是 `docs:`（`3988d74` / `6b7574a` / `ff0174d` / `caa4e39`），
即「代码基线 `8ed1021` + 4 个文档提交 = `caa4e39`」，与交接文档一致。

---

## 1. 三配置全量构建 + ctest

统一口径：`cmake ../on_cxx98/src -DCXX14_ENABLE_INFRA_TESTS=ON -DCMAKE_BUILD_TYPE=<…> -DCMAKE_CXX_COMPILER=<…>`，
`make -j4`，`ctest -j4 --output-on-failure`。
ctest 总数 **331 = 286**（`cxx14_public` 275 + `cxx14_integration` 11）**+ 45**（`cxx14_infra`）。

### 1.1 gcc Debug（新建 `build-gcc-debug`）

```bash
cd ~/桌面/tmp/cxx14-local/build-gcc-debug
cmake ../on_cxx98/src -DCXX14_ENABLE_INFRA_TESTS=ON \
      -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=g++
make -j4 2>&1 | tee build.log
ctest -j4 --output-on-failure 2>&1 | tee ctest.log
```

关键输出（`build-gcc-debug/`）：

```text
$ grep -ci 'warning:' build.log
0
$ grep -E 'tests passed|tests failed' ctest.log
100% tests passed, 0 tests failed out of 331
Label Time Summary:
cxx14_infra                 = 142.65 sec*proc (45 tests)
cxx14_integration           =   0.07 sec*proc (11 tests)
cxx14_public                =   8.78 sec*proc (275 tests)
Total Test time (real) =  50.95 sec
```

### 1.2 clang Release（新建 `build-clang-rel`）

```bash
cd ~/桌面/tmp/cxx14-local/build-clang-rel
cmake ../on_cxx98/src -DCXX14_ENABLE_INFRA_TESTS=ON \
      -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang++
make -j4 2>&1 | tee build.log
ctest -j4 --output-on-failure 2>&1 | tee ctest.log
```

关键输出（`build-clang-rel/`）：

```text
$ grep -ci 'warning:' build.log
0
$ grep -E 'tests passed|tests failed' ctest.log
100% tests passed, 0 tests failed out of 331
cxx14_infra                 =  87.43 sec*proc (45 tests)
cxx14_integration           =   0.06 sec*proc (11 tests)
cxx14_public                =   8.73 sec*proc (275 tests)
Total Test time (real) =  38.79 sec
```

### 1.3 gcc Release（既有 `build-gcc-rel`，门禁修复后复跑 ctest）

`build-gcc-rel` 是 lead 预先构建的 Release 目录（`CMAKE_CXX_COMPILER=/usr/bin/g++`、
`CMAKE_BUILD_TYPE=Release`、`CXX14_ENABLE_INFRA_TESTS=ON`），构建日志 `build-gcc-rel/build.log`
warning 数 = **0**。修复前该目录全量 ctest 为 331 项中仅 `std_deps_guard` FAIL（见 §2.1）。
修复后复跑（未重建，仅工具脚本变更）：

```bash
cd ~/桌面/tmp/cxx14-local/build-gcc-rel
ctest -j4 --output-on-failure 2>&1 | tee ctest-postfix.log
```

```text
100% tests passed, 0 tests failed out of 331
cxx14_infra                 = 146.59 sec*proc (45 tests)
cxx14_integration           =   0.17 sec*proc (11 tests)
cxx14_public                =   9.80 sec*proc (275 tests)
Total Test time (real) =  50.06 sec
```

> 说明：三配置各跑一次全量；gcc Release 的「修复前」跑由 lead 完成（`build-gcc-rel/ctest.log`，
> 失败证据保留），本报告只在修复后复跑一次，未重复空跑。

---

## 2. std_deps_guard 门禁回归修复（最小改动）

### 2.1 复现（修复前）

```bash
cd ~/桌面/tmp/cxx14-local/build-gcc-debug
ctest -R std_deps_guard --output-on-failure
```

```text
Test #323: std_deps_guard ...................***Failed   23.23 sec
S1 include 分类（UNKNOWN/平台/ABI 头违规）   FAIL  <- cxx14/detail/platform/compiler/atomic_backend.hpp
                                                       -> <atomic>（未分类 include（需登记））
…
小结：18 项，FAIL 1 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 3 项）
0% tests passed, 1 tests failed out of 1
```

修复前完整证据也已从 lead 的 `build-gcc-rel/ctest.log`（第 663-666 行）截出：
`reports/logs/probe_std_deps-before-fix-prefixrun.log`。

**根因**：commit `41d72db` 为修 MSVC 宿主宏污染，在
`src/include/cxx14/detail/platform/compiler/atomic_backend.hpp` 增加

```cpp
#if defined(_MSC_VER)
# include <atomic>
#endif
```

而 `src/tools/probe_std_deps.py` 的 **S1 是纯文本 include 扫描**（不展开预处理条件），
`atomic` 是 C++11 标准头、不在其 C++98 标准头集合 → 判 `UNKNOWN/FAIL`。
这是「工具口径」而非产品缺陷：该 include 只对 MSVC 生效（GCC/Clang 走 `__atomic_*`/`__sync_*`）。

### 2.2 修复设计（`src/tools/probe_std_deps.py`）

- 新增「已登记 MSVC 专属 C++11 标准头」例外表 `MSVC_ONLY_STD_HEADERS`，**只登记确切的
  `(文件, 头)` 二元组**：`("cxx14/detail/platform/compiler/atomic_backend.hpp", "atomic")`；
- `classify_header()` 命中登记对时返回新 kind `MSVC_STD`（ok=True），S1 不再判违规；
- S1 汇总把命中项打印为 **B 类登记**（`PASS[B]` + 明细行 + JSON `klass:"B"`），
  只影响报告分类，**不放宽 `not bad_inc` 的通过判定**：任何其它文件/其它头的
  `UNKNOWN` 仍使 S1 FAIL（退出码语义不变：`Result.summary()` 未改，真实违规仍返回 1）；
- `--selftest` 增加反放宽用例：合成树里 `atomic_backend.hpp` 的 `<atomic>` 必须不误报，
  而 `demo/atomic_leak.hpp` 的 `<atomic>` 必须仍进 FAIL hint（证明例外没有扩散）。

改动量：`1 file changed, 45 insertions(+), 5 deletions(-)`（含注释/自检用例；产品代码 0 改动）。
`git status --short` → `M src/tools/probe_std_deps.py`（**未 commit，交 lead 统一提交**）。
完整 diff：`reports/probe_std_deps-S1-fix.diff`。

### 2.3 修复后验证

单独跑与 ctest 完全相同的命令（`--repo src --cxx g++ --link-check --hostile --gate`）：

```text
$ python3 src/tools/probe_std_deps.py --repo src --cxx g++ --link-check --hostile --gate
S1 include 分类（UNKNOWN/平台/ABI 头违规）                    PASS[B]
  [B] 已登记 MSVC 专属 C++11 标准头（仅登记对，不放宽其它文件）：
      cxx14/detail/platform/compiler/atomic_backend.hpp -> <atomic>
…
小结：18 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 4 项）
退出码 = 0
```

（完整日志：`reports/logs/probe_std_deps-after-fix.log`）

局部门禁回归（含自检项）：

```bash
cd ~/桌面/tmp/cxx14-local/build-gcc-debug
ctest -R 'std_deps_guard|module_guard|layer_guard|platform_guard' --output-on-failure
# 100% tests passed, 0 tests failed out of 6（std_deps_guard 25.33s PASS）
```

```bash
cd ~/桌面/tmp/cxx14-local/on_cxx98
python3 src/tools/probe_std_deps.py --selftest     # PASS 11/11, rc=0
```

（日志：`reports/logs/gate-subset-gcc-debug.log`、`reports/logs/probe_std_deps-selftest-after-fix.log`；
三配置全量 ctest 中 `std_deps_guard` 均 PASS，见 §1。）

---

## 3. ubuntu26 `gcc32×O2` 矩阵重跑

### 3.1 基线失败（交接文档说法已核实）

`honor-all/MATRIX-LINUX-RESULTS-R3/ubuntu26/ubuntu26-gcc32-O2.json`（基线）：

- `pass=274 fail=1 skip=0 total=275`，失败用例
  `unit_container_sequence_internal_edges_test`，状态 **BUILD-FAIL**；
- `fail.log` 原文：

```text
.../src/tests/unit/container/sequence_internal_edges_test.cpp:829:1:
fatal error: error writing to /tmp/ccWeCKSB.s: 超出磁盘配额
compilation terminated.
```

→ 确认为**本机 `/tmp` 3.7G tmpfs 配额环境问题，非代码缺陷**（与交接文档一致）。

### 3.2 重跑方式（按脚本自带过滤，不改 runner）

`run_matrix_r3.sh` 支持 `MATRIX_CXXS/MATRIX_BITS/MATRIX_OPTS` 过滤（脚本 55-68 行），
`run_group.py` 用法见其 `--help`/文档头；本次只跑 `g++ × 32 位 × O2` 一组：

```bash
cd ~/桌面/tmp/cxx14-local/on_cxx98
TMPDIR=$HOME/桌面/tmp/cxx14-local/tmpdir \
CXX14_MATRIX_WORK=$HOME/桌面/tmp/cxx14-local/matrix-work \
MATRIX_BASE=$HOME/桌面/tmp/cxx14-local/matrix-r3-scratch \
MATRIX_CXXS=g++ MATRIX_BITS=32 MATRIX_OPTS=O2 MATRIX_PAR=1 \
bash tools/cross_matrix/run_matrix_r3.sh ubuntu26 python3 \
     $HOME/桌面/tmp/cxx14-local/on_cxx98
```

- `TMPDIR` 指到 `/dev/sda2`（68G 可用）下目录，绕开 `/tmp` 配额；
- 只跑 1 组（`FILTER: cxxs='g++' bits='32' opts='O2' -> groups=1`），`PAR=1`；
- runner 零改动，sha256 = `abb87ad53644aa881295644408683202985dcce1698149737d3bd4f8364d6749`；
- tree 用本地仓库副本 `~/桌面/tmp/cxx14-local/on_cxx98`（HEAD `caa4e39`），
  驱动记录 `tree_TU=296`（`find src/tests -name '*_test.cpp'` 原始计数）；
  runner 实际计划 **TU=275**（275 个 unit 运行时用例；18 个 integration 与 legacy 等不在矩阵层，见 §4.6）。

### 3.3 重跑结果

```text
== GROUP host=tipray label=ubuntu26-gcc32-O2 opt=O2 cxx=g++ flags=-std=c++98 -pthread
   -Wall -Wextra -pedantic -O2 -m32 link_flags= TU=275 start=2026-12-07T02:15:01Z
RESULT pass=275 fail=0 total=275 warnings=26 elapsed=364.2s end=2026-12-07T02:21:06Z
GROUP-DONE rc=0 wall=365s avg … avail0=4142MB avail1=3944MB disk_avail=68777MB stdref='--stdref-cxx=g++'
```

| 项 | 基线 | 重跑 |
|---|---|---|
| pass / fail / skip / total | 274 / 1 / 0 / 275 | **275 / 0 / 0 / 275** ✅ |
| 失败用例 | 1（BUILD-FAIL，/tmp 配额） | 0 |
| warnings 计数 | 27 | 26（失败 TU 的 1 条不再出现；均为 `-Wlong-long` 等既有告警，不影响判定） |
| elapsed | 1171.2 s | 364.2 s |
| stdref / oracle 对 | g++ / 36 | g++ / 36 |
| host 字段 | `vivi` | `tipray` |

### 3.4 产物落盘

**已按现有目录结构写回** `honor-all/MATRIX-LINUX-RESULTS-R3/ubuntu26/`：

- `ubuntu26-gcc32-O2.json`（275/0/0/275，`warnings=26`，`failures=[]`，`skip_reasons={}`）
- `ubuntu26-gcc32-O2.stdout.log`（275 行 PASS + `RESULT pass=275 fail=0 …`）
- `ubuntu26-gcc32-O2.fail.log`（`# (no failures)`）
- `.meta.ubuntu26-gcc32-O2` / `.row.ubuntu26-gcc32-O2` / `.grp.ubuntu26-gcc32-O2.log`

**基线失败证据 + 重跑驱动证据**归档在
`honor-all/MATRIX-LINUX-RESULTS-R3/_evidence/ubuntu26-gcc32-O2-retry/`
（含 `README.md`、基线失败 JSON/fail.log/stdout、基线 16 组 log/tsv 原样、本次驱动 log 与单行 TSV）。
`ubuntu26/matrix-ubuntu26.log` 与 `matrix-ubuntu26.tsv` 是基线 16 组历史记录，**未覆盖**；
最终汇总请以新 JSON / `RETRY-matrix-ubuntu26-gcc32-O2.tsv` 为准（见 §5 遗留项）。

---

## 4. 与交接文档不符 / 需注意项

1. **cmake 版本**：`TEAM-CONTEXT.md` §0 写 cmake 3.28，实测 **4.2.3**（三配置配置/生成均正常）。
2. **clang 版本表述**：`HANDOVER-2026-12-07.md` 写「clang21」，实测 **clang++ 22.1.2**
   （`TEAM-CONTEXT.md` §0 的 22.1.2 与实测一致；HANDOVER 该处为旧值）。
3. **提交数两文档不一致**：HANDOVER 写 `origin/main..HEAD = 45 提交`，TEAM-CONTEXT 写「49 提交」。
   本地克隆的 `origin` 是 `cxx14-caa4e39.bundle`（`origin/main` == HEAD），无法核验该计数；
   但 ancestry 已核实：`8ed1021` 之后恰好 4 个 docs 提交 = `caa4e39`，代码基线一致。
4. **HANDOVER 的「本地验收 infra 45/45」与当前 HEAD 事实不符**：HANDOVER §1/§2 称本地
   g++ Release / Debug / clang Release 均 286/286、infra 45/45、0 warning；但在 `caa4e39`
   实测 `std_deps_guard` **FAIL**。结合 `TEAM-CONTEXT.md` §3 的说明，HANDOVER 的本地验收是在
   `41d72db`（MSVC 修复 + 引入 `<atomic>`）之前跑的，属**旧结论**；本次三配置验收以本报告为准。
5. **基线 ubuntu26 矩阵的执行机身份**：基线 JSON 的 `host=vivi`、失败日志里 tree 为
   `/home/yxl/cxx14-matrix/tree-r3`；本次重跑在本机 `tipray`（`~/桌面/tmp/cxx14-local/on_cxx98`）。
   即「ubuntu26」这一格的历史数据来自另一台同名系统机器。代码树按交接文档为同一 HEAD，
   但严格说跨机一致性只能靠文档背书；本次结果 JSON 的 `host` 字段如实为 `tipray`。
   若最终矩阵表要求 host 口径统一，需要 lead 决定是否接受该差异（或补一台与基线同机重跑）。
6. **`tree_TU=296` vs 矩阵 `total=275`**：驱动日志的 `tree_TU` 是 `find src/tests -name '*_test.cpp'`
   原始计数（296 = 275 unit + 18 integration + legacy 等），runner 实际矩阵口径 total=275。
   `TEAM-CONTEXT/HANDOVER` 的「275 TU」指矩阵运行时用例，「286 = 275 + 11」指 CMake 全量
   （unit 275 + integration 11），两者口径不同，均属实。
7. **elapsed 1171s → 364s、warnings 27 → 26**：基线重跑受 `/tmp` 配额拖慢（失败侧写入重试）；
   warnings 少 1 条正是失败 TU 编译时产生的那条。均属环境性差异，不影响 275/0/0。
8. `/tmp` tmpfs 3.7G 与 `TMPDIR` 规避方案已实测有效（本组 peak 156MB work dir，无 OOM 降级）。

---

## 5. 遗留 / 交 lead 处理

1. **`src/tools/probe_std_deps.py` 修复未提交**（`git status`：`M`）。本 agent 按要求不 commit，
   请 lead 审核后提交回 honor（diff：`reports/probe_std_deps-S1-fix.diff`）。
   - 若 lead 认为「B 类登记例外」不符合门禁零白名单原则，替代方案是让 S1 跳过
     `#if defined(_MSC_VER)` 分支（需真实预处理/条件过滤，改动更大），本次按任务书选择了最小登记法。
2. **矩阵汇总表口径**：`ubuntu26/matrix-ubuntu26.tsv` 仍保留基线 16 组（含旧 `274/1` 行）；
   `_summary/r3_group_matrix.*` 等汇总若已被引用，需要把 `ubuntu26-gcc32-O2` 行更新为
   `275/0/0`（建议以本报告 JSON 与 `_evidence/ubuntu26-gcc32-O2-retry/RETRY-*.tsv` 为准）。
   至此 Linux 四机 R3 应为 **64/64 组 275/275 PASS、FAIL=0、SKIP=0**（其余 63 组交接文档已确认）。
3. 本轮未触碰 honor（只读/未连接）；未运行 win11/其它目标机任务；未改 runner 逻辑、产品源码与既有测试。
4. 本地构建/测试产物位置（供复核）：`build-gcc-debug/`、`build-clang-rel/`、`build-gcc-rel/`；
   矩阵 scratch：`matrix-r3-scratch/`、`matrix-work/`、`tmpdir/`（均在 `~/桌面/tmp/cxx14-local/` 下）。

## 6. 证据清单

| 证据 | 路径（相对 `~/桌面/tmp/cxx14-local/`） |
|---|---|
| 本报告 | `reports/LOCAL-VALIDATION.md` |
| probe 修复 diff | `reports/probe_std_deps-S1-fix.diff` |
| probe 修复后门禁日志 | `reports/logs/probe_std_deps-after-fix.log` |
| probe 修复前失败证据 | `reports/logs/probe_std_deps-before-fix-prefixrun.log` |
| probe 自检 11/11 | `reports/logs/probe_std_deps-selftest-after-fix.log` |
| 局部门禁 6/6 | `reports/logs/gate-subset-gcc-debug.log` |
| gcc Debug 构建/ctest | `build-gcc-debug/build.log`、`build-gcc-debug/ctest.log` |
| clang Release 构建/ctest | `build-clang-rel/build.log`、`build-clang-rel/ctest.log` |
| gcc Release 修复后 ctest | `build-gcc-rel/ctest-postfix.log`（修复前：`build-gcc-rel/ctest.log`） |
| gcc32-O2 新 JSON/日志 | `honor-all/MATRIX-LINUX-RESULTS-R3/ubuntu26/ubuntu26-gcc32-O2.{json,stdout.log,fail.log}` |
| gcc32-O2 基线失败 + 重跑证据 | `honor-all/MATRIX-LINUX-RESULTS-R3/_evidence/ubuntu26-gcc32-O2-retry/` |
