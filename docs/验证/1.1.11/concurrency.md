# 1.1.11 负向测试修订 · concurrency 模块报告

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.11 负向测试修订（N1/N2/N3 重分类） |
| 模块 | `concurrency`（`<cxx14/concurrency/concurrency.hpp>` 聚合；6 公开头） |
| 任务 | task-261（worker w118b-3） |
| 分支 / 基线 | `ver1111/integration`（1.1.10 已发布：tag `1.1.10`，main `7660218f`；本任务基线 `40de7fe5` 后续未提交工作树） |
| 参考 | GCC 6.4 `third_party/gcc-6.4/include/c++/6/`（唯一基线）；宿主 `::std`（g++ 15.2.0 / clang++ 22.1.2，`-std=c++14`）仅作标准强制可观察语义对照 |
| 结论 | 34 条 → **27 条**；**N1 22 条 / N2 5 条 / N3 0 条**；删除 7 条（5 条转释放条目 R-1..R-5，P0 待 1.1.12 实现；2 条非接口/实现细节）；**P0=0（1.1.11 不改库源码）** |
| 改动 | `docs/test-contract/concurrency.md`；`tests/negative/concurrency/`（删 7 文件）；本报告 `docs/验证/1.1.11/concurrency.md`；**未改 `include/**`、`src/**`、既有正测** |
| 验证 | 负向 27/27 PASS（g++、clang++）；契约检查 5/5；purity 16/16；独立 ctest concurrency 30/30；`git diff --check` 0；licenses/includes 见 §7 |
| 状态 | **完成**（分类、删除、契约落盘、验证均已实跑；未 commit） |

## 0. 结论摘要

- 按 `docs/1.1.11计划书.md` §1 三分类对 `tests/negative/concurrency/` 34 条逐条复核：**N1（C++14 明确禁止/无匹配）= 22 条**、**N2（C++98 语言边界，保留并写替代写法）= 5 条**、**N3（实现假设）= 0 条**。
- 删除 7 条：
  1. **A 组「本应支持却被锁」5 条**（N3 实现假设/未实现）：`neg_future_set_value_at_thread_exit.cpp`（原 #13）、`neg_packaged_task_make_ready_at_thread_exit.cpp`（原 #14）、`neg_thread_id_ostream.cpp`（原 #15）、`neg_thread_id_qualified_eq.cpp`（原 #28）、`neg_thread_id_qualified_lt.cpp`（原 #29）。均属 C++14 标准强制接口（[futures.promise]/[futures.task]/[thread.thread.id]），旧 C 类/实现细节理由不成立；按 lead 裁定（m05433）**不在 1.1.11 改库**，登记为「释放条目（本应支持、库未实现/实现细节）P0 待 1.1.12 实现」= R-1..R-4（§3），契约行 #4/#23/#40 改 **R**。
  2. **B 组非接口/实现细节 2 条**：`neg_native_names_not_exported.cpp`（原 #20）、`neg_execute_native_thread_routine_not_exported.cpp`（原 #21）——锁定 1.0.3 已移除的旧适配名/`detail` 实现细节，非标准接口，不属 N1/N2/N3；删除（§3.3），公开面收缩事实保留契约 §8/§15.2。
- 保留 27 条并重编号：#1–#12 不变；原 #16–#19→#13–#16（N2）；原 #22–#27→#17–#22（N1×5 + N2×1）；原 #30–#34→#23–#27（N1）。N2 全部写明替代写法（§5）。原 #10/#11/#12 为 N1 保留（非删除；计划阶段曾误列为 A 组，复核后纠正：可调用体 MoveConstructible/INVOKE 不匹配/分配器扩展拷贝构造 `= delete` 均是 C++14 约束）。
- 契约同步：§0 计数（40 行 A18/B18/C1/D0/R3；§3 27 条负向）、§1 图例/行 2 注/行 4/行 23/行 40、§3 整表重写（27 行 + 分类列 + 旧→新映射）、§8/§14.2/§14.4/§15.1/§15.3/§15.4/§16.4/§16.6 旧负向编号与「30/34 条」历史叙述加修订注，新增 **§17 1.1.11 负向测试修订**（分类表、释放条目、N1 依据、N2 替代、验证、未执行）。
- 无新增库缺陷（A 组为已知未实现接口，非本次新发现）；1.1.11 未改库源码/共享平台头；跨模块事项见 §8。

## 1. 判定规则（口径）

依据 `docs/1.1.11计划书.md` §1 与 lead 裁定（m05433）：

- **N1** = C++14 标准明确禁止/要求编译期拒绝，或该重载/实参与标准接口无匹配；**保留**，补 C++14 依据（标准条款 + GCC 6.4 行锚；C++14 档 `= delete` 行）。若测试实际锁的是 `= delete` 之外的实现限制（如可调用体非 tag 构造），按 C++14 接口语义判定并写明理由。
- **N2** = C++98 语言/库可实现性边界（变参模板 0~8 元展开、`aligned_storage` 256 对齐桶）；**保留**并写明替代写法（把实参打包为 ≤8 元/降低对齐等），负向文件保留 "B 类" 注。
- **N3** = 实现假设/实现细节（如“无 setter 钩子→退化为立即就绪即 C 类”“hidden friend 限定名不可见”“1.0.3 旧适配名不导出”）。**A 组**（C++14 标准要求的公开接口/形态却未实现或形态偏差）→ 删除负向 + 登记释放条目（P0 待 1.1.12），不标 B/C；**B 组**（非接口实现细节/公开面收缩）→ 删除；**N3 清零**。
- 不把 A 组写成“B/C”或“已实现”；1.1.11 不改库源码；负向只以 `-c` 编译（`run_negative_tests.py` 语义：`NEG-STD: c++14`、`NEG-EXPECT`/`NEG-LINE`）。
- 基线事实：1.1.11 前负向 34 条（1.1.10 新增 #31–#34 为 `= delete` 的 mutex/once_flag C++14 负向）。

## 2. 34 条分类总表（旧 # → 结论 → 新 #/处置）

| 旧 # | 用例文件（`tests/negative/concurrency/`） | 分类 | 处置 | 新 # | 依据（摘要；详见 §4/§5/§3） |
|---|---|---|---|---|---|
| 1 | `neg_thread_copy_ctor.cpp` | N1 | 保留 | 1 | [thread.thread.constr] thread 拷贝 `= delete`；GCC 6.4 `thread:120-124` |
| 2 | `neg_thread_copy_assign.cpp` | N1 | 保留 | 2 | 同型赋值 `= delete`；GCC 6.4 `thread:149` |
| 3 | `neg_mutex_copy_ctor.cpp` | N1 | 保留 | 3 | mutex 不可拷贝；GCC 6.4 `bits/std_mutex.h:97` |
| 4 | `neg_unique_lock_copy_ctor.cpp` | N1 | 保留 | 4 | `unique_lock` 不可拷贝；GCC 6.4 `bits/std_mutex.h:235` |
| 5 | `neg_promise_copy_ctor.cpp` | N1 | 保留 | 5 | promise 不可拷贝；GCC 6.4 `future:1064,1175,1267` |
| 6 | `neg_once_flag_copy.cpp` | N1 | 保留 | 6 | once_flag 不可拷贝（C++98 private 未定义；C++14 `= delete` 见 #26/#27）；GCC 6.4 `<mutex>:570-572` |
| 7 | `neg_packaged_task_copy_ctor.cpp` | N1 | 保留 | 7 | packaged_task 不可拷贝；GCC 6.4 `future:1514` |
| 8 | `neg_condition_variable_copy_ctor.cpp` | N1 | 保留 | 8 | condition_variable 不可拷贝；GCC 6.4 `condition_variable:82-83` |
| 9 | `neg_shared_timed_mutex_copy_ctor.cpp` | N1 | 保留 | 9 | shared_timed_mutex 不可拷贝；GCC 6.4 `shared_mutex:373-374` |
| 10 | `neg_thread_moveonly_requires_tag_ctor.cpp` | N1 | 保留 | 10 | 可调用体须 MoveConstructible/decay-copy；GCC 6.4 `thread:127+`；tag 载体为承载方式 |
| 11 | `neg_thread_pmf_wrong_arg.cpp` | N1 | 保留 | 11 | INVOKE 实参不匹配无重载；[thread.thread.constr] |
| 12 | `neg_packaged_task_allocator_copy_ctor.cpp` | N1 | 保留 | 12 | allocator-extended 拷贝构造 `= delete`；GCC 6.4 `future:1514-1515` |
| 13 | `neg_future_set_value_at_thread_exit.cpp` | N3（A） | **删除→R-1** | — | [futures.promise] 30.6.6.4 强制；未实现（§3.1） |
| 14 | `neg_packaged_task_make_ready_at_thread_exit.cpp` | N3（A） | **删除→R-2** | — | [futures.task] 30.6.9 强制；未实现（§3.1） |
| 15 | `neg_thread_id_ostream.cpp` | N3（A） | **删除→R-4** | — | [thread.thread.id] 非成员模板；`thread.hpp:71` 未提供（§3.1） |
| 16 | `neg_async_nine_args.cpp` | N2 | 保留+替代 | 13 | 变参上限 9 元；C++98 0~8 元（行 #19）；替代见 §5 |
| 17 | `neg_call_once_nine_args.cpp` | N2 | 保留+替代 | 14 | 变参上限 9 元（行 #10）；替代见 §5 |
| 18 | `neg_packaged_task_nine_signature_args.cpp` | N2 | 保留+替代 | 15 | 变参上限 9 元（行 #18）；替代见 §5 |
| 19 | `neg_thread_nine_args.cpp` | N2 | 保留+替代 | 16 | 变参上限 9 元（行 #1）；替代见 §5 |
| 20 | `neg_native_names_not_exported.cpp` | 非接口 | **删除** | — | 1.0.3 旧适配名/实现细节（§3.3） |
| 21 | `neg_execute_native_thread_routine_not_exported.cpp` | 非接口 | **删除** | — | `detail` 实现细节（§3.3） |
| 22 | `neg_promise_copy_assign.cpp` | N1 | 保留 | 17 | promise 不可拷贝赋值；GCC 6.4 `future:1080,1191,1283` |
| 23 | `neg_packaged_task_copy_assign.cpp` | N1 | 保留 | 18 | packaged_task 不可拷贝赋值；GCC 6.4 `future:1515` |
| 24 | `neg_unique_lock_copy_assign.cpp` | N1 | 保留 | 19 | unique_lock 不可拷贝赋值；GCC 6.4 `bits/std_mutex.h:236` |
| 25 | `neg_shared_lock_copy_assign.cpp` | N1 | 保留 | 20 | shared_lock 不可拷贝赋值；GCC 6.4 `shared_mutex:582` |
| 26 | `neg_future_copy_assign.cpp` | N1 | 保留 | 21 | future 不可拷贝赋值；GCC 6.4 `future:772,815,858` |
| 27 | `neg_future_overaligned_result_512.cpp` | N2 | 保留+替代 | 22 | over-256 对齐桶边界（行 #34）；替代见 §5 |
| 28 | `neg_thread_id_qualified_eq.cpp` | N3（A） | **删除→R-3** | — | 标准要求命名空间作用域非成员；现状 hidden friend（§3.1） |
| 29 | `neg_thread_id_qualified_lt.cpp` | N3（A） | **删除→R-3** | — | 同上 |
| 30 | `neg_launch_implicit_int.cpp` | N1 | 保留 | 23 | `enum class launch` 仅接受 `_enum`；GCC 6.4 `future:127-131` |
| 31 | `neg_mutex_copy_ctor_deleted.cpp` | N1 | 保留 | 24 | C++14 档 `= delete`；GCC 6.4 `bits/std_mutex.h:97` |
| 32 | `neg_mutex_copy_assign_deleted.cpp` | N1 | 保留 | 25 | C++14 档 `= delete`；GCC 6.4 `bits/std_mutex.h:98` |
| 33 | `neg_once_flag_copy_ctor_deleted.cpp` | N1 | 保留 | 26 | C++14 档 `= delete`；GCC 6.4 `<mutex>:570` |
| 34 | `neg_once_flag_copy_assign_deleted.cpp` | N1 | 保留 | 27 | C++14 档 `= delete`；GCC 6.4 `<mutex>:572` |

**计数**：N1 = #1–#12、#17–#21、#23–#27 = 22；N2 = #13–#16、#22 = 5；N3 = 0；删除 = 7（旧 #13/#14/#15/#20/#21/#28/#29）；保留 = 27（34−7）。

## 3. N3 删除/改写清单

### 3.1 A 组：释放条目（本应支持，库未实现/实现细节；P0 待 1.1.12）

| 释放 | 条目 | C++14 标准依据 | 现状证据 | 旧负向 | 1.1.12 处置 |
|---|---|---|---|---|---|
| R-1 | `promise::set_value_at_thread_exit` / `set_exception_at_thread_exit` | [futures.promise] 30.6.6.4 | `include/cxx14/concurrency/future.hpp` `promise` 无成员；`future.hpp:526/529` 仅 `__cv_detail::__at_thread_exit_*` 前向声明（`detail` 内退出元素已存在，未接 promise）；GCC 6.4 `future:1108-1125,1215-1224,1307-1313` | #13 | 复用退出钩子/延迟结果 + 正测（线程退出后 ready） |
| R-2 | `packaged_task::make_ready_at_thread_exit` | [futures.task] 30.6.9 | 无；GCC 6.4 `future:1558` | #14 | 同上 |
| R-3 | `thread::id` 非成员 `operator==`/`operator<`（限定名/取址可用） | [thread.thread.id] 30.3.1.2 | `thread.hpp:164-186` hidden friend（GCC 6.4 `thread:88-107` 同形，但标准要求命名空间作用域非成员）；`!=/<=/>/>=` 已是命名空间函数（`thread.hpp:480+`）；行 #40 R | #28/#29 | 改/补命名空间非成员（注意 ABI/重载与 GCC 6.4 同形关系，登记 B）+ 正/负向 |
| R-4 | `operator<<(ostream&, thread::id)` | [thread.thread.id] 30.3.1.2（非成员模板） | `thread.hpp:71` 注释未提供；GCC 6.4 `thread:109-111,261-270` 声明+定义 | #15 | 评估 `<ostream>` 依赖后实现 + 正测（格式/往返） |

> 说明：旧 C 类理由「C++98 无流/无线程退出钩子，退化为立即就绪即语义谎言」在 C++14 强制档不成立；`notify_all_at_thread_exit` 既有实现（`condition_variable.hpp:247-350,503-550`）已证明退出链设施可用。R-1..R-4 均已登记契约 §17.2，对应行 #4/#23/#40 标 **R（1.1.11 释放；P0 待 1.1.12 实现）**，不计 A/B/C/D。R-5 = 对应 5 条负向（原 #13/#14/#15/#28/#29）已删，实现后补回。

### 3.2 删除的负向文件（7 个，删除前已 `ls` 核对）

`tests/negative/concurrency/` 现有 27 文件，删除：`neg_future_set_value_at_thread_exit.cpp`、`neg_packaged_task_make_ready_at_thread_exit.cpp`、`neg_thread_id_ostream.cpp`、`neg_thread_id_qualified_eq.cpp`、`neg_thread_id_qualified_lt.cpp`、`neg_native_names_not_exported.cpp`、`neg_execute_native_thread_routine_not_exported.cpp`。

### 3.3 B 组：非接口项删除说明

- 原 #20、#21 锁定 1.0.3 已移除的旧内部适配名 `native_t` 与 `detail::concurrency::execute_native_thread_routine`（`detail` 命名空间、无 ABI 承诺），属实现细节/公开面收缩，不属 N1/N2/N3 接口类；删除。公开面收缩与 `nm` 弱符号 `W` 事实保留契约 §8/§15.2（未回退任何库行为）。
- 未发现其它 N3：所有保留负向均为 C++14 `= delete`/接口约束（N1）或 C++98 语言/设施边界（N2）。

## 4. 保留 N1 清单与 C++14 依据（22 条）

- **不可拷贝/不可拷贝赋值（19 条）**：#1–#9、#12、#17–#21、#24–#27。C++14 标准：`thread`（[thread.thread.constr]）`= delete`；`mutex`（[thread.mutex.requirements.mutex]）；`unique_lock`/`shared_lock`（[thread.lock.unique.cons]/[thread.lock.shared.cons]）；`promise`/`packaged_task`/`future`（[futures.promise]/[futures.task.members]/[futures.unique_future]）；`condition_variable`（[thread.condition.condvar]）；`shared_timed_mutex`（[thread.sharedtimedmutex.class]）；`once_flag`（[thread.once.onceflag]）。GCC 6.4 行锚见 §2/§17.4。C++14 档 `= delete` 路径由 #24–#27 锁定；C++98 档负向依赖 private 未定义声明（#3/#4/#5/#6/#7/#8/#9/#17–#20/#21 的 `NEG-EXPECT` 含 `private|cannot be copied|deleted`），`neg_future_copy_assign.cpp` 的 C++98 封印为 private 未定义、C++14 档由 `future` 移动赋值/`= delete` 覆盖。
- **可调用体 MoveConstructible/decay-copy（#10）**：C++14 [thread.thread.constr]/[thread.thread.requirements] 要求可调用体可 decay-copy；GCC 6.4 `thread:127+` 以 `__decay_copy` 构造；非移动/非拷贝体与 tag 移动协议不兼容者被拒（tag 载体是承载方式，不是标准接口）。
- **INVOKE 实参不匹配（#11）**：PMF+缺/多实参无匹配，不得被万能入口吞掉；[thread.thread.constr]/[func.require] INVOKE；GCC 6.4 `thread:127-140` 无匹配。
- **`launch` 不隐式接受 `int`（#23）**：`enum class launch`（[futures.async]，GCC 6.4 `future:127-131`）；1.1.9 起 `launch()` 值初始化 0、去默认实参；带值仅接受 `_enum`。
- N1 依据均为接口层语义；N1 保留 22 条中 19 条为 `= delete` 编译期拒绝，其余 3 条（#10/#11/#23）为接口匹配/类型约束。

## 5. N2 登记与替代写法（5 条）

| 新 #（旧） | N2 边界 | C++98 事实 | 替代写法（写入 §3 表与负向注释） |
|---|---|---|---|
| 13（旧 16） | `async` 9 元实参 | 无变参模板；0~8 元（行 #19，B） | 实参打包进结构体/函数对象走 ≤8 元；或减少实参 |
| 14（旧 17） | `call_once` 9 元实参 | 0~8 元（行 #10，B） | 包装为 0 元可调用体（实参存对象成员）后 `call_once(flag, fn)` |
| 15（旧 18） | `packaged_task<R(Args...)>` 9 元签名 | 0~8 元特化（行 #18，B） | 合并实参为结构体参数，签名 ≤8 元（如 `packaged_task<int(Pack)>`） |
| 16（旧 19） | `thread` 9 元实参 | 0~8 元（行 #1，B） | 函数对象包装/打包结构体后启动 |
| 22（旧 27） | over-256 对齐结果（`alignas(512)`） | `aligned_storage` 1..256 桶（行 #34，B/§14.2） | 存 `T*`/句柄并外部 512 对齐分配（`promise<T*>`），或结果对齐 ≤256 |

> N2 保留不表示接口永远不扩展；若 1.1.12+ 放宽变参上限/对齐桶，需同步 §3 表与本报告。负向文件注释/`NEG-EXPECT` 保留 B 类兼容词（`no matching|no type|too many|invalid`、`incomplete type|implicit instantiation of undefined template|undefined template`）。

## 6. 契约更新清单（`docs/test-contract/concurrency.md`；已落盘）

- **§0 概览**：行 13 负向 **34→27**（含 1.1.11 删除 7 条并重编号说明）；行 15 完成状态追加 1.1.11 段（任务/结论/报告路径）；计数行改为「A 18 / B 18 / C 1 / D 0 / R 3（#4/#23/#40），共 40 行；1.1.11 前 39 行 A18/B18/C3/D0」。
- **§1 接口契约表**：图例增 **R** 定义；行 2 note 追加「限定名不可见→R-3/行 #40」；行 4 改 **R**（原 C，§17.2 R-4）；行 23 改 **R**（§17.2 R-1/R-2）；行 22/34 负向编号引用改（原 #27→新 #22）；行 39 后**新增行 40**（`thread::id` 非成员 `==`/`<` 命名空间作用域，R-3）；行 35 C 保留。
- **§3 负向清单**：整表重写为 **27 条**（新 #1–#27）+ 分类列（N1/N2）+ C++14 依据/替代写法列；加 1.1.11 分类规则注（N1/N2/N3、删除映射）与 2 条历史注（once_flag/public 未定义旧述、原 #20/#21 删除说明）。
- **§8/§14.2/§14.4/§15.1/§15.3/§15.4/§16.4/§16.6**：旧负向编号与「30/34 条」历史叙述加 1.1.11 修订注（保留历史记录并标新号/删除），§15.3 B-1 行改「~~B~~ **R（1.1.11 释放）**」、B-3 行改「非契约（实现细节，1.1.11 复核）」。
- **新增 §17「1.1.11 负向测试修订（task-261，worker w118b-3）」**：17.1 分类结果与删除清单/保留映射；17.2 释放条目 R-1..R-5（含现状证据/1.1.12 处置）；17.3 非接口项删除；17.4 N1 依据汇总；17.5 N2 替代；17.6 验证（实跑输出）；17.7 未执行声明与后续。
- 行数/大小：596 → 668 行（113,648 字节；`edit_contract.py`/`edit_contract2.py`/`append_s17.py`/`fix_contract3.py` 在 `/home/wpx/桌面/tmp/cxx14-1111-w118b-3/`）。契约最终一致性检查：`check_contract_refs` PASS（§7）。
- **未改** `docs/test-contract/cxx14.md`（共享伞契约，归 lead/task-278）。

## 7. 验证（本机实跑，真实输出摘要）

| 命令 | 结果 |
|---|---|
| `python3 tools/run_negative_tests.py --repo . --module concurrency --cxx g++` | **27 项，FAIL 0 项**（A 0 / C 0 / B 0）；RC=0 |
| `python3 tools/run_negative_tests.py --repo . --module concurrency --cxx clang++` | **27 项，FAIL 0 项**；RC=0 |
| `python3 tools/check_contract_refs.py --repo . --module concurrency` | **5 项 PASS，FAIL 0**；A/B 接口契约行 36 条、B 边界行 0 条；契约标记 313 个（32 文件）；RC=0（标记数含同树其他 1.1.11 模块并发改动；本任务 +契约行 #40） |
| `python3 tools/test_purity.py --repo . --module concurrency --gate` | **16 项 FAIL 0**（R1–R16 规零）；RC=0 |
| `git diff --check` | 本任务范围文件（`docs/test-contract/concurrency.md`、负向删除、本报告）无输出/无空白错误；全仓命令对其它模块并发改动报 `docs/test-contract/container-*.md: new blank line at EOF`（非本任务，未触碰） |
| `cmake -S . -B /home/wpx/桌面/tmp/cxx14-1111-build-w118b-3 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCXX14_ENABLE_API_GUARD=OFF -DCXX14_ENABLE_COVERAGE=OFF -DCXX14_ENABLE_CXX14_TESTS=AUTO -DCXX14_ENABLE_INFRA_TESTS=OFF -DCXX14_ENABLE_INSTALL=ON` | CFG_RC=0（1.6s configure） |
| `ninja -j4 <30 个 concurrency 测试目标>`（build.log 保存于 `/home/wpx/桌面/tmp/cxx14-1111-build-w118b-3.build.log`） | 67 步，**BUILD_RC=0** |
| `ctest -R concurrency --output-on-failure`（log `/home/wpx/桌面/tmp/cxx14-1111-build-w118b-3.ctest.log`） | **100% tests passed, 0 failed out of 30**；总 4.86s；CTEST_RC=0 |
| `python3 tools/check_license_headers.py --repo .` | `license headers: total=1301 derived=68 self=1233 bad=0`（本报告落盘后；RC=0） |
| `python3 tools/check_test_includes.py --repo .` | `PASS（0 条细粒度/detail include，0 个 detail 测试目录）；检查 1625 条 cxx14 include，允许 21 个头`（RC=0；脚本无 `--module` 参数，仓库级扫描） |

- 负向 27 项组成：N1 22 + N2 5；`tests/negative/concurrency/` 27 文件与契约 §3 一一对应。
- ctest 30 项 = `tests/unit/concurrency` 19 + `tests/regression/concurrency` 3 + `tests/cxx14/concurrency` 7 + `tests/integration` 1（concurrency/chrono 相关）；1.1.10 报告中的 cxx14 6 TU/41 TEST 与本轮新增 `type_member_attr_test` 1 TU/5 TEST 均包含在内（总 cxx14 7 TU/46 TEST，契约 §0 行 13）；未改任何正测。
- 未重跑 1.1.10 三机/TSan/ASan/覆盖率（非本任务范围）；严格档正测结果以 1.1.10 报告（`docs/验证/1.1.10/concurrency.md`）与本轮独立构建 ctest 为准（30/30 PASS）。

## 8. 跨模块登记 / 遗留

- **1.1.12 必做（P0 释放条目）**：R-1/R-2（`set_value_at_thread_exit`/`set_exception_at_thread_exit`/`make_ready_at_thread_exit`，复用 `notify_all_at_thread_exit` 退出链/延迟结果）、R-3（`thread::id` 非成员 `==`/`<` 命名空间作用域）、R-4（`operator<<(ostream&, thread::id)`）；实现后补正测/负向并回填契约行 #4/#23/#40 为 A/B（消失 R 类）。
- **`include/cxx14/detail/platform/**`**：本任务未改（R-3/R-4 若 1.1.12 需 iostream/ABI 调整仅涉及 concurrency 头，不涉共享平台头；如涉及 `<ostream>` 依赖评估需 lead 确认）。
- **伞契约 `docs/test-contract/cxx14.md`**：本模块行/计数由 lead task-278 汇总更新；本报告 §6 提供增量。
- **1.1.11 README 索引**：`docs/验证/1.1.11/README.md` 归 lead/umbrella；本报告路径供其登记。
- **未提交**：工作树改动仅 3 处范围（contract、负向 7 删除、本报告）；`git status` 中其它模块改动为并发 worker 所有，本任务未触碰。
- 遗留疑点：无新增；R-1/R-2 的 1.1.12 实现需避免与 `detail::__cv_detail::__at_thread_exit_*` 命名/ABI 冲突；R-3 若改为命名空间函数需检查与 GCC 6.4 hidden friend 行为差异（负数/顺序/ADL 歧义），登记 B。

## 9. 未执行声明

- 未运行三机矩阵（CentOS6/Windows11/macOS，1.1.11 打 tag 前由 lead 安排）；未跑 TSan/ASan/覆盖率、`coverage_report` 未更新。
- 未实现 R-1..R-4（1.1.12 范围）；未改 `include/**`、`src/**`、共享平台头、共享伞契约 `cxx14.md`、其他模块契约/测试。
- 1.1.10 严格档 `-m32` 正测未在本轮重跑（无库/正测改动；1.1.10 报告记录通过；ctest 30/30 为 x64 Release）。
- 负向仅 `-c` 编译（不链接，`run_negative_tests.py` 语义）；负向未在 `-m32` 单独重跑（纯编译期诊断与目标架构无关）。
- 本报告所有数字来自本机实跑输出（§7 命令）；契约最终行数/标记数在报告落盘后由最后一次 `check_contract_refs` 复核；未虚构未执行结果。
