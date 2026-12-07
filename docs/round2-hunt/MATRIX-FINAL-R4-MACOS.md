# MATRIX-FINAL-R4-MACOS — 最终矩阵 macOS 半区（clang64 × 4 档，冻结 ac0080c）

- 执行：matrix-macos（subagent，task-29）；2026-12-07 12:09–13:10 CST
- 目的：在**最终冻结 SHA `ac0080c`** 上跑 macOS 有效组 4 组 = clang64 × {Debug,O1,O2,O3}，
  每组验收线 **pass=279 / fail=0 / skip=0**（275 基线 + 4 个 R2 回归测试）。
- 结论：**4/4 组全部 279/0/0，全绿通过**（failures=[]、skip_reasons={}、4 组测试集合完全一致）。

## 1. 冻结与产物标识

| 项 | 值 |
|---|---|
| 冻结 SHA | **`ac0080c2c70c280bfffc5c145b2c9ba440354e2f`**（`ac0080c`，分支 `feat/r2-integration`；在 `8789f7c` 之上仅 +MSVC FORCE_LOCK 修复 20 行） |
| 树 tar | `/tmp/cxx14-final-ac0080c.tar.gz`，size 2,311,739 B，**sha256 `d30b2526b792b89b2aaa6ec7b309487bcb000f72fe804ab40e34edbd7d5de435`**（含 vendored googletest；树根含 `src/`；排除 `src/third_party/gcc-6.4`，与 R3/冒烟同口径） |
| 远端树 | `macos:/Users/wpx/cxx14-matrix-final/tree`，`files=1090`，含 `src/third_party/googletest`，13 MB |
| 树内容 digest | **`c5b7b88ab5b533a02697a193bd7f388f39daeb860766622769fa623cdc6579be`**（`sha256` of `find src -type f \| LC_ALL=C sort \| xargs shasum -a 256 \| shasum -a 256`，本地 tar 解包与 macos 远端树**逐字节一致**） |
| TU 数 | 300 个 `*_test.cpp`（runner 按 `PUBLIC_TEST_DIRS` 口径实际执行 **279** 个测试） |
| runner | `honor-all/MATRIX-LINUX-TOOLS/run_group_matrix.py`，**sha256 `f85e089c6557d51376881f8661b4a26e35d04024ecffda7ee585362e9484dd5d`**（本地=远端） |
| 驱动脚本 | `MATRIX-FINAL-R4/macos/run_macos_r4_ac0080c.sh`，sha256 `72d8f5694d3bafac011fe8940a793f1b483f80a6849d890cd5b50cde7b7d67cc` |

> 说明：本任务最初下发的冻结 SHA 为 `8789f7c`，lead 于 12:17 通知改为 `ac0080c`（R2-WIN-001 MSVC FORCE_LOCK 修复）。
> 切换时 8789f7c 树**尚未跑过任何组**（只做过树同步与校验），故直接换树重跑，无 8789f7c 结果残留。
> 新旧树内容 diff 实测**仅 `src/include/cxx14/detail/platform/compiler/atomic_backend.hpp` 一个文件**（与"仅 MSVC 分支"一致）；
> 该文件远端 sha256 `67d3a4f117d516e5cf8b1bb5b118b2998410e86827c442d7b35d162f6fe53bcd` == 本地冻结树。

## 2. 机器环境

- host `wpxs-Mac.local`：**macOS 15.7.7（Build 24G720）**，`x86_64`
- 编译器：**Apple clang version 17.0.0 (clang-1700.0.13.5)**，`Target: x86_64-apple-darwin24.6.0`
- Python：3.14.0（`/usr/local/bin/python3`）
- 磁盘：跑前 88 GiB 可用，跑后 87 GiB（4 组 out 共约 950 MB；Debug 541 MB）
- **TMPDIR 规避**：每机先 `mkdir -p ~/tmp`，驱动脚本 `export TMPDIR=$HOME/tmp` 并在每组命令前再次指定
  （`TMPDIR=/Users/wpx/tmp`）。证据：4 组 stdout **首行均为 `STDREF: 选用 clang++ -std=c++14（主编译器 clang++，static=False）`**，
  未出现冒烟报告中的"unable to make temporary file → 回退 g++-14 → 36 oracle FAIL"回退。

## 3. 结果（4 组串行，全部 279/0/0）

命令模板（路径一律绝对；macOS 无 `-m32`、无 gcc）：
```bash
TMPDIR=$HOME/tmp python3 /Users/wpx/cxx14-matrix-final/run_group_matrix.py \
  --repo /Users/wpx/cxx14-matrix-final/tree --cxx clang++ --opt <Debug|O1|O2|O3> \
  --link-flags=-lc++abi --stdref-cxx=clang++ --label mac-clang64-<opt> \
  --out /Users/wpx/cxx14-matrix-final/out/mac-clang64-<opt> \
  --json /Users/wpx/cxx14-matrix-final/out/mac-clang64-<opt>.json \
  --fail-log /Users/wpx/cxx14-matrix-final/out/mac-clang64-<opt>.fail.log \
  > /Users/wpx/cxx14-matrix-final/out/mac-clang64-<opt>.stdout.log 2>&1
```

| # | 组 | opt 档位 | pass | fail | skip | total | warnings | runner elapsed | 组 wall | stdref 选择 | oracle 配对 | 判定 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | mac-clang64-Debug | `-O0 -g` | **279** | **0** | **0** | 279 | 3 | 532.1 s | 702 s | clang++ `-std=c++14` | 36 | ✅ PASS |
| 2 | mac-clang64-O1 | `-O1` | **279** | **0** | **0** | 279 | 3 | 477.5 s | 479 s | clang++ `-std=c++14` | 36 | ✅ PASS |
| 3 | mac-clang64-O2 | `-O2` | **279** | **0** | **0** | 279 | 3 | 385.4 s | 386 s | clang++ `-std=c++14` | 36 | ✅ PASS |
| 4 | mac-clang64-O3 | `-O3` | **279** | **0** | **0** | 279 | 3 | 427.5 s | 429 s | clang++ `-std=c++14` | 36 | ✅ PASS |

- 公共编译 flags：`-std=c++98 -pthread -Wall -Wextra -pedantic -O<档>`；链接 flags：`-lc++abi`（`link_flags=['-lc++abi']`）。
- 验证口径（对 4 份 JSON 逐组机器校验，全部 `OK`）：`pass==279 && fail==0 && skip==0 && total==279 &&
  len(results)==279 && status=PASS 计数==279 && failures==[] && skip_reasons=={} && oracle_pairs==36 &&
  stdref_cxx==clang++ && stdref_flag==-std=c++14`；且 **4 组测试名集合完全相同**。
- 串行总墙钟：04:29:36Z → 05:02:53Z = **1997 s ≈ 33 分 17 秒**（远低于 45 分钟上限）。
- 计数口径：**279 = 275 基线 + 4 个 R2 回归测试**；R3 口径为 275，冒烟期树为 277（275+2）。
- 备注：Debug wall(702 s) > runner elapsed(532 s)，差额为含 gtest 依赖预编译与 probe 的阶段；4 组间 wall 差异属机器负载/档位正常波动，
  本次比冒烟 376 s/组偏慢约 1.0–1.9×（同机负载较高），**不影响 PASS 口径**。

## 4. 警告说明（warnings=3/组，非库头 warning）

- 本 runner(`f85e089c`) 把 `--link-flags` **只传给链接步**：JSON 里 `link_flags=['-lc++abi']`、编译 `flags` 不含 `-lc++abi`。
  因此**不会产生**冒烟报告里那 277 条 `clang++: warning: -lc++abi: 'linker' input unused`（那是旧 runner 把 link flag 也传编译步所致）；
  本报告 4 组 warnings 均为 **3**。
- 3 条 warning **全部来自同一测试 TU**：`src/tests/unit/cxx14/umbrella_macro_host_preserve_test.cpp`
  → `warning: unused variable 'umb_before_assert_fail'` / `'umb_after_assert_fail'` `[-Wunused-const-variable]`。
- 属**历史测试基线 warning（测试 TU，非库头）**，与交接文档"全库基线 warning 在测试 TU"口径一致；仅告警、不影响 PASS。
- 4 组 `warn_tests` 完全一致（同 1 个测试、同 3 条）。

## 5. 环境限制登记（macOS 平台不适用项，**不是 skip/fail**）

1. **无 i386 SDK / 不移 -m32** → macOS 不跑 clang32 / gcc32 组（`--extra-flags=-m32` 不下发）。
2. **无 gcc**（系统无 `g++`；`g++` 若存在也是 Apple clang 别名，不构成 GCC 工具链）→ 不跑 gcc64 组。
3. 故 **macOS 有效组 = clang64 × {Debug,O1,O2,O3} = 4 组**，与最终矩阵 4 机/6 机汇总口径一致；
   其余 Linux/Windows 专有组（gcc、32 位、MSVC）登记为**平台不适用**，不计入 skip、不计入 fail。
4. 无 `-static-libstdc++`/`-static-libgcc` 语义（macOS libc++ 静态链接不适用）；stdref 用同编译器 `clang++ -std=c++14`，无需跨编译器 static 处理。

## 6. 证据路径

### 6.1 本地（交付归档）
目录：`~/桌面/tmp/cxx14-local/honor-all/MATRIX-FINAL-R4/macos/`

| 文件 | sha256 |
|---|---|
| `macos-clang64-Debug.json` | `40e45a71067ef75f05167570fe48ef7e886f3f9549c3cf5de63ca060c22b35e9` |
| `macos-clang64-Debug.fail.log` | `25805fc8c5fcc280c02a3ce08ff21301dbb8895bb8cd5c2f591cd79b83f359a1` |
| `macos-clang64-Debug.stdout.log` | `e3e8895e733ef46344eab2bbe841a4a5575547cc014bce98196a4fc72759eeb0` |
| `macos-clang64-O1.json` | `97826aee120aa0a68e1a961c6727827fc8472e6319df467872f2d8e6a29a10a7` |
| `macos-clang64-O1.fail.log` | `1b667008a389ca135507cd2cfd532cbdb58a8aa8aa79e4f81589a74bea7166a0` |
| `macos-clang64-O1.stdout.log` | `f06c3b43b608d5c64dfe1fc21233f7b33caa2e7ce2c680fd9b947347e08f8d18` |
| `macos-clang64-O2.json` | `8ae04d9b8a558c7bbb752ba12e333a3cab2399ae1862e3813a74c6b3696cb893` |
| `macos-clang64-O2.fail.log` | `822a3f51e56f7bc6c64a1a99cfaea4b134acfb89c1c95488df22d1457dc7f86f` |
| `macos-clang64-O2.stdout.log` | `675fb4ea8e83aa32490d6f8fce03068eb463dc7cbf67324412616750d10e5895` |
| `macos-clang64-O3.json` | `9fb1293d9d7b539b171d562402b2bbbb73629b386681183cc0f39af46dfe6493` |
| `macos-clang64-O3.fail.log` | `595221fa65d03f57f948b79cd1f541d454c684b7dc10e85ff20d4d9dc66e7d70` |
| `macos-clang64-O3.stdout.log` | `50eac13ede0f458da73f3b19dade31df617b91bc16cf00e1c0251775fb120be0` |
| `macos-matrix-R4-progress.log` | `1ef3ec6e2af7d8be4af5d09356c30b9d855f6d7a4d8baf1d10670e157b1d45c6` |
| `run_macos_r4_ac0080c.sh` | `72d8f5694d3bafac011fe8940a793f1b483f80a6849d890cd5b50cde7b7d67cc` |

> 传输完整性：4 组 JSON 的**本地 sha256 与 macos 远端 `shasum -a 256` 逐一相同**（上表即远端值），非仅 scp 成功。
> `fail.log` 均为 4 行、含 `# (no failures)`。

### 6.2 远端（原始现场，macOS）
- 工作树：`/Users/wpx/cxx14-matrix-final/tree`（digest 见 §1）
- 结果目录：`/Users/wpx/cxx14-matrix-final/out/`
  - `mac-clang64-{Debug,O1,O2,O3}.{json,fail.log,stdout.log}`
  - 各组构建目录 `mac-clang64-<opt>/`；总日志 `matrix-macos-R4.log`（驱动进度，含 START/DONE/RESULT/ALL-DONE）
  - 树 tar：`/Users/wpx/cxx14-matrix-final/tree.tar.gz`（sha256 `d30b2526…`，已远端校验）

## 7. 执行记录与异常

- 12:09 task-29 claim；12:11–12:26 首次同步 8789f7c 树并校验（未跑组）→ 12:17 lead 通知最终冻结 `ac0080c`，立即停用旧树。
- 12:26–12:29 传新 tar（远端 sha `d30b2526…` 校验一致）→ 解包 → `files/TU/digest/runner sha/atomic_backend sha` 全部核对 → 12:29:36 启动 4 组串行。
- 12:41:18 Debug 完成（279/0/0）→ 12:49:18 O1（279/0/0）→ 12:55:44 O2（279/0/0）→ 13:02:53 O3（279/0/0）→ 13:02:53 `ALL-DONE`。
- 13:03–13:06 取回 12 份证据并做 sha256 一致性 + 4 组 JSON 全量校验。
- 异常：macOS sshd 在传输 2.3 MB tar 时较慢（约 2 分钟，冒烟已记录"高负载下偶发 banner 超时"），**本次未发生 banner 超时/重试**；
  4 组 runner 均 `rc=0`，无重跑、无降级、无静默跳过。

## 8. 结论

**macOS 半区 4/4 组在冻结 SHA `ac0080c` 上全部 pass=279 / fail=0 / skip=0，warnings 仅 3 条历史测试 TU 基线告警，
stdref 正确选用 clang++ -std=c++14（未回退），验收线达成，可入最终矩阵汇总。**
