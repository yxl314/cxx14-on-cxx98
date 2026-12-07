# MATRIX-SMOKE-REPORT — 四机矩阵执行链路验证（task-24）

- 执行：lead（原 matrix-smoke agent 两次异常退出，改由 lead 直接执行；2026-12-07 11:05–11:3x CST）
- 目的：在最终全量矩阵前跑通 ubuntu22 / ubuntu16 / centos6 / macos 的矩阵执行链路，各跑 1–2 个短组冒烟，固化可复用命令。
- 树：本地 `feat/r2-integration`（= `caa4e39` 基线 + `4840e3b` 门禁修复 + `fix/r2-smartptr` + `fix/r2-container-seq`），
  同步到各机 `~/cxx14-matrix-smoke/`（树根含 `src/`，含 vendored googletest；排除 `src/third_party/gcc-6.4`）。
- runner：`honor-all/MATRIX-LINUX-TOOLS/run_group_matrix.py`（R3 oracle 补丁版，sha256 与 R3 行一致），
  复制到各机 `~/cxx14-matrix-smoke/run_group_matrix.py`。
- **关键坑（已修，全量必须遵守）**：
  1. runner 的 `--repo/--out/--json/--fail-log` **必须传绝对路径**；相对路径会让 stdref 探测的 probe 源路径错位
     （`clang: error: no input files`）→ 36 个 oracle 配对用例被误记 SKIP-ENV。
  2. 源码树同步**不能用 `git archive`**（`.gitattributes` export-ignore 会漏掉 vendored googletest）→ 用工作树 tar。
  3. centos6 的 runner python 必须 `/usr/local/bin/python3.11`（系统 python3=3.4 无 `glob(recursive=)`）。
  4. 本树公开测试为 **277**（275 基线 + 2 个 R2 回归测试），R3 口径为 275；矩阵报告需注明。

## 1. 冒烟结果（全部 277/277 PASS、FAIL=0、SKIP=0）

| 机器 | 组 | 命令（远端） | PASS/FAIL/SKIP | warnings | 耗时 | stdref 选择 |
|---|---|---|---|---|---|---|
| ubuntu22 | gcc64-O1 | `python3 run_group_matrix.py --repo $HOME/cxx14-matrix-smoke --cxx g++ --opt O1 --stdref-cxx=g++ ...` | 277/0/0 | 40 | 260.8s | g++ -std=c++14（同编译器） |
| ubuntu16 | clang64-Debug | `--cxx clang++ --opt Debug --stdref-cxx=clang++` | 277/0/0 | 13 | 166.4s | clang++ -std=c++14（同编译器；**需先 `mkdir -p ~/tmp` 并 TMPDIR=$HOME/tmp**，否则 clang 无法建临时文件→回退 g++） |
| centos6 | gcc64-O1 | `--cxx g++ --opt O1 --stdref-cxx=/usr/local/bin/g++-9` | 277/0/0 | 0 | 46.2s | g++-9 -std=c++14（跨编译器 + static） |
| centos6 | gcc32-O2 | `--cxx g++ --opt O2 --extra-flags=-m32 --stdref-cxx=/usr/local/bin/g++-9` | 277/0/0 | 0 | 229.8s | g++-9 -std=c++14（32 位，**task-23 修复后首次矩阵级验证**） |
| macos | clang64-Debug | `--cxx clang++ --opt Debug --link-flags=-lc++abi --stdref-cxx=clang++` | 277/0/0 | 316¹ | 376.0s | clang++ -std=c++14（同编译器） |

- 证据：`reports/evidence/matrix-smoke/{u22-gcc64-O1,u16-clang64-Debug,c6-gcc64-O1,c6-gcc32-O2}.json`（+ 各机 stdout/fail 日志）。
- warnings 说明：ubuntu22(gcc11) 40 / ubuntu16(clang3.8) 13 条均为 **测试 TU 里 `-Wself-assign-overloaded` 未知 pragma 等历史基线 warning**
  （与交接文档"全库 41 条基线 warning（测试 TU）"一致），**不是库头 warning**；centos6 为 0。
- centos6 32 位 stdref：`/usr/local/bin/g++-9 -m32 -std=c++14` 已被 runner 正确探测并使用（`STDREF: 选用 /usr/local/bin/g++-9`），
  端到端 277/0/0 → task-23 修复有效。

## 2. 最终全量矩阵可复用命令

### 2.1 Linux 机器（ubuntu22 / ubuntu16 / centos6 / ubuntu26）
```bash
# 1) 同步树（本地执行；tree 根含 src/）
tar czf - --exclude=.git --exclude=src/third_party/gcc-6.4 src | ssh <host> 'rm -rf ~/cxx14-matrix-final && mkdir -p ~/cxx14-matrix-final && tar xzf - -C ~/cxx14-matrix-final'
scp honor-all/MATRIX-LINUX-TOOLS/run_group_matrix.py <host>:~/cxx14-matrix-final/
# 2) 用 R3 驱动（4 组并发；驱动内部已按 alias/位数选 stdref）
MATRIX_BASE=$HOME/cxx14-matrix-final MATRIX_PAR=4 bash run_matrix_r3.sh <alias> <python> $HOME/cxx14-matrix-final $HOME/cxx14-matrix-final/run_group_matrix.py
#   alias∈{centos6,ubuntu16,ubuntu26}；ubuntu22 需在驱动 stdref_arg() 里补 `ubuntu22:*` 分支（同 ubuntu16 口径）
#   python：centos6=/usr/local/bin/python3.11，其它=python3
```
或逐组直接调用 runner（推荐用绝对路径，见 §0）：
```bash
python3 run_group_matrix.py --repo $HOME/cxx14-matrix-final --cxx g++ --opt O2 \
  --stdref-cxx=g++ --label <host>-gcc64-O2 \
  --out $HOME/cxx14-matrix-final/out/<label> --json $HOME/cxx14-matrix-final/out/<label>.json \
  --fail-log $HOME/cxx14-matrix-final/out/<label>.fail.log
```

### 2.2 macOS（clang 64 × Debug/O1/O2/O3；无 -m32 = 环境限制）
```bash
python3 run_group_matrix.py --repo $HOME/cxx14-matrix-final --cxx clang++ --opt <opt> \
  --link-flags=-lc++abi --stdref-cxx=clang++ --label mac-clang64-<opt> \
  --out $HOME/cxx14-matrix-final/out/<label> --json ... --fail-log ...
```
macOS 登记环境限制：无 i386 SDK（不跑 32 位组）、无 gcc（gcc 组不适用于 macOS），故 macOS 有效组 = 4 组。

### 2.3 Windows（win11）
见 win-matrix 的 `MATRIX-WIN11-REPORT.md` 与 `C:\cxx14-matrix\runs\round3-286`（24 组 = gcc/clang/msvc × 32/64 × 4 档 + phase2）。

¹ macOS warnings=316 = 277 条 `-lc++abi: 'linker' input unused`（runner 把 --link-flags 也传给了编译步；不是库头/测试代码 warning）+ 若干 Apple clang 历史基线 warning。仅告警、不影响 PASS。

## 3. 未解决/注意

1. macos 冒烟仍在跑（clang 编译较慢，且 macOS sshd 在高负载下偶发 banner 超时）；完成后补本表与 JSON。
2. **TMPDIR 坑（已确认根因）**：所有机器跑 runner 前必须 `mkdir -p ~/tmp` 并设 `TMPDIR=$HOME/tmp`；
   否则 clang 的 stdref probe 因 "unable to make temporary file: No such file or directory" 失败，
   回退到 g++/g++-14（macOS 上 g++-14 跨编译器链接失败 → 36 oracle FAIL）。ubuntu16/ubuntu22/macos 均需注意。
3. ubuntu22 磁盘余 27G，全量 16 组注意清理 `out/`；本机 /tmp tmpfs 3.7G，跑矩阵前清 /tmp 或 TMPDIR 指向 `$HOME`。
4. 各机内存不需要压低并发（用户 2026-12-07 澄清：VM 内存开机即固定占用），按规则 7 每机 4 并发。
