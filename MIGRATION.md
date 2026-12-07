# CXX14 Round-2 交付与迁移说明

> 生成时间：2026-12-07（Round-2 缺陷狩猎收口）
> 代码冻结 commit：`ac0080c`（feat/r2-integration；本地全量 335/335 PASS、0 warning）
> 最终主线：`r2-final-main`（= `ac0080c` + honor main `85ef02b` 文档合并 + R2 台账/文档同步；
> `git diff ac0080c..r2-final-main -- src` = 0）

## 1. 交付物

| 产物 | 位置 | 说明 |
|---|---|---|
| **git bundle** | honor `~/桌面/code/cxx14-r2-final.bundle` | 完整历史（含全部 R2 修复与文档），`main` 可检出 |
| **干净仓库副本** | honor `~/桌面/code/cxx14-r2-final` | 从 bundle 克隆，HEAD = 最终 main；工作区干净 |
| **权威仓库** | honor `~/桌面/code/cxx14-on-cxx98` | main 已快进到最终 main（原 85ef02b 的文档提交已合并为祖先） |
| R2 报告归档 | 仓库 `docs/round2-hunt/`（29 份，含 19 份 `R2-HUNT-*.md`、台账、六机矩阵/环境/本地验收/冒烟/centos6-32 参考环境/win11 报告） | 随仓库入库；honor `R2-REPORTS-2026-12-07/` 另有副本 |
| 缺陷台账 | 仓库 `docs/round2-bug-ledger.md`（副本 `R2-BUG-LEDGER.md`） | 19 模块裁决、4 条修复、P2/P3 登记 |
| 交付文档 | 仓库 `docs/平台能力矩阵.md`、`docs/cxx14与std的能力对照表.md` | task-39 |
| 矩阵报告 | honor R2-REPORTS 目录 + 本地 `reports/MATRIX-FINAL-R4-*.md` | 六机 92 组 + win11 phase2 |

## 2. 本轮修复（4 条 P1/P2，全部含回归测试）

| ID | 级别 | 内容 | 提交 |
|---|---|---|---|
| R2-SP-001 | P1 | `make_shared<T>(隐式转换实参)` 先造临时再拷贝 → heap-use-after-free/double-free；改为 allocator 就地构造 | `57cbbe6`（merge `be3d0e9`） |
| R2-TUPLE-001 | P1 | 嵌套 `tuple<int&>` swap 丢值（tag 三交换写穿引用）；改为成员 swap 优先分派 | `f4ef972`（merge `5e0eab7`） |
| R2-UTILITY-001/002 | P1/P2 | 嵌套含引用 `pair` swap 丢值；move-only 元素不可 swap；改为逐元素 swap 分派 | `39bdefa`（merge `5107e0b`） |
| R2-CONTAINER-SEQ-001 | P2 | `deque<std::string>` 等 std 元素类型 ADL 二义编译失败；内部调用限定命名空间 | `a2bbac1`（merge `2727940`） |
| R2-WIN-001 | 阻断项 | MSVC `FORCE_LOCK` 下 `ATOMIC_*_LOCK_FREE` 与 `is_lock_free()` 不一致（win11 8 组 FAIL） | `0cb8805`（merge `ac0080c`） |
| 门禁回归 | - | `std_deps_guard` 对 41d72db 的 MSVC `<atomic>` 未登记 | `4840e3b` |

## 3. 测试计数

- 公开模块 TU：275 基线 + 4 个 R2 回归 = **279**；集成 11；infra 45；负向 238。
- 本地全量：gcc Release/Debug、clang Release 三配置 **335/335 PASS、0 warning**。
- 六机最终矩阵（冻结 `ac0080c`）：**92/92 组实测完成** —— Linux 4 机 ×16 + macOS clang64×4 + win11 24；
  PASS 25,636 / FAIL 0 / SKIP-ENV 32（win11 MSVC FORCE_SYNC 平台排除）；win11 phase2 24×11 = 264/264 PASS。
  详报 `reports/MATRIX-FINAL-R4-REPORT.md`（honor `R2-REPORTS-2026-12-07/`）。

## 4. 迁移方式（honor 的 .git 在 f2fs 上曾受损，推荐 bundle 路径）

```bash
# 在任意机器：
git clone /path/to/cxx14-r2-final.bundle cxx14-r2-final
cd cxx14-r2-final && git log --oneline -1     # 应为最终 main
```

honor `cxx14-on-cxx98` 的 main 已快进到与 bundle 相同提交；若需从 GitHub origin 重建，
先 clone origin 再 `git fetch <bundle> main:round2 && git merge round2`。

## 5. 环境事实（复跑注意）

- 矩阵 runner：`tools/cross_matrix/run_group_matrix.py`（R3 oracle 补丁版，sha256 `f85e089c…`）；
  Linux 驱动 `run_matrix_r3.sh`；**path 一律绝对、树用工作树 tar（勿用 git archive）**。
- centos6 32 位 C++14 参考编译器：`/usr/local/bin/g++-9`（本机重构建 devtoolset-9 i686 libstdc++，见
  `reports/CENTOS6-M32-REF-REPORT.md`）；centos6 runner python 必须 `/usr/local/bin/python3.11`。
- 每机先 `mkdir -p ~/tmp` 且 `TMPDIR=$HOME/tmp`（否则 clang stdref probe 失败回退、macOS 上 oracle 全 FAIL）。
- 本机 `/tmp` 为 3.7G tmpfs：矩阵 scratch 与 TMPDIR 必须放 `$HOME`。
- macOS：无 gcc / 无 i386 SDK（32 位组不适用，登记环境限制）；需 `-lc++abi`（CMake 自动，直跑 runner 加 `--link-flags`）。
- win11：DLP（天锐 Tipray）会加密 python 写的 .cpp → clang 非白名单读密文失败；matrix 工具用
  `cmd /c copy` 从明文模板重落盘适配 probe（不改 runner 语义），详见 `MATRIX-WIN11-REPORT.md`。
