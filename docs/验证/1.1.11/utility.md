# 1.1.11 负向测试修订 · utility 模块报告

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.11 负向测试修订（N1/N2/N3 重分类） |
| 模块 | `utility`（`include/cxx14/utility/**`、`include/cxx14/detail/container/pair.hpp`） |
| 任务 | task-276（原 owner w118b-7，QUOTA 后由 lead 收口） |
| 分支 / 基线 | `ver1111/integration`，1.1.10 发布后基线 `40de7fe5` |
| 参考 | C++14 N4140 `[utility]`/`[pair]`/`[pair.astuple]`/`[integer.seq]`/`[utility.swap]`；GCC 6.4 `third_party/gcc-6.4/include/c++/6/utility`、`bits/stl_pair.h`；宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` |
| 结论 | 负向 **26 条 → 24 条**；N1 **20 条**、N2 **4 条**、**N3 0 条**（另删 2 条非 `neg_` 旧形状用例，N3 清零）；库/正测/CMake 零改动 |
| 改动 | 删 2 条非 `neg_` N3；24 条补 `1.1.11 N1/N2 依据` 注释；`docs/test-contract/utility.md` §0/§3/§16；本报告 |
| 状态 | **完成**（已实测回填） |

## 0. 结论摘要

- 对 utility 原 26 个负向文件逐条判定：**N1 20、N2 4、N3 0**；另 2 条非 `neg_` 旧形状用例被 worker 判 N3 并已删除，故 N3 清零、目录 26→24。
- **N3 删除 2 条（非 `neg_`）**：`pair_piecewise_ctor_not_provided.cpp`（锁 `pair` 不提供 C++14 `[pair.piecewise]` 合法构造；1.1.9 已实现 `piecewise_construct`，用例过时）、`rel_ops_not_provided.cpp`（锁 `cxx14` 不导出 `rel_ops`，公开面/政策项，非 C++14 要求）。
- **N2 4 条**：`neg_cxx98_pair_default_ctor_no_default_element.cpp`（C++98 语言边界）、`neg_utility_not_overaligned.cpp`（B2 对齐边界）、`neg_utility_thread_local_no_default_ctor.cpp`（B3/K1 TLS 载体边界）、`swap_scalar_boundary.cpp`（B 类：本库刻意不重载标量 `swap` 以避免二义）。
- **N1 20 条**：`get` 越界/歧义、`index_sequence`/`make_integer_sequence` 越界/负长度、`make_pair` move-only 拒绝、`pair` 拷贝构造/拷贝赋值删除、默认构造约束/显式元素、`override` 非虚、`piecewise` 显式、五个非多态形状锁定、`pair_const_assign`、`pair_noncopy_copy_ctor`、`pair_tag_ctor_requires_constructible`。
- 契约 A/B 39 行（A19/B20）不变；负数总目录 24，N3 清零。
- 库源码/正测/CMake 0 改动；`git diff --check` rc=0；仅动负向、契约与本报告。

## 1. 判定规则（口径）

| 类 | 含义 | 处理 |
|---|---|---|
| N1 | C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同样拒绝 | 保留；补 C++14 条款/源码锚点 + 真实诊断 |
| N2 | C++14 合法但 C++98 不可表达，或 B 类边界（库明确不提供/限制） | 保留；登记替代写法/边界 |
| N3 | 锁定本应支持的 C++14 合法接口、旧契约/实现形状 | 删除/改写 |

- `NEG-STD`：24 条保留项逐文件核对，14 条 `NEG-STD: c++14`、1 条 `c++98`、其余默认 C++98；删除项均为默认 C++98。
- 依据顺序：C++14 条款 → GCC 6.4 源码锚点/公开面 → 宿主 std 探针 → 真实编译诊断。

## 2. 24 条分类总表

| # | 用例文件 | 判定 | 依据 / 处理 |
|---|---|---|---|
| 1 | `get_out_of_range.cpp` | **N1** | `pair` 越界 `get` 无匹配；C++14 `[pair.astuple]`/GCC 6.4 同拒。保留 |
| 2 | `get_type_ambiguous_pair.cpp` | **N1** | 同型元素 `get<int>(pair<int,int>)` 歧义；C++14/GCC 6.4 同拒。保留 |
| 3 | `index_sequence_out_of_range.cpp` | **N1** | 序列无第 I 元素，incomplete 硬错；C++14/GCC 6.4 同。保留 |
| 4 | `make_integer_sequence_negative_length.cpp` | **N1** | 负长度 ill-formed；GCC 6.4/宿主 std 同。保留 |
| 5 | `make_integer_sequence_out_of_range.cpp` | **N1** | `signed char` 越界 200 被拒绝；宿主 std 同。保留 |
| 6 | `make_pair_move_only_rejected.cpp` | **N1** | `make_pair` 左值 move-only 走删除拷贝；C++14/GCC 6.4 同。保留 |
| 7 | `neg_cxx14_index_sequence_polymorphic.cpp` | **N1** | 1.1.7 正向断言 `index_sequence` 非多态；无虚函数 ABI 边界。保留 |
| 8 | `neg_cxx14_integer_sequence_polymorphic.cpp` | **N1** | 同上，`integer_sequence` 非多态。保留 |
| 9 | `neg_cxx14_pair_copy_assign_deleted.cpp` | **N1** | 不可赋值元素使 `pair` 拷贝赋值删除（GCC 6.4 `stl_pair.h:362-378` deleted 分支）。保留 |
| 10 | `neg_cxx14_pair_copy_ctor_deleted.cpp` | **N1** | 不可拷贝元素使 `pair` 拷贝构造隐式删除（GCC 6.4 `stl_pair.h:288`）。保留 |
| 11 | `neg_cxx14_pair_default_ctor_explicit_element_copy_list.cpp` | **N1** | 显式默认构造元素不可拷贝列表初始化；C++14/GCC 6.4 同。保留 |
| 12 | `neg_cxx14_pair_default_ctor_no_default_element.cpp` | **N1** | 元素不可默认构造时 `pair()` 不可用（BUG-UTILITY-009 回归）。保留 |
| 13 | `neg_cxx14_pair_override_not_virtual.cpp` | **N1** | `override` 只能标覆盖虚函数；`cxx14::pair` 无虚函数。保留 |
| 14 | `neg_cxx14_pair_piecewise_default_ctor_explicit.cpp` | **N1** | 显式默认构造元素不可拷贝列表初始化；C++14 `[pair.piecewise]` 同。保留 |
| 15 | `neg_cxx14_pair_polymorphic_with_final_element.cpp` | **N1** | 元素多态不使 `pair` 自身多态；1.1.7 正向边界。保留 |
| 16 | `neg_cxx14_piecewise_construct_tag_polymorphic.cpp` | **N1** | `piecewise_construct_t` 无虚函数；1.1.7 正向边界。保留 |
| 17 | `neg_cxx14_tuple_size_pair_polymorphic.cpp` | **N1** | `tuple_size<pair>` 继承 `integral_constant` 且非多态；1.1.7 正向边界。保留 |
| 18 | `neg_cxx98_pair_default_ctor_no_default_element.cpp` | **N2** | C++98 档无法表达默认实参约束（K1 边界）；C++14 档由 #12 覆盖。保留 |
| 19 | `neg_utility_not_overaligned.cpp` | **N2** | B2：`pair` 自然对齐 == max(元素对齐)，1..256 over-aligned 存储边界。保留 |
| 20 | `neg_utility_thread_local_no_default_ctor.cpp` | **N2** | B3/K1：TLS 载体不豁免 `pair` 元素默认构造。保留 |
| 21 | `pair_const_assign.cpp` | **N1** | 含 `const` 成员的 `pair` 拷贝赋值不可用；C++14/GCC 6.4 同。保留 |
| 22 | `pair_noncopy_copy_ctor.cpp` | **N1** | 不可拷贝元素使 `pair` 拷贝构造不可用；C++14/GCC 6.4 同。保留 |
| 23 | `pair_tag_ctor_requires_constructible.cpp` | **N1** | tag 二参构造要求元素可构造（SFINAE）；C++14 同。保留 |
| 24 | `swap_scalar_boundary.cpp` | **N2** | B 类：本库刻意不重载标量 `swap` 以避免二义；C++14 合法但公开面收缩，替代 `cxx14::swap` 仅容器/对。保留 |

## 3. N3 删除清单（2 条非 `neg_`）

| 文件 | 原锁定 | 删除理由 | 契约处置 |
|---|---|---|---|
| `pair_piecewise_ctor_not_provided.cpp` | `pair` 不提供 C++14 `piecewise_construct` 构造 | 1.1.9 已实现 `piecewise_construct`，用例过时；且锁本应支持的合法接口 | 契约 §1.5 B4 保留；1.1.11 取消负向锁定 |
| `rel_ops_not_provided.cpp` | `cxx14` 不导出 `std::rel_ops` | `rel_ops` 是 C++98/14 标准设施，本库公开面/政策不导出，非 C++14 要求；旧形状锁 | 契约 §7 保留公开面说明；1.1.11 取消负向锁定 |

- 两条均已在 QUOTA 前由 worker 删除；本报告复核其 N3 定性并保留契约注记。删除后 24 条全部可归入 N1/N2。

## 4. 保留依据与诊断稳定性

- N1 20 条均有真实 g++/clang++ 编译失败诊断；`NEG-EXPECT` 未逐字绑定，实测 24/24 双编译器 PASS。
- N2 4 条均有 C/B 行与替代写法；`swap_scalar_boundary`、`neg_utility_not_overaligned`、`thread_local` 三条为 B 类边界，保留而非删除。
- 五个“非多态”负向与 1.1.7 正测同口径（库类型无虚函数，ABI/接口形状锁定）；不属“本应支持的合法接口”缺口。

## 5. 写域与零改动声明

- 写域：`tests/negative/utility/**`、`docs/test-contract/utility.md`、`docs/验证/1.1.11/utility.md`。
- **未改**：`include/cxx14/utility/**`、`include/cxx14/detail/container/pair.hpp`、`tests/unit/utility/**`、`tests/cxx14/utility/**`、`tests/CMakeLists.txt`、`tools/**`、其它模块文件。
- 24 条保留项只加首部 `1.1.11 N1/N2 依据` 注释，未改 `NEG-STD`/`NEG-EXPECT`/`NEG-LINE`/断言行；删除项为 2 个非 `neg_` 文件。

## 6. 验证记录

| 项 | 命令 | 结果 |
|---|---|---|
| 负向 g++ | `python3 tools/run_negative_tests.py --repo . --module utility --cxx g++` | **24/24 PASS**，FAIL 0 |
| 负向 clang++ | `... --cxx clang++` | **24/24 PASS**，FAIL 0 |
| 契约 | `python3 tools/check_contract_refs.py --repo . --module utility` | **5/5 PASS**（A/B 39 行不变） |
| 纯净度 | `python3 tools/test_purity.py --repo . --module utility --gate` | **16/16 PASS** |
| ctest | `ctest --test-dir /home/wpx/桌面/tmp/cxx14-1111-build-w118b-3 -R utility` | **23/23 PASS** |
| diff 卫生 | `git diff --check` | rc=0 |

## 7. 未执行声明

- 独立三机（centos6/win11/macos）未在模块任务内执行；按 1.1.11 发布口径在全部模块收口后统一跑 8 配置。
- 1.1.0–1.1.10 历史轮次未复跑；库源码/正测/CMake 零改动，不适用历史回归。
- 覆盖率门禁未重跑（负向文件不参与覆盖统计；utility 库零改动）。

## 8. 问题与备注

- 原 owner w118b-7 在 QUOTA 中断前已完成 2 条 N3 删除与 24 条注释/检查；本报告由 lead 接续复核并实测，未改动其删除判断。
- 目录计数 26→24；全仓负向总数相应下降，1.1.11 最终计数以全仓汇总为准。
- `rel_ops`/`piecewise_construct` 的公开面事实保留在契约 §7/§1.5，不因删除负向而扩展实现。

## 9. 结论

utility 模块 26→24，N3 清零（N1 20/N2 4/N3 0；另删 2 条非 `neg_` 旧形状），保留项全部有依据/替代写法，双编译器负向、契约、纯度、ctest 全过；库源码、正测、CMake 零改动。**完成**。
