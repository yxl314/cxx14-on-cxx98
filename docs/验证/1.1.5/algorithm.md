# algorithm 模块 1.1.5 属性验证（noexcept / throw / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 | **1.1.5**（属性族：`noexcept` / `throw` / 异常规范） |
| 模块 | `algorithm`（`include/cxx14/algorithm/**`、`tests/unit/algorithm/**`、`tests/cxx14/algorithm/**`）；只读核对 container 归属的 `include/cxx14/detail/container/algorithm.hpp` |
| worktree / 分支 | `/home/honor/桌面/tmp/cxx14-115-worktrees/algorithm` / `ver115/algorithm` |
| 基线 | 1.1.4 `84acc17ae` |
| 参考 | C++14 `[algorithms]` / `[numeric.ops]` / `[res.on.exception.handling]`；vendored GCC 6.4 `bits/stl_algo.h`、`bits/stl_algobase.h`、`bits/stl_numeric.h`、`bits/stl_heap.h`、`bits/stl_tempbuf.h`、`bits/move.h`；宿主 `g++ 13.3 -std=c++14` 的 `std::` 对拍；C++98 抛异常传播探针 |
| 审计维度 | 声明层异常规范（`noexcept`/`throw()`）；`is_nothrow_*` 与 `move_if_noexcept` 相关 trait/路径；`throw()` 内可抛调用与 terminate 风险；`__proxy_sort`/`vector<bool>` 代理引用路径；helper 与 `_Temporary_buffer` 内部边界 |
| 结论 | **本模块 P0 = 0**；P1/B = 0；P2 = 3。`algorithm.hpp`/`numeric.hpp` 公开面 **0 处**异常规范声明，与 C++14（及 GCC 6.4）对这些算法**不声明 `noexcept`** 的规范一致；**144 项 `noexcept` 对拍**（136 项算法/数值 API + 8 项代理迭代器路径）全部 `cxx14 == std == false`；C++98 抛异常传播 **84/84** 无 terminate。**跨模块发现 4 项（均在 move 模块，本模块未改他人文件）**：`move`/`move_if_noexcept` 缺无条件 `noexcept`（候选 P0）；`swap` 类/数组缺条件 `noexcept`（候选 B）；`swap` 对非类/指针无重载（既有可观察面差异）。 |
| 测试 | 新增 `tests/cxx14/algorithm/algorithm_cxx14_noexcept_test.cpp`（12 TEST：136+8 项 `noexcept` 对拍、代理路径运行时对拍与异常传播）；新增 `tests/unit/algorithm/exception_propagation_test.cpp`（7 TEST、84 项抛异常传播） |
| 源码改动 | **无**。未改 `include/cxx14/**`（P0=0；P2 注释不实仅登记，见 §5） |
| 结果 | 新增 2 目标 **19 TEST 全 PASS**（ctest #7、#316）；严格档 `-Wall -Wextra -Werror -pedantic-errors` 下 `g++ 13.3` / `clang++ 18.1` 对 C++98 unit 与 C++14 对拍均零警告通过；探针 `noexcept_matrix` 140 项 136 匹配/4 mismatch（全部 move，见 §6）、`propagate_cxx98` 84/84、`move_primitives_noexcept` 4 mismatch（全部 move）。按 lead 指令未跑全量 327；本模块未改头文件，既有测试面不受影响。 |

## 1. 审计口径与 P 级定义

- **P0**（须本轮修复）：C++14 合法用法被 `throw()`/错误规范破坏，或异常规范与 C++14 可观察属性不一致到错误程度。具体到异常规范族：可抛函数误标 `throw()`（合法可抛用例触发 terminate）；C++14 条件 `noexcept` 被写成 `throw()`；C++14 **无条件** `noexcept` 缺失导致 `noexcept(expr)`/`is_nothrow_*` 误判；trait 申报 nothrow 而对应操作实际可抛；析构/move/swap/allocator 等关键路径的规范错误；`throw()` 函数体内存在可抛调用（含隐式调用）。
- **P1 / B**：C++98 语言不可精确表达、按策略登记近似。审查范围 §3.1 默认策略：C++14 **条件 `noexcept`** 在 C++98 无 `noexcept(expr)` 运算符与 `is_nothrow_*` trait → **省略 + 登记 B**；`noexcept` 运算符本身不存在 → 语言层 B，由 `tests/cxx14` 对拍覆盖。判定 B 须给出 std 行为对照与省略理由，不得当 A。
- **P2**：契约/文档同步、注释不实、测试缺口、跨模块移交。

**C++98 语义对照要点**：C++98 不写异常规范 = 可抛任意异常；C++14 不写 `noexcept` = potentially-throwing（`noexcept(expr)==false`）。因此"公开算法全部无异常规范"本身就是与 C++14 一致的声明；本族审计重点转向：是否存在误加 `throw()`、内部 helper 是否错误窄化、以及可观察的 `noexcept(expr)` 是否与 std 一致。

**algorithm 模块 1.1.5 检查面**：

| 面 | 位置 | 现状 | 判定 |
|---|---|---|---|
| `algorithm.hpp` 公开算法（非修改/修改/排序/堆/二分/集合/排列/`shuffle`/`for_each`/`generate` tag 重载等） | `include/cxx14/algorithm/algorithm.hpp`（2863 行） | 0 处 `noexcept`/`throw()` | A（无规范，与 C++14 一致） |
| `numeric.hpp` 5 族（`accumulate`/`inner_product`/`partial_sum`/`adjacent_difference`/`iota`，各含 2 形态） | `include/cxx14/algorithm/numeric.hpp`（181 行） | 0 处 | A |
| `_Temporary_buffer`（内部保留名，非公开 API） | `algorithm.hpp:363`（声明）、`:431`/`:458`（定义/析构） | 无显式规范；C++14 析构隐式 `noexcept(true)` | A（内部；body 无显式抛出，见 §3） |
| `iter_swap` / `swap_ranges`（container 归属） | `include/cxx14/detail/container/algorithm.hpp:240` / `:253` | 0 处 | A（只读核对；对拍一致） |
| `min` / `max` / `minmax`（两值，container 归属） | `include/cxx14/detail/container/algorithm.hpp:375-397`；`algorithm.hpp:2749`/`:2757` | 0 处 | A（只读核对；GCC 6.4 `std::min/max` 本无 `noexcept`，C++14 为 `constexpr`） |
| `__proxy_sort` 及代理路径 | `algorithm.hpp:1734`（`__proxy_sort`）、`:1752`（分派） | 0 处 | A（`vector<bool>` 路径 `noexcept==false`、可抛，与 std 一致） |

**P0=0 的复核方式**（不只靠 grep）：(1) 声明层逐文件 grep `throw(`/`noexcept`（§7）；(2) 对 136 项算法/数值 API 与 8 项 `vector<bool>` 代理路径做 `noexcept(cxx14::f(...))` vs `noexcept(std::f(...))` 对拍；(3) C++98 实机抛异常：谓词/比较器/二元运算/生成器/引擎/元素赋值/tag 移动/代理排序共 84 项，验证"异常从算法内抛出 → 不被吞、不 terminate、调用方可捕获"；(4) 逐条核对内部 `catch(...)` 清理后 `throw;` 重抛路径。

## 2. C++14 异常规范清单与对照表

C++14 对 `[algorithms]` / `[numeric.ops]` 中本模块所有公开算法**均未声明 `noexcept`**；GCC 6.4 的 `stl_algo.h`/`stl_algobase.h`/`stl_numeric.h`/`stl_heap.h`/`stl_tempbuf.h` 中 `noexcept`/`throw()` 计数为 **0**。`cxx14` 公开算法同样 0 处声明。逐族对拍（`noexcept` 断言均为 `cxx14 == std == false`，无例外）：

| 家族（TEST 分组） | 检查项数 | C++14/`std` 规范 | `cxx14` 声明 | 对拍结果 | 判定 |
|---|---:|---|---|---|---|
| 非修改序列（`NonModifyingQueries`） | 25 | 无 `noexcept` | 无 | 25/25 一致 | A |
| 修改/复制/移动/填充/生成（`ModifyingCopyMoveFillGenerate`） | 13 | 无 `noexcept` | 无 | 13/13 一致 | A |
| 删除/替换/反转/旋转/唯一/划分（`RemovalReplaceReverseRotateUniquePartition`） | 21 | 无 `noexcept` | 无 | 21/21 一致 | A |
| 排序/选择（`SortingAndSelection`，含 `sort`/`stable_sort`/`partial_sort`/`nth_element`/`is_sorted*`） | 14 | 无 `noexcept` | 无 | 14/14 一致 | A |
| 二分查找（`BinarySearch`） | 8 | 无 `noexcept` | 无 | 8/8 一致 | A |
| 归并/集合（`MergeAndSetOperations`） | 14 | 无 `noexcept` | 无 | 14/14 一致 | A |
| 堆（`HeapOperations`） | 12 | 无 `noexcept` | 无 | 12/12 一致 | A |
| `min`/`max`/排列（`MinMaxAndPermutation`，含两值 `min`/`max`/`minmax`、`*_element`、`next/prev_permutation`） | 18 | 无 `noexcept`（C++14 为 `constexpr`） | 无 | 18/18 一致 | A |
| 数值（`NumericOperations`：`accumulate`/`inner_product`/`partial_sum`/`adjacent_difference`/`iota`） | 9 | 无 `noexcept` | 无 | 9/9 一致 | A |
| `iter_swap` / `swap_ranges` / `shuffle`（`IterSwapAndShuffle`） | 2 | 无 `noexcept` | 无 | 2/2 一致 | A |
| `vector<bool>` 代理迭代器路径（`ProxyIteratorPaths`：`sort`/`stable_sort`/`partial_sort`/`nth_element`/`reverse`/`make_heap`/`iter_swap`/`swap_ranges`） | 8 | 无 `noexcept`，`std::vector<bool>` 路径同样 `false` | 无 | 8/8 一致 | A |

合计 **136 项算法/数值 API 检查**（134 函数族 + `iter_swap`/`shuffle` 2 项）+ **8 项代理路径检查** = **144 项 `noexcept` 对拍全部一致**。`std::declval` 仅在 `noexcept(...)` 未求值操作数中使用（测试文件内定义 `template<class T> T declval();`，不依赖 C++11 的 `std::declval`）。

**运行时补充**：`AlgorithmCxx14ProxyIterators.SortAndThrowPropagation` 验证 `cxx14::sort` 对 `cxx14::vector<bool>` 迭代器（`__proxy_sort` 分派）的结果与 `std::vector<bool>` 对拍（7 项），并验证比较器抛 `std::runtime_error` 时异常从排序内部**传播到调用方**（`EXPECT_THROW`），不 terminate。

## 3. P0 修复

**无（P0 = 0）**，未改任何头文件。证据：

1. **声明层**：`include/cxx14/algorithm/algorithm.hpp`、`numeric.hpp` 中 `noexcept`/`throw()` 关键词出现 **0 次**；`throw` 仅有两处 `throw;` 重抛（`algorithm.hpp:426`、`:452`），分别位于 `__uninitialized_construct_buf` 与 `_Temporary_buffer` 构造的 `catch (...)` 清理块，语义为"清理后原样重抛"，不是异常规范。无任何 `throw()` 声明被误加或误用。
2. **条件/无条件规范**：本模块没有 C++14 无条件 `noexcept` 的公开算法（GCC 6.4 亦无），因此不存在"应写 `throw()` 而缺失"的 P0；也不存在把 C++14 条件规范写成 `throw()` 的 P0。
3. **`is_nothrow_*` / `move_if_noexcept` 影响**：algorithm 不提供 `is_nothrow_*` trait；无 `noexcept` 声明即不会被 `is_nothrow_*` 误判为 nothrow。`generate` tag 重载（`algorithm.hpp:1071-1090`）调用 `cxx14::move_if_noexcept(__gen.get())` 属于 **move 模块**语义（见 §6），algorithm 侧不引入规范声明。
4. **`throw()` 内可抛调用**：不存在 `throw()` 函数体，故无"`throw()` 内隐含可抛调用"风险。唯一隐式 `noexcept(true)` 的析构是 `_Temporary_buffer::~_Temporary_buffer`（`algorithm.hpp:458`，C++14 析构默认）：body 仅逐元素 `__destroy_one` 与 `__return_temporary_buffer`，不主动抛；元素析构抛出会 terminate 与 std 语义相同。其构造（`:431-455`）在异常时释放 buffer 并重抛，供 `stable_sort`/`inplace_merge` 等使用，`exception_fallback_test.cpp` 已覆盖 buffer 不足回退路径。
5. **运行时传播**：C++98 单测 84/84（§7）覆盖排序（`sort`/`stable_sort`/`partial_sort`/`nth_element`）、堆、二分/归并/集合、`min`/`max`/排列、谓词/比较器/生成器/引擎、元素赋值与 tag 移动、`iter_swap`/`swap_ranges`、`__proxy_sort`；全程无 terminate、异常均到达 `EXPECT_THROW`。`__proxy_sort` 的 `__proxy_iter_swap` 为按值交换（代理引用），异常由代理赋值/比较器抛出并透传，不吞异常。

## 4. P1/B 登记

**本模块无 P1/B 条目。** 理由：

- C++14 `[algorithms]`/`[numeric.ops]` 中本模块公开算法**没有任何 `noexcept` 声明**（无论无条件还是条件），GCC 6.4 实现亦为 0；`cxx14` 省略规范即与 C++14 的 potentially-throwing 语义一致 → 不存在"条件 `noexcept` 被省略"的 B。
- C++98 无 `noexcept` 运算符、无 `is_nothrow_*`，这是语言层普遍 B，由 `tests/cxx14` 的 `noexcept(expr)` 对拍证明可观察面一致；algorithm 自身无公开 trait/类型，不单独登记。
- 内部 `_Temporary_buffer` 非公开 API（实现保留名），其隐式析构 `noexcept` 与 std 内部 `__temporary_buffer` 语义同类，不列 B。

## 5. P2 与测试补充

| 编号 | 内容 | 处置 |
|---|---|---|
| P2-1 | `tests/cxx14/algorithm/` 缺失（1.1.4 时 algorithm 仅有 unit 测试；C++14 对拍缺口）；C++98 侧缺少系统性的"异常传播不 terminate"回归 | **已补**：新增 `tests/cxx14/algorithm/algorithm_cxx14_noexcept_test.cpp`（12 TEST）与 `tests/unit/algorithm/exception_propagation_test.cpp`（7 TEST、84 项 `EXPECT_THROW`）。原桌面探针 `propagate_cxx98.cpp` 的 84 项现已入库为黑盒 C++98 unit 测试。 |
| P2-2 | `include/cxx14/algorithm/numeric.hpp:35-36` 注释称"C++98 词汇替换：constexpr/noexcept 去掉"，但 GCC 6.4 `bits/stl_numeric.h` 与宿主 libstdc++ 13 的 `<numeric>` 均为 **0 处** `constexpr`/`noexcept`，实际无词汇可去 | **仅登记，未改**（避免无谓头文件改动；建议后续顺手改为"GCC 6.4 numeric 无 constexpr/noexcept，无需词汇替换"）。 |
| P2-3 | 旧文档口径：`docs/API分析/api-comparison/algorithm.md:127` 仍把 "`noexcept`/`constexpr` 未表达" 作为"表示差异"归入语义等价结论；`docs/API分析/` 下算法相关文件无异常规范逐项记录（0 处） | **仅登记**：1.1.5 汇总时以本报告 §2/§6 为异常规范口径；旧文档不在本模块可写范围。 |
| P2-4 | C++98 探针边界：`move`/`move_backward` 未用"赋值抛异常"类型测试（`cxx14::move` 返回 `tag<T>`，需元素具 tag 赋值；`ThrowAssign` 无 tag 赋值，探针已删该 2 行）；`stable_sort` 分配失败回退由既有 `exception_fallback_test.cpp` 覆盖 | **记录为已知边界**，非阻塞；tag 路径已由 `ThrowTag` 覆盖 `iter_swap`/`sort`/`reverse`。 |

## 6. 跨模块发现（move 模块，已移交）

以下 4 项由 `noexcept` 对拍/探针暴露，**根因与修复均在 move 模块**（`include/cxx14/move/move.hpp`）；本模块未改他人文件，特此移交 lead 与 move owner：

| 编号 | 发现 | 证据（本机 `g++ 13.3 -std=c++14` 对拍 vs `std`；GCC 6.4 参考） | 建议判定 |
|---|---|---|---|
| X-1 | `cxx14::move` 全部重载**无异常规范** | `noexcept(cxx14::move(x))=0` vs `noexcept(std::move(x))=1`（`C` 类与 `int` 左值均如此）；C++14 `[forward]`/`[move]`：`std::move` 无条件 `noexcept`；GCC 6.4 `bits/move.h:101` `noexcept`。`cxx14::move` body 仅返回 `tag<T>`/引用（`move.hpp` 立于 `tag` 构造用已 `throw()` 的 `addressof`，`:33`），无抛点，可对齐 `throw()` | **候选 P0**（move） |
| X-2 | `cxx14::move_if_noexcept` 无异常规范 | `noexcept(cxx14::move_if_noexcept(C&))=0` vs `std=1`；C++14 无条件 `noexcept`；GCC 6.4 `bits/move.h:121` `noexcept`。实现按 `move_traits<T>::nothrow_move` 选 `tag<T>` 或 `const T&`（`move.hpp:870-874`）；`nothrow_move=1` 契约要求 tag 移动构造不抛（`:831-844`），故可安全 `throw()`；用户谎报 `nothrow_move=1` 时 terminate 与 std 对谎报 nothrow move 的语义一致 | **候选 P0**（move） |
| X-3 | `cxx14::swap`（类/数组两形态）无**条件** `noexcept` | 平凡可拷贝类 `Gen`：`noexcept(cxx14::swap(a,b))=0` vs `std=1`；`int[2]`：`0` vs `1`；有用户拷贝构造的 `C`：`0` vs `0`（std 条件为 false）。GCC 6.4 `bits/move.h:179-180` 类 `noexcept(is_nothrow_move_constructible && is_nothrow_move_assignable)`、`:184`/`:203` 数组 `noexcept(__is_nothrow_swappable)` | **候选 B**（move；C++98 无 `noexcept(expr)`/`is_nothrow_*`，按 §3.1 默认省略+登记） |
| X-4 | `cxx14::swap` 仅对 class/union 与数组启用（`enable_if` `is_class_or_union`，`move.hpp:1156-1180`）；标量/指针/其他可移动类型 `swap(int&,int&)` 无匹配，而 `std::swap` 可用 | `noexcept(cxx14::swap(int&,int&))` 无可行重载编译失败；`cxx14::swap(C,C)` 可用 | 既有可观察面差异（不属异常规范 P0；若 1.1.4 未登记 B，请 move/lead 决定补通用重载或登记） |

**已核对且无需动作的相邻面**：

- `cxx14::addressof` 已 `throw()`（`include/cxx14/detail/platform/support/addressof.hpp:33`），与 GCC 6.4 `bits/move.h:135` `noexcept` 对齐（正向佐证）。
- `container::less` 等比较器无 `noexcept`，与 GCC 6.4 `std::less` 一致（`stl_function.h:380-387` 无 `noexcept`；仅 C++14 transparent `<void>` 特化 `:236-433` 有）。
- `include/cxx14/iterator/iterator.hpp` 无异常规范声明（仅注释）；`detail/container/algorithm.hpp`（container 归属）0 处异常规范，`iter_swap`/`__move_assign` 不主动抛，异常由元素操作透传。
- `cxx14::forward<T>` 为受限转发 API（`forward(C&)` 形参显式时编译错，属 move 1.1.4 已登记 B 边界），无法与 `std::forward` 无条件 `noexcept` 直接对拍；本轮未列 mismatch。

> 说明：上述 4 项**未写入**新增 C++14 对拍断言（否则本模块提交即为红）；仅探针与报告记录。待 move 修复 X-1/X-2（及 X-3 若按 B 关闭）后，可将 `swap_class`/`swap_array`/`move_if_noexcept`/`move_if_noexcept_class` 4 项纳入跨模块 `tests/cxx14` 对拍。

## 7. 验证命令与结果

环境：`g++ (Ubuntu 13.3.0-6ubuntu2~24.04) 13.3.0`、`clang++ 18.1.3`、`cmake 3.28.3`；构建/探针目录 `/home/honor/桌面/tmp/cxx14-115-probes/algorithm/`（out-of-tree，不入库）。

```bash
WT=/home/honor/桌面/tmp/cxx14-115-worktrees/algorithm
PB=/home/honor/桌面/tmp/cxx14-115-probes/algorithm

# 配置与构建（GLOB 自动注册；只构本模块新增目标；-j2 串行）
cmake -S "$WT" -B "$PB/build" -DCMAKE_BUILD_TYPE=Debug
cmake --build "$PB/build" --target cxx14_test_cxx14_algorithm_algorithm_cxx14_noexcept_test -j2
cmake --build "$PB/build" --target cxx14_test_unit_algorithm_exception_propagation_test -j2

# ctest 注册与结果（Test #7 / #316）
cd "$PB/build" && ctest -R "algorithm_(cxx14_noexcept|exception_propagation)" --output-on-failure
# 1/2 Test   #7: cxx14_test_unit_algorithm_exception_propagation_test ....... Passed 0.01 sec
# 2/2 Test #316: cxx14_test_cxx14_algorithm_algorithm_cxx14_noexcept_test ... Passed 0.00 sec
# 100% tests passed, 0 tests failed out of 2

# 运行计数
./tests/cxx14_test_unit_algorithm_exception_propagation_test   # 7 tests PASSED（84 项 EXPECT_THROW）
./tests/cxx14_test_cxx14_algorithm_algorithm_cxx14_noexcept_test  # 12 tests from 2 test cases PASSED

# 严格档（g++ 13.3 / clang++ 18.1；C++98 unit 与 C++14 对拍均零警告）
g++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -I include -I tests \
    -isystem third_party/googletest/include -isystem third_party/googletest \
    -c tests/unit/algorithm/exception_propagation_test.cpp -o /tmp/ep_unit.o
clang++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -I include -I tests \
    -isystem third_party/googletest/include -isystem third_party/googletest \
    -c tests/unit/algorithm/exception_propagation_test.cpp -o /tmp/ep_unit_clang.o
g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -DCXX14_TEST_STD_LEVEL=__cplusplus \
    -I include -isystem third_party/googletest/include -isystem third_party/googletest \
    -c tests/cxx14/algorithm/algorithm_cxx14_noexcept_test.cpp -o /tmp/ep_cxx14.o
clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -DCXX14_TEST_STD_LEVEL=__cplusplus \
    -I include -isystem third_party/googletest/include -isystem third_party/googletest \
    -c tests/cxx14/algorithm/algorithm_cxx14_noexcept_test.cpp -o /tmp/ep_cxx14_clang.o

# 一次性探针（位于 $PB，不随仓库提交）
g++ -std=c++14 -O0 -I "$WT/include" "$PB/noexcept_matrix.cpp" -o "$PB/noexcept_matrix" && "$PB/noexcept_matrix"
#   140 checks, 136 OK, 4 mismatch（swap_class/swap_array/move_if_noexcept/move_if_noexcept_class，全部 move）
g++ -std=c++98 -O0 -Wall -Wextra -I "$WT/include" "$PB/propagate_cxx98.cpp" -o "$PB/propagate_cxx98" && "$PB/propagate_cxx98"
#   passed=84 failed=0（无 terminate）
g++ -std=c++14 -O0 -I "$WT/include" "$PB/move_primitives_noexcept.cpp" -o "$PB/move_primitives_noexcept" && "$PB/move_primitives_noexcept"
#   4 mismatch：move(C)、move(int)、move_if_noexcept(C)、swap(int[2])；addressof 一致；swap(C,C) 一致（均 false）

# 声明层 grep（算法两个公开头 + container 归属 + iterator）
grep -nE 'throw[[:space:]]*\(|noexcept' include/cxx14/algorithm/algorithm.hpp \
  include/cxx14/algorithm/numeric.hpp include/cxx14/detail/container/algorithm.hpp \
  include/cxx14/iterator/iterator.hpp
#   algorithm.hpp: 仅 throw; 重抛 2 处（:426, :452）与 move_if_noexcept 标识符；无 noexcept/throw()
#   numeric.hpp / detail/container/algorithm.hpp / iterator.hpp: 0 处
```

> 注：C++98 严格档直编时 gtest 1.8.1 头须作为系统头（`-isystem`，CMake 侧本身以 SYSTEM 包含）；若用 `-I` 会把 gtest 自身的 variadic-macros/long-long/pedantic 噪声报成错误，非本模块代码问题。C++14 对拍直编不含 gtest 噪声。

## 8. 风险、边界与遗留

1. **GCC 6.4 仅源码级参考**：本轮在宿主 GCC 13.3/clang 18 上完成 `std::` 对拍，未在 GCC 6.4 实机运行对拍；GCC 6.4 `bits/move.h` 等结论来自 vendored 源码逐行核对；五机验证（含 GCC 6.4/centOS6、MSVC）待 lead 统一执行。
2. **五机严格验证待 lead**：按 `docs/1.1.5计划书.md` 由 lead 在五台机器上统一构建/测试（`-O2`、`-j2`）并出 `docs/验证/1.1.5-five-machine.md`；本报告仅本机结果。
3. **C++14 测试的旧编译器行为**：`tests/cxx14` 按 README 仅在支持 C++14 的编译器注册；MSVC 路径用 `_MSVC_LANG`，本轮未在 MSVC 实跑。
4. **探针覆盖边界**：C++98 传播 84 项覆盖家族主路径与 `__proxy_sort`，不能穷尽所有模板实例化；`move`/`move_backward` 的"赋值抛异常"路径未测（原因见 P2-4）；`shuffle` 仅运行时异常传播（引擎抛），未做"随机源分布"对拍（不属本族）。
5. **跨模块动作**：X-1/X-2 为 move 候选 P0，需 move owner 修复；X-3 需 move 报告登记 B；X-4 待 move/lead 定性。修复后建议把 4 项 move mismatch 加入跨模块对拍（如 `tests/cxx14/move/` 或合并对拍文件），本模块不越界修改。
6. **文档/注释**：`numeric.hpp:35-36` 注释不实（P2-2）与旧 API 分析口径（P2-3）未改，留待 1.1.5 汇总或后续清理。
7. **未跑全量**：遵循 lead 指令未跑全量 327；新增测试为独立目标，且未改 `include/cxx14/**`，不影响既有测试。

> **五机汇总轮补充 2（2026-12-19，MSVC）**：`AlgorithmCxx14Noexcept.MinMaxAndPermutation` 中两值 `min/max/minmax` 的 6 条 `std` 对拍在 MSVC STL 上失败（MSVC 给 `std::min/max/minmax` 标了 noexcept；GCC 6.4/N4140 无，libstdc++ 13 未标）。按参照 cxx14 保持非 noexcept，已将 6 条改为仅断言 `cxx14::min/max/minmax` 非 noexcept，不再与宿主 std 对拍；其余 18 条对拍与断言不变。
