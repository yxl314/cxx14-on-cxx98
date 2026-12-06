# 第五轮 Bug 审查记录（Round-5 Review）

- **轮次**：Round-5 Bug 狩猎（只狩猎+报告，本轮不修复）
- **基准版本**：**v8.0.0 = `b8273e4`**（第四轮修复版，已 tag 并合并 honor main）
- **狩猎树**：`wt-r5`（detached @ `b8273e4`，只读；各 agent 自检 `git status` 均为 0 改动）
- **执行方式**：**7 个全新无偏见 agent**（禁止读前几轮缺陷清单/报告），分区独立狩猎；lead 对 A 类逐条抽查复现
- **硬截止**：2026-12-04 **17:20**（超时未报按放弃登记）
- **判定口径**：A = C++98+框架可表达、C++14 标准要求、缺失/错误且官方文档未声明（**唯一计入**）；B = 文档化边界；C = C++98 语言硬限制；D = 标准未要求/更晚标准
- **状态**：✅ **收口**（平台组见 §2 备注）

## 1. 执行摘要

| 项 | 结果 |
|---|---|
| 收到报告 | **7/7 分区全部收口**（平台组 17:20 前压哨提交） |
| **A 类** | **7 条**（P1×3、P2×3、P3×1），**lead 抽查 7/7 复现确认**；平台组 A=0 |
| B/C/D | 见各分区报告；文档缺陷 16 条、分类存疑 5 组、潜在 P1 边界 1 条（D-001 待裁决） |
| 本轮修复 | **不修复**（按用户口径，修复排入下一批次） |
| 证据 | `reports/r5-*.md` 7 份 + `probe/round5/**`（各分区探针/日志/双构建输出） |

## 2. 分区结果

| Agent | 范围 | A | B | C | D | 报告 | 备注 |
|---|---|---|---|---|---|---|---|
| r5-allocator-move | 12 容器 × 有状态 allocator × move 全矩阵 | **3**（P1×2、P2） | 5 | 2 | 0 | `reports/r5-allocator-move.md` | lead 3/3 复现 |
| r5-traits-sfinae | 117 trait 深矩阵 + 访问控制/SFINAE | **3**（P1/P2/P3） | 10 组 | 6 | 4 | `reports/r5-traits-sfinae.md` | lead 3/3 复现 |
| r5-exception-safety | 异常安全/资源泄漏矩阵（ASan/LSan） | **1**（P2） | 1 实质 + 2 登记 | 2 | 5 | `reports/r5-exception-safety.md` | lead 1/1 复现；D-001 待裁决 |
| r5-concurrency-stress | 并发动态/压力（69 差分+32 特有+3 death+TSan） | **0** | 6 | 3 | 3 | `reports/r5-concurrency-stress.md` | 69/69 std 差分一致；TSan 0 warning |
| r5-differential-oracle | 固定种子随机差分 + 复杂度计数 | **0** | 5 | 0 | 4 | `reports/r5-differential-oracle.md` | 4778 值断言 V 行差异 0；复杂度 0 违约 |
| r5-contract-drift | 契约-实现漂移审计（21 文件/4466 行） | **0** | 16（文档缺陷） | 5 组分类存疑 | — | `reports/r5-contract-drift.md` | 负向 238/238 PASS；抽验确认计数过期 |
| r5-platform-config | 平台/配置矩阵 | **0** | 7 | 4 | 3 | `reports/r5-platform-config.md` | 17:20 前压哨提交；B-5 文档漂移待裁决 |
| **合计** | | **7** | | | | | P1×3、P2×3、P3×1 |

> 平台组备注：17:20 前压哨提交（最后一份）。矩阵规模：58 公开头 × 13 编译器/配置 = 754 单 TU（仅 `-fno-exceptions` 13 FAIL=文档化）；58 头 × 11 配置组合 638 TU 全 PASS；176 全库头 × 4 编译器 704 TU；多 TU/ODR/链接 11/11 PASS；运行时探针 82 PASS；error 模块 std 差分 14/14 逐字节一致。A=0，最接近 A 的边界为 B-5（compat §8「单线程退化下 timed 族不提供」与实测不提供不一致）→ 建议转文档修复；若 lead 认定该文字不构成边界，可升 P3 A 候选（仅 SINGLE 退化配置可观察）。

## 3. A 类台账（7 条，全部 lead 抽查复现）

| # | 编号 | P | 模块 | 摘要 | 复现路径 | Lead 复核 |
|---|---|---|---|---|---|---|
| 1 | **A-R5-ALLOC-001** | **P1** | container | `unordered_map`/`unordered_multimap`/`unordered_set`/`unordered_multiset` **拷贝赋值**在不等有状态 allocator 下跨 allocator deallocate（`hashtable.hpp:447-458` copy-and-swap 前置条件不满足） | `probe/round5/allocator/badfree.cpp` | ✅ cxx14 `umap/copy-assign badMM=5 FAIL` vs std `badMM=0 ok` |
| 2 | **A-R5-ALLOC-002** | **P1** | container | POCS=true 且 allocator 不等时成员/自由 `swap` 跨 allocator 释放（std 交换 allocator，id 1→2） | 同上 `grep POCS` | ✅ cxx14 `vector badMM=2`、`map badMM=6` vs std `badMM=0 id=2 ok` |
| 3 | **A-R5-ALLOC-003** | **P2** | container | `deque` 缺 `deque(const tag<deque>&, const allocator_type&)`（契约 #54 声称提供）；回退到 copy+alloc，等 allocator 多 2 次元素构造、move-only 不可用 | `probe/round5/allocator/deque_missing_ctor.cpp` | ✅ cxx14 `copies=2` vs std `copies=0` |
| 4 | **A-R5-TT-001** | **P1** | type_traits | `is_base_of` 对私有/保护/歧义基类**硬编译错误**（标准要求 true，契约 A28 明确 A 类；同头已有 `is_base_of_access_agnostic` 可复用） | `probe/round5/traits/repro/A1_is_base_of_access.cpp` | ✅ cxx14 `error: 'Base' is an inaccessible base of 'DPriv'`；std 输出 `1 1 1` |
| 5 | **A-R5-TT-002** | **P3** | type_traits | `is_trivially_constructible<int, 含转换运算符类>` 假阳性（std=0，cxx14=1；同 TU 内建=0） | `probe/round5/traits/repro/A2_trivially_constructible_conv.cpp` | ✅ cxx14 `=1`、内建 `=0`（std=0） |
| 6 | **A-R5-TT-003** | **P2** | type_traits | GCC 5.4 上 `is_trivially_default_constructible<含引用成员类>` 硬编译错误（契约 §9 六机含 g++5.4，未声明） | `probe/round5/traits/repro/A3_gcc5_trivially_default_ctor_refmember.cpp` | ✅ 本机 `g++-5 -std=c++98` 编译 rc=1（std C++14 值=0） |
| 7 | **A-R5-EXC-001** | **P2** | container | `list::sort(comp)` 比较器抛异常时**销毁未合并的既有元素**（数据丢失、基本保证被破坏；上游 GCC 15 已有 catch 回接修复先例，C++98 可表达） | `probe/round5/exception/a001_list_sort_data_loss.cpp` | ✅ cxx14 `after: size=24 live=24` vs std `40/40`；无泄漏 |

## 4. 非 A 重要发现

### 4.1 文档缺陷（r5-contract-drift，16 条）——全部经抽验
- `docs/cxx14兼容说明.md` 计数严重过期：文档 unit 108 / 负向 216 / include 411 / 18 模块 vs 实际 **unit 262 / 负向 238 / 模块 17**；`integration/<模块>/*_cxx14_diff_test.cpp` 布局描述不存在
- 契约 TU/TEST 计数过期：chrono（8/9 vs 实际 12/53/17）、iterator、type_traits、algorithm、smart_ptr、bitset、functional、move、variadic、tuple、atomic、cxx14
- 表格未转义 `|` 断裂/引用不可解析（atomic.md 14 处引用不存在测试名；README 18 vs 17 模块等）

### 4.2 分类存疑（5 组，可表达 + C++14 标准要求，被文档误归 C/D；待裁决，本轮不计 A）
1. `is_pod`/`is_literal_type`/`has_trivial_*`（兼容说明:114/:301、type_traits.md:161-166）
2. `is_final`（兼容说明:113；lead 实测 `__is_final` 在 `-std=c++98` 可用）
3. `atomic_init`/`ATOMIC_VAR_INIT`/`ATOMIC_FLAG_INIT`
4. `uncaught_exception`（C++98 `std::uncaught_exception` 已存在，转发即可）
5. `shared_ptr::unique()`（C++14 要求，C++17 弃用）

### 4.3 潜在边界（待 lead 裁决，未计入 A）
- **D-001（r5-exception-safety 提请复核）**：`unordered_map::rehash()` 用户哈希函数抛异常后容器桶/链不一致，随后 insert SEGV。若按 C++14 [unord.req]「hash 函数不得抛异常」为用户前提 → **D**；否则升 **P1 A 候选（容器损坏+崩溃）**。本库契约未声明该边界。

### 4.4 平台组 B-5（文档漂移，待裁决）
- `docs/cxx14兼容说明.md` §8 写「单线程退化下 timed 族不提供」，实测 `timed_mutex`/`recursive_timed_mutex` 可编译可运行（平台层注释自称「诚实降级」）→ 文档与实现不一致；建议并入文档修复包。若认定该文字不构成 B 边界，可升 P3 A 候选（仅 SINGLE 退化配置、UB 前置条件下可观察）。

## 5. Lead 复核方法与结论

- 对 7 条 A 逐条在 **v8.0.0 只读树**上独立编译/运行复现（不采信 agent 自测），全部与报告一致；对照侧 std C++14 行为如报告所述
- 各 agent 自检 `wt-r5` 零改动；未发现报告造假/复制前轮内容（本轮 A 与 Round-4 清单无重叠：说明见证据）
- 文档缺陷抽查：`unit 262 vs 108`、`负向 238 vs 216`、模块数 `17 vs 18`、`__is_final`/`uncaught_exception` 可表达性均实测确认
- 平台组 A=0，无需 A 类复核；其矩阵/边界结论按其报告采信（未逐项复跑平台矩阵）

## 6. 未覆盖与风险

- 平台组未覆盖：MSVC/Windows/macOS 真机运行（仅 MinGW 交叉/静态证据）、`-fno-exceptions` 非 error 模块运行期、SINGLE 下 future deferred/promise 同步路径、`-m32`×锁池/futex 运行组合、LTO/ASan/UBSan×平台配置、全量 CMake/CTest
- 各分区自报未覆盖：concurrency（ASan 环境受限、self-join TSan 跳过、长活锁）；exception（并发异常路径、适配器/vector<bool>、stateful allocator 配平、UBSan）；differential（bitset/atomic/memory/smart_ptr 未差分、introsort killer 未构造）；traits（common_type 5~8 元、访问控制 58 项全矩阵、clang/MSVC）；allocator（allocate 抛异常注入未跑、POCS swap 仅 vector/map 抽测）
- 本轮只读、未跑全量 cmake/gtest；性能/ABI/长稳不在范围

## 7. 结论与下一步

1. **Round-5 发现 7 条 A 类**（P1×3、P2×3、P3×1），均为 v8.0.0 上真实、可复现、C++98 可表达的缺陷；**本轮不修复**
2. 建议修复批次（v8.1.0 或独立修复轮）优先级：
   - **P1**：A-R5-ALLOC-001/002（跨 allocator 释放 UB）、A-R5-TT-001（is_base_of 硬错误）
   - **P2**：A-R5-EXC-001（list::sort 丢元素）、A-R5-TT-003（g++5.4 硬错误）、A-R5-ALLOC-003（deque tag+alloc）
   - **P3**：A-R5-TT-002（trivially_constructible 假阳性）
3. 文档缺陷 16 条 + 分类存疑 5 组 → 并入 v8.1「文档/边界登记」包；D-001 需先做标准条款定性
4. 平台组已收口（A=0；B-5 文档漂移转文档修复）；MSVC/macOS 真机仍留待六机验收
5. 第五轮报告/证据已按要求归档（`reports/r5-*.md`、`probe/round5/**`），并提交 honor `debug` 分支

## 8. 证据索引

| 内容 | 路径 |
|---|---|
| 第五轮计划 | `reports/round5-plan.md` |
| 7 份分区报告 | `reports/r5-{allocator-move,traits-sfinae,exception-safety,concurrency-stress,differential-oracle,contract-drift,platform-config}.md`（7 份全部收口） |
| 探针/证据 | `probe/round5/{allocator,traits,exception,concurrency,differential,contract}/` |
| 基准版本 | v8.0.0（`b8273e4`）；第四轮闭环 `reports/round4-final.md`、`reports/v8.0.0-FINAL-REPORT.md` |
| 上一轮 | `reports/round4-report.md`、`reports/round4-verified.md` |

> 收口：2026-12-04 17:20（硬截止）；本轮为狩猎+审查轮，未修改任何库代码。
