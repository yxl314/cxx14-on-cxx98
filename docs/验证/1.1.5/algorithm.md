# algorithm 模块 · 1.1.5 属性审计报告（noexcept / throw() / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.5 / **异常规范（noexcept / throw() 申报与真实性）** |
| 模块 | `algorithm`（`include/cxx14/algorithm/**`、`tests/unit/algorithm/**`、`tests/cxx14/algorithm/**`）；只读核对 container 归属的 `include/cxx14/detail/container/algorithm.hpp` |
| worktree / 分支 | 审计：`/home/honor/桌面/tmp/cxx14-115-worktrees/algorithm` / `ver115/algorithm`（基线 `84acc17ae`）；测试落地：`/home/honor/桌面/tmp/cxx14-iron-worktrees/g3` / `ver115/iron-g3`（基线 `b81b27b5f`）；最终态主仓 `/home/honor/桌面/code/cxx14-on-cxx98`（`ver115/integration`，`a947fd5f5`；库侧异常规范统一 `c35c77914`） |
| 基线 | 1.1.4 `84acc17ae` |
| 参考 | C++14 标准 N4140 `[algorithms]` / `[numeric.ops]` / `[res.on.exception.handling]`；vendored GCC 6.4 `bits/stl_algo.h`、`bits/stl_algobase.h`、`bits/stl_numeric.h`、`bits/stl_heap.h`、`bits/stl_tempbuf.h`、`bits/move.h`（逐行核对，作为标准未规定项的契约选择基准）；C++98 实机抛异常传播 |
| 编译器 / 矩阵 | 本机 g++ 13.3.0 / clang++ 18.1.3，严格档 `-std=c++98`（unit）与 `-std=c++14`（cxx14 TU），`-Wall -Wextra -Werror -pedantic-errors`；其余平台矩阵由总验证轮统一执行 |
| 结论 | **P0 = 0**；P1/B = 0；P2 = 4 项（1 项测试覆盖已落实，3 项登记）。`algorithm.hpp`/`numeric.hpp` 公开面 **0 处**异常规范声明，与 C++14 及 GCC 6.4 对本模块算法**不声明 `noexcept`** 的基线一致；**144 项 `noexcept` 直接断言**（136 项算法/数值 API + 8 项 `vector<bool>` 代理路径）全部 `noexcept(cxx14::f(...)) == false`，统一登记「标准未规定/契约选择」（§2、§9.2）；C++98 抛异常传播 **84/84** 无 terminate。跨模块发现 4 项均在 move 模块：`move`/`move_if_noexcept` 由 move 1.1.5 落实 `CXX14_DETAIL_NOEXCEPT`（X-1/X-2），`swap` 条件规范登记 B（X-3），`swap` 标量/指针无重载为既有可观察面差异（X-4）；本模块未改他人文件。 |
| 测试 | `tests/cxx14/algorithm/algorithm_cxx14_noexcept_test.cpp`（306 行、12 TEST、144 条 `EXPECT_FALSE(noexcept(...))` + 4 处运行期断言）；`tests/unit/algorithm/exception_propagation_test.cpp`（310 行、7 TEST、84 条 `EXPECT_THROW`）。模块 **23 个目标**：22 unit + 1 cxx14；负向 `tests/negative/algorithm/` 11 文件（11 项） |
| 源码改动 | **无**。未改 `include/cxx14/**`（P0=0；P2 注释/文档仅登记，见 §5） |
| 结果 | 两编译器严格档：algorithm **23/23 PASS**（22 unit + 1 cxx14），0 警告 0 错误；与 iterator 合计 **43/43 PASS**；负向 algorithm **11/11 PASS**。按 lead 指令未跑全量 327 |

## 1. 审计口径与关键事实

### 1.1 P 级与判定口径

- **P0**（须修复）：C++14 合法用法被 `throw()`/错误规范破坏，或异常规范与 C++14 可观察属性不一致。具体到异常规范族：可抛函数误标 `throw()`（合法可抛用例触发 terminate）；C++14 条件 `noexcept` 被写成 `throw()`；C++14 **无条件** `noexcept` 缺失导致 `noexcept(expr)`/`is_nothrow_*` 误判；trait 申报 nothrow 而对应操作实际可抛；析构/move/swap/allocator 等关键路径的规范错误；`throw()` 函数体内存在可抛调用（含隐式调用）。
- **P1 / B**：C++98 语言不可精确表达、按策略登记的项。默认策略：C++14 **条件 `noexcept`** 在 C++98 无 `noexcept(expr)` 运算符与 `is_nothrow_*` trait → **省略 + 登记 B**；`noexcept` 运算符本身不存在 → 语言层 B，由 `tests/cxx14` 直接断言覆盖。判定 B 须给出 std 行为对照与省略理由，不得当 A。
- **P2**：契约/文档同步、注释不实、测试缺口、跨模块移交。
- **C++98 语义对照**：C++98 不写异常规范 = 可抛任意异常；C++14 不写 `noexcept` = potentially-throwing（`noexcept(expr) == false`）。因此"公开算法全部无异常规范"本身就是与 C++14 一致的声明；本族审计重点转向：是否存在误加 `throw()`、内部 helper 是否错误窄化、可观察 `noexcept(expr)` 是否与契约基线一致。

### 1.2 检查面与结构扫描

| 面 | 位置（当前行号） | 现状 | 判定 |
|---|---|---|---|
| `algorithm.hpp` 公开算法（非修改/修改/排序/堆/二分/集合/排列/`shuffle`/`for_each`/`generate` tag 重载等） | `include/cxx14/algorithm/algorithm.hpp`（2863 行） | **0 处** `noexcept`/`throw()`；`throw` 仅两处 `throw;` 重抛（`:426`、`:452`） | A（无规范，与基线一致） |
| `numeric.hpp` 5 族（`accumulate`/`inner_product`/`partial_sum`/`adjacent_difference`/`iota`，各含 2 形态） | `include/cxx14/algorithm/numeric.hpp`（181 行） | **0 处** | A |
| `_Temporary_buffer`（内部保留名，非公开 API） | `algorithm.hpp:363`（类）、`:393`（构造声明）、`:431`（构造定义）、`:458`（析构定义） | 无显式规范；C++14 析构隐式 `noexcept(true)` | A（内部；body 无显式抛出，见 §3） |
| `iter_swap` / `swap_ranges`（container 归属） | `include/cxx14/detail/container/algorithm.hpp:240` / `:253` | **0 处** | A（只读核对） |
| `min` / `max` / `minmax`（两值，container 归属） | `include/cxx14/detail/container/algorithm.hpp`（两值族）；`algorithm.hpp:2749`、`:2757` | **0 处** | A（只读核对；GCC 6.4 `std::min/max` 本无 `noexcept`，C++14 为 `constexpr`） |
| `__proxy_sort` 及 `vector<bool>` 代理路径 | `algorithm.hpp:1700`（`__proxy_iter_swap`）、`:1734`（`__proxy_sort`）、`:1752`（分派） | **0 处** | A（代理路径可抛，与基线一致） |
| `generate` 的 tag 重载调用点 | `algorithm.hpp:1074`、`:1084` 调用 `cxx14::move_if_noexcept(__gen.get())` | 本模块不声明规范；调用点继承 move 的无条件规范（§6 X-2） | A |
| `detail/container/algorithm.hpp` 其余 | 749 行 | **0 处** `noexcept`/`throw()` | A |

### 1.3 契约选择基准

C++14 `[algorithms]`/`[numeric.ops]` 对本模块公开算法**均未规定 `noexcept`**；vendored GCC 6.4 的 `stl_algo.h`/`stl_algobase.h`/`stl_numeric.h`/`stl_heap.h`/`stl_tempbuf.h` 中 `noexcept`/`throw()` 计数为 **0**；本机 libstdc++ 13 同样为 0。现代实现存在未规定项上的差异（例如 MSVC STL 对 `std::min/max/minmax` 标注了 `noexcept`），属于实现选择而非 C++14 契约。因此：

- 本模块全部 `noexcept` 可观察项按 **「标准未规定/契约选择」** 处理：以 C++14 + GCC 6.4 基线（公开算法不声明 `noexcept`）直接断言 `EXPECT_FALSE(noexcept(cxx14::f(...)))`，**不以宿主 `std` 作为 noexcept oracle**，保证全机同断言、不随宿主实现变化。
- 运行时结果、不变式与异常传播属标准强制语义：以直接断言（期望值/`is_sorted`/逐元素比较/`EXPECT_THROW`）锁定，见 §2.2、§3。
- 标准强制项与未规定项的逐项归类见 §9.2；测试侧口径见 §9.1。

## 2. C++14 异常规范清单与断言结果

### 2.1 逐族对照表

| 家族（TEST 分组） | 检查项数 | N4140 / GCC 6.4 基线 | `cxx14` 声明 | 直接断言结果 | 登记 |
|---|---:|---|---|---|---|
| 非修改序列（`NonModifyingQueries`） | 25 | 无 `noexcept` | 无 | 25/25 通过 | A；标准未规定/契约选择 |
| 修改/复制/移动/填充/生成（`ModifyingCopyMoveFillGenerate`） | 13 | 无 `noexcept` | 无 | 13/13 通过 | 同上 |
| 删除/替换/反转/旋转/唯一/划分（`RemovalReplaceReverseRotateUniquePartition`） | 21 | 无 `noexcept` | 无 | 21/21 通过 | 同上 |
| 排序/选择（`SortingAndSelection`：`sort`/`stable_sort`/`partial_sort`/`nth_element`/`is_sorted*`） | 14 | 无 `noexcept` | 无 | 14/14 通过 | 同上 |
| 二分查找（`BinarySearch`） | 8 | 无 `noexcept` | 无 | 8/8 通过 | 同上 |
| 归并/集合（`MergeAndSetOperations`） | 14 | 无 `noexcept` | 无 | 14/14 通过 | 同上 |
| 堆（`HeapOperations`） | 12 | 无 `noexcept` | 无 | 12/12 通过 | 同上 |
| `min`/`max`/排列（`MinMaxAndPermutation`，含两值 `min`/`max`/`minmax`、`*_element`、`next/prev_permutation`） | 18 | 无 `noexcept`（C++14 为 `constexpr`） | 无 | 18/18 通过 | 同上 |
| 数值（`NumericOperations`：`accumulate`/`inner_product`/`partial_sum`/`adjacent_difference`/`iota`） | 9 | 无 `noexcept` | 无 | 9/9 通过 | 同上 |
| `iter_swap` / `swap_ranges` / `shuffle`（`IterSwapAndShuffle`；前两者实现归 container） | 2 | 无 `noexcept` | 无 | 2/2 通过 | 同上 |
| `vector<bool>` 代理迭代器路径（`ProxyIteratorPaths`：`sort`/`stable_sort`/`partial_sort`/`nth_element`/`reverse`/`make_heap`/`iter_swap`/`swap_ranges`） | 8 | 无 `noexcept`；`std::vector<bool>` 路径亦非 noexcept | 无 | 8/8 通过 | 同上 |

合计 **136 项算法/数值 API 检查**（11 族，含 `iter_swap`/`swap_ranges`/`shuffle` 2 项）+ **8 项代理路径检查** = **144 条 `EXPECT_FALSE(noexcept(cxx14::f(...)))` 直接断言全部通过**。断言位于 `tests/cxx14/algorithm/algorithm_cxx14_noexcept_test.cpp`（`-std=c++14`）；`std::declval` 仅用于 `noexcept(...)` 的未求值操作数，`std::runtime_error` 仅用于异常传播用例。

### 2.2 运行时补充

`AlgorithmCxx14ProxyIterators.SortAndThrowPropagation` 验证 `cxx14::sort` 对 `cxx14::vector<bool>` 迭代器（`__proxy_sort` 分派）的输出按升序排列：`ASSERT_EQ` 尺寸、`EXPECT_TRUE(cxx14::is_sorted(...))`、循环内逐元素 `EXPECT_EQ(expected[i], static_cast<bool>(cv[i]))`（期望序列硬编码为 `{false,false,false,true,true,true,true}`，不与 `std::vector<bool>` 对拍），并用 `EXPECT_THROW(..., std::runtime_error)` 验证用户比较器抛出时异常从排序内部**传播到调用方**、不 terminate。

## 3. P0：无（P0 = 0）

**无 P0 条目，未改任何头文件。** 复核证据：

1. **声明层**：`include/cxx14/algorithm/algorithm.hpp`、`numeric.hpp` 中 `noexcept`/`throw()` 关键词出现 **0 次**；`throw` 仅有两处 `throw;` 重抛（`algorithm.hpp:426`、`:452`），分别位于 `__uninitialized_construct_buf` 与 `_Temporary_buffer` 构造的 `catch (...)` 清理块，语义为"清理后原样重抛"，不是异常规范。无任何 `throw()` 声明被误加或误用。
2. **条件/无条件规范**：本模块没有 C++14 无条件 `noexcept` 的公开算法（GCC 6.4 亦无），不存在"应写 `throw()` 而缺失"或"把条件规范写成 `throw()`"的 P0。
3. **trait / `move_if_noexcept` 影响**：algorithm 不提供 `is_nothrow_*` trait；无 `noexcept` 声明即不会被 trait 误判为 nothrow。`generate` 的 tag 重载（`algorithm.hpp:1074`、`:1084`）调用 `cxx14::move_if_noexcept(__gen.get())` 属于 move 模块语义（§6 X-2），algorithm 侧不引入规范声明。
4. **`throw()` 内可抛调用**：不存在 `throw()` 函数体，故无"`throw()` 内隐含可抛调用"风险。唯一隐式 `noexcept(true)` 的析构是 `_Temporary_buffer::~_Temporary_buffer`（`algorithm.hpp:458`）：body 仅逐元素 `__destroy_one` 与 `__return_temporary_buffer`，不主动抛；元素析构抛出会 terminate，与标准语义相同。其构造（`algorithm.hpp:431`）在异常时释放 buffer 并重抛，供 `stable_sort`/`inplace_merge` 等使用；既有 `exception_fallback_test.cpp` 覆盖 buffer 不足回退路径。
5. **运行时传播**：C++98 单测 84/84（§7.2）覆盖排序（`sort`/`stable_sort`/`partial_sort`/`nth_element`）、堆、二分/归并/集合、`min`/`max`/排列、谓词/比较器/生成器/引擎、元素赋值与 tag 移动、`iter_swap`/`swap_ranges`、`__proxy_sort`；全程无 terminate、异常均到达 `EXPECT_THROW`。`__proxy_sort` 的 `__proxy_iter_swap` 为按值交换（代理引用），异常由代理赋值/比较器抛出并透传，不吞异常。

## 4. P1 / B 登记

**本模块无 P1/B 条目。** 理由：

- C++14 `[algorithms]`/`[numeric.ops]` 中本模块公开算法**没有任何 `noexcept` 声明**（无论无条件还是条件），GCC 6.4 实现亦为 0；`cxx14` 省略规范即与 C++14 的 potentially-throwing 语义一致 → 不存在"条件 `noexcept` 被省略"的 B。
- C++98 无 `noexcept` 运算符、无 `is_nothrow_*`，这是语言层普遍边界，由 `tests/cxx14` 的 144 条直接断言覆盖可观察面；algorithm 自身无公开 trait/类型，不单独登记。
- 内部 `_Temporary_buffer` 非公开 API（实现保留名），其隐式析构 `noexcept` 与 std 内部 `__temporary_buffer` 语义同类，不列 B。

## 5. P2 与测试面

### 5.1 P2 登记表

| 编号 | 内容 | 处置 |
|---|---|---|
| P2-1 | C++14 侧算法 `noexcept` 直接断言与 C++98 侧异常传播回归缺口 | **已落实**：`tests/cxx14/algorithm/algorithm_cxx14_noexcept_test.cpp`（12 TEST、144 条直接断言、4 处运行期断言）与 `tests/unit/algorithm/exception_propagation_test.cpp`（7 TEST、84 条 `EXPECT_THROW`）入库（§7.1）。 |
| P2-2 | `include/cxx14/algorithm/numeric.hpp:35-36` 注释称"C++98 词汇替换：constexpr/noexcept 去掉"，但 N4140、GCC 6.4 `bits/stl_numeric.h` 与本机 libstdc++ 13 该头均无 `constexpr`/`noexcept` 可去 | **仅登记，未改**（避免无谓头文件改动；后续可改为"GCC 6.4 numeric 无 constexpr/noexcept"）。 |
| P2-3 | 旧文档口径：`docs/API分析/api-comparison/algorithm.md:127` 仍把 "`noexcept`/`constexpr` 未表达" 作为"表示差异"归入语义等价结论；`docs/API分析/` 下算法相关文件无异常规范逐项记录 | **仅登记**：以本报告 §2/§6/§9 为异常规范口径；旧文档不在本模块写域。 |
| P2-4 | C++98 传播覆盖边界：`move`/`move_backward` 未用"赋值抛异常"类型测试（`cxx14::move` 返回 `tag<T>`，需元素具 tag 赋值；`ThrowAssign` 无 tag 赋值）；`stable_sort` 分配失败回退由既有 `exception_fallback_test.cpp` 覆盖 | **记录为已知边界**，非阻塞；tag 路径已由 `ThrowTag` 覆盖 `iter_swap`/`sort`/`reverse`。 |

### 5.2 测试文件与计数

| 文件 | 行数 | TEST | 断言计数 | 覆盖 |
|---|---:|---:|---|---|
| `tests/cxx14/algorithm/algorithm_cxx14_noexcept_test.cpp` | 306 | 12 | 144 条 `EXPECT_FALSE(noexcept(...))` + 4 处运行期断言：`ASSERT_EQ` 1、`EXPECT_TRUE` 1、`EXPECT_EQ` 1、`EXPECT_THROW` 1（共 147 EXPECT + 1 ASSERT_EQ） | 136 API + 8 代理路径的 noexcept 直接断言；`SortAndThrowPropagation` 输出/异常传播 |
| `tests/unit/algorithm/exception_propagation_test.cpp` | 310 | 7 | 84 条 `EXPECT_THROW` | C++98 实机异常传播不 terminate |
| `tests/negative/algorithm/*.cpp` | — | — | 11 文件 | 负向 API/边界（11 项，全部 PASS） |

- 模块测试目标合计 **23**：`tests/unit/algorithm/` 22 个测试目标（21 个既有 `*_test.cpp` + `exception_propagation_test.cpp`；辅助 TU `exception_fallback_test_allocation.cpp` 与本地 helper 头 `exception_fallback_test_allocation.hpp`、`support_algorithm_fixtures.hpp` 不单独成目标）+ `tests/cxx14/algorithm/` 1 个目标（`-std=c++14`）。回归目录 algorithm 无目标（仅 `.gitkeep`）。
- 测试源码零平台/编译器条件、零能力分档宏、零 `#if`（除 2 个本地 helper/支持头 `exception_fallback_test_allocation.hpp`、`support_algorithm_fixtures.hpp` 的 include guard）、零 `GTEST_SKIP`/条件早退；C++14 TU 由构建层语言能力门决定注册并以 `-std=c++14` 编译。

### 5.3 C++98 断言形态（只依赖本库等价物）

C++98 断言语句（含跨行）中 `std::` 出现 **0 次**；`std` 仅作输入数据/异常类型，断言 oracle 使用本库等价物或字面量。最终形态：

| 文件 | 最终断言形式 |
|---|---|
| `const_cv_test.cpp` | `cxx14::size_t`（`:104`）、`cxx14::distance`（6 处）；补 `<cxx14/cstddef.hpp>` |
| `copy_move_fill_test.cpp` | 交换断言使用 `cxx14::iter_swap` |
| `empty_range_edges_test.cpp` | `cxx14::size_t`（`:105`/`:107`） |
| `heap_select_paths_test.cpp` | `cxx14::size_t`（`:56`） |
| `hunt_round2_edges_test.cpp` | `cxx14::size_t` 断言（`:240`/`:245`）；`cxx14::back_inserter` 输出迭代器；注释中性化 |
| `ref_binding_test.cpp` | `cxx14::size_t`（`:162`/`:165`）；`cxx14::back_inserter` 输出迭代器；`:320` `cxx14::iter_swap` |
| `exception_fallback_test_allocation.{cpp,hpp}`、`modify_test.cpp` | 仅注释中性化；断言不变 |
| `exception_propagation_test.cpp` | 新增（7 TEST/84 EXPECT_THROW）；`std` 仅输入数据/异常类型 |

C++98 既有断言无删除、无弱化（期望值、比较关系与覆盖范围保持）。

## 6. 跨模块发现（move 模块）

以下 4 项由 `noexcept` 对照与通用探针暴露，**根因与修复均在 move 模块**（`include/cxx14/move/move.hpp`）；本模块未改他人文件。当前状态：

| 编号 | 条目 | 参考基线（N4140 / GCC 6.4） | 本库当前状态与处置 |
|---|---|---|---|
| X-1 | `cxx14::move` 重载缺异常规范 | N4140 `[forward]`/`[move]` 要求无条件 `noexcept`；GCC 6.4 `bits/move.h:101` | **已由 move 1.1.5 落实**：`move.hpp:726`、`:747`、`:756`、`:764`、`:773`、`:776`、`:779`、`:782`、`:796`、`:812`、`:825` 共 11 处 `move` 重载全部使用 `CXX14_DETAIL_NOEXCEPT`（C++11+ 展开 `noexcept`，C++98 展开 `throw()`）；`noexcept(cxx14::move(x)) == true`。 |
| X-2 | `cxx14::move_if_noexcept` 无异常规范 | N4140 无条件 `noexcept`；GCC 6.4 `bits/move.h:121` | **已由 move 1.1.5 落实**：`move.hpp:876` 使用 `CXX14_DETAIL_NOEXCEPT`；实现按 `move_traits<T>::nothrow_move` 选 `tag<T>` 或 `const T&`，`nothrow_move=1` 时 tag 移动构造不抛；用户谎报 `nothrow_move=1` 时 terminate，与 std 对谎报 nothrow move 的语义一致。 |
| X-3 | `cxx14::swap`（类/数组两形态）无**条件** `noexcept` | 类：GCC 6.4 `bits/move.h:179-180` `noexcept(is_nothrow_move_constructible && is_nothrow_move_assignable)`；数组：`:184`/`:203` 条件 `noexcept` | 当前无规范：`move.hpp:1188`（类/联合）、`:1199`（数组）；前向声明 `:1058`/`:1062`。C++98 无可表达条件规范 → **move 报告登记 B**；本模块不依赖其标注。 |
| X-4 | `cxx14::swap` 仅对 class/union 与数组启用（`enable_if` `is_class_or_union` 且非 const/volatile，`move.hpp:1184-1189`）；标量/指针无 `swap(int&, int&)` 重载 | `noexcept(cxx14::swap(int&,int&))` 无可行重载；`cxx14::swap(C,C)` 可用 | **既有可观察面差异**（不属异常规范 P0；归 move/既有边界登记）；本模块不依赖。 |

**已核对且无需动作的相邻面**：

- `cxx14::addressof` 使用 `CXX14_DETAIL_NOEXCEPT`（`include/cxx14/detail/platform/support/addressof.hpp:36`；include 于 `:11`），与 GCC 6.4 `bits/move.h:135` 对齐；`iterator.hpp` 的 10 处 P0 规范见 iterator 报告，与 algorithm 无直接耦合。
- `container::less` 等比较器无 `noexcept`，与 GCC 6.4 `std::less` 一致（仅 C++14 transparent `<void>` 特化有标注）。
- `include/cxx14/detail/container/algorithm.hpp`（container 归属）0 处异常规范；`iter_swap`/`__move_assign` 不主动抛，异常由元素操作透传。
- `cxx14::forward<T>` 为受限转发 API（`forward(C&)` 形参显式时编译错，属 move 既有 B 边界），不与 `std::forward` 无条件 `noexcept` 直接对拍；本轮未列 mismatch。

## 7. 变更文件与验证

### 7.1 变更文件

| 文件 | 类型 | 内容 |
|---|---|---|
| `tests/cxx14/algorithm/algorithm_cxx14_noexcept_test.cpp` | C++14 TU（新增） | 306 行、12 TEST、144 条 `EXPECT_FALSE(noexcept(...))` + 4 处运行期断言（§2、§5.2） |
| `tests/unit/algorithm/exception_propagation_test.cpp` | C++98 unit（新增） | 310 行、7 TEST_F、84 条 `EXPECT_THROW` |
| `tests/unit/algorithm/const_cv_test.cpp`、`copy_move_fill_test.cpp`、`empty_range_edges_test.cpp`、`heap_select_paths_test.cpp`、`hunt_round2_edges_test.cpp`、`ref_binding_test.cpp` | 既有 C++98 unit | 断言改用本库等价物（§5.3） |
| `tests/unit/algorithm/exception_fallback_test_allocation.{cpp,hpp}`、`modify_test.cpp` | 既有 C++98 unit / helper | 注释中性化；断言不变 |
| `docs/验证/1.1.5/algorithm.md` | 报告 | 本文件 |
| `include/cxx14/**` | — | **未改**（algorithm 模块 0 处规范，无 P0） |

### 7.2 构建、测试与负向（最终验证记录）

环境：Ubuntu 24.04 aarch64，`g++ 13.3.0`、`clang++ 18.1.3`、CMake 3.28.3；构建目录 `/home/honor/桌面/tmp/cxx14-iron-g3-build-gcc`、`/home/honor/桌面/tmp/cxx14-iron-g3-build-clang`（out-of-tree，不入库）。验证在测试落地树（`ver115/iron-g3`，`a8e45c86e` + `f01189196`）执行；该树与当前集成树 `tests/{unit,cxx14,regression,negative}/{algorithm,iterator}` 逐字节一致。集成侧头文件以 `CXX14_DETAIL_NOEXCEPT` 表达规范（C++98 展开 `throw()`，C++11+ 展开 `noexcept`；见 `include/cxx14/detail/platform/compiler/noexcept_spec.hpp:23-28`），对 `noexcept(...)` 的可观察语义与测试预期一致。

```bash
WT=/home/honor/桌面/tmp/cxx14-iron-worktrees/g3
cmake -G Ninja -S "$WT" -B /home/honor/桌面/tmp/cxx14-iron-g3-build-gcc \
      -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_CXX14_TESTS=ON \
      -DCMAKE_CXX_FLAGS="-Wall -Wextra -Werror -pedantic-errors"
ninja -C /home/honor/桌面/tmp/cxx14-iron-g3-build-gcc -j2 $(cat /tmp/g3_targets.txt)
# 43 个 algorithm/iterator 目标（37 unit + 4 cxx14 + 2 regression）；0 警告 0 错误

ctest --test-dir /home/honor/桌面/tmp/cxx14-iron-g3-build-gcc \
      -R "unit_algorithm_|unit_iterator_|cxx14_algorithm_|cxx14_iterator_|regression_iterator_" \
      --output-on-failure -j2
# 100% tests passed, 0 tests failed out of 43

python3 tools/run_negative_tests.py --repo "$WT" --cxx g++ --jobs 2 --filter algorithm
# algorithm：11 项，FAIL 0；iterator：9 项，FAIL 0
```

- **GCC 严格档**：43 目标构建 **0 警告 0 错误**；ctest **43/43 PASS**，其中 algorithm **23/23**（22 unit + 1 cxx14）；负向 algorithm **11/11 PASS**、iterator **9/9 PASS**。
- **Clang 严格档**（`CXX=clang++` 同 flags）：43 目标构建 **0 警告 0 错误**；ctest **43/43 PASS**（algorithm 23/23）；负向 algorithm **11/11 PASS**、iterator **9/9 PASS**。
- C++98/C++14 模式由 CMake 源码级 `-std=c++98` / 构建层 C++14 语言模式注册（`-std=c++14`）施加；`tests/cxx14/**` 经 GLOB 自动注册（默认 `AUTO` 按语言能力探测，构建时 `CXX14_ENABLE_CXX14_TESTS=ON` 强制）。集成侧 `tests/CMakeLists.txt` 由铁面门禁提交 `46c7a7697` 收口（构建基线集中在 `cmake/cxx14_cmake_compat.cmake`，无测试侧宏注入/分档）；本模块测试文件未改，目标名/数量不变。

### 7.3 仓库工具自检

在测试落地分支的旧版工具口径下（参考）：`check_license_headers` total=894 derived=68 self=826 bad=0；`check_test_includes` PASS（1126 条 cxx14 include，21 头）；`test_purity` 8 项 FAIL 0；`check_contract_refs` 23 项 FAIL 0。集成后 `tests/CMakeLists.txt` 与 `tools/test_purity.py` 已由 lead 更新为铁面最终口径，测试源码侧事实见 §9.1。

## 8. 风险、边界与 1.1.6 交接

1. **未规定项的契约基准**：本模块全部 `noexcept` 断言取 C++14/GCC 6.4「不声明」基线；现代实现的未规定差异（如 MSVC STL 对 `std::min/max/minmax` 标 `noexcept`）不进入断言。若未来调整契约基准，须同步 §2/§9.2 与 144 条断言。
2. **验证范围**：本轮仅本机 g++ 13.3 / clang++ 18.1 严格档实测；完整 327 项未跑（按 lead 指令）；跨平台矩阵由总验证轮统一执行。C++14 测试由构建层语言能力门决定注册（不支持 C++14 的机器不注册，不跳过、不改断言）。
3. **C++98 传播覆盖边界**：84 项覆盖各 family 主路径、谓词/比较器/生成器/引擎/元素赋值/tag 移动与 `__proxy_sort`，不穷尽全部模板实例化；`move`/`move_backward` 的赋值抛异常路径未测（P2-4）；`shuffle` 测运行时异常传播（引擎抛），随机源分布不属本族。
4. **跨模块**：X-1/X-2 已由 move 1.1.5 落实；X-3 登记 move B；X-4 为既有可观察面差异；本模块断言不依赖宿主 `std` 或这些修复结果，无跨模块红。
5. **文档/注释**：P2-2（`numeric.hpp:35-36` 注释）与 P2-3（旧 API 分析口径）仅登记未改。
6. **1.1.6 交接**：无待办代码。若后续为本模块新增任何 `noexcept` 标注，须按 §1.3/§9.2 的契约选择重新审计并同步 144 条直接断言与 A/B 登记。
7. **负向/命名**：algorithm 负向 11 文件（11 项）全部 PASS；本模块 P0=0，无新增负向。测试目标名由 CMake 按 `cxx14_test_<相对路径/→_，去 .cpp>` 生成（C++14 TU 如 `cxx14_test_cxx14_algorithm_algorithm_cxx14_noexcept_test`、unit 如 `cxx14_test_unit_algorithm_exception_propagation_test`）。

## 9. 测试侧铁面口径与最终验证（2026-12-19）

### 9.1 最终口径

- 测试侧**零平台/编译器宏、零能力分档、零 `#if`（include guard 除外）、零跳过/放宽**：`tests/unit/algorithm`、`tests/negative/algorithm`、`tests/cxx14/algorithm` 不引用 trait 精确性/标准等级/编译器分支宏，不含 `GTEST_SKIP` 或条件早退；标准模式仅由构建层对 `tests/cxx14/**` 施加 `-std=c++14`。
- **C++14 标准对拍/直接断言统一在 `tests/cxx14/algorithm/algorithm_cxx14_noexcept_test.cpp`**（`-std=c++14`）：本模块标准未规定项为全部 `noexcept` 可观察项，按契约选择统一为 144 条直接断言 `EXPECT_FALSE(noexcept(cxx14::f(...)))`（§9.2）；运行时结果与异常传播以直接断言锁定。
- **C++98 单测只做本库契约直接断言**：断言语句中 `std::` 0 次（`std` 仅作输入数据/异常类型），由 `exception_propagation_test.cpp`（84 条 `EXPECT_THROW`）与既有 unit 断言承担；断言未删未弱化。
- 负向用例 11 项全部 PASS、未删未弱化；测试文件与验证树 `ver115/iron-g3` 逐字节一致。

### 9.2 标准强制项对拍与契约登记项

| 项 | 标准 / 参考基线 | 最终测试处置 | 登记 |
|---|---|---|---|
| 公开算法/数值 API 的 `noexcept`（144 项检查：136 API + 8 代理路径） | C++14 `[algorithms]`/`[numeric.ops]` 未规定；GCC 6.4 该五头 0 处；本机 libstdc++ 13 亦 0；MSVC STL 对 `min/max/minmax` 的标注属实现选择 | cxx14 侧 144 条直接断言 `EXPECT_FALSE(noexcept(cxx14::f(...)))` | **标准未规定/契约选择**（取 C++14 + GCC 6.4 基线：不声明 noexcept；不依赖宿主 `std`） |
| 运行时结果、不变式、异常传播（排序/重排/查找/堆/数值/排列/代理） | C++14 强制语义 | `SortAndThrowPropagation` 硬编码升序期望 + `is_sorted` + 逐元素 `EXPECT_EQ`；C++98 侧 84 条 `EXPECT_THROW`（不 terminate） | **标准强制项**（直接断言，不以宿主 `std` 为 oracle） |
| `_Temporary_buffer` 析构隐式 `noexcept(true)`（内部） | C++14 析构默认；GCC 6.4 `__temporary_buffer` 同类 | 既有 `exception_fallback_test.cpp` 覆盖 buffer 不足回退路径 | 内部边界（A） |
| `iter_swap`/`swap_ranges`、`min/max/minmax` 两值实现（container 归属） | C++14 未规定 noexcept；GCC 6.4 同 | 只读核对 0 处规范；其 `noexcept(...)` 已由 144 条直接断言覆盖（`iter_swap` 2 项、`min/max/minmax` 6 项） | **标准未规定/契约选择**（归 container 独立审计；本模块只读） |

### 9.3 最终计数与两编译器复核

| 检查 | GCC 13.3 | Clang 18.1 |
|---|---|---|
| algorithm 目标构建（23：22 unit + 1 cxx14） | RC=0，0 警告 0 错误 | RC=0，0 警告 0 错误 |
| `ctest` algorithm（23） | 23/23 PASS | 23/23 PASS |
| 与 iterator 合计（43） | 43/43 PASS | 43/43 PASS |
| 负向 algorithm / iterator | 11/11 PASS；9/9 PASS | 11/11 PASS；9/9 PASS（同语义诊断措辞覆盖，见 iterator 报告） |

日志与构建目录在 `/home/honor/桌面/tmp/cxx14-iron-g3-build-{gcc,clang}`（out-of-tree，不入库）。

### 9.4 整改历史（已废止）

- 1.1.5 初期 `algorithm_cxx14_noexcept_test.cpp` 以宿主 `std` 为 noexcept oracle，使用本地 `CXX14_NOEXCEPT_EQ` 宏（129 处调用）与 `CXX14_TEST_STD_LEVEL` 自检；五机二轮曾因 MSVC STL 对 `std::min/max/minmax` 的标注差异，把 6 条 `std` 对拍改为仅断言本库非 noexcept（`d74c9f92e`/`412c94f85`）。
- `a8e45c86e`（G3）：144 项对拍全部改为直接契约断言；`SortAndThrowPropagation` 改为硬编码期望序列的直接断言；C++98 断言中的 `std::` 依赖改为本库等价物/字面量；删除 `CXX14_TEST_STD_LEVEL`、`CXX14_NOEXCEPT_EQ` 等本地宏/门控；`f01189196`（R11）移除 `copy_move_fill_test.cpp` 未使用的 `<algorithm>` include。
- 集成侧 `c35c77914`：库侧无条件规范统一为 `CXX14_DETAIL_NOEXCEPT`（C++98 展开 `throw()`，C++11+/MSVC 1900+ 展开 `noexcept`），覆盖 move/iterator/`addressof`；algorithm 公开头 0 处规范、未改。
- 上述历史处置不改变最终测试语义；最终状态以 §9.1–§9.3 为准。
