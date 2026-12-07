# macOS 平台矩阵报告（task-52）

> 主机：`ssh macos`（192.168.253.131，macOS 15.7.7 / x86_64，8 vCPU / 8 GiB）。
> **基线：main `970b023` 冻结快照**（worktree `_wt/macos-frozen`，远端 `git archive | ssh tar`）。
> 环境/工具链细节：`_matrix/macos.md`（AppleClang 17.0.0 / SDK 15.5 / CMake 4.5.1 / Python 3.14 / openrsync 2.6.9 兼容层）。
> 本报告含 4 配置矩阵、SKIP 审计、失败归因与两处测试修复（task-52 内提交）。

## 1. 结论

- **AppleClang 17 × {Debug,O1,O2,O3} × 64 位：4/4 配置 PASS，全量 **343/343**（每配置），最终 build **0 warning**。**
- **32 位 = N/A（平台限制）**：SDK 已无 i386 slice（`clang++ -m32` 链接报 missing required architecture i386），macOS 10.15+ 无 32 位运行时；非环境缺失、非放行。
- 无库缺陷：本矩阵发现的唯一真实失败是 **测试假设**（AppleClang 诊断措辞）与 **libc++ 下未使用符号告警**，均已修测试并在 4 配置验证；另有 3 项 ctest 并行调度导致的**瞬态 Timeout**，串行复核全部 PASS（非真实失败，未放行/未 allowlist）。
- 测试轮次依据：全量 343 项在 4 配置均执行；失败项以 `ctest --rerun-failed` 串行复核，并在两处测试修复后重编重跑至 PASS（详见 §4/§5）。

## 2. 矩阵表

| # | 配置 | configure/build | build warning（最终） | ctest | 结果 |
|---|---|---|---|---|---|
| 1 | macos-Debug-64 | OK | **0** | **343/343** | ✅ PASS |
| 2 | macos-O1-64 | OK | **0** | **343/343** | ✅ PASS |
| 3 | macos-O2-64 | OK | **0** | **343/343** | ✅ PASS |
| 4 | macos-O3-64 | OK | **0** | **343/343** | ✅ PASS |

> 结果文件：`_matrix/results/macos-<opt>-64.txt`（`RESULT ... rc=0 cmake=4.5 old=0 failed=0 warns=0 100% tests passed, 0 tests failed out of 343`）。
> 本机 VMware x86_64（Intel Ultra 7 265K），非 Apple Silicon；arm64 原生矩阵不适用。无真 gcc（gcc 是 AppleClang 符号链接），gcc 组不适用。

## 3. SKIP 审计

本地全量 **343** = 公开模块 **287** + Phase2 集成 **11** + infra **45**。

| SKIP 类 | 数量 | 说明 |
|---|---|---|
| oracle（C++14 参考侧） | **0** | AppleClang 17 支持 C++14，全部 oracle 双标准用例真实注册并运行 |
| Python 门禁（需 ≥3.6） | **0** | Python 3.14.0，全部门禁/自检真跑（非 SKIP） |
| POSIX/MSVC 专属 | **0** | 非 MSVC；POSIX 用例全部注册 |
| **合计 SKIP** | **0** | 343 项全部真实执行；32 位为平台 N/A（不计入 SKIP） |

## 4. 失败清单与归因（含修复）

### F1（真实失败，已修测试）：`negative_tests` — WRONG-REASON 1/240
- 现象（4 配置串行复核均复现）：`总计 240 项：PASS 239, WRONG-REASON 1`，
  失败项 `tuple/neg_tuple_explicit_element_ctor_not_provided.cpp`：
  首条错误为 AppleClang 的 `no matching constructor for initialization of '_Head_base<...>'`，
  不匹配原 NEG-EXPECT（`no matching function|no known conversion|not a function`）。
- 归因：**测试假设**（libc++/AppleClang 诊断措辞差异），非库缺陷；NEG-LINE/语义不变。
- 修复：NEG-EXPECT 补 `no matching constructor`（commit `e8b80bf`）→ 4 配置 `negative_tests` 240/240 PASS。

### W1（告警，已修测试）：libc++ 宿主 3 条 `-Wunused`（每配置）
- 现象：`tests/unit/cxx14/umbrella_macro_host_preserve_test.cpp:30/63/92`：
  `unused variable 'umb_before/after_assert_fail'`、`unused function 'umb_normalize'`。
- 归因：**测试假设**——这些符号只在 `#if defined(__GLIBCXX__)` 分支使用；libc++ 宿主
  `__GLIBCXX__` 未定义 → 声明/定义变成未使用；libstdc++ 宿主（Linux）不告警。
- 修复：声明/定义与使用处同条件 `#if defined(__GLIBCXX__)` 门控（commit `5394929`）
  → 4 配置增量重编 **0 warning**（`build_final.log` 实测；全量 build 其余部分无告警）。

### T1（瞬态，非真实失败）：ctest 并行调度下 3 个门禁 Timeout
- 现象：以 `ctest -j4` 加速时，Debug 的 `layout_guard`/`test_include_guard`/`test_purity_guard`
  超时（120s TIMEOUT），O1/O2 的 `layout_guard` 超时；O3 未出现。
- 归因：8 vCPU VM 上多个全仓库 Python 扫描门禁与其余测试并发 + 宿主已被并行任务占用 →
  门禁 120s 超时；**串行 `ctest --rerun-failed` 全部 PASS**，无逻辑失败。
- 处理：不修改门禁超时/不放行；以串行复核结果为准，并在报告中明确记录调度影响因素。

## 5. 0 warning 达成

- 首次全量 build：3 warning/配置（W1 的 libc++ unused）。
- W1 修复后增量重编 4 配置：`build_final.log` 均 **0 warning**；库本体/其他测试无告警。
- 未使用 `-Wno-*`/allowlist；W1 是测试代码的平台条件编译问题，按“测试假设修测试”修复。

## 6. 可复跑入口

```bash
# 冻结快照 = main 970b023（本报告基线；worktree 可复用 _wt/macos-frozen，分支 test/macos-matrix）
git -C /home/wpx/桌面/tmp/main-project/cxx14-on-cxx98 worktree add --detach \
  /home/wpx/桌面/tmp/main-project/_wt/macos-frozen 970b023
cd /home/wpx/桌面/tmp/main-project/_wt/macos-frozen
for opt in Debug O1 O2 O3; do
  bash _matrix/run_matrix.sh macos "macos-$opt-64" clang clang++ "$opt" 64
done
# macOS 单测进程启动慢（本机实测 11–36s/项）：runner 默认 ctest -j2；如加速可用
#   ctest --test-dir build -j4    （注意并行调度下全仓库门禁可能 120s 超时，需串行复核）
# 结果：_matrix/results/macos-<opt>-64.txt；远端日志：macos:~/cxx14-matrix/macos-<opt>-64/{cfg,build,ctest}.log
```

## 7. 待办 / 边界

1. 无库缺陷子任务；两处测试修复已随本报告提交（`e8b80bf`、`5394929`），建议 6 平台回归。
2. macOS 仅覆盖 x86_64；Apple Silicon arm64 原生矩阵需另设备，本机不适用。
3. 后续如需 CI 全量，建议 runner 的 macOS 默认 `ctest -j2`，或并行时对 Python 门禁单独串行。
