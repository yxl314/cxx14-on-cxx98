# 1.0.7 API 差异分类口径（A/B/C/D = 1468/1584/297/652）

> 任务：task-13「1.0.7 A 类复审整合与 bug 修复门禁」· 分支 `feat/107-a-integration`（基线 `main@e338fc92`，含 task-32/33/34 三组 A 复审 commit）。
> 输入：1.0.3 **冻结**分类 CSV（`classification/{core,runtime,meta-extensions,bitset}.csv`，本任务**未改动**，sha256 见 §7）、1.0.5 处置 `b-actions/*.csv`、A 复审逐行记录 `a-review/{core,runtime,meta-extensions}.csv`、三份组报告 `a-review/*.md`、`classification-1.0.5.md`、`docs/test-contract/`。
> 产物：本文件（1.0.7 总口径 + 14 行降 B 登记）+ `a-review/scripts/check_closure_107.py`（闭合校验，输出 `a-review/logs/closure-107.json`）+ `docs/1.0.7报告.md`。
> 计数全部由本任务从冻结 CSV + b-actions + a-review CSV 独立复算（方法见 §6）。

## 0. 结论速览

| 项 | 1.0.5（收口） | 1.0.7（本轮） | 变化 |
|---|---:|---:|---:|
| **A 语义等价** | 1482 | **1468** | **−14（A 复审降 B）** |
| **B 有可复现边界** | 1570 | **1584** | **+14** |
| **C 不可诚实模拟/不提供** | 297 | **297** | 0 |
| **D 废弃/政策不提供** | 652 | **652** | 0 |
| **合计（完整公开面差异）** | 4001 | **4001** | 0（口径不变） |
| A 复审行数 | — | **1482** | core 701 + runtime 439 + meta 342 |
| A 复审结果 | — | **pass 1454 + fixed 14 + downgraded 14** | 逐行闭合 PASS |
| A 实现（C++98 转发/已实现） | 102（65 forwarded + 37 delta） | **102（未改）** | 复审不重复实现 |
| B 处置闭合 | 1570 = keep-B 1570 | **1584 = 1.0.5 keep-B 1570 + 1.0.7 降 B 14** | 逐行闭合 |

- **口径不变**：A/B/C/D 仍是「本库 target 公开面 vs GCC 6.4 C++14 reference 公开面」的完整 4001 行差异分类；1.0.7 只把 14 条经复审**不能等价**的原 A 行依法降 B，其余 1468 条 A 行经逐行复审继续成立，C/D 未动、1.0.3 冻结 CSV 未动。
- **不冒充 A**：14 行降 B 均有可复现边界/编译矩阵证据（§3），未把近似项继续标 A；同时 14 行 `fixed` 是发现真实实现 bug 后**修复到等价**再保留 A，不是降级（§4）。
- **与 lead 预计一致**：预计 1.0.7 = 1468/1584/297/652=4001；实际 CSV 复算结果相同，无需修正。

---

## 1. 口径定义（沿用 1.0.3/1.0.5，未改）

| 类 | 定义 | 1.0.7 动作 |
|---|---|---|
| **A** | 语义等价（含已提供、纯表示/拼写/抽取差异、1.0.4 缺面已实现） | 逐行复审：`pass` 保留 A；`fixed` 修复后仍 A；无法等价 → **降 B** |
| **B** | 有可复现边界的近似（C++98 语言/宿主平台/实现载体限制） | 1.0.7 新增 14 行（§3）；其余沿用 1.0.5 keep-B |
| **C** | C++98 不可诚实模拟、显式不提供 | 1.0.7 不改 |
| **D** | 废弃/C++17+/SD-6 宏/内部名/扩展政策、不提供 | 1.0.7 不改 |

> 关键语义（不变）：A 允许「表示差异」（哈希具体数值、noexcept 未表达按项目文档化异常保证、命名空间前缀拼写、载体 typedef），要求**可观察语义/签名约束等价**；B 要求边界可复现（测试/负向/探针/编译矩阵）并在契约登记；两者不得互相冒充。

## 2. A 类复审结果（1482 行逐行闭合）

### 2.1 分组统计（以 `a-review/*.csv` 实际 CSV 为准）

| 分组 | A 行（1.0.5 口径） | pass | fixed（修复后 A） | downgraded（降 B） | 复审后 A | 复审后 B |
|---|---:|---:|---:|---:|---:|---:|
| core（algorithm/container/iterator/memory/tuple/utility/cstddef/cstdint/typeindex） | 701 | 697 | 4 | 0 | **701** | 0 |
| runtime（atomic/chrono/concurrency/error/smart_ptr） | 439 | 419 | 6 | 14 | **425** | **14** |
| meta-extensions（type_traits/functional/bitset/move） | 342 | 338 | 4 | 0 | **342** | 0 |
| **合计** | **1482** | **1454** | **14** | **14** | **1468** | **14** |

- A 行全集构成：1.0.3 冻结 A **1472** + 1.0.5 upgrade-A **10**（core 5、runtime 1、meta/bitset 4）= **1482**；与 `classification-1.0.5.md` 口径一致。
- 1482/1482 行均有非空 `review_result`/`action`/`evidence`；`review_result ∈ {pass, fixed, downgrade-b}`，无未审行、无未知分类、无重复/遗漏映射（`check_closure_107.py` RESULT: PASS）。

### 2.2 复审后分模块 A/B

| 分组 | 模块 × A/B | 小计 A/B |
|---|---|---:|
| core | algorithm 116/0、container 264/0、iterator 72/0、memory 100/0、tuple 28/0、utility 21/0、cstddef 6/0、cstdint 85/0、typeindex 9/0 | 701/0 |
| runtime | atomic 106/0、chrono 83/1、concurrency 101/13、error 91/0、smart_ptr 44/0 | 425/14 |
| meta | functional 200/0、type_traits 123/0、bitset 16/0、move 3/0 | 342/0 |
| **合计** | — | **1468/14** |

## 3. 降 B 14 行登记（不得继续标 A）

> 全部位于 runtime 组 concurrency 13 + chrono 1；`a-review/runtime.csv` 的 `class=B`、`prior_class=A`；逐行理由/证据见 `a-review/runtime.md` §4。

| # | runtime.csv 行 | module | 1.0.5 定位（qualname / kind） | 降 B 理由（可复现边界） |
|---:|---:|---|---|---|
| 1 | 249 | concurrency | `std::future::future`（reference_only/constructor） | std `future(const future&) = delete`；本库为公开 auto_ptr 风格转移构造（C++98 return-by-value 需要），`future<int> b(a)` 可编译并转移状态 → 非等价 |
| 2 | 252 | concurrency | `std::future::future<T&>`（reference_only/constructor） | 同上（`future<int&>` 形态） |
| 3 | 1065 | concurrency | `std::future::future<_Res>`（signature_mismatch/constructor） | 同上（三种 future 形态编译矩阵：cxx14=OK / std=FAIL） |
| 4 | 311 | concurrency | `std::future::operator=`（reference_only/member_function） | std 拷贝赋值 deleted；本库公开转移赋值（`future.hpp`），编译矩阵 cxx14=OK / std=FAIL |
| 5 | 312 | concurrency | `std::future::operator=`（第二形态） | 同上 |
| 6 | 1103 | concurrency | `std::future::operator=`（signature_mismatch/member_function） | 同上 |
| 7 | 294 | concurrency | `std::packaged_task::packaged_task`（reference_only/function_template） | allocator-extended **移动构造** reference 形参为 `&&`；C++98 以 `const tag<...>&` 载体承载，源级需 `cxx14::move`、异常规范不同 → 非等价 |
| 8 | 298 | concurrency | `std::promise::promise`（reference_only/function_template） | 同上（promise allocator-extended 移动构造） |
| 9 | 300 | concurrency | `std::promise::promise<_Res>`（reference_only/function_template） | 同上 |
| 10 | 302 | concurrency | `std::promise::promise<T&>`（reference_only/function_template） | 同上 |
| 11 | 1061 | concurrency | `std::packaged_task<R(Args...)>`（signature_mismatch/class_partial_specialization） | reference 无界变参类模板；本库 C++98 展开为 0~8 元 9 个特化（arity 上限 8），arity 131 行 B 家族；负向 `neg_packaged_task_nine_signature_args.cpp` 锁定 |
| 12 | 888 | concurrency | `cxx14::future::swap`（target_only/member_function） | C++14 `[futures.unique_future]` **不存在** `future::swap`（GCC 6.4 与 libstdc++ 15 均无公开成员）；本库公开 swap 为非标准扩展，extra-audit 原「reference 漏采」判定有误 → 按扩展保留 B |
| 13 | 897 | concurrency | `cxx14::shared_future::swap`（target_only/member_function） | 同上（`[futures.shared_future]` 无 swap；`std::shared_future` 无 swap 编译实测失败） |
| 14 | 1025 | chrono | `std::chrono::duration::duration<_Rep,_Period>`（signature_mismatch/constructor） | std `duration() = default`（`rep` 不初始化，读取未定义）；本库 `duration() : __r()` 零初始化，属**更确定但非等价**的行为；契约 chrono.md #11 早已登记 B |

降 B 后口径：runtime A 439→425、B +14；全仓 A 1482→**1468**、B 1570→**1584**，C 297 / D 652 不变，合计 4001 不变。
> 分类表 `classification/runtime.csv` 为 1.0.3 冻结口径，本任务**未改动**；14 行降 B 以 `a-review/runtime.csv` 为准登记，建议 1.0.8 按本表同步分类表/b-actions 并更正 extra-audit 的 `future::swap`/`shared_future::swap`「标准成员」判定。

## 4. bug 修复清单（14 行 fixed，修复后保留 A）

| # | 缺陷 | 影响 A 行 | 修复 | 证据 |
|---:|---|---|---|---|
| 1 | BUG-107-CORE-01：`get<T>(pair&)`/`get<T>(const pair&)` 按类型取元素缺面（C++14 [pair.astuple]/4-7） | core 4 行（classification/core.csv 1598/1599/1600/1610） | `include/cxx14/utility/utility.hpp` +32 行补 4 个重载（C++98 用 `__pair_lref/__pair_param` 折叠引用元素；`T` 重复时二义与 std 同） | `tests/unit/utility/get_test.cpp`、`tests/negative/utility/get_type_ambiguous_pair.cpp`、utility 契约 #41 |
| 2 | BUG-CONCURRENCY-003：`promise<T>/<T&>/<void>` 只封印拷贝构造未封印拷贝赋值 → `a=b` 可编译（隐式公开拷贝赋值浅拷贝共享状态） | runtime 3 行（325/1193/1194） | `include/cxx14/concurrency/future.hpp` 三形态补 `operator=(const promise&)` private 未定义 | `tests/negative/concurrency/neg_promise_copy_assign.cpp` |
| 3 | BUG-CONCURRENCY-004：`packaged_task<R(Args...)>` 0~8 元九特化同缺陷 | runtime 1 行（1191） | 九特化补 private 未定义拷贝赋值 | `neg_packaged_task_copy_assign.cpp` |
| 4 | BUG-CONCURRENCY-005：`unique_lock<Mutex>` 同缺陷（浅拷贝 `_M_device/_M_owns`） | runtime 1 行（1112） | `include/cxx14/concurrency/mutex.hpp` +2 | `neg_unique_lock_copy_assign.cpp` |
| 5 | BUG-CONCURRENCY-006：`shared_lock<Mutex>` 同缺陷 | runtime 1 行（1109） | `include/cxx14/concurrency/shared_mutex.hpp` +2 | `neg_shared_lock_copy_assign.cpp` |
| 6 | BUG-A-META-01：`logical_and/logical_or/logical_not` 主模板缺 `= void` 默认实参（C++14 [logical.operations]） | meta 3 行（source_row 17/18/19） | `include/cxx14/detail/container/functional.hpp` 三主模板补 `= void`（空实参选择既有 `<void>` 透明特化） | `tests/unit/functional/function_objects_test.cpp`、`tests/cxx14/functional/functional_cxx14_a_review_test.cpp` |
| 7 | BUG-A-META-02：`std::hash` 主模板可调用面过宽（对任意可 `static_cast<size_t>` 的类可调用，GCC 6.4 `__hash_enum` 对非枚举 SFINAE 毒化） | meta 1 行（source_row 15） | `include/cxx14/detail/container/functional_hash.hpp` 主模板按 `is_enum||is_integral` 门控 `operator()` | `tests/unit/functional/function_hash_test.cpp`、`tests/negative/error/neg_hash_error_code.cpp`（诊断期望更新为 `no match for call`） |

- 合计 7 类缺陷 / 14 条 A 行 `fixed`：core 4 + runtime 6 + meta 4。
- 修复范围仅 6 个公开/detail 头（`git diff 42e4c40e..e338fc92 -- include`：future.hpp +36、mutex.hpp +2、shared_mutex.hpp +2、functional.hpp 12±、functional_hash.hpp 48±、utility.hpp +32；合计 +124/−8），**未改 1.0.4/1.0.5 已实现的 A 语义**（只新增重载/封印/门控）。

## 5. C++98 forwarded 不复实现（A 实现 102 未改）

- 1.0.4 的 A 实现 **102 = 65 行 C++98 inherited/forwarding（error 模块 std 异常层级/辅助名，`using` 转发、不重复实现）+ 37 行 C++14 delta（container 23 allocator-extended、concurrency 12 allocator-aware、functional `bit_not` 2）**；1.0.5/1.0.6/1.0.7 均未改变该结构。
- 1.0.7 复审对 error 模块 **91 条 A 行全部 pass**（`a-review/runtime.csv`）：只核对转发与实体同一性，未重复实现；`git diff 42e4c40e..e338fc92 -- include/cxx14/error` **为空**（1.0.7 三个复审 commit 未触碰 error 公开头，仅更新契约/证据）。
- 1.0.7 的代码改动全部是「复审发现的 A 面 bug 修复」（§4），不是新增 A 实现；A 实现行数仍为 102。

## 6. 闭合校验（1482/1482，RESULT: PASS）

| 检查 | 结果 |
|---|---|
| 期望 A 行 | 1.0.3 冻结 A 1472（core 696 + runtime 438 + meta 326 + bitset 12）+ 1.0.5 upgrade-A 10 = **1482** |
| a-review 行数 | 1482（core 701 + runtime 439 + meta 342），逐行有 `review_result/action/evidence` |
| 行级映射 | core 按 `(module,qualname)` 多重集（与冻结 A 行 + upgrade-A 5 行一致）；runtime 按 `row_id`（数据行号）唯一映射，含 upgrade 行 1126；meta 按 `source_file+source_row` 唯一映射（含 bitset upgrade 1/16/17/18） |
| 重复/遗漏/未分类 | 0 / 0 / 0；`review_result` 归一化后仅 `pass/fixed/downgrade-b` 三值 |
| 自洽性 | `pass`+`fixed` → A；`downgrade-b` → B 且 `prior_class=A`（冻结 class 为 A）；14 行降 B 均在 `a-review/runtime.md` §4 登记 |
| 汇总 | 1482 = 1454 + 14 + 14；A 1468 + B 1584 + C 297 + D 652 = **4001** |

复现：

```bash
python3 docs/API分析/api-surface/a-review/scripts/check_closure_107.py \
  --json docs/API分析/api-surface/a-review/logs/closure-107.json
# 输出：RESULT: PASS
```

## 7. 与历史口径的关系（保留历史，不覆写）

- **不覆写 1.0.3/1.0.5**：`classification/{core,runtime,meta-extensions,bitset}.csv` 为 1.0.3 冻结件，本任务**未改**；sha256[:16] 与 `classification-1.0.5.md` §1.3 记录一致：

| 文件 | sha256[:16]（1.0.7 复核） |
|---|---|
| `classification/core.csv` | `e48b51cfe6852df5` |
| `classification/runtime.csv` | `de507e789eba75f5` |
| `classification/meta-extensions.csv` | `2d2bd3e799fc1f69` |
| `classification/bitset.csv` | `58b6bbfcb9cde206` |

- 1.0.3 完整历史仍以 `classification-summary.md`（正文）+ 四份冻结 CSV 为准（A/B/C/D = 1472/1580/297/652）；1.0.5 处置口径仍以 `classification-1.0.5.md` 为准（A/B/C/D = 1482/1570/297/652）；1.0.6 逐模块对照表（`docs/API分析/api-comparison/`）的数字保持其发布时口径。
- **1.0.7 口径**（本文件）：A/B/C/D = **1468/1584/297/652 = 4001**；可追溯链：冻结行 → 1.0.5 upgrade-A（`b-actions/*.csv`）→ 1.0.7 复审 `review_result`（`a-review/*.csv`）→ 本文件统计。
- 未创建/移动/重写任何版本 tag；1.0.3 冻结 CSV、1.0.5 口径文档正文均保留。
