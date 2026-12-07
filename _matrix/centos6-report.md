# centos6 平台矩阵报告（task-49 + task-56A/57 修复复跑）

> 主机：`ssh centos6`（192.168.253.130，el6 x86_64，4 vCPU / 3.8 GiB；CMake 2.8.12.2 / gcc 4.4.7 / clang 3.4.2 / Python 3.4.10）
> **基线：main `234c5fa` + 本分支 `b9db8c4`（task-57 atomic 兼容修复）**，冻结 worktree `_wt/c6-frozen`（分支 `test/centos6-matrix`），远端用 `git archive <commit>` 快照构建。
> 执行器：`_matrix/run_matrix.sh`（CMake 2.8 旧入口：`cd build && cmake .. && make -j2 && ctest`）。
> 结果文件：`_matrix/results/centos6-<cc>-<opt>-<arch>.txt` ×16。工具链/环境探测见 `_matrix/centos6.md`。
> 上一版（d86bb70 基线）的失败清单保留于 §6 历史对照；本版已全部转绿。

## 1. 结论：16/16 全绿

- **gcc 4.4.7 × {Debug,O1,O2,O3} × {64,32}：8/8 PASS，每配置 ctest 281/281，build 0 warning。**
- **clang 3.4.2 × 同 8 档：8/8 PASS，每配置 ctest 282/282，build 11 warning（均为已知测试 pragma 门控，见 §5）。**
- 32 位非 N/A：glibc-devel.i686/libstdc++-devel.i686 已装，gcc/g++/clang/clang++ `-m32` 实测运行（`sizeof(void*)==4`），64/32 全部真跑。
- CMake 2.8.12 configure 0 失败（旧入口 `cmake ..`；`cmake ../src` 非本仓库入口，按实际根 `CMakeLists.txt` 记录）。
- **修复验证**：
  - task-56A（F1：`cache_line.hpp` 常量 `||` → `-Wconstant-logical-operand`）已由 main `a20207a` 修复；本版 clang 8/8 配置 `platform_warn_error_guard` **PASS**，平台词汇头零告警门禁转绿。
  - task-57（clang3.4 无 `__is_trivially_destructible` 导致 build 失败）由本分支 `b9db8c4` 修复：clang<4 明确 SKIP 该编译期断言（注释说明原因），clang 8/8 配置 build 成功。
- 未做任何 `-Wno-*`/allowlist 放行；矩阵在冻结快照上执行，不直接跑滚动 main 头。

## 2. 矩阵表（16/16 PASS）

| # | 配置 | configure | build warning | ctest | 结果 |
|---|---|---|---|---|---|
| 1 | gcc-Debug-64 | OK（旧入口） | 0 | **281/281** | ✅ PASS |
| 2 | gcc-Debug-32 | OK | 0 | **281/281** | ✅ PASS |
| 3 | gcc-O1-64 | OK | 0 | **281/281** | ✅ PASS |
| 4 | gcc-O1-32 | OK | 0 | **281/281** | ✅ PASS |
| 5 | gcc-O2-64 | OK | 0 | **281/281** | ✅ PASS |
| 6 | gcc-O2-32 | OK | 0 | **281/281** | ✅ PASS |
| 7 | gcc-O3-64 | OK | 0 | **281/281** | ✅ PASS |
| 8 | gcc-O3-32 | OK | 0 | **281/281** | ✅ PASS |
| 9 | clang-Debug-64 | OK | 11 | **282/282** | ✅ PASS |
| 10 | clang-Debug-32 | OK | 11 | **282/282** | ✅ PASS |
| 11 | clang-O1-64 | OK | 11 | **282/282** | ✅ PASS |
| 12 | clang-O1-32 | OK | 11 | **282/282** | ✅ PASS |
| 13 | clang-O2-64 | OK | 11 | **282/282** | ✅ PASS |
| 14 | clang-O2-32 | OK | 11 | **282/282** | ✅ PASS |
| 15 | clang-O3-64 | OK | 11 | **282/282** | ✅ PASS |
| 16 | clang-O3-32 | OK | 11 | **282/282** | ✅ PASS |

> 合计 PASS = 8×281 + 8×282 = **4504**，FAIL 0，环境 N/A 0。

## 3. SKIP 审计（281/282 的构成，可审计）

latest main 本地全量 ctest **342** = 公开源 286 − 37 oracle SKIP + 集成 11 + infra 45。

| SKIP 类 | gcc4.4.7 | clang3.4.2 | 数量/依据 |
|---|---|---|---|
| oracle（编译器无 C++14 参考侧） | 37 | 37 | cfg.log 逐条 `SKIP oracle 用例：<name>` + 汇总行（明确 SKIP，不计入公开矩阵） |
| Python 门禁（CMake 版本门控，Python 3.4 < 3.6） | 23 | 23 | cfg.log `SKIP Python 门禁（需 Python >= 3.6，当前 3.4）`；45 infra − 22 注册 = 23（contract_refs、*_guard(+selftest)、gcc_tests、negative_tests、test_* 等） |
| `repro_void_neg`（旧 libstdc++ 接受 `void*` 构造 shared_ptr） | 1 | 0（clang 注册为真实编译失败用例） | cfg.log `SKIP 负向用例：repro_void_neg` |
| **合计 SKIP** | **61** → 342−61=**281** | **60** → 342−60=**282** | |

- 不降低门禁严格性：门禁脚本未改；Python 门禁在现代平台（3.11+）按 342 全量口径执行。
- 旧入口 `cmake ../src`：仓库入口在根目录 `CMakeLists.txt`（`src/` 由根 `add_subdirectory` 引入），正确旧入口是构建目录内 `cmake ..`；矩阵 runner 已按 CMake<3.13 自适应。

## 4. 环境/工具链结论

- gcc 4.4.7（默认）、clang 3.4.2（默认）、CMake 2.8.12.2、GNU Make 3.81、Python 3.4.10（另有 `/usr/local/bin/python3.11`，但 CMake 2.8 旧分支取 PATH 首个 `python3`=3.4，故门禁明确 SKIP）。
- devtoolset-9 已装（可切 gcc9，非本矩阵口径）。
- 32 位 multilib 完整（glibc-devel.i686、libstdc++-devel.i686），非环境 N/A。

## 5. 告警归因（build 口径）

- **gcc4.4.7：0 warning**（上一版 22/24 条基线告警已随本任务前序合并的修复分支清除；本矩阵无新告警）。
- **clang3.4.2：11 warning，全部同一类**：`unknown warning group '-Wself-assign-overloaded'`（tests 内 23 处 `# pragma clang diagnostic ignored` 未按 clang 版本/`__has_warning` 门控，该诊断 clang13 才有）→ **测试假设问题，task-56B 待修**；不影响 `platform_warn_error_guard`（该门禁只探平台词汇头，已 PASS）。
  - 上一版的 654 条 `-Wconstant-logical-operand`（库头 `cache_line.hpp`）已由 main `a20207a` 修复，本版实测 0 条。
- 结论：matrix 口径 **gcc 0 warning / clang 11 条已知测试 pragma 告警**；0-warning 全部达成需 task-56B，不允许 `-Wno-*`/allowlist 掩盖。

## 6. 历史对照（d86bb70 基线 → 本版）

| 项 | d86bb70 基线（上一版） | 234c5fa + b9db8c4（本版） |
|---|---|---|
| gcc 8 配置 | 275/275 PASS，22/24 warning | **281/281 PASS，0 warning** |
| clang 8 配置 | 275/276，1 failed（`platform_warn_error_guard`），666 warning | **282/282 PASS（门禁转绿），11 warning** |
| 32 位 | 有结果，24 warning（gcc） | 有结果，0 warning（gcc） |
| F1（cache_line `||`） | 打开 | **已关闭（a20207a）** |
| C（clang3.4 `__is_trivially_destructible`） | d86bb70 不命中；545184f 引入 build 回归 | **已关闭（b9db8c4/task-57）** |

## 7. 可复跑入口

```bash
# 冻结快照（矩阵基线 = main 234c5fa + b9db8c4）
git -C /home/wpx/桌面/tmp/main-project/cxx14-on-cxx98 worktree add --detach /home/wpx/桌面/tmp/main-project/_wt/c6-frozen 234c5fa
# 或使用保留 worktree：_wt/c6-frozen（分支 test/centos6-matrix）

cd /home/wpx/桌面/tmp/main-project/_wt/c6-frozen
for cc in gcc clang; do for opt in Debug O1 O2 O3; do for arch in 64 32; do
  if [ "$cc" = gcc ]; then CC=gcc CXX=g++; else CC=clang CXX=clang++; fi
  bash _matrix/run_matrix.sh centos6 "centos6-$cc-$opt-$arch" "$CC" "$CXX" "$opt" "$arch"
done; done; done
# 结果：`_matrix/results/centos6-<cc>-<opt>-<arch>.txt`；远端日志：centos6:~/cxx14-matrix/centos6-<cc>-<opt>-<arch>/{cfg,build,ctest}.log
```

## 8. 待办

1. **task-56B**：tests 内 23 处 `-Wself-assign-overloaded` pragma 按 `__has_warning`/`__clang_major__` 门控（clang3.4 明确 SKIP），使 clang build 也达 0 warning；不改变断言/门禁严格性。
2. 修复合并后按新冻结 main 快照重跑本矩阵（16 配置）与 6 平台回归。
3. 若 docs 引用本矩阵，请以本报告 §1/§2 的 4504/0/0 为准（`docs/平台能力矩阵.md` centos6 行已同步）。
