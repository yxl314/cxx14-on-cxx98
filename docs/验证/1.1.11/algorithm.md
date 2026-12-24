# 1.1.11 负向测试修订 · algorithm 模块报告

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.11 负向测试修订（N1/N2/N3 重分类） |
| 模块 | `algorithm`（`cxx14/algorithm/algorithm.hpp`、`cxx14/algorithm/numeric.hpp`，聚合头 `cxx14/algorithm/algorithm.hpp`） |
| 任务 | task-263 |
| 分支 / 基线 | `ver1111/integration`，1.1.10 发布后基线 `40de7fe5`；工作树 `/home/wpx/桌面/tmp/cxx14-111-base` |
| 参考 | C++14 N4140（`[algorithms]` 25.1、`[alg.sorting]`、`[alg.stable_sort]`、`[alg.nth.element]`、`[alg.min.max]`、`[alg.random.shuffle]`、`[alg.move]`、`[alg.heap.operations]`、`[numeric.ops]`）；GCC 6.4 `third_party/gcc-6.4/`（`include/c++/6/bits/stl_algo.h`、`stl_heap.h`、`stl_tempbuf.h`、`stl_algobase.h`、`stl_numeric.h`）；宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` 仅作标准强制可观察语义补充 |
| 结论 | 负向 **21 条 → 16 条**；**N1 13 条、N2 3 条、N3 0 条（清零）**；删 7 条 N3（`_Temporary_buffer` 内部类 6 条 + `random_shuffle` 1 条）、新增 2 条 N1、改写 1 条 N2；**库源码零改动**（`git diff -- include/ include/cxx14/detail/` 为空；本轮 1.1.11 口径不改库源码，未发现“本应支持的 C++14 接口被负向误锁”） |
| 改动 | `tests/negative/algorithm/` 21→16（删 7、增 2、改写 1、13 条保留补 N1/N2 依据注释）；`docs/test-contract/algorithm.md`（493→580 行，§0/§1/§3/§7/§8/§12–§15 注记 + 新增 §16）；本报告；**未改** `docs/验证/1.1.11/README.md`（lead/README 维护者回填） |
| 状态 | **完成**（实测回填；共享 `docs/test-contract/cxx14.md` 无本模块增量） |

## 0. 结论摘要

- 按 `docs/1.1.11计划书.md` §3 对 1.1.10 基线 21 条负向逐条作 N1/N2/N3 判定：**N1 = 13 条（原 11 + 新增 2），N2 = 3 条，N3 = 7 条**。
- **N3 清零（删 7 条）**：
  - `_Temporary_buffer` 内部类相关 **6 条**（原 #12 `temporary_buffer_copy`、#13 `_copy_cxx14`、#18 `_copy_assign`、#19 `_aggregate_init_cxx14`、#20 `_protected_access`、#21 `_const_begin_cxx14`）：该 class 自 1.1.7 已登记为**内部实现细节、非公开 API**（1.1.10 契约 §15 / 报告亦只按 GCC 6.4 `bits/stl_tempbuf.h:122-187` 形状锁定）；拷贝构造/拷贝赋值私有与返回类型、protected 数据成员、无 `begin() const`、聚合初始化拒绝等均属 GCC 6.4 实现形状，**不是 C++14 可观察公开语义**（C++14 未规定该内部类的存在、名字或访问控制）。负向锁的是实现假设，故删；正测 `tests/cxx14/algorithm/algorithm_cxx14_type_member_test.cpp` 与 `tests/unit/algorithm/type_member_test.cpp` **保留并已在注释注明**“内部实现细节、非公开 API、形态对齐 GCC 6.4 `bits/stl_tempbuf.h:122-187`”（未改正测，写域仅负向/契约/报告）。
  - `random_shuffle` 1 条（原 #1 `neg_random_shuffle_not_provided.cpp`）：C++14 **仍保留** `std::random_shuffle`（仅 deprecated；C++17 才移除；GCC 6.4 `stl_algo.h:4439/4474` 未加 `__cplusplus` 守卫），因此“不提供”是库的 D 政策/边界，不是“C++14 明确禁止”的 N1；按 lead 裁定作为 N3 释放负向锁定，**`random_shuffle`/无引擎 `shuffle` 仍不提供**（契约 #47/#100 保持 D 并注明取消负向锁定，不把 D 误升为 N1）。
- **N1 补依据 / 新增 2 条**：
  - 保留 11 条 N1：C++17 名 6 条（`clamp`/`sample`/`gcd`+`lcm`/`for_each_n`/`reduce`/`searcher`）、`sort` 前向迭代器拒绝 1 条、over-aligned/private-copy 与 TLS/deleted-copy 元素构造赋值要求 2 条、全局命名空间不泄露 `sort` 1 条、`min` 混合类型拒绝 1 条；均补标准条款 + GCC 6.4 锚点 + 宿主 `std::` 对拍。
  - **新增 2 条 N1**：`neg_algorithm_stable_sort_forward_iterator.cpp`（[alg.stable_sort] 要求 RandomAccessIterator，`std::list` 实参被拒；GCC 6.4 `stl_algo.h:4902/4936`）与 `neg_algorithm_nth_element_forward_iterator.cpp`（[alg.nth.element] 要求 RandomAccessIterator；GCC 6.4 `stl_algo.h:4621/4660`）；宿主 `std::stable_sort`/`std::nth_element` 对 `std::list` 对拍均同样失败。
- **N2 保留 3 条**：`move` 无 tag 类类型（C++14 `std::move(PlainCopyable)` 合法；C++98 无右值引用/移动重载，本库 tag 载体 B 边界 → 替代：copy/赋值或加 `operator=(const cxx14::tag<T>&)`）；`shuffle` 临时引擎（C++14 `std::shuffle` 接受 URBG&&，宿主 `std::minstd_rand(1)` 对拍通过；C++98 无转发引用，形参 `URNG&` → 替代：具名左值引擎）；`min/max/minmax(initializer_list)`（C++14 [alg.min.max] 合法，宿主 `std::min({a,b,c})` 通过；C++98 无 `initializer_list` 语法/类型 → 替代：两值形态或手写循环）。`minmax` 用例由旧模板形参/单值判定改写为花括号三值调用，直接验证“initializer_list 重载未提供”。
- 未发现负向误锁 C++14 必须支持的接口：`stable_sort`/`nth_element`/`sort` 前向迭代器本就 ill-formed；over-aligned/TLS 不豁免元素可构造/可赋值；`move`/`shuffle`/`minmax(initializer_list)` 是 C++98 载体边界（N2，登记 B/C 并给替代写法），不是缺陷。
- 库源码/正测零改动；仅动写域内 `tests/negative/algorithm/` 与 `docs/test-contract/algorithm.md`、本报告。

## 1. 判定规则（口径）

| 类 | 含义 | 处理 |
|---|---|---|
| N1 | C++14 明确禁止（ill-formed/deleted/无匹配/明确不提供）；GCC 6.4 与宿主 std（`-std=c++14`）同样拒绝 | 保留（或补足负向）；补 C++14 条款/源码锚点 + 真实诊断 |
| N2 | C++14 合法但 C++98 不可表达，或仅 C++11+ 设施且库明确不提供 | 保留；登记为 B/C 并写清替代写法 |
| N3 | 旧契约/旧分类/实现细节推导，不是标准要求 | 删除或改写；本轮 N3 清零 |

- `NEG-STD` 规则：C++14 用例带 `// NEG-STD: c++14`（本轮 7 条：`stable_sort`/`nth_element`/`minmax`/overaligned×2/全局泄露/min 混合类型）；C++98 用例不带（默认 c++98：clamp/sample/gcd_lcm/for_each_n/reduce/searcher/sort_forward/move/shuffle 共 9 条）。
- 依据顺序：C++14 条款 → GCC 6.4 源码锚点 → 宿主 `std::`（标准强制可观察语义）与真实诊断；`std::` 对拍不把实现定义值当标准要求。
- 负向文件必须真实编译失败，不得以放宽 `NEG-EXPECT` 或删正测断言换通过；改写/新增均两编译器实跑 16/16。

## 2. 21 条分类总表（1.1.10 基线 → 1.1.11）

| 原 # | 负向文件（`tests/negative/algorithm/`） | 1.1.10 所锁内容 | 分类 | 处置 | 修订后 # |
|---|---|---|---|---|---|
| 1 | `neg_random_shuffle_not_provided.cpp` | 无引擎 `random_shuffle` 不提供 | **N3** | **删**（C++14 仍保留该名仅弃用；政策不提供不受 C++14 强制） | — |
| 2 | `neg_clamp_not_provided.cpp` | C++17 `clamp` 不提供 | N1 | 保留 | 1 |
| 3 | `neg_sample_not_provided.cpp` | C++17 `sample` 不提供 | N1 | 保留 | 2 |
| 4 | `neg_gcd_lcm_not_provided.cpp` | C++17 `gcd`/`lcm` 不提供 | N1 | 保留 | 3 |
| 5 | `neg_for_each_n_not_provided.cpp` | C++17 `for_each_n` 不提供 | N1 | 保留 | 4 |
| 6 | `neg_reduce_not_provided.cpp` | C++17 `reduce` 不提供 | N1 | 保留 | 5 |
| 7 | `neg_search_searcher_not_provided.cpp` | C++17 searcher 重载不提供 | N1 | 保留 | 6 |
| 8 | `neg_algorithm_move_requires_tag.cpp` | 无 tag 的类不可 `move` | **N2** | 保留（补 C++14 对拍 + 替代） | 10 |
| 9 | `neg_sort_forward_iterator.cpp` | `sort` 拒绝前向迭代器 | N1 | 保留 | 7 |
| 10 | `neg_minmax_initializer_list_not_provided.cpp` | 三值/initializer_list 形态不提供 | **N2** | **改写**为花括号三值调用 | 12 |
| 11 | `neg_algorithm_shuffle_temporary_engine.cpp` | 临时引擎不能绑定 `URNG&` | **N2** | 保留（补 C++14 对拍 + 替代） | 11 |
| 12 | `neg_algorithm_temporary_buffer_copy.cpp` | 内部类拷贝构造不可用 | **N3** | **删** | — |
| 13 | `neg_algorithm_temporary_buffer_copy_cxx14.cpp` | 同上（C++14 档） | **N3** | **删** | — |
| 14 | `neg_algorithm_overaligned_private_copy.cpp` | 不得以字节拷贝绕过 private copy | N1 | 保留 | 13 |
| 15 | `neg_algorithm_overaligned_thread_local_deleted_copy.cpp` | TLS/over-aligned 不豁免可构造/赋值 | N1 | 保留 | 14 |
| 16 | `neg_algorithm_global_namespace_no_leak.cpp` | `::sort` 不可解析（不向全局泄露） | N1 | 保留 | 15 |
| 17 | `neg_algorithm_min_mixed_types.cpp` | `min(int,long)` 推导冲突 | N1 | 保留 | 16 |
| 18 | `neg_algorithm_temporary_buffer_copy_assign.cpp` | 内部类拷贝赋值不可用 | **N3** | **删** | — |
| 19 | `neg_algorithm_temporary_buffer_aggregate_init_cxx14.cpp` | 内部类非聚合/聚合初始化拒 | **N3** | **删** | — |
| 20 | `neg_algorithm_temporary_buffer_protected_access.cpp` | 内部类 protected 成员不可直接访问 | **N3** | **删** | — |
| 21 | `neg_algorithm_temporary_buffer_const_begin_cxx14.cpp` | 内部类 `begin() const` 不存在 | **N3** | **删** | — |

新增（无原 #）：`neg_algorithm_stable_sort_forward_iterator.cpp` → 新 8（N1）；`neg_algorithm_nth_element_forward_iterator.cpp` → 新 9（N1）。

**计数**：N1 13（原 11 + 新 2）、N2 3（原 #8/#10/#11）、N3 7（原 #1 + 6 条 `_Temporary_buffer`）= 修订后 16 条；删除 7、保留 16（含改写 1、新增 2）。

## 3. N3 删除/改写清单

### 3.1 删除 7 条

| 文件 | 原锁定 | 删除理由 |
|---|---|---|
| `neg_random_shuffle_not_provided.cpp` | 原 #1：`cxx14::random_shuffle` 不存在（C/D 边界） | C++14 仍保留 `std::random_shuffle`（deprecated，C++17 移除；GCC 6.4 `stl_algo.h:4439` 无守卫）；本库不提供属 D 政策，不是 C++14 明确禁止 → N3 释放。契约 #47/#100 保持 D 并注明取消负向锁定；`shuffle(gen)` 仍由正测覆盖 |
| `neg_algorithm_temporary_buffer_copy.cpp` | 原 #12：`_Temporary_buffer` 拷贝构造不可用 | `_Temporary_buffer` 为**内部实现类**（1.1.7 起登记“内部实现细节、非公开 API”）；是否可拷贝/可赋值不是 C++14 公开语义，属 GCC 6.4 形状（`bits/stl_tempbuf.h:122-187`）→ N3 |
| `neg_algorithm_temporary_buffer_copy_cxx14.cpp` | 原 #13：同上（C++14 档） | 同上；C++14 标准未规定该内部类，不构成公开契约负向 → N3 |
| `neg_algorithm_temporary_buffer_copy_assign.cpp` | 原 #18：内部类拷贝赋值不可用 | 同上；正测锁定 `!is_copy_assignable` 已注明“内部类/GCC 6.4 形状” → N3 |
| `neg_algorithm_temporary_buffer_aggregate_init_cxx14.cpp` | 原 #19：内部类拒绝聚合初始化 | 内部类非聚合来自私有拷贝/访问形状，不是 C++14 对公开类型的要求 → N3 |
| `neg_algorithm_temporary_buffer_protected_access.cpp` | 原 #20：protected 数据成员受保护 | 访问控制是内部类实现形状；公开面不承诺该类型/成员 → N3 |
| `neg_algorithm_temporary_buffer_const_begin_cxx14.cpp` | 原 #21：内部类无 `begin() const` | const 成员资格是 GCC 6.4 形状（`begin()/end()` 非 const）；C++14 未规定该内部类 → N3 |

### 3.2 改写 1 条（N2）

- `neg_minmax_initializer_list_not_provided.cpp`（原 #10，新 #12）：1.1.10 旧判定仅以“模板形参/单值”间接推断；1.1.11 改写为**直接花括号三值调用** `cxx14::min({a,b,c})`（同文件 `max`/`minmax({a,b,c})` 一并尝试），两编译器均 `no matching function`；宿主 `std::min({a,b,c})` 对拍通过，证明 C++14 合法而纯 C++98 不可表达，保留 N2。`NEG-EXPECT` 为 `no matching function|no match for`，`NEG-LINE` 定位 `min({a, b, c})` 行。`NEG-STD: c++14`。

### 3.3 新增 2 条（N1）

- `neg_algorithm_stable_sort_forward_iterator.cpp`（新 #8）：`std::list<int>` 迭代器 + `cxx14::stable_sort`，`NEG-STD: c++14`，`NEG-EXPECT: no match for .operator-|invalid operands|no matching function`；[alg.stable_sort] 要求 RandomAccessIterator；GCC 6.4 `stl_algo.h:4902/4936` 与宿主 `std::stable_sort(list)` 对拍同样拒绝。
- `neg_algorithm_nth_element_forward_iterator.cpp`（新 #9）：`std::list<int>` + `cxx14::nth_element`，`NEG-STD: c++14`，`NEG-EXPECT: no matching function|no match for`；[alg.nth.element] 要求 RandomAccessIterator；GCC 6.4 `stl_algo.h:4621/4660` 与宿主 `std::nth_element(list)` 对拍同样拒绝。

### 3.4 保留 13 条补依据注释

- 新增 2 条与 13 条保留文件（新 #1–#16）均在 `#include`/`NEG-STD` 前加入 **N1 依据 / N2 依据** 注释（标准条款 + GCC 6.4 锚点 + 宿主 `std::` 对拍结论），不改 `NEG-EXPECT`/`NEG-LINE` 语义。
- 13 条保留计数：N1 11 条（新 #1–#7、#13–#16）+ N2 3 条（新 #10–#12，其中 #12 改写）；加新增 2 条 = 16 条。

## 4. 保留的 N1 清单与 C++14 依据

| 新 # | 文件 | C++14 依据 | GCC 6.4 锚点 | 宿主 `std::`/真实诊断 |
|---|---|---|---|---|
| 1 | `neg_clamp_not_provided.cpp` | C++14 Table 30 无 `clamp`（C++17 新增） | GCC 6.4 `<algorithm>` 无 | 两编译器 `is not a member of` / `no member named` |
| 2 | `neg_sample_not_provided.cpp` | C++14 无 `sample`（C++17 新增） | 同上 | 同上 |
| 3 | `neg_gcd_lcm_not_provided.cpp` | [numeric.ops] 为 C++17；C++14 `<numeric>` 无 | GCC 6.4 `stl_numeric.h` 无 | 同上 |
| 4 | `neg_for_each_n_not_provided.cpp` | C++17 新增；C++14 [alg.foreach] 仅 `for_each` | GCC 6.4 `<algorithm>` 无 | 同上 |
| 5 | `neg_reduce_not_provided.cpp` | C++17 [numeric.ops] 新增 | GCC 6.4 无 | 同上 |
| 6 | `neg_search_searcher_not_provided.cpp` | C++17 [alg.search] searcher 重载（`default_searcher` 等） | GCC 6.4 `stl_algo.h` 无 | `no matching function` / `no match for` |
| 7 | `neg_sort_forward_iterator.cpp` | [alg.sorting] `sort` 要求 RandomAccessIterator | `stl_algo.h:4697` 依赖随机访问 | 宿主 `std::sort(list)` 失败 |
| 8 | `neg_algorithm_stable_sort_forward_iterator.cpp` | [alg.stable_sort] 要求 RandomAccessIterator | `stl_algo.h:4902/4936` | 宿主 `std::stable_sort(list)` 失败；两编译器 `operator-` 无效 |
| 9 | `neg_algorithm_nth_element_forward_iterator.cpp` | [alg.nth.element] 要求 RandomAccessIterator | `stl_algo.h:4621/4660` | 宿主 `std::nth_element(list)` 失败 |
| 13 | `neg_algorithm_overaligned_private_copy.cpp` | [alg.stable_sort] 元素需可构造/可赋值；实现须经构造/赋值而非 `memcpy` 绕过（[class.copy] 可观察语义） | `stl_tempbuf.h`/`stl_algo.h` 用构造+赋值 | 宿主 `std::stable_sort` 对同类 private-copy 类型同样失败 |
| 14 | `neg_algorithm_overaligned_thread_local_deleted_copy.cpp` | [alg.stable_sort]/[basic.stc.thread]：存储期不豁免 deleted 拷贝 + 无 tag 搬移 | 同上 | 宿主 `std::stable_sort` 对 deleted-copy+`thread_local` 失败 |
| 15 | `neg_algorithm_global_namespace_no_leak.cpp` | C++14 标准名位于 `std`；库公开名只在 `cxx14`，不向全局注入 | GCC 6.4 名在 `std` | 宿主 `<algorithm>` 后 `::sort` 失败；两编译器 `::sort` 未声明 |
| 16 | `neg_algorithm_min_mixed_types.cpp` | [alg.min.max] 两值 `min`/`max` 同 `_Tp`，`int`/`long` 推导冲突 | `stl_algo.h:3447/3459` 单 `_Tp` | 宿主 `std::min(int,long)` 失败；`deduced conflicting types` |

> 说明：#14 的 `thread_local` 仅在 C++14 档（`NEG-STD: c++14`）出现，C++98 档无该关键字；文件不引用任何内部名，仅经公开聚合头。

## 5. N2 登记与替代写法

| 新 # | 文件 | N2 性质 | 契约行 | 替代写法 | 不改库理由 |
|---|---|---|---|---|---|
| 10 | `neg_algorithm_move_requires_tag.cpp` | C++14 [alg.move] 对任意可拷贝类合法（宿主 `std::move(PlainCopyable)` 通过）；C++98 无右值引用/移动重载，库以 `tag<T>` 为载体（B 边界） | #25（B） | 用 copy/赋值；或为类型加 `operator=(const cxx14::tag<T>&)`；move-only 类型不支持（BUG-ALGO-009 已文档化） | C++98 语法下无法表达通用右值移动；tag 是 1.1.6 起既定 B 边界 |
| 11 | `neg_algorithm_shuffle_temporary_engine.cpp` | C++14 [alg.random.shuffle] 形参 `URBG&&`（宿主 `std::shuffle(..., std::minstd_rand(1))` 通过）；C++98 无转发引用/右值绑定，库形参 `URNG&` | #46（B） | 具名左值引擎（或引擎包装对象）；确定性引擎语义与 std 一致（正测 `AlgorithmModify.ShuffleEngineContractAndDeterminism`） | C++98 无右值引用的语言边界 |
| 12 | `neg_minmax_initializer_list_not_provided.cpp` | C++14 [alg.min.max] 提供 initializer_list 重载（宿主 `std::min({a,b,c})` 通过；GCC 6.4 `stl_algo.h:3471`）；C++98 无 `initializer_list` 类型/花括号实参推导 | #99（C/N2） | 两值 `min`/`max`/`minmax` 或手写循环/数组 | 纯 C++98 不可书写 `{a,b,c}` 到 `initializer_list`；C 类不提供 |

- 三条 N2 均**保留负向**锁定“不可用边界真实存在”，同时在契约/本报告写清替代写法；不计入“C++14 合法却被拒绝”的库缺陷。
- 另：`minmax` 两值形态自 1.1.1 起已返回 `pair<const T&,const T&>`（1.1.6 升 A），不属 N2；本次 N2 仅指 initializer_list/三值形态。

## 6. 契约更新

本模块契约 `docs/test-contract/algorithm.md` 直接更新（493 → **580** 行；共享 `docs/test-contract/cxx14.md` **无本模块增量**，未改）：

- **§0 模块概览**：负向 21→`16 条（1.1.11 修订：删 7 N3、新增 2 N1、保留 14）`；维护/完成状态追加 1.1.11 负向审计（task-263）；新增/删除契约行说明（102 行不变，A 90/B 3/C 7/D 2）。
- **§1 契约表**：#25 `move`、#46 `shuffle` 保留 B 并加 **1.1.11 N2** 说明（C++14 合法/宿主对拍、替代写法引 §16.5）；#47 `shuffle` 与 #100 `random_shuffle` 保持 D 并注明“1.1.11 取消负向锁定（N3 释放），不改 D 为 N1”；#99 `min/max/minmax(initializer_list)` 保留 C/N2，负向改为花括号三值 `cxx14::min({a,b,c})` 两编译器 `no matching function`；#102 追加 `stable_sort`/`nth_element` 前向迭代器 2 条 N1 负向。
- **§3 负向测试清单**：整表替换为 16 条（N1 13 / N2 3 / N3 0，NEG-EXPECT 正则、运行结果、1.1.11 修订说明）。
- **§7 已知差异**：第 2 条 B 边界补 1.1.11 N3 释放说明（`_Temporary_buffer` 内部类、`random_shuffle` 无引擎形态）；新增第 7 条 1.1.11 修订结论与 §16 指引。
- **§8 验收核对清单**：负向 16 条两编译器 PASS、ctest 509/509 入账；1.1.11 项勾选。
- **§12–§15（历史 1.1.6–1.1.10 复核章节）**：原负向表/计数处加 1.1.11 注记（历史快照保留，不篡改原记录）。
- **新增 §16（1.1.11 负向用例修订）**：16 行 21 条分类总表、删除/改写/新增清单、N1 依据、N2 登记与替代、验证表、跨模块/残留/未执行声明。
- 契约对账：`python3 tools/check_contract_refs.py --repo . --module algorithm` → **5/5 PASS**（A/B 93 行、B 边界 0、标记 485 个/31 文件；1.1.10 基线同数，无幽灵标记）。

## 7. 负向计数与验证（真实执行）

环境：`/home/wpx/桌面/tmp/cxx14-111-base`（分支 `ver1111/integration`，基线 `40de7fe5`）；g++ `15.2.0-16ubuntu1`、clang++ `22.1.2 (1ubuntu1)`、cmake 4.2.3、ninja 1.13.2。所有命令经 `flock /home/wpx/桌面/tmp/cxx14-build.lock` 串行化；构建/日志目录 `/home/wpx/桌面/tmp/cxx14-1111-build-w118b-5/`（`cmake/`、`logs/`、`build.log`、`ctest.log`）。

| 项 | 命令 | 真实结果 | 日志 |
|---|---|---|---|
| 负向（algorithm 16 条，g++） | `python3 tools/run_negative_tests.py --repo . --module algorithm --cxx g++` | **16 项，PASS 16，FAIL 0**（A 0/C 0/B 0），rc=0 | `.../logs/neg_algorithm_gcc.log` |
| 负向（algorithm 16 条，clang++） | `... --module algorithm --cxx clang++` | **16 项，PASS 16，FAIL 0**，rc=0 | `.../logs/neg_algorithm_clang.log` |
| 契约覆盖 | `python3 tools/check_contract_refs.py --repo . --module algorithm` | **5/5 PASS**（A/B 93 行、B 边界 0、标记 485/31 文件），rc=0 | `.../logs/contract_algorithm.log` |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module algorithm --gate` | **16/16 PASS**（扫描 55 个测试源：gtest 30、辅助 3、负向 16、helper 6），rc=0 | `.../logs/purity_algorithm.log` |
| 独立 CMake 配置 | `cmake -S . -B /home/wpx/桌面/tmp/cxx14-1111-build-w118b-5/cmake -G Ninja -DCMAKE_BUILD_TYPE=Release` | rc=0（configure log 1.4K） | `.../configure.log` |
| 独立 CMake 构建 | `ninja -C .../cmake -j2` | RC=0，**1096/1096 步**、**0 warning、0 error** | `.../build.log` |
| ctest（全量） | `ctest --test-dir .../cmake -j2 --output-on-failure` | **509/509 PASS**，0 failed，Total Test time **4.36 s**；含 algorithm cxx14/unit 目标 | `.../ctest.log` |
| 测试包含粒度 | `python3 tools/check_test_includes.py --repo .` | **PASS**（检查 1625 条 cxx14 include，允许 21 个头；0 条细粒度/detail include，0 个 detail 测试目录） | 本轮输出 |
| 许可头 | `python3 tools/check_license_headers.py --repo .` | `total=1301 derived=68 self=1233 bad=0` | 本轮输出 |
| 空白/差异 | `git diff --check -- docs/test-contract/algorithm.md tests/negative/algorithm/`；`git diff --numstat -- include/` | `git diff --check` rc=0；`include/` 零改动（空输出） | — |

- 负向 16 条计数：`tests/negative/algorithm/` 目录 16 文件（7 条 `NEG-STD: c++14` + 9 条默认 c++98），1.1.10 基线 21 条；删 7 增 2 后 16。
- 构建日志无 warning/error；ctest 509 项含 1.1.10 基线 509 项全量回归（本轮仅改负向/契约/报告，库与正测未动，无回退）。
- 历史对照：1.1.10 基线负向 21/21（`run_negative_tests.py --module algorithm` 两编译器）、契约 5/5、纯度 16/16；本轮复跑均保持 PASS。

## 8. 跨模块登记 / 遗留

- **无共享契约增量**：`docs/test-contract/cxx14.md` 未改、无需合并；本任务仅 `docs/test-contract/algorithm.md` 与 `tests/negative/algorithm/`、本报告。
- **README 索引待回填**：`docs/验证/1.1.11/README.md` 中 algorithm 行（状态、负向基线 21、分类 N1 13/N2 3/N3 0、删除/改写 7 删 1 改 2 增、报告链接）与“汇总”计数需 lead/README 维护者按本报告回填（写域未含 README，未改）。
- **`docs/验证/README.md` 索引 / CHANGELOG / 版本号 / 三机报告**：不在本任务写域；1.1.11 为进行中快照，未 bump、未打 tag、未更新 `九机验证报告.md`。
- **正测实现形状保留说明**：`tests/cxx14/algorithm/algorithm_cxx14_type_member_test.cpp`（及 C++98 的 `tests/unit/algorithm/type_member_test.cpp`）继续以 `_Temporary_buffer` 类型/成员 parity 锁定 GCC 6.4 形状（注释已注明“内部实现细节、非公开 API”）；本轮未改正测（写域仅负向/契约/报告），不构成公开 API 承诺。
- **`random_shuffle` 政策**：仍不提供（#47/#100 保持 D）；负向释放后无编译期锁定，正测不覆盖；不属 C++14 缺陷。
- **未发现跨模块 P0/P1**：负向分类与契约修订不涉及 `include/`、`src/`、正测、CMake/profile 或其它模块文件；`docs/1.1.10/algorithm.md` 历史报告保持发布快照，1.1.11 修订记录在本报告与契约 §16。

## 9. 未执行声明

- 未执行三机严格验证（`docs/验证/1.1.11-three-machine.md` 等发布前/lead 统一执行）；未 bump 版本号、未打 tag、未 commit/切分支/push。
- 未执行全仓负向运行器（仅 `--module algorithm` 16 条）；未执行全仓 ctest 之外的额外矩阵（10 头包含矩阵、i386 `-m32` ABI 探针）——本轮库源码零改动、正测未改，故未重跑 1.1.10 已记录的头矩阵/32 位探针；严格档逐 TU 独立编译仅由 ctest 全量 509 项覆盖（构建 0 warning/0 error）。
- 未运行 `tools/coverage_report.py --module algorithm --gate`（契约覆盖率口径以 1.1.10 报告为准；本轮未新增/删除契约行与正测）。
- 未改 `docs/验证/1.1.11/README.md`、`docs/验证/README.md`、`CHANGELOG.md`、共享 `docs/test-contract/cxx14.md`、`docs/1.1.10/` 历史报告与任何 `include/`/`src/` 文件。
- 未对 `random_shuffle` 重新引入负向（按 N3 释放）；未新增宿主 `std::` 探针文件（探针为一次性命令执行，结论已写入本报告与契约 §16，不入库）。
