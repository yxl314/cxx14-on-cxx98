# 1.0.8 API 差异分类口径（A/B/C/D = 1471/1581/297/652）

> 任务：task-14「1.0.8 B 类边界处理与收口 + 三机验证」· 分支 `feat/108-b-integration`（基线 `main@8cdcb3c3`，已含 task-35/36/37 三组 B 收口 commit `39da814c` / `c8dea14a` / `8cdcb3c3`）。
> 输入：1.0.3 **冻结**分类 CSV（`classification/{core,runtime,meta-extensions,bitset}.csv`，本任务**未改动**，sha256 见 §7）、1.0.5 处置 `b-actions/*.csv`、1.0.7 复审 `a-review/*.csv` + `classification-1.0.7.md`、1.0.8 B 收口 `b-review/*.csv` + 三份组报告、`docs/test-contract/`、`include/`、`tests/`、`third_party/gcc-6.4/`、`main` 已含的 1.0.8 修复。
> 产物：本文件（1.0.8 总口径 + 3 行升级 A 登记 + 35 行 fix 登记 + B 收口闭合表）+ `docs/1.0.8报告.md`。逐行明细分别在 `b-review/{core,runtime,meta-extensions}.csv`（组报告 `*.md` 为 task-35/36/37 产物，本任务校验后引用）。
> 计数全部由本任务从冻结 CSV + `b-actions` + `a-review` + `b-review` CSV **独立复算**（方法见 §5），不抄组报告结论。

## 0. 结论速览

| 项 | 1.0.7（上版） | 1.0.8（本轮） | 变化 |
|---|---:|---:|---:|
| **A 语义等价** | 1468 | **1471** | **+3**（B 复核升级 A：`future` 拷贝赋值 3 行） |
| **B 有可复现边界** | 1584 | **1581** | **−3** |
| **C 不可诚实模拟/不提供** | 297 | **297** | 0 |
| **D 废弃/政策不提供** | 652 | **652** | 0 |
| **合计（完整公开面差异）** | 4001 | **4001** | 0（口径不变） |
| B 收口行数 | — | **1584**（core 847 + runtime 516 + meta 221） | 逐行闭合 |
| B 处置 | — | **keep 1546 / fix 35 / upgrade-A 3** | 1584 = 1546 + 35 + 3 |
| B 类 bug | — | **5 类 / fix 35 行**（另有 1 类升级 A） | §4 |
| 三机验证 | 待办 | **待办**（本任务只做单机整合；ubuntu26/win11/macarm 由 lead 安排） | 不视为本报告 PASS 项 |

- **口径不变**：A/B/C/D 仍是「本库 target 公开面 vs GCC 6.4 C++14 reference 公开面」的完整 4001 行差异分类。1.0.8 只把 3 条经 B 复核**修复到与 std `= delete` 编译期等价**的 `future` 拷贝赋值行升 A；其余 1581 行继续保留 B，C/D 未动，1.0.3 冻结 CSV 未动。
- **预期与实际一致**：lead 预计 1.0.8 = **A1471/B1581/C297/D652=4001**；本任务从 CSV/处置记录独立复算结果**相同**（§5），无需按实际修正。
- **不冒充 A**：3 行升级有编译期拒绝等价证据（负向用例 + 4 个既有 TU 适配），35 行 `fix` 分类**仍为 B**（修的是实现/平台缺陷，边界未消除）；C++98 已有/转发项不重复实现。

---

## 1. 口径定义（沿用 1.0.3/1.0.5/1.0.7，未改）

| 类 | 定义 | 1.0.8 动作 |
|---|---|---|
| **A** | 语义等价（含已提供、纯表示/拼写/抽取差异、1.0.4 缺面已实现） | B 复核确认**可消除边界**且与 std 可观察语义/签名约束等价 → 升级 A（本轮 3 行）；其余不动 |
| **B** | 有可复现边界的近似（C++98 语言/宿主平台/实现载体限制） | 逐行复核：边界可复现 → keep；真实实现缺陷 → fix（仍 B）；可诚实升级 → upgrade-A |
| **C** | C++98 不可诚实模拟、显式不提供 | 1.0.8 不改 |
| **D** | 废弃/C++17+/SD-6 宏/内部名/扩展政策、不提供 | 1.0.8 不改 |

> 关键语义（不变）：A 允许「表示差异」（哈希具体数值、noexcept 未表达按项目文档化异常保证、命名空间前缀拼写、载体 typedef），要求**可观察语义/签名约束等价**；B 要求边界可复现（测试/负向/探针/编译矩阵）并在契约登记；两者不得互相冒充。`fix` 不是分类变化：修好缺陷后若边界仍在，仍记 B。

---

## 2. B 类收口（1584 行逐行闭合）

### 2.1 B 全集与来源（可追溯链）

| 来源 | 行数 | 说明 |
|---|---:|---|
| 1.0.3 冻结 B | 1580 | `classification/*.csv`（core 852 / runtime 503 / meta 219 / bitset 6） |
| 1.0.5 upgrade-A | −10 | core 5 / runtime 1 / meta+bitset 4（`classification-1.0.5.md`） |
| 1.0.7 A 复审降 B | +14 | runtime concurrency 13 + chrono 1（`classification-1.0.7.md` §3） |
| **1.0.7 口径 B（= 本轮输入）** | **1584** | 按下表拆到三组 |
| 本轮按组拆分 | 1584 | core **847**（852−5）/ runtime **516**（503−1+14）/ meta **221**（219+6−4） |

- 三组逐行处置文件：`b-review/core.csv`（847 行）、`b-review/runtime.csv`（516 行）、`b-review/meta-extensions.csv`（221 行，含 1.0.5 upgrade-A 4 行已从 B 面剔除）。
- 每组均带 `row_id/core_csv_row/source_row` 回溯到 1.0.3 冻结分类 CSV，无新建行、无遗漏、无重复（§6 闭合校验 PASS）。

### 2.2 模块 × 处置（以 `b-review/*.csv` 实算）

| 分组 | 模块 | B 行 | keep | fix | upgrade-A | 处置后 |
|---|---|---:|---:|---:|---:|---|
| core | algorithm | 5 | 5 | 0 | 0 | B 5 |
| core | container | 631 | 615 | **16** | 0 | B 631 |
| core | iterator | 3 | 3 | 0 | 0 | B 3 |
| core | memory | 1 | 1 | 0 | 0 | B 1 |
| core | tuple | 193 | 193 | 0 | 0 | B 193 |
| core | utility | 14 | 14 | 0 | 0 | B 14 |
| **core 小计** | — | **847** | **831** | **16** | **0** | **B 847** |
| runtime | atomic | 98 | 98 | 0 | 0 | B 98 |
| runtime | chrono | 15 | 15 | 0 | 0 | B 15 |
| runtime | concurrency | 246 | 240 | **3** | **3** | B 243 / A 3 |
| runtime | error | 86 | 86 | 0 | 0 | B 86 |
| runtime | smart_ptr | 71 | 71 | 0 | 0 | B 71 |
| **runtime 小计** | — | **516** | **510** | **3** | **3** | **B 513 / A 3** |
| meta | functional | 130 | 121 | **9** | 0 | B 130 |
| meta | type_traits | 77 | 70 | **7** | 0 | B 77 |
| meta | move | 12 | 12 | 0 | 0 | B 12 |
| meta | bitset | 2 | 2 | 0 | 0 | B 2 |
| **meta 小计** | — | **221** | **205** | **16** | **0** | **B 221** |
| **合计** | — | **1584** | **1546** | **35** | **3** | **B 1581 / A +3** |

> `cstddef`/`cstdint`/`typeindex`/`variadic`/`version`/`detail` 在 1.0.3 分类中无 B 行（前 3 个全 A，后 3 个扩展模块全 D），不在 1584 内。

### 2.3 边界族（按 CSV `module×group/family/boundary_group` 实算）

| 分组 | 边界族数 | 说明 |
|---|---:|---|
| core | 23 | 详见 `b-review/core.md` §3（emplace 499 行/透明比较 36/元组 arity 族…） |
| runtime | 23 | 1.0.5 既有 19 族 + 1.0.7 降 B 新增 4 族（future copy-ctor/copy-assign、ext-swap、duration-default-ctor） |
| meta | 58 | functional 10 / type_traits 37 / move 9 / bitset 2 |
| **合计** | **104** | 与 `b-review/*.csv` 的 `group/family/boundary_group` 列一一对应 |

> **整合更正（组内笔误，不影响计数）**：`b-review/meta-extensions.md` §2.2 记 move 为 8 个边界组，按 CSV 实算为 **9 组**（`move(T(&)[N])` 数组四 cv 形态 + exchange 两入口 + fwd + 两个 move 左值形态 + move_if_noexcept，4+2+1+1+1=9）；221 行/57→58 组不影响任何 A/B 计数，以 CSV 为准。

### 2.4 每行必须可复现的边界证据（本轮统一要求）

1. **边界声明**：`boundary`（core `reason`）+ `cxx98_limit`/`platform_limit`（runtime）或 `boundary_group`（meta）写清语言/载体/平台限制；
2. **测试/契约锚点**：`docs/test-contract/<stem>.md #N` + `tests/unit|negative/<...>.cpp:TEST(Suite,Name)`，逐行校验文件/行/TEST 真实存在（`stale_test_rows=0`、`bad_anchor_rows=0`）；
3. **探针/负向**：core 25 key 正向探针 + 12 条编译失败负向 + C++14 严格档消费方；runtime 双编译对拍（cxx14 vs std）+ std 负向；meta 跨标准档差分（LP64 与 `-m32`）+ 376 例构造/赋值矩阵；
4. **fix/upgrade 额外证据**：`change_ref` 非空、实现位置、回归 TU、契约发文（§3/§4）。

---

## 3. 升级 A（3 行，全部 runtime/concurrency）

> 判定依据：修复后**编译期拒绝**与 std `= delete` 等价（可观察行为=「拷贝赋值不可编译」），不存在残留 C++98 载体/拼写边界。

| # | `b-review/runtime.csv` row | 模块 | 1.0.5/1.0.7 定位 | 1.0.7 | 1.0.8 | 理由与证据 |
|---:|---:|---|---|---|---|---|
| 1 | 311 | concurrency | `std::future::operator=`（reference_only/member_function） | B | **A** | **BUG-108-RUNTIME-01**：原公开「转移赋值」使 `a = b` 可编译（与 std deleted 不符）→ 拷贝赋值改 private 未定义声明封印，编译期拒绝 = `= delete` 等价；类型内转移改用 tag 赋值 `f = cxx14::move(g)`。证据：`tests/negative/concurrency/neg_future_copy_assign.cpp` + `unit/concurrency/future_test.cpp:TEST(Future, CopyTransfersStateForCxx98Return)`；契约 concurrency #15 |
| 2 | 312 | concurrency | `std::future::operator=`（第二形态） | B | **A** | 同上（`future` 形态 2） |
| 3 | 1103 | concurrency | `std::future::operator=`（signature_mismatch/member_function） | B | **A** | 同上（`future<_Res>` 形态 3） |

- 升级行在 `b-review/runtime.csv` 中 `disposition=upgrade-a`、`final_class=A`，`change_ref` 指向 `include/cxx14/concurrency/future.hpp`（+3 行净）。
- 对照保留 B 的同组行：**拷贝构造**（row 249/252/1065）因 C++98 return-by-value 需要公开转移构造（private 会硬错），保留 B；tag 移动构造/赋值（row 313/314/1104 等）因 `T&&` 载体/拼写差异保留 B。

---

## 4. B 类 bug 修复（5 类 / 35 行 fix；fix 后分类仍 B）

| # | BUG | 分组 | fix 行 | 缺陷 → 修复 | 证据 |
|---:|---|---|---:|---|---|
| 1 | **BUG-108-B-CORE-01** | core | 16（container tag 赋值入口：row 221-230、369、374、399、1107-1109） | `new_allocator`/`__allocator_base`/`allocator` 有用户拷贝构造但无同型拷贝赋值 → GCC 9+ `-Werror=deprecated-copy` 下 C++14 严格档消费方 tag 移动赋值路径（`__do_alloc_on_move`）编译失败。修复：三分配器补同型拷贝赋值（无状态，语义=逐成员），仅 `detail/` 支撑层，公开面不变 | `include/cxx14/detail/container/allocator.hpp` +25；`tests/unit/container/allocator_copy_assign_test.cpp`（C++98 回归）；`b-review/probes/consumer_cxx14_strict.cpp`（修前 5 处 FAIL → 修后 PASS）；契约 container §10 |
| 2 | **BUG-108-RUNTIME-01** | runtime | 3（升级 A，见 §3） | `future` 公开转移拷贝赋值与 std `= delete` 不符 → 改 private 未定义声明封印（同 promise/packaged_task/unique_lock A 先例） | `include/cxx14/concurrency/future.hpp`；`tests/negative/concurrency/neg_future_copy_assign.cpp`；4 个既有 TU 转移写法适配 |
| 3 | **BUG-108-RUNTIME-02** | runtime | 3（promise row 260/261/262） | `promise<T>/<T&>/<void>` 纯 tag 移动构造缺 `throw()`（std 为 `noexcept`）→ 三处补 `throw()`（allocator-extended tag 构造在 std 本就无 noexcept，保持无规格）；边界收窄、tag 载体/拼写差异仍在 → 保留 B | `future.hpp`；`unit/concurrency/promise_test.cpp`；契约 concurrency #17/§11 |
| 4 | **BUG-108-META-01** | meta | 9（functional row 482-488、528、936） | 无 `result_type` 的类可调用体经 `cxx14::invoke`/`reference_wrapper::operator()` 调用时硬错误（模板体 `return __f(...)` 落在 void 返回函数；`invoke.hpp` 18 个非成员指针重载）。修复：新增 `_Invoke_weak_return<bool,_Res>` 分派（非 void 返回原值、void 只调用丢弃结果），18 个重载统一改走分派；refwrap 0~8 元全档恢复 | `include/cxx14/functional/invoke.hpp` +163；`unit/functional/invoke_test.cpp`、`reference_wrapper_test.cpp`、`tests/cxx14/.../functional_cxx14_a_review_test.cpp`；契约 functional #13/#17/#28/#29/§7-5 |
| 5 | **BUG-108-META-02** | meta | 7（type_traits：`aligned_union` B32 2 行 + `alignment_of` B33 5 行） | i386（`-m32`）下抽象类不能作数据成员 → `CXX14_ALIGNOF` ABI 探针实例化硬错误（`alignment_of<Abstract>`/`aligned_union<...,Abstract>` 编译失败）。修复：平台层新增 `CXX14_ALIGNOF_DIRECT`，`alignment_of` 对「类且抽象」走直接 `__alignof__`（=ABI 对齐），其余保持探针；`union_align_of` 复用同一分派 | `include/cxx14/detail/platform/compiler/attributes.hpp` +13、`include/cxx14/type_traits/type_traits.hpp` +38；`unit/type_traits/aligned_test.cpp:TEST(TypeTraitsAligned, AlignmentOfAbstractClass)`（`-m32` 回归锁）；契约 type_traits B32/B33 |

### 4.1 只登记不修（保持 B，不冒充 A）

- **`bind` 弱结果类型**（meta，27 行 bind 边界组）：C++98 无 `decltype`，`bind` 的结果类型不可表达 → 无 `result_type` 的非 void 类可调用体不能直接 `bind`（诚实编译失败，不静默返回错误值）；用 `bind<R>` 或补 `result_type`。补登记到 functional.md #28/#29/§7-5，保持 B。
- **`duration` 默认构造**（runtime row 1025）：1.0.7 曾建议「删除零初始化升 A」，1.0.8 复核发现会产生反向不等价（`duration<int> d;` 默认初始化在 std 下不写值，本库零初始化；`d{}`/`d()` 值初始化两者一致），且 C++98 下删除零初始化/`= default` 均不可行 → 保留 B（契约 chrono #11 补双侧语义）。
- **`future::swap`/`shared_future::swap`**（runtime row 888/897）：非标准扩展（GCC 6.4/libstdc++ 15 均无公开成员 swap；本机 `std::future<int> a,b; a.swap(b);` 编译失败）→ 保留 B。1.0.3 `extra-audit.md` 原「标准成员（libc++ 明确声明）」判定有误，本轮在 `extra-audit.md` §4.5 表后追加 **1.0.8 更正**注释（不改原表原文、保留 1.0.3 历史结论可追溯）。

### 4.2 文档/门禁卫生（无分类行变化）

| 项 | 处理 |
|---|---|
| `docs/test-contract/concurrency.coverage-exceptions` | `future.hpp` 行插入导致 116 条锚点漂移 → `b-review/scripts/remap_coverage_anchors.py` 以 difflib equal 块重映射并逐条复核 sha 不变；删除 1 条失效锚点（被删函数签名行）；清理 1 条历史重复登记；文件头计数 188 → 200（清 1.0.7 遗留） |
| `docs/API分析/api-inventory-report.md` | runtime 修复使 `future::operator=` 公开面收缩 → 按 `tools/api_inventory.py + api_diff.py --report` 刷新（diff 仅 1 行），`api_inventory_guard --check-report` PASS |
| `docs/test-contract/{algorithm,container-sequences,container-associative,iterator,memory,tuple,utility,atomic,chrono,concurrency,error,smart_ptr,functional,type_traits,move,bitset}.md` | 各追加 1.0.8 B 收口节（组/行数/边界/证据/负向锚点） |
| `extra-audit.md` | 追加 `future::swap`/`shared_future::swap` 判定更正（§4.1） |

---

## 5. 全局计数复算（独立复算，以 CSV 实算为准）

### 5.1 四步可追溯链

| 步骤 | 来源 | A | B | C | D | 合计 |
|---|---|---:|---:|---:|---:|---:|
| ① 1.0.3 冻结 | `classification/{core,runtime,meta-extensions,bitset}.csv` | 1472 | 1580 | 297 | 652 | 4001 |
| ② 1.0.5 upgrade-A | `b-actions/*.csv`（core 5 / runtime 1 / meta+bitset 4） | 1482 | 1570 | 297 | 652 | 4001 |
| ③ 1.0.7 降 B | `a-review/runtime.csv` DOWNGRADE-B 14 行 | 1468 | 1584 | 297 | 652 | 4001 |
| ④ 1.0.8 B 收口 upgrade-A | `b-review/runtime.csv` upgrade-a 3 行 | **1471** | **1581** | 297 | 652 | **4001** |

分模块冻结计数（①，与 1.0.3 口径一致）：core A696/B852/C98/D79（1725）；runtime A438/B503/C134/D127（1202）；meta A326/B219/C65/D446（1056）；bitset A12/B6（18）。

### 5.2 本轮独立复算（不抄组报告）

```text
① 冻结 CSV 行数与分类: core 1725 {A696,B852,C98,D79}; runtime 1202 {A438,B503,C134,D127};
   meta 1056 {A326,B219,C65,D446}; bitset 18 {A12,B6}
   → A1472 / B1580 / C297 / D652 = 4001
② b-actions: core upgrade-A 5; runtime 升级 A 1; meta 升级 A 4 → upgrade 10
   → 1.0.5: A1482 / B1570 = 4001
③ a-review/runtime.csv: class B 14（review_result DOWNGRADE-B）
   → 1.0.7: A1468 / B1584 = 4001
④ b-review: core 847 全 B（keep831/fix16）; runtime final B513/A3（keep-b510/fix-b3/upgrade-a3）;
   meta 221 全 B（keep205/fix16）
   → B 收口面 847+516+221 = 1584; 升级 A 3
   → 1.0.8: A 1468+3 = 1471; B 1584−3 = 1581; C297 / D652
   → 1471+1581+297+652 = 4001  ✔（与 lead 预期 A1471/B1581/C297/D652=4001 一致）
```

### 5.3 B 处置闭合

```text
1584 = keep 1546（core 831 + runtime 510 + meta 205）
     + fix  35（core 16 + runtime 3 + meta 16）
     + upgrade-A 3（runtime 3）
     = 1546 + 35 + 3 = 1584  ✔
无未分类/未知处置/重复行；upgrade 与 fix 互斥；每行 disposition 非空。
```

---

## 6. 闭合校验（RESULT: PASS）

| 校验 | 命令 | 结果 |
|---|---|---|
| meta 组闭合 | `python3 docs/API分析/api-surface/b-review/scripts/check_closure_108_meta.py --repo .` | **RESULT: PASS**（冻结 B 225 = b-actions 225 = b-review 221+4 升级；221 = keep205+fix16+upgrade0；1.0.7 全局 B 复算 1584） |
| runtime 组闭合 | `python3 docs/API分析/api-surface/b-review/scripts/gen_runtime_review.py --check` | **RESULT: PASS**（516 = keep-b510+fix-b3+upgrade-a3；final B513/A3；row_id 唯一） |
| core 组闭合 + 探针 | `python3 docs/API分析/api-surface/b-review/scripts/review_b_core.py` | **RESULT: PASS**（847 行闭合；正向探针 25/25 PASS；负向 12 条编译失败锁定；C++14 严格档消费方 PASS；`stale_test_rows=0`、`bad_anchor_rows=0`）；且脚本重生成 `core.csv/core.md` 后 `git status` 为空（确定性可复现） |
| 全局复算 | 本文件 §5（冻结 CSV + b-actions + a-review + b-review 逐行计数） | **1.0.8 = A1471/B1581/C297/D652=4001**；B 收口面 1584 = 847+516+221 |
| 冻结件完整性 | `sha256sum classification/*.csv` | 与 1.0.5/1.0.7 记录一致（§7），三组 B 收口 commit 未改动冻结 CSV |

---

## 7. 与历史口径的关系（保留历史，不覆写；不改冻结 CSV）

- **1.0.3**：以 `classification-summary.md`（正文）+ 四份冻结 CSV 为准（A/B/C/D = **1472/1580/297/652 = 4001**）。
- **1.0.5**：以 `classification-1.0.5.md` 为准（A/B/C/D = **1482/1570/297/652**，10 行 upgrade-A）。
- **1.0.6**：逐模块对照表（`docs/API分析/api-comparison/`）保持其发布时口径（1.0.5 数字）。
- **1.0.7**：以 `classification-1.0.7.md` 为准（A/B/C/D = **1468/1584/297/652**，14 行降 B）。
- **1.0.8**（本文件）：A/B/C/D = **1471/1581/297/652 = 4001**；可追溯链：冻结行 → 1.0.5 upgrade-A（`b-actions`）→ 1.0.7 降 B（`a-review/runtime.csv`）→ 1.0.8 B 收口升级 A（`b-review/runtime.csv`）→ 本文件统计。

**冻结 CSV 未改动**（sha256[:16]，1.0.8 复核）：

| 文件 | sha256[:16] |
|---|---|
| `classification/core.csv` | `e48b51cfe6852df5` |
| `classification/runtime.csv` | `de507e789eba75f5` |
| `classification/meta-extensions.csv` | `2d2bd3e799fc1f69` |
| `classification/bitset.csv` | `58b6bbfcb9cde206` |

**关于 1.0.7 §3 遗留建议的处理**：1.0.7 文档建议「1.0.8 按本表同步分类表/b-actions 的 14 行 A→B」。本任务按用户/lead 指令 **保留 1.0.3 冻结 CSV 与 1.0.5 b-actions 为历史只读件**，不把 1.0.7 降 B 写回冻结件；1.0.7/1.0.8 的降级/升级谱系统一由 `a-review/runtime.csv`、`b-review/runtime.csv` 与本文件承载，分类表冻结语义不变。若后续版本要求冻结表反映最终口径，需单独立项（不在 1.0.8 范围）。

---

## 8. 复现命令

```bash
# 1) 三组 B 闭合校验（期望 RESULT: PASS）
python3 docs/API分析/api-surface/b-review/scripts/check_closure_108_meta.py --repo .
python3 docs/API分析/api-surface/b-review/scripts/gen_runtime_review.py --check
python3 docs/API分析/api-surface/b-review/scripts/review_b_core.py

# 2) 全局计数独立复算（输入均为只读 CSV）
#    classification/*.csv + b-actions/*.csv + a-review/*.csv + b-review/*.csv
#    期望：A1471 / B1581 / C297 / D652 = 4001；B 收口面 847+516+221 = 1584

# 3) 冻结件未被改动
git diff --stat main~3..HEAD -- docs/API分析/api-surface/classification \
    docs/API分析/api-surface/b-actions docs/API分析/api-surface/a-review \
    docs/API分析/api-surface/classification-1.0.5.md \
    docs/API分析/api-surface/classification-1.0.7.md \
    docs/API分析/api-surface/classification-summary.md
sha256sum docs/API分析/api-surface/classification/*.csv
```

---

## 9. 遗留事项（不在本轮 PASS 范围）

1. **三机验证**：ubuntu26 / win11 / macarm（lead 安排；本轮只做单机整合 + 本机门禁）。要求沿用历史纪律：每机每指令 ≤2 核、严格串行、仅桌面 tmp、严格旗标、全量 ctest、记录 SKIP 但不计 PASS。
2. **推送与 tag**：本任务只 commit（不 push、不 tag）；push `main` + tag `1.0.8` 由 lead 在三机验证全部 PASS 后统一执行。
3. **审核遗留**：`extra-audit.md` 的 swap 判定已追加更正注释（§4.1/§4.2）；`b-review/meta-extensions.md` 的 move 边界组数 8→9 以 CSV 为准（§2.3）。
