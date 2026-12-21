# algorithm 模块 · 1.1.6 属性审计报告（constexpr / auto / 返回类型）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.6 / **constexpr / auto / 返回类型** |
| 模块 | `algorithm`（`include/cxx14/algorithm/**`、`tests/**/algorithm/**`）；只读核对 container 归属的 `include/cxx14/detail/container/algorithm.hpp`（`min`/`max` 两值族） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-111-base` / `ver116/integration`（基线 `2874aec4`，1.1.5 集成态） |
| 参考 | C++14 标准 N4140 `[alg.min.max]` / `[algorithms]` / `[numeric.ops]` / `[pairs.pair]`；vendored GCC 6.4 `bits/stl_algo.h`、`bits/stl_algobase.h`、`bits/stl_numeric.h`（`_GLIBCXX14_CONSTEXPR` 基线）；本机 libstdc++ 对拍（仅运行期/constexpr 值） |
| 编译器 / 矩阵 | 本机 `g++ 15.2.0` / `clang++ 22.1.2`；严格档 `-std=c++14`（cxx14 TU）与 `-std=c++98`（unit/兼容性），`-Wall -Wextra -Werror -pedantic-errors`；全量构建/多平台矩阵由 lead 最终轮统一执行 |
| 结论 | **本模块 P0 = 1 项已修**：极值 6 族（`min`/`max`/`min_element`/`max_element`/`minmax_element`/`minmax`，含 `[,comp]` 两形态）在 C++14 模式缺 `constexpr`（静默清空），已用 `CXX14_DETAIL_CONSTEXPR` 恢复（`algorithm.hpp` 10 处；`min`/`max` 四载在 container 写域，见 §2.2 X-1，已由 worker-7 修复）。**B = 3 项**（C++98/11 无 constexpr 关键字与 C++11 函数体限制；`auto`/`decltype(auto)`/尾置返回语法 C++98 不可表达；initializer_list 重载 C 类）。**P2 = 5 项**（契约计数与 #84 B→A 订正已落实；`numeric.hpp` 注释与旧 API 分析口径仅登记）。返回类型逐族核对与 C++14 标准一致，无返回类型 P0。 |
| 测试 | 新增 `tests/cxx14/algorithm/algorithm_cxx14_constexpr_return_test.cpp`（837 行、5 TEST、129 处 `static_assert` + 105 处 `EXPECT`）；既有 `algorithm_cxx14_noexcept_test.cpp`（306 行、12 TEST）回归；`tests/unit/algorithm/` 22 测试 TU + 1 辅助 TU（`exception_fallback_test_allocation.cpp`）/ 266 TEST（259 `TEST` + 7 `TEST_F`）；负向 `tests/negative/algorithm/` 11 项 |
| 源码改动 | `include/cxx14/algorithm/algorithm.hpp`（+15/−10：10 处 `CXX14_DETAIL_CONSTEXPR` + 极值节 1.1.6 注释）；`numeric.hpp` **未改**（C++14 标准本无 constexpr）；共享平台头/`tests/CMakeLists.txt`/根文档 **未改** |
| 结果 | g++/clang++ 严格档：新 cxx14 测试 **5/5 PASS**（编译 0 警告 0 错误）；既有 cxx14 noexcept 回归 12/12 PASS；unit 抽样 34/34 PASS；负向 **11/11 PASS**；C++98 卫生程序 g++/clang++ 编译+运行 exit 0；多标准头检查 g++ c++11/14/17/20、clang++ c++98/11/14 全 OK；`test_purity.py --gate` 16/16 PASS；`check_contract_refs.py` 5/5 PASS。按约束未跑全量 `build-1.1.6`/ctest（由 lead 最终执行）。 |

## 1. 审计口径与范围

### 1.1 P 级与判定口径（1.1.6）

- **P0**：①公开 API 在 C++14 标准中可/应 constexpr 且实现可常量求值，却被静默去掉；②返回类型可观察错误（const/volatile/引用/值/void/代理类型）；③C++14 模式无法编译/常量求值失败，或 `auto`/`decltype(auto)`/尾置返回产生错误推导；④C++98 模式被破坏。
- **P1 / B**：C++98 无法表达（`auto` 返回类型推导、`decltype(auto)`、尾置返回、C++11 单 `return` 的 constexpr 函数体限制、泛型 lambda 等）；须写清标准要求、本库边界、替代写法与测试证据，不得把 B 写成 A。
- **P2**：契约/文档计数与口径订正、注释不实、测试缺口、跨模块移交登记。
- **属性基线**：N4140 中 `<algorithm>` 仅 `min`/`max`/`minmax`/`min_element`/`max_element`/`minmax_element` 六族为 `constexpr`（`[alg.min.max]`，含 `[,comp]` 与 `initializer_list` 重载；后者本库 C 类不提供），其余 `<algorithm>` 与 `<numeric>` 全部 API 在 C++14 **不是** constexpr（C++17 起才逐步增加）。GCC 6.4 以 `_GLIBCXX14_CONSTEXPR` 标在同样的六族上。

### 1.2 检查面与结构扫描

| 面 | 位置（当前行号） | 1.1.6 前现状 | 判定与处置 |
|---|---|---|---|
| `algorithm.hpp` 极值 6 族 | `include/cxx14/algorithm/algorithm.hpp:139`（`__minmax_element` 前置声明）、`:2645/:2657`（`min_element` 2 载）、`:2670/:2682`（`max_element` 2 载）、`:2695/:2704/:2739`（`minmax_element`/`__minmax_element`/比较器版）、`:2753/:2761`（`minmax` 2 载） | **10 处均无 `constexpr`**（C++14 模式被静默清空） | **P0-1**：补 `CXX14_DETAIL_CONSTEXPR`（§2.1） |
| `min` / `max` 两值族（container 写域） | `include/cxx14/detail/container/algorithm.hpp:378/:385/:392/:399` | 4 载均无 `constexpr` | **X-1**：登记并通知 lead → worker-7（task-104）已修（§2.2） |
| `algorithm.hpp` 其余公开算法（查找/修改/排序/堆/二分/集合/归并/排列/`shuffle`/`for_each`/`generate` 等） | `algorithm.hpp` 全文（2868 行） | 无 constexpr | **A**：N4140 非 constexpr，保持不标（不得超前于 C++14 标准） |
| `numeric.hpp` 5 族（`accumulate`/`inner_product`/`partial_sum`/`adjacent_difference`/`iota`，各 2 形态） | `include/cxx14/algorithm/numeric.hpp`（181 行） | 无 constexpr | **A**：N4140 `[numeric.ops]` 均非 constexpr（GCC 6.4 亦无）；不标 |
| 返回类型族（全部公开 API） | `algorithm.hpp`/`numeric.hpp` | 与 C++14 标准一致 | **A**：逐族核对无差异（§1.3） |
| `auto` / `decltype(auto)` / 尾置返回推导点 | 全部公开 API（C++14 消费侧） | 可正常推导与引用绑定 | **A**：新 cxx14 TU 覆盖（§5.1） |
| `detail/container/algorithm.hpp` 其余（`copy`/`move`/`fill`/`equal`/`lexicographical_compare`/`iter_swap`/`swap_ranges` 等） | 同文件（container 写域，只读） | 无 constexpr | **A**：N4140 均非 constexpr，无需动作 |
| 负向用例 | `tests/negative/algorithm/` 11 文件 | 11 项 PASS | 1.1.6 不改负向；回归 11/11 PASS |

### 1.3 返回类型与属性基线核对（只读）

- **极值族**：`min`/`max` → `const T&`（两值，引用实参）；`minmax` → `pair<const T&, const T&>`（自 1.1.1 起；C++14 语义，`NonCopyable` const 对象可调用、成员绑定实参身份）；`min_element`/`max_element` → `_ForwardIterator`；`minmax_element` → `pair<_ForwardIterator, _ForwardIterator>`。与 N4140 `[alg.min.max]` 逐项一致。
- **pair 返回族**：`mismatch` → `pair<_InputIterator1, _InputIterator2>`；`partition_copy` → `pair<_OutputIterator1, _OutputIterator2>`；`equal_range` → `pair<_ForwardIterator, _ForwardIterator>`；均与标准一致。
- **数值族**：`accumulate`/`inner_product` → `_Tp`（init 类型，非 value_type）；`partial_sum`/`adjacent_difference` → `_OutputIterator`；`iota` → `void`；均与 `[numeric.ops]` 一致。
- **其余族**：查找/修改/排序/堆/二分/集合/归并/排列返回迭代器、输出迭代器、`bool`、`void` 或函数对象，与标准及 `docs/API分析` 参考 CSV 逐项无 DIFF。
- **`auto`/`decltype(auto)`/尾置返回**：C++14 下 `auto` 返回 `minmax` 保留 `pair<const T&, const T&>` 引用成员；`decltype(auto)` 返回 `min`/`max`/`minmax` 保留 `const T&`/引用对；尾置 `-> decltype(cxx14::minmax_element(...))` 与 API 返回类型一致（§5.1）。
- **依赖**：`minmax` 的 constexpr 依赖 `cxx14::pair` 构造/成员在 C++14 下为 constexpr（`include/cxx14/detail/container/pair.hpp`，utility 模块 1.1.6 写域，工作树已含该修改；见 §7）。

## 2. P0 修复

### 2.1 P0-1：极值 6 族 C++14 constexpr 被静默清空（本模块，已修）

- **现象**：C++14 模式下 `static_assert(cxx14::minmax(2, 1).first == 1)`、`static_assert(cxx14::min_element(kData, kData + 8) == kData + 1)`、`constexpr cxx14::pair<const int&, const int&> mm = cxx14::minmax(kA, kB);` 均编译失败（`minmax`/`min_element` 不是常量表达式）；`min`/`max` 两值族同样失败（X-1）。宿主 `std::min`/`std::max`/`std::minmax`/`std::min_element` 在同模式下全部可常量求值。
- **根因**：`algorithm.hpp` 自 C++98 基线起未对极值族标注 `constexpr`；1.1.6 前无 `CXX14_DETAIL_CONSTEXPR` 属性宏，C++14 模式与 C++98 同源码，属性被静默丢失。实现本身只用比较与三元/循环，对 `int`/指针/字面类型均可常量求值，属标准要求而缺失（N4140 `[alg.min.max]` 六族 `constexpr`）。
- **修法**：在 `algorithm.hpp` 的 10 处极值声明/定义前加 `CXX14_DETAIL_CONSTEXPR`（由 `platform.hpp`/`noexcept_spec.hpp` 带入，无需新增 include；C++14+ 展开 `constexpr`，C++98/11 展开为空）；未改函数体与 C++98 语义。`numeric.hpp` 与其余算法按标准保持非 constexpr。
- **修复前后可观察差异**：
  - 修复前：`static_assert(cxx14::minmax(kA, kB).first == 10)`、`static_assert(cxx14::min_element(kData, kData + 8) == kData + 1)`、`static_assert(cxx14::minmax_element(kData, kData + 8).first == kData + 1)` 编译失败。
  - 修复后：以上全部通过；`constexpr cxx14::pair<const int&, const int&> kMinMax = cxx14::minmax(kA, kB);` 的 `first`/`second` 分别绑定 `kA`/`kB`（`&kMinMax.first == &kA` 为常量表达式）；`min_element`/`max_element`/`minmax_element` 返回的指针在常量表达式中可比较；C++98 编译与运行结果不变（宏为空）。
- **代表项**：`tests/cxx14/algorithm/algorithm_cxx14_constexpr_return_test.cpp`（`ConstexprMinMaxFamily`/`ConstexprElementAlgorithms` 及命名空间作用域 110 处 `static_assert`）；§5.1。

### 2.2 X-1（跨模块 P0，container 写域）：`min`/`max` 四载缺 constexpr

- **现象**：`cxx14::min(a, b)`/`cxx14::max(a, b)`（含 `[,comp]`）在 C++14 下不可常量求值（`static_assert(cxx14::min(2, 1) == 1)` 失败）；实现位于 `include/cxx14/detail/container/algorithm.hpp`（container 写域，非本模块可改）。
- **处置**：登记 X-1 并 `send_message` 通知 lead → lead 转 worker-7（task-104）；worker-7 已在 `include/cxx14/detail/container/algorithm.hpp` 现 `:378/:385/:392/:399` 四载加 `CXX14_DETAIL_CONSTEXPR`（`constexpr_spec.hpp` 经 `functional.hpp` 带入，无新增 include）；container 侧新增 `tests/cxx14/container/container_cxx14_constexpr_test.cpp`（5/5 PASS，g++/clang++）、`all_headers` 多标准 OK，报告 `docs/验证/1.1.6/container.md` 记 A-CONTAINER-1.1.6-003。
- **本模块验证**：`algorithm_cxx14_constexpr_return_test.cpp` 中 `min`/`max` 两值族 constexpr、`const T&` 返回类型、与 `std::min`/`std::max` 常量对拍均通过（依赖该修复，已收紧）；本模块未改 container 文件。

## 3. P1 / B 登记表

| 编号 | 形态 | 标准要求（C++14） | 本库处置 / 边界 | 替代写法 | 证据 |
|---|---|---|---|---|---|
| B-1 | `CXX14_DETAIL_CONSTEXPR` 在 C++98/C++11 展开为空 | C++14 起六族为 constexpr；C++11 的 constexpr 函数体仅允许单 `return`，`minmax_element` 含循环/多语句无法在 C++11 如实标注 | 宏按标准模式展开：C++14+ 为 `constexpr`，C++98/11 为空（C++98 无该关键字；C++11 函数体限制不承诺）；C++14 行为 A（已修），C++98/11 为 B 边界 | C++98/11 消费侧按运行期调用（语义不变，无编译期求值）；C++14 侧用 `constexpr`/`static_assert` | 新 cxx14 TU（C++14 5/5）；C++98 卫生程序 exit 0；`platform/compiler/constexpr_spec.hpp` |
| B-2 | `auto` 返回类型推导 / `decltype(auto)` / 尾置返回类型 | C++14 语言特性（C++11 起 `auto`/尾置、C++14 起 `decltype(auto)` 与函数返回类型推导） | C++98 语法不可表达 → 语言层 B；API 本身无此语法，消费侧 C++14 推导结果与标准一致（A） | C++98 显式书写返回类型（本库 API 均显式返回类型）；C++14 用 `auto`/`decltype(auto)`/尾置 | 新 cxx14 TU `AutoAndDecltypeAutoDeduction`（`kTrailingMinmaxElement`/`kAutoMinmax`/`kDecltypeAutoMinmaxComp` 及引用绑定断言） |
| B-3 | `initializer_list` 极值重载（`min/max/minmax({...})`） | C++11 起 `[alg.min.max]` 提供 `initializer_list` 重载 | C++98 无法书写花括号实参语法 → 不提供（C 类，契约 #99，负向锁定；非本版新增） | 对数组/迭代器调用 `min_element`/`max_element`/`minmax_element` | 负向 `neg_minmax_initializer_list_not_provided.cpp` PASS；契约 #99 |
| C 类 | C++17 新增（`clamp`/`sample`/`for_each_n`/`reduce`/`gcd`/`lcm`/searcher 等） | 超出 C++14 目标 | 不提供（契约 #93-#98） | — | 负向 6 项 PASS |

> 本模块无“返回类型错误”类 P0/P1；`minmax` 引用对（#84）与 `min`/`max` 引用返回（#79/#80）均已为 A 类（见 §4.2 订正）。

## 4. P2 与测试 / 契约债

### 4.1 P2 登记表

| 编号 | 内容 | 处置 |
|---|---|---|
| P2-1 | 契约 `docs/test-contract/algorithm.md` 计数过时：公开头 2724/155 行（合计 2879）→ 实测 2868/181（合计 3049；`algorithm.hpp` 2863→2868 为 1.1.6 +15/−10 后）；测试目录 18 TU/212 TEST → 22 测试 TU + 1 辅助 TU（`exception_fallback_test_allocation.cpp`）/ 266 TEST（259 `TEST` + 7 `TEST_F`），且缺 `tests/cxx14/algorithm/`（2 TU/17 TEST）；A/B/C/D 89/4/8/1 → 90/3/8/1 | **已落实**：由 worker-7 task-124 契约同步（§0 概览与 §8 清单已按 2868/181/3049、22 测试 TU+1 辅助/266 TEST 更新；A/B 93 行、标记 353 个/26 文件，`check_contract_refs` PASS） |
| P2-2 | 契约 #84 `minmax` 仍为 B 且文案称「本库 C++98 按值返回 `pair<T,T>`」；实际自 1.1.1 起返回 `pair<const T&,const T&>`，1.1.6 补齐 constexpr | **已落实**：契约 #84 改 A（1.1.6 B→A），文案订正为引用对 + constexpr，补 `MinMaxReturnsReferencePair` 与新 cxx14 证据；§7.2 删去按值边界、§8 计数同步、§9/§10 历史保留并加说明、新增 §11 |
| P2-3 | `include/cxx14/algorithm/numeric.hpp:35-36` 注释称「C++98 词汇替换：constexpr/noexcept 去掉」，但 N4140/GCC 6.4 `bits/stl_numeric.h`/libstdc++ 13 该头均无 constexpr/noexcept 可去（1.1.5 P2-2 遗留） | **仅登记未改**（避免无谓头文件改动；非 1.1.6 属性缺失） |
| P2-4 | 旧 API 分析文档口径：`docs/API分析/api-comparison/algorithm.md:127` 把「`noexcept`/`constexpr` 未表达」归入语义等价（1.1.5 P2-3 遗留） | **仅登记**：以本报告 §1–§2 与契约 §11 为 1.1.6 口径；旧文档不在本模块写域 |
| P2-5 | 全量 ctest / 多平台矩阵未在本 worker 执行（遵守“不并发跑全量 `build-1.1.6`”约束） | **交接 lead**：最终轮统一 `cmake -S . -B build-1.1.6 -G Ninja` + build + ctest；本报告给出独立路径轻量真实验证（§6.2） |

### 4.2 契约订正要点（`docs/test-contract/algorithm.md`）

- 行数/用例计数、完成状态与 A/B/C/D 计数更新（A 90 / B 3 / C 8 / D 1，共 102 行；已由 worker-7 task-124 同步）。
- #79–#84 边界列补 1.1.6 constexpr 证据与 X-1 归属；测试证据列补 `tests/cxx14/algorithm/algorithm_cxx14_constexpr_return_test.cpp:TEST(AlgorithmCxx14ConstexprReturn, ConstexprMinMaxFamily)` 等。
- #84 由 B 升 A（`minmax` 引用对 + constexpr）；`initializer_list` 仍为 C 类（#99）。
- §7.2 删除「`minmax(2 值)` 按值返回 `pair<T,T>`」；§8 清单计数与负向 11/11 同步；§9/§10 历史 B 复核记录保留原文并注明已由 §11 覆盖；新增 §11「1.1.6 属性族复核（task-109）」。

## 5. 测试清单与结果

### 5.1 新增 C++14 测试 `tests/cxx14/algorithm/algorithm_cxx14_constexpr_return_test.cpp`

- 837 行；只 include 公开聚合头 `<cxx14/algorithm/algorithm.hpp>` + `<gtest/gtest.h>` + std 对拍头（`<algorithm>`/`<numeric>`/`<type_traits>`/`<utility>`）；无平台/编译器条件分支、无测试侧宏、无跳过。
- **5 个 TEST**（`AlgorithmCxx14ConstexprReturn`）：`ConstexprMinMaxFamily`（:544）、`ConstexprElementAlgorithms`（:592）、`AutoAndDecltypeAutoDeduction`（:654）、`PairReturningFamilies`（:709）、`NumericFamilies`（:762）；`// CONTRACT: algorithm:79`–`84` 标记贴首个 TEST。
- **129 处 `static_assert`**（命名空间作用域 110 + TEST 内 19）+ **105 处 EXPECT**（104 `EXPECT_EQ` + 1 `EXPECT_TRUE`）：
  - constexpr 编译期求值：`min`/`max`/`minmax`/`min_element`/`max_element`/`minmax_element` 六族（含 `[,comp]`、字面类型、`const` 不可拷贝对象、`constexpr` 数组/指针比较），与宿主 `std` 常量对拍；
  - 返回类型静态断言：`const T&`、`pair<const T&, const T&>`、迭代器/指针、`pair<It, It>`、`bool`/`void`/输出迭代器/函数对象/数值类型；
  - 运行期：`minmax` 引用身份（`&mm.first == &kA`）、`min`/`max`/`*_element` 值与 `std` 对拍、空区间/重复值/极值、`auto`/`decltype(auto)`/尾置推导与引用绑定、pair 返回族、numeric 5 族与自定义运算。

### 5.2 既有测试与工具结果

| 项 | 命令（要点） | 结果 |
|---|---|---|
| 新 cxx14 TU（g++） | `g++ -std=c++14 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Ithird_party/googletest/include tests/cxx14/algorithm/algorithm_cxx14_constexpr_return_test.cpp /tmp/cxx14-116-worker2/gtest_build/libgtest116w2.a -lpthread` | 编译 exit 0、**5/5 PASS** |
| 新 cxx14 TU（clang++） | 同上，`clang++` | 编译 exit 0、**5/5 PASS** |
| 既有 cxx14 noexcept 回归（g++） | 同上替换 `algorithm_cxx14_noexcept_test.cpp` | **12/12 PASS** |
| 单元测试回归（C++98 抽样） | `minmax_permutation_test` / `numeric_test` / `ref_binding_test` / `empty_range_edges_test`，`-std=c++98 -Wall -Wextra -Werror -isystem third_party/googletest/include -Iinclude -Itests ... -lgtest116w2 -lpthread` | 11/11、6/6、12/12、5/5 PASS |
| 负向用例 | `python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 2 --filter algorithm` | **11/11 PASS**（FAIL 0） |
| C++98 兼容卫生 | `/tmp/cxx14-116-worker2/algo_hygiene98.cpp`（`min_element`/`max_element`/`sort`/`iota`/`accumulate`），g++ 与 clang++ `-std=c++98 -Wall -Wextra -Werror -pedantic-errors -Iinclude` | 编译+运行 exit 0 |
| 多标准头检查 | g++ c++11/14/17/20、clang++ c++98/11/14 `-fsyntax-only` include `algorithm.hpp`+`numeric.hpp` | 全部 OK |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module algorithm --gate` | **16/16 PASS**（EXIT 0；R1/R9 首轮发现并修复后复跑） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module algorithm` | **5/5 PASS**（A/B 行 93、353 标记/26 文件；改契约后复跑） |

> 首轮门禁暴露并已修复：R1 禁 `#include <cxx14/algorithm/numeric.hpp>`（细头；numeric API 已由 `algorithm.hpp` 末尾带入，删除该行）；R9 把 TEST 体内带 `return` 的尾置返回/`decltype(auto)` lambda 误判为提前 return（三个推导点 lambda 移至匿名命名空间作用域，TEST 内仅调用与 `static_assert`）。修复后重编译 5/5 PASS 且门禁全绿。

## 6. 变更文件与验证证据

### 6.1 变更文件

| 文件 | 类型 | 内容 |
|---|---|---|
| `include/cxx14/algorithm/algorithm.hpp` | 修改（+15/−10） | 极值 6 族 10 处 `CXX14_DETAIL_CONSTEXPR`（`:139`、`:2645`、`:2657`、`:2670`、`:2682`、`:2695`、`:2704`、`:2739`、`:2753`、`:2761`）+ 极值节 1.1.6 注释；未改语义/C++98 兼容 |
| `tests/cxx14/algorithm/algorithm_cxx14_constexpr_return_test.cpp` | 新增 | 837 行、5 TEST、129 `static_assert` + 105 `EXPECT`（§5.1） |
| `docs/test-contract/algorithm.md` | 修改 | 概览计数、#79–#84 证据与 #84 B→A、§7.2/§8、§9/§10 说明、新增 §11（§4.2） |
| `docs/验证/1.1.6/algorithm.md` | 新增 | 本报告 |
| `include/cxx14/algorithm/numeric.hpp`、`tests/unit/algorithm/**`、`tests/negative/algorithm/**` | — | **未改** |
| 共享文件（`detail/platform/**`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG） | — | **未改**（无需求） |

### 6.2 验证环境与说明

- 环境：`Ubuntu 26.04.1 LTS` x86_64（`Linux 7.0.0-31-generic`）；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`（clang 默认使用 libstdc++ 15）；GCC 6.4 仅作仓库内源码对照（`third_party/gcc-6.4/`），未在宿主机运行；三机/六机待重跑/待验证。
- 独立路径：`/tmp/cxx14-116-worker2`（gtest 静态库 `gtest_build/libgtest116w2.a`、探针与卫生程序）；未使用/未并发触碰 `build-1.1.6`。
- 未执行项：全量 cmake build + ctest、多平台/多标准构建矩阵、覆盖率门禁（`coverage_report.py`）——按 brief 由 lead 最终轮执行；本报告不声称已跑。
- 未改 git 历史/分支/版本号/根文档/共享平台头；未 commit。

## 7. 跨模块发现、风险与 1.1.7 交接

1. **X-1（已闭环）**：`cxx14::min`/`max` 四载 constexpr 缺失，根因在 `include/cxx14/detail/container/algorithm.hpp`（container 写域）；已由 worker-7（task-104）修复（现 `:378/:385/:392/:399`），container 侧 5/5 与 `all_headers` 多标准 OK，报告 `docs/验证/1.1.6/container.md` A-CONTAINER-1.1.6-003。本模块新 cxx14 测试已收紧对 `min`/`max` constexpr 的断言。
2. **依赖（无待办）**：`minmax` constexpr 依赖 `cxx14::pair` 构造/成员在 C++14 下为 constexpr（`include/cxx14/detail/container/pair.hpp`，utility 模块 1.1.6 写域，工作树已含修改）；若最终集成回退该修改，`minmax` constexpr 断言会失败，需同步回退/协调。`algorithm.hpp` 经 `platform.hpp`/`noexcept_spec.hpp` 获得 `CXX14_DETAIL_CONSTEXPR`，未新增 include。
3. **风险 / 边界**：
   - C++11 模式下 `CXX14_DETAIL_CONSTEXPR` 为空（`minmax_element` 含循环不满足 C++11 constexpr 函数体限制），属 B-1 登记边界；本版目标为 C++14，未对 C++11 承诺 constexpr。
   - `initializer_list` 极值重载与 C++17 新增名字按 C 类不提供（负向锁定，1.1.6 未改负向）。
   - 本模块仅极值 6 族按 C++14 标准 constexpr 化；未给其余算法超前加 constexpr（避免偏离 C++14 基线）。
   - `numeric.hpp:35-36` 注释与旧 API 分析文档口径为 P2 登记项，未改（非本模块写域/避免无谓改动）。
4. **1.1.7 交接**：无待办代码。若后续将目标提升到 C++17/20 并为更多算法加 constexpr，须按对应标准逐族重新审计并同步契约 §1/#79-#84、本报告 §1.3/§3 与 cxx14 测试；若调整 `min/max` 归属或 pair constexpr 依赖，需同步 X-1 登记。
