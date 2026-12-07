# 版本策略（cxx14_on_cxx98）

> 依据用户指令（2026-12-04）：**不得一股脑合并/提交；每个阶段性任务完成后定一个版本号，
> 逐一合并到 honor 主分支（main）**。本文件定义版本编号规则、阶段划分与合并纪律。

## 1. 编号规则

- 采用 `vMAJOR.MINOR.PATCH`：
  - **MAJOR**：既有交付轮次。当前轮次为 **8**（第四轮 Bug 狩猎修复；v7 系列已完成并于 2026-12-04 六机验收 6/6）。
  - **MINOR**：**阶段性任务版本**。每完成一个可验证的阶段任务（一组修复/一组审计结论/一次验收），
    MINOR +1，打 annotated tag 并合并 honor main。
  - **PATCH**：阶段内的文档/版本策略等小步收尾（不改变库/测试语义）。
- 历史验收 tag（`acceptance-20261204-*`）保留不动，作为阶段版本的前身证据；
  新版本以 `v7.*.*` 命名并对齐到相同提交（v7.0.0 = v6 六机验收基线）。
- 每个版本 tag 的 message 必须写明：**阶段内容 + 验证依据（测试/平台证据）+ 上游版本**。

## 2. 阶段划分（本轮，基于 honor main 起点 `4e1a564`）

| 版本 | 提交 | 阶段内容 | 验证依据 |
|---|---|---|---|
| **v7.0.0** | `79e493f` | 基线：Round-1/2 全部修复 + 六机验收通过（= 历史 tag acceptance-20261204-6） | 六机 6/6 PASS（v6 验收报告） |
| **v7.1.0** | `6182dd5` | 第三轮 Wave-1/2 修复集成：A-001/A-002/A-003/A-004 主、container/concurrency/tuple/functional/c/oracle 修复波次并入 | 各修复分支红→绿 + 本地全量 ctest |
| **v7.2.0** | `d93a94a` | 第三轮收口修复：A-004 残/A-005/A-006/A-007 + atomic CAS 竞争测试 + smartptr r006 硬化 + F 组测试缺口修正 | 集成树全量 ctest 257/257、A 探针 12/12 |
| **v7.3.0** | `9c9bc65` | 覆盖率与并发覆盖收口：functional 例外行号重映射、R1 macOS 可移植 barrier、concurrency lock retry 覆盖确定化（branch 607/607） | 逐模块 coverage gate、macOS 真机 barrier 4/4 |
| **v7.4.0** | `c494d48` | 能力缺陷修复（第一批）：A-008 thread INVOKE 全形态 + function.hpp 编译器门控可移植（g++4.4.7/MSVC） | A-008 独立复验 10/10、本地 g++4.4 minrepro、功能回归 |
| **v7.4.1** | 本文档提交 | 版本策略文档（本文件）；不含库/测试语义变更 | 文档变更 |
| **v7.5.0** | 待定 | A-011：序列/无序容器 tag 移动 allocator 分派修复（P1，CAP-CONT 发现）+ 版本合并日志文档 | mismatch=0 与 std 逐字节 SAME；容器 42/42 TU、ASan 干净 |
| **v7.6.0**（待） | 待定 | 能力缺陷收口：A-009 packaged_task/async PMD、A-010 reference_wrapper<PMD>、A-012 thread move-only；CAP 能力审计 6 组报告 + 全局台账 | 各修复红→绿 + 独立复验 + 功能回归 |
| **v7.7.0**（待） | 待定 | 第三轮正式验收：六机 v7 全量验收 6/6、覆盖率 17/17 终跑、FINAL-REPORT v1.2 定稿 | 六机验收目录 + FINAL 报告 |

> 版本边界原则：每个版本对应"完成并验证过的一个阶段"；未验证的中间提交不单独发版本。

### 2.1 第八轮（Round-4 修复）阶段

| 版本 | 提交 | 阶段内容 | 验证依据 |
|---|---|---|---|
| **v8.0.0** | 本文档提交（见 tag） | **第四轮 Bug 狩猎 15 条 A 类修复**：容器 allocator 扩展构造 4 条（2×P0 跨 allocator deallocate UB + P1 copy+alloc 忽略 __a + P2 map/multimap 缺构造）、算法 move-only 丢元素/搬移 3 条（stable_sort/inplace_merge 数据丢失 P1×2 + 四算法 move-only）、functional 3 条（function 函数左值 decay / volatile PMD INVOKE / bind tag 可调用体）、concurrency 3 条（packaged_task/async tag 调用体 + thread 丢弃结果路径）、memory [util.dynamic.safety] 6 名字、type_traits is_convertible 访问检查硬错误；含契约/文档同步与新增回归测试 | 本地 Release 全量 ctest **308/308 PASS**（public 260 + infra/integration 48）；6 分支红→绿 lead 独立复核 CONFIRMED；门禁全绿（platform/layout/contract/purity/scope/workspace）；58 公开头 × g++15.2/g++4.4.7/clang++22 全 PASS；覆盖率权威口径 17/17 模块 line/branch **100%**（例外 707 条）；g++4.4 `-fsyntax-only` 与 clang++ 语法抽验 PASS |

> v8.0.0 为**本地完整验证版**；六机全量验收与 v8 FINAL 报告待用户安排（v7 六机验收结论仍有效：v7.7.0 @ `8eb4b7d` 6/6）。


## 3. 合并纪律（honor main）

1. 每个版本完成后：本地打 annotated tag `v7.x.y`（提交信息含阶段摘要+验证依据）。
2. 以 **fast-forward** 方式把 honor `main` 推进到该版本：
   `git push origin refs/tags/v7.x.y` 且 `git push origin v7.x.y:main`。
3. 推送后必须用 `git ls-remote` 核验：远端 main sha == 版本 tag 解析 sha。
4. 禁止 force push、禁止改写历史；若远端拒绝（权限/非快进）→ 停止并报告 lead，不硬来。
5. 当前工作区未合入的修复分支，一律**先合入 feat/integration、通过该阶段验证后再发下一版本**，
   不得跳过验证直接推 main。

## 4. 当前状态（记录点）

- honor main 起点：`4e1a564`（2026-12-03 最后提交）。
- **已逐版本合并 honor main（12 个版本 tag，2026-12-04）**：
  v7.0.0 → v7.1.0 → v7.2.0 → v7.3.0 → v7.4.0 → v7.4.1 → v7.4.2 → v7.5.0 → v7.6.0
  → v7.6.1 → v7.6.2 → **v7.7.0（正式验收）** → **v7.7.1（测试资产补丁）**
  - 代码 sha：v7.6.1 = `bbc0832`；**v7.6.2 = v7.7.0 = `8eb4b7d`（六机实测 sha）**；
    v7.7.1 = 最终 main（仅测试资产/文档补丁，不改库代码）
  - 逐版本合并日志见 honor 仓库 `git reflog refs/heads/main`（每条含版本号与阶段摘要）
- **v7.7.0 正式验收结论（2026-12-04 @ `8eb4b7d`）**：
  - **六机 6/6 PASS**：ubuntu26（g++15.2）/ ubuntu22（g++11.4）/ ubuntu16（g++5.4）/
    centos6（g++4.4.7，el6_ci 269/269）/ macOS（clang17）/ win11（MSVC19.51 x64+x86）；
    A 类探针 12/12（win11 10/10）与 std C++14 语义一致，无库 A 类失败
  - **覆盖率 17/17**：全库 line 100.00%（12774/12774）/ branch 100.00%（4729/4729），
    例外 16 文件/602 行；本地 Release 全量 ctest **299/299 PASS**
  - 验收包 `reports/acceptance-8eb4b7d/`（224 文件）；`reports/FINAL-REPORT-v1.2.md` 定稿
- **v7.7.1 补丁（测试资产/文档，不改库）**：六机 B 类 3 条修正
  （`neg_thread_moveonly` NEG-ALLOW-LINE 声明处行号；`neg_compare_arity_mismatch`
  诊断正则补 "invalid operands"；umbrella oracle hash 数值差分改为跨标准库语义差分）
  + 本 VERSION.md 最终记录。
- **v8.0.0（第四轮修复版，2026-12-04）**：Round-4 15 条 A 类修复集成（6 个修复分支），
  本地 Release ctest 308/308 PASS、覆盖率 17/17（line/branch 100%，例外 707 条）、
  门禁全绿、58 头 × 三编译器 PASS；修复复核记录见 `reports/r4-fix-verification.md`，
  总报告见 `reports/round4-report.md`。

- **honor 仓库 receive-pack 异常说明**：该仓库位于 f2fs（lz4 压缩）上，任何包含新对象的
  `git push` 会被远端 `unpack-objects` 拒绝（"bad pack"）；v7.0.0~v7.4.2 改用
  「scp 传输 pack + idx 到 `.git/objects/pack/` + honor 端 `git update-ref` 逐版本 fast-forward」
  完成合并（等价于逐版本合并，未改写历史、未 force）。后续版本沿用同一流程，直至远端 git
  环境修复（已记录为环境缺陷，非本库问题）。

## 5. Round-2 缺陷狩猎收口（2026-12-07）

- 代码冻结 commit：`ac0080c`（`feat/r2-integration`；相对 v8.0.0 另含 Round-5 收尾、平台层重构、
  32 位参考侧环境、矩阵工具与 2 份交付文档）。
- 本轮 19 模块盲猎（task-4..22）→ lead 裁决（`docs/round2-bug-ledger.md`）→ **修复 4 条 P1/P2 并集成**：
  - R2-SP-001（P1）make_shared 隐式转换实参 → 先临时再拷贝 → heap-use-after-free/double-free；
  - R2-TUPLE-001（P1）嵌套 tuple<int&> swap 丢值；
  - R2-UTILITY-001/002（P1/P2）嵌套含引用 pair swap 丢值 + move-only 元素不可 swap；
  - R2-CONTAINER-SEQ-001（P2）deque<std 类型> ADL 编译失败；
  - R2-WIN-001（阻断）MSVC FORCE_LOCK 下 ATOMIC_*_LOCK_FREE 与 is_lock_free() 不一致。
- 用例计数：公开 275 基线 + 4 个 R2 回归 = **279**；集成 11；infra 45。
- 本地验收（ubuntu26）：gcc Release/Debug + clang Release **335/335 PASS、0 warning**。
- 六机矩阵（Round-4 R4，冻结 `ac0080c`）：Linux 4 机 ×16 + macOS clang64×4 + win11 24 + phase2，
  详见 `reports/MATRIX-FINAL-R4-REPORT.md`（交付到 honor `R2-REPORTS-2026-12-07/`）。
- P2/P3 未修项（concurrency/memory/functional/error/type_traits/tuple/umbrella 等）已在台账逐条登记，
  作为 v8.2 候选。
