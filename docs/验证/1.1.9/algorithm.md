# algorithm 模块 1.1.9 审查报告（声明与链接）

> 轮次：1.1.9（声明/链接/ODR）；任务：**task-221**（owner: `w118b-5`）；工作区 `/home/wpx/桌面/tmp/cxx14-111-base`，分支 `ver119/integration`（HEAD `a1a2f52a`，`main` `1df01f22`，T0 `b93f05d5`）。
> 唯一参考基准：`third_party/gcc-6.4`（`include/c++/6/bits/` 与 `include/c++/6/`，下称 GCC 6.4）；宿主 std 仅作标准强制可观察语义补充；实现定义项锁 GCC 6.4。
> 结论：**P0 = 0、P1 = 0、P2 = 4（2-TU 链接/ODR 用例、负向 2 条、契约 §14 与计数同步、本报告）**；库实现**零改动**（`include/cxx14/algorithm/**` 无 diff，`algorithm.hpp` 2896 行、`numeric.hpp` 181 行）；cxx14 4 TU/28 TEST → **6 TU（5 测试 + 1 辅助）/ 31 TEST**；负向 15 → **17**；契约 102 行（A 90 / B 3 / C 8 / D 1）；本机 g++ 15.2.0 / clang++ 22.1.2 严格档与独立 CMake/Ninja ctest **27/27** 全过。

## 0. 结论摘要

- **范围**：`include/cxx14/algorithm/algorithm.hpp`（2896 行）、`include/cxx14/algorithm/numeric.hpp`（181 行）；公开面声明修饰/可见性、链接属性、跨 TU ODR 与地址一致、全局命名空间泄漏；既有 1.1.5/1.1.6/1.1.7/1.1.8 结论不回退。
- **P0 = 0（证伪尝试未发现库缺陷）**：公开函数全部为函数模板或 `inline`（header-only），`nm -C` 对辅助 TU 目标文件显示模板/内联公开函数全为弱符号 `W`、**无 `cxx14::*` 强符号 `T`**；两 TU 各自编译后链接成功，50 个公开函数地址逐项相等、流水线结果与校验和一致；无默认实参、无模板默认实参、无 `static`/`extern` 定义、无 inline 变量、无匿名 namespace、无 `using` 导出、无 `extern template`；`numeric.hpp` 9 个公开函数模板在跨 TU 流水线中结果一致。
- **声明对照 GCC 6.4 无新增缺口**：`__lg` 为 GCC 6.4 六个 `constexpr` 重载（`bits/stl_algobase.h:999-1022`）的实现定义变体（本实现 `int`/`long` 两个 `inline` + 模板兜底，`:147/151/160`，C++14 档亦非 `constexpr`；仅内部使用、非公开 API，沿用 1.1.6 B 登记，不新增契约行）；`_S_threshold`/`_S_chunk_size` 与 GCC 6.4 同为命名空间级 enum（`stl_algo.h:1872`/`:2698`，本实现 `:1675`/`:2197`）；`generate`/`generate_n` 的 `tag<_Generator>` 重载仍为 1.1.6 已登记 B。
- **P1 = 0**：无新增 P1；边界登记见 §5。
- **P2 = 4**：新增 2-TU 链接/ODR 用例（`algorithm_cxx14_linkage_{test,test_tu2,shared}.{cpp,hpp}`）、负向 2 条（#16 全局命名空间泄漏、#17 `min` 混合类型推导）、契约 §0/§3/§7/§8/§14 与计数/标记同步、本报告。
- **测试**：cxx14 **6 TU（5 测试 + 1 辅助）/ 31 TEST**（7+5+3+12+4），unit **22 测试 TU + 1 辅助 TU / 266 TEST**，负向 **17**；新 2-TU 用例 3 TEST、46 个 `static_assert`、50 字段地址表、86 个 `// CONTRACT` 标记。
- **验证**：严格档直编 cxx14 全量 31 TEST、C++98 unit 全量 266 TEST 均 PASS（g++/clang++ 各一遍）；负向 17/17 PASS（两编译器）；契约对账 5/5 PASS（A/B 行 93、B 边界 0、标记 **459 个/29 文件**）；纯度 16/16 PASS；多标准头 10/10 PASS；独立 CMake/Ninja ctest `-R 'cxx14_test_(cxx14|unit)_algorithm'` **27/27 PASS**；2-TU i386/64 ABI 探针 4/4 exit 0。
- **跨模块交接**：`python3 tools/check_test_includes.py --repo .` 报 2 条 FAIL，均在 functional 写域（`tests/cxx14/functional/functional_cxx14_decl_link_test.cpp:28`、`..._test_tu2.cpp:11` include `cxx14/functional/result_of.hpp`），非本模块改动，见 §8。

## 1. 范围、口径与基线

- **轮次口径**：`接口属性审查范围.md` §6（1.1.9 专章：声明修饰与可见性；链接属性/ODR/跨 TU 地址一致/头文件非 inline 强符号；负向与 2-TU 用例；C 边界登记；P 级定义；报告 9 节）；`docs/1.1.9计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`；`docs/test-contract/algorithm.md`。
- **基线**：`ver119/integration` HEAD `a1a2f52a`（docs: start 1.1.9 scope, queue and development snapshot）；T0 `b93f05d5`（functional placeholders 外部链接）；自 `main` `1df01f22` 分叉。
- **写域**：`include/cxx14/algorithm/**`、`tests/{unit,cxx14,negative}/algorithm/**`、`docs/test-contract/algorithm.md`、`docs/验证/1.1.9/algorithm.md`。未改 `include/cxx14/detail/platform/**`、共享平台头、其它模块、CMake；未 commit/未切分支/未 push。
- **基准口径**：GCC 6.4 为唯一统一参考（`bits/stl_algobase.h`、`bits/stl_algo.h`、`bits/stl_tempbuf.h`、`bits/stl_iterator_base_types.h` 等）；宿主 std（libstdc++ 15）仅用于标准强制可观察语义（如 `__lg` 的 constexpr 行为、`min` 重载约束）对拍；实现定义项锁 GCC 6.4。
- **基线测试**（改动前，取自 1.1.8 报告并在本轮复跑确认）：cxx14 `tests/cxx14/algorithm/` 4 测试 TU / 28 TEST PASS（align_tls 7、constexpr_return 5、noexcept 12、virtual_final 4）；unit 22 测试 TU + 1 辅助 TU / 266 TEST PASS；负向 15/15 PASS；契约 102 行（A 90/B 3/C 8/D 1）、标记 373 个/28 文件；纯度 16 项 PASS。

## 2. 审计：声明 / 链接 / ODR

### 2.1 方法与原始证据（全部本机真实执行）

1. **公开头扫描**（`wc -l`：`algorithm.hpp` 2896、`numeric.hpp` 181；工作目录仓库根）：
   - `^static` 0、`^extern` 0、`extern "C"` 0、`extern template` 0、`friend` 0、`using namespace` 0、`using std::` 0、行首 `using` 0、匿名 namespace 0、`thread_local`/`__thread` 0、`CXX14_NORETURN`/`CXX14_DEPRECATED`/`CXX14_CARRIES` 0、属性 `[[`/`__attribute__` 0（两公开头一致）。
   - `^inline`：`algorithm.hpp` 60 行、`numeric.hpp` 0 行（`numeric.hpp` 的 9 个公开函数全部为函数模板：`accumulate`×2、`inner_product`×2、`partial_sum`×2、`adjacent_difference`×2、`iota`×1）；`^namespace [a-z_]`：两文件各 1（`namespace cxx14`：`algorithm.hpp:79-2891`、`numeric.hpp:40-179`）。
   - 平台/实现宏面：`algorithm.hpp` 仅 `CXX14_DETAIL_CONSTEXPR` 11、`CXX14_DIAGNOSTIC_IGNORE_MSVC` 4 + `PUSH_MSVC`/`POP_MSVC` 各 1、`CXX14_ALIGNOF` 3、`CXX14_ALGORITHM_ALGORITHM_HPP` 3（include guard）、`CXX14_CONSTEXPR` 1、`CXX14_COMPILER_GNU_BEFORE_4006` 1（诊断 pragma）、`CXX14_BUILTIN_CLZ`/`CXX14_BUILTIN_CLZL` 各 1；`numeric.hpp` 仅 include guard 3。均为既有只读平台头或本头诊断/内建封装，不改变声明或链接面。
2. **Clang AST 统计**（`/tmp/cxx14-118b-5/a119/ast_tu.cpp` 仅 include `algorithm.hpp`+`numeric.hpp`+`type_traits.hpp`；`ast14.txt` 文本 AST，`audit_ast.py` 统计 `algorithm.hpp:79` 起 `namespace cxx14` 直接子节点）：
   - `FunctionTemplateDecl` **186**（含 `__partial_sort`/`__merge`/`__lg`/`__get_temporary_buffer` 等内部助手与全部公开算法）；
   - `FunctionDecl` **4**：`__lg(int)`（`:147`，`inline`）、`__lg(long)`（`:151`，`inline`），加两个编译器合成的 `__builtin_clz`/`__builtin_clzl` `extern` 引用（无可定义实体）；
   - `EnumDecl` **2**：`_S_threshold`（`:1675`）、`_S_chunk_size`（`:2197`），与 GCC 6.4 `stl_algo.h:1872`/`:2698` 的命名空间级 enum 同形；
   - `ClassTemplateDecl` **1**：内部类 `_Temporary_buffer`（`:390`）；无 `using`/`UsingDecl`、无 `StaticAssertDecl`、无命名空间级 `VarDecl`；`ParmVarDecl` 的 `cinit`（默认实参）0 处、`TemplateTypeParmDecl` 默认 0 处。
3. **GCC 6.4 逐项对照**：
   - `bits/stl_algobase.h:999-1022`：`__lg` 六个 `inline _GLIBCXX_CONSTEXPR` 重载（`int`/`unsigned`/`long`/`unsigned long`/`long long`/`unsigned long long`）；本实现仅 `int`/`long` 内联 + 模板兜底，C++14 档不标 `constexpr`（`algorithm.hpp:147/151/160`）——1.1.6 已按实现定义 B 登记；`__lg` 非公开接口，不在契约 102 行内。
   - `bits/stl_algo.h:1872` `enum { _S_threshold = 16 };`、`:2698` `enum { _S_chunk_size = 7 };`；本实现值/位置一致（`:1675`/`:2197`）。
   - `bits/stl_tempbuf.h:122` `class _Temporary_buffer`：内部缓冲类；其拷贝构造/赋值私有（1.1.7 双档负向锁定），1.1.8 修复 over-aligned 缓冲；本轮无成员/访问级变化。
   - 公开 `min`/`max` 位于 `detail/container/algorithm.hpp` 的 `cxx14` 命名空间，`(min)`/`(max)`（`:386`/`:379`，comp 版 `:400`/`:393`）为 `CXX14_DETAIL_CONSTEXPR inline`，防宏且不污染全局。
4. **2-TU 证据**（`tests/cxx14/algorithm/algorithm_cxx14_linkage_test.cpp` + `algorithm_cxx14_linkage_test_tu2.cpp` + `algorithm_cxx14_linkage_shared.hpp`；CMake 自动按 `<stem>_test.cpp` + `<stem>_test_*.cpp` 链接，未改 CMake）：
   - 共享 `AddressTable` **50** 个精确函数指针字段：排序/选择 5（`sort`×2、`stable_sort`、`partial_sort`、`nth_element`）、二分 4（`lower_bound`/`upper_bound`/`equal_range`/`binary_search`）、极值 9（`min`/`max` 两值与 comp、`minmax` 两值与 comp、`min_element`/`max_element`/`minmax_element`）、归并/集合/查找/相等/去重/划分 8（`merge`/`inplace_merge`/`set_union`/`search`/`equal`/`unique`/`partition`/`stable_partition`）、拷贝/变换/生成/修改 8（`copy`/`fill`/`transform`/`for_each`/`generate`/`reverse`/`reverse_copy`/`rotate`）、堆/有序/排列 10（`make_heap`/`push_heap`/`pop_heap`/`sort_heap`/`is_heap`/`is_heap_until`/`is_sorted`/`is_sorted_until`/`next_permutation`/`prev_permutation`）、`shuffle`（引擎左值）1、numeric 5（`accumulate`/`inner_product`/`partial_sum`/`adjacent_difference`/`iota`）；主 TU 逐项 `EXPECT_EQ(main_addr, tu2_addr)`（同一特化跨 TU 同一实体）。
   - 默认实参/模板默认实参跨 TU 与主 TU 自调用结果一致；`tu2_pipeline` 与主 TU `run_pipeline` 对同一输入产出相同数组与校验和（覆盖 `sort`/`transform`/`accumulate`/`iota`/`min`/`max`/`minmax` 等）。
   - 仅公开接口：共享头与辅助 TU 只 include 聚合头 `<cxx14/algorithm/algorithm.hpp>` 与标准头，无 `detail/`、无内部宏、无 `using`。
5. **符号/ODR 探针**（辅助 TU 目标文件 `nm -C`，`-O2`）：模板/内联公开函数均为弱符号 `W`（如 `cxx14::sort<int*>`、`cxx14::min<int>`、`cxx14::minmax<int>`、`cxx14::iota<int*, int>` 等）；`cxx14::*` 强符号 `T` **0**；强 `T` 仅辅助 TU 自身 `tu2_addresses`/`tu2_pipeline`；统计 **57 `W` / 2 `T` / 27 `t`**。`-O2` 两 TU 链接成功即证明 inline 函数/模板无多重定义。
6. **2-TU ABI 探针**（`/tmp/cxx14-118b-5/a119/probe/abi_{tu1,tu2,shared}`；g++/clang++ × `-m32/-m64` 严格档）：**4/4 exit 0**；`addr_ok=1 pipe_ok=1 ref_ok=1 sorted=1`。i386：`sizeof(void*)=4`、`alignof(long double)=4`、`alignof(int)=4`；x86-64：`8`、`16`、`4`。i386 上两 TU 函数地址相等、流水线结果一致、`cxx14::min` 返回引用地址正确。
7. **多标准头检查**：`algorithm.hpp` + `numeric.hpp`，g++/clang++ × `c++98/11/14/17/20`（`-O2 -Wall -Wextra -Werror -pedantic-errors -c`）→ **10/10 PASS**，声明/链接面不因标准档改变。

### 2.2 逐项结论（对照 §6）

- **A 类（声明修饰与可见性）**：公开函数全部为模板或 `inline`，定义均在头内；无 `static`/匿名 namespace/内部链接公开实体；无 `extern` 声明/`extern template`/显式实例化；无默认实参和模板默认实参（与 GCC 6.4 同形，未引入额外默认）；`numeric.hpp` 全模板；未发现 A 类缺陷。
- **B 类（链接/ODR/跨 TU）**：公开模板/内联函数为弱符号、可跨 TU 合并；50 个公开函数地址两 TU 相等；相同输入下流水线/校验和相同；header-only 无库级强符号；`min/max` 为 `inline` 定义于 `detail/container/algorithm.hpp` 的 `cxx14` 命名空间，跨 TU 地址相等（探针 `ref_ok=1`/`min<int>` 地址一致）；未发现 B 类缺陷。
- **C 类（实现定义/边界）**：`__lg` 非 `constexpr`（GCC 6.4 为 `constexpr`，1.1.6 B）；`generate`/`generate_n` 的 `tag<_Generator>` 重载（1.1.6 B）；`_Temporary_buffer` 内部类与私有拷贝（1.1.7/1.1.8，不承诺公开）；`tag` 移动载体（1.1.6/1.1.7）；`shuffle` 引擎 `gen(n)` 接口（既有 B）；无新增 C 类。
- **D 类（不提供）**：`random_shuffle`、C++17 名字（clamp/sample/for_each_n/reduce/gcd/lcm/searcher）保持既有 D 类，不因 1.1.9 改动。
- **全局命名空间**：无 `using`/`using namespace std`/`::` 注入；负向 #16 锁定 `::sort` 不可解析；`min` 混合类型不推导（负向 #17），不引入 `std::min` 式混合重载。

## 3. P0 判定与修复

**P0 = 0：未发现需要修改库代码的声明/链接/ODR 缺陷；`include/cxx14/algorithm/**` 零改动。**

证伪/排查记录（均未构成 P0）：

1. **公共函数未内联/强符号风险**：`generate`/`generate_n` 等非模板入口均为 `inline`（`algorithm.hpp:1069-1113` 等）；`numeric.hpp` 全模板；`nm` 无 `cxx14::*` 强 `T`；2-TU 链接无多重定义；地址逐项相等 → 非缺陷。
2. **`__lg` 六重载缺口**：GCC 6.4 有 6 个 `constexpr` 重载；本实现 2 个 `inline` + 模板兜底且非 `constexpr`。该函数仅内部使用、非公开 API；C++98 `-pedantic` 下不引入 `long long` 拼写是有意设计（1.1.6 已登记 B）；无 ODR/链接异常；**不是 1.1.9 的声明/链接缺陷**，不新增库代码。
3. **`_S_threshold`/`_S_chunk_size` 命名空间级 enum**：与 GCC 6.4 同形且值一致（16/7），位于 `cxx14` 命名空间、受 include guard 保护；无外部强符号；非缺陷。
4. **`min`/`max` 定义于 `detail/container/algorithm.hpp`**：为该模块既有分工（1.1.6/1.1.7 复核），`CXX14_DETAIL_CONSTEXPR inline` 且 `(min)`/`(max)` 防宏；跨 TU 地址相等；非缺陷。
5. **`_Temporary_buffer` 类外 ctor/dtor**：类模板成员定义隐含弱符号；1.1.8 已审其对齐与私有拷贝；无强符号/ODR 问题；非缺陷。
6. **全局命名空间/`using` 泄漏**：grep 0、负向 #16 编译失败证明无泄漏；非缺陷。
7. **`generate` 额外 tag 重载**：1.1.6 B 已登记，不改变既有重载集选择（负向/回归覆盖）；非缺陷。
8. **跨标准/平台**：10/10 头检查、i386/64 2-TU 探针、两编译器严格档均通过；无平台相关声明差异；非缺陷。

## 4. 测试变更

### 4.1 新增 2-TU 链接/ODR 用例（C++14）

| 文件 | 行数 | 作用 |
|---|---|---|
| `tests/cxx14/algorithm/algorithm_cxx14_linkage_shared.hpp` | 268 | 仅聚合头 + 标准头；`AddressTable`（50 字段）；`run_pipeline`；无 TEST、无 `detail/`、无内部宏 |
| `tests/cxx14/algorithm/algorithm_cxx14_linkage_test.cpp` | 449 | 3 TEST；86 个 `// CONTRACT` 标记；46 个 `static_assert`；50 字段地址逐项比较、流水线一致性、直接调用对照 |
| `tests/cxx14/algorithm/algorithm_cxx14_linkage_test_tu2.cpp` | 82 | 辅助 TU（无 TEST）；`tu2_addresses`/`tu2_pipeline`；按 `<stem>_test_*.cpp` 自动链接 |

- **3 个 TEST**：`PublicFunctionAddressesMatchAcrossTranslationUnits`（50 个公开函数/特化指针 `main_addr == tu2_addr`，含第二 TU 重复取表自洽）；`PipelineResultsMatchAcrossTranslationUnits`（共享 `run_pipeline` 在两 TU 各自执行并实例化全部公开模板：8 槽输出数组 + 校验和一致，重复执行确定性一致）；`DirectCallsAgreeWithSecondTranslationUnit`（主 TU 直接调用 `sort/min/max/minmax/accumulate/iota` 并核对返回引用地址/结果，再与辅助 TU 流水线校验和对照）。
- **契约行覆盖**：地址表与流水线覆盖排序/二分/极值/归并集合/查找相等去重划分/堆有序排列/shuffle/numeric 等 §1 A/B 行（标记 86 个/文件；具体映射以 `// CONTRACT: algorithm:<行号>` 为准）。
- **编译命令**（两编译器严格档，rc=0；0 警告）：
  `{g++,clang++} -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include tests/cxx14/algorithm/algorithm_cxx14_linkage_test.cpp tests/cxx14/algorithm/algorithm_cxx14_linkage_test_tu2.cpp /tmp/cxx14-118b-5/a119/build-cmake/tests/libcxx14_gtest.a /tmp/cxx14-118b-5/a119/build-cmake/tests/libcxx14_gtest_main.a`
  运行：**g++ 3/3 PASS、clang++ 3/3 PASS**。

### 4.2 负向用例（C++14，均含 `NEG-STD: c++14`）

| # | 文件 | 行 | 锁定内容 | `NEG-LINE` | 实测诊断（摘要） |
|---|---|---|---|---|---|
| 16 | `tests/negative/algorithm/neg_algorithm_global_namespace_no_leak.cpp` | 21 | 聚合头不向全局命名空间注入 `sort`；`::sort(v, v+3)` 必须无法解析 | 全局 `::sort` 调用行 | g++ `'::sort' has not been declared`；clang++ `no member named 'sort' in the global namespace`（正则含 `not a member of '::'\|no member named 'sort'\|not declared in this scope\|has not been declared\|no matching function\|no match for`） |
| 17 | `tests/negative/algorithm/neg_algorithm_min_mixed_types.cpp` | 22 | `cxx14::min(int, long)` 模板实参推导冲突，不提供混合类型重载 | `min(1, 2L)` 调用行 | g++ `deduced conflicting types for 'const _Tp&'`；clang++ `deduced conflicting types`（正则含 `no matching function\|deduced conflicting types\|no match for`） |

- 负向由 `python3 tools/run_negative_tests.py --repo . --module algorithm --cxx g++`（及 `--cxx clang++`）执行：**17/17 PASS**（g++ 与 clang++ 各一遍）；测试注册/发现范围未改（既有注册逻辑按目录发现）。
- 新增负向不依赖平台/编译器/标准宏、无 `detail` include、无内部宏（纯度门禁 R1–R16 通过）。

### 4.3 既有测试未改动

- `tests/cxx14/algorithm/` 既有 4 测试 TU 与 `tests/unit/algorithm/` 22 测试 TU 未改；本轮全量严格档复跑通过（见 §7）。
- `tests/CMakeLists.txt` 未改；2-TU 用例靠既有限定 `<stem>_test_*.cpp` 自动链接（`tests/CMakeLists.txt:109-121`）。

## 5. P1 / B 类边界与 C 类（登记，不改）

- **P1 = 0**：未发现需升级为 P1 的声明/链接问题。
- **B 类（沿用既有登记，无新增）**：
  - `__lg` 非 `constexpr`（GCC 6.4 `bits/stl_algobase.h:999-1022` 为 `constexpr`；本实现 `algorithm.hpp:147/151/160` 为 `inline`/模板，C++14 档亦非 `constexpr`；仅内部使用、非公开 API；1.1.6 B 登记）。
  - `generate`/`generate_n` 的 `tag<_Generator>` 重载（`algorithm.hpp:1098-1100`/`:1109-1110`；1.1.6 B；值语义与 `tag` 移动载体）。
  - `_Temporary_buffer` 内部类、拷贝构造/赋值私有、不承诺公开稳定性（1.1.7 双档负向锁定；1.1.8 修其 over-aligned 缓冲）。
  - `tag` 移动载体（类元素 tag 移动赋值；1.1.6/1.1.7 B）。
  - `shuffle` 引擎接口 `gen(n)`、`random_shuffle` D 类不提供、C++17 名字 C 类不提供（既有）。
- **C 类（实现定义/不提供）**：`random_shuffle`、C++17 算法名等既有 C/D 项不变；本轮无新增 C/D。
- **未升 A 的说明**：`__lg` 无公开契约行（非公开 API），不因 GCC 有 `constexpr` 形态而升 A；`min`/`max`/`minmax` 两值形态已在 1.1.1/1.1.6 升 A，不受本轮影响。

## 6. P2 与契约/报告同步

- **P2-1（已完成）**：新增 2-TU 链接/ODR 用例（3 文件、3 TEST、50 字段地址表 + 流水线 + 直接调用对照）。
- **P2-2（已完成）**：负向 #16/#17 两条，负向总数 15 → 17。
- **P2-3（已完成）**：更新 `docs/test-contract/algorithm.md`（现 439 行）：
  - §0：维护口径增加 1.1.9（task-221）；完成状态注明 P0=0、P1=0、cxx14 6 TU/31 TEST、负向 17、报告路径；公开头 2896+181=3077 行；cxx14 TU/用例计数与辅助 TU 说明；
  - §3：标题与计数 15 → 17，新增 #16/#17 行与运行口径；
  - §7：新增第 5 条「1.1.9 声明与链接复核（P0=0 / P1=0）」；
  - §8：cxx14 6 TU/31 TEST、ctest 27/27、负向 17/17、1.1.9 未改库代码的核对项；
  - 新增 §14（审计结论、改动、验证表、残留风险）；A/B 行仍 93 条（A 90/B 3/C 8/D 1=102）。
- **P2-4（已完成）**：本报告 `docs/验证/1.1.9/algorithm.md`（9 节）。
- 契约对账：`check_contract_refs.py --repo . --module algorithm` → **5/5 PASS**（A/B 行 93、B 边界 0、标记 **459 个/29 文件**；1.1.8 为 373/28）。
- 未新增公开契约行（无公开接口增删）；契约标记新增来自 2-TU 测试 TU（86 行标记）。

## 7. 验证命令与结果（真实执行）

| 项 | 命令（要点） | 结果 |
|---|---|---|
| 新 2-TU 用例 g++/clang++ | 见 §4.1（严格档 + gtest 静态库） | 两编译器编译 0 警告、**3/3 PASS** |
| 既有 cxx14 回归 | `align_tls`/`constexpr_return`/`noexcept`/`virtual_final`（严格档，同 gtest 链接） | **7/7、5/5、12/12、4/4 PASS**（两编译器） |
| cxx14 全量 | `tests/cxx14/algorithm/*_test.cpp`（5 测试 TU + 1 辅助 TU；`/tmp/cxx14-118b-5/a119/run_suite.sh`，日志 `suite.log`） | g++ **5 TU/31 TEST PASS**；clang++ **5 TU/31 TEST PASS**（0 compile FAIL） |
| C++98 单元全量 | `tests/unit/algorithm/*_test.cpp`（22 测试 TU + `exception_fallback_test_allocation.cpp` 链入）；`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests` + gtest | g++ **22 TU/266 TEST PASS**；clang++ **22 TU/266 TEST PASS** |
| 负向测试 | `python3 tools/run_negative_tests.py --repo . --module algorithm --cxx g++`；`--cxx clang++` | **17/17 PASS**（g++ 15.2.0）、**17/17 PASS**（clang++ 22.1.2） |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module algorithm --gate` | 16 项 FAIL 0（EXIT 0） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module algorithm` | 5/5 PASS（A/B 行 93、B 边界 0、标记 **459 个/29 文件**） |
| 独立 CMake/Ninja 构建 | `cmake -S . -B /tmp/cxx14-118b-5/a119/build-cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`；`ninja` 27 个 algorithm 目标 | configure rc=0（单元 277 TU、集成 17、回归 41、C++14 标准模式 123 TU；find_package 1.1.8）；构建 exit 0 |
| ctest | `ctest -R 'cxx14_test_(cxx14|unit)_algorithm' --output-on-failure` | **27/27 PASS**（cxx14 5 + unit 22） |
| 多标准头检查 | `algorithm.hpp` + `numeric.hpp`，g++/clang++ × `c++98/11/14/17/20`，`-O2 -Wall -Wextra -Werror -pedantic-errors -c` | **10/10 PASS** |
| 2-TU 符号检查 | `nm -C` 辅助 TU 目标文件 | 57 `W`/2 `T`/27 `t`；公开模板/内联函数全 `W`、无 `cxx14::*` 强 `T` |
| i386/64 2-TU ABI 探针 | `/tmp/cxx14-118b-5/a119/probe/abi_{tu1,tu2,shared}`，g++/clang++ × `-m32/-m64` 严格档 | **4/4 exit 0**；`ptr/align_ld`：i386 `4/4`、x86-64 `8/16`；`addr_ok=1 pipe_ok=1 ref_ok=1 sorted=1` |
| 许可头检查 | `python3 tools/check_license_headers.py --repo .` | total=1132 derived=68 self=1064 **bad=0** |
| 包含粒度守卫 | `python3 tools/check_test_includes.py --repo .` | **FAIL 2 条**，均在 functional 写域（见 §8），非本模块文件 |
| 差异/空白检查 | `git diff --check -- include/cxx14/algorithm/ docs/test-contract/algorithm.md tests/cxx14/algorithm/ tests/negative/algorithm/` | rc=0 |
| 工作区状态 | `git status --short`（algorithm 写域） | `M docs/test-contract/algorithm.md`；新增 5 文件（3 cxx14 + 2 负向）；`include/cxx14/algorithm/**` 无改动 |

> 注：AST 统计见 §2.1；`check_test_includes.py` 的 2 条 FAIL 属 functional 写域（`tests/cxx14/functional/functional_cxx14_decl_link_test.cpp:28`、`..._test_tu2.cpp:11` include `cxx14/functional/result_of.hpp`），不在本模块写域，未改动，已交接。

## 8. 跨模块风险与遗留

1. **functional 写域 `check_test_includes.py` 2 FAIL（交接）**：`tests/cxx14/functional/functional_cxx14_decl_link_test.cpp:28` 与 `tests/cxx14/functional/functional_cxx14_decl_link_test_tu2.cpp:11` include `cxx14/functional/result_of.hpp`（只允许伞头或模块聚合头）；由 functional owner/lead 处理，本模块不动其它写域。
2. **`detail/container/algorithm.hpp` 的 `min`/`max`**：`min`/`max` 两值/comp 形态定义于此（`detail/container/algorithm.hpp:379/386/393/400`），为 `inline`；若后续维护改为非 inline 或移出头文件，将产生跨 TU 强符号/ODR 风险——当前 2-TU 探针与地址一致证据锁定既有形态。
3. **`__lg` 非 `constexpr`**：沿用 1.1.6 实现定义 B；若后续要求 C++14 公开 `constexpr` 辅助面，需评估是否新增内部/公开契约（本轮不改）。
4. **2-TU 辅助 TU 不计入 TEST**：`algorithm_cxx14_linkage_test_tu2.cpp` 82 行不含 `TEST()`，按契约覆盖规则不参与标记统计；TU 计数按「6 TU（5 测试 + 1 辅助）」口径列示。
5. **2-TU 测试依赖 CMake 自动链接规则**：`<stem>_test_*.cpp` 自动链接（`tests/CMakeLists.txt:109-121`）；本轮未改 CMake；若规则变更需同步本用例。
6. **未跑项**：三机矩阵（centos6/win11/macos）、全量 `ctest`、integration/regression、`coverage_report.py`（无库代码改动）、mutation、ASan、GCC 6.4 实机、MSVC 实机；由 lead 最终轮统一执行/覆盖。

## 9. 未执行声明与结论

- **未执行**：三机八配置矩阵、全量 `ctest`（仅 algorithm 相关 27 项）、integration/regression 模块用例、覆盖率门禁、mutation、ASan/UBSan、GCC 6.4 实机、MSVC/Windows 平台运行、`check_test_includes.py` 全仓通过（functional 2 FAIL 见 §8）。本报告结论仅基于本机 g++ 15.2.0 / clang++ 22.1.2、GCC 6.4 源码基线对照与独立验证目录实测。
- **结论**：algorithm 模块 1.1.9 声明/链接/ODR 审查完成：**P0=0、P1=0、P2=4 全部落地**；公开面声明与 GCC 6.4 对齐（既有 B 边界不变），header-only 链接属性经 2-TU 地址/结果/符号三重验证；未发现需修改库代码的缺陷，`include/cxx14/algorithm/**` 零改动；新增 2-TU 用例、负向 #16/#17、契约 §14 与本报告已同步；测试/门禁/ctest 全绿。
- **后续**：按队列领取下一个 ready 的 1.1.9 模块任务；本模块无遗留 P0/P1。

---

生成时间：2026-12-22；验证目录：`/tmp/cxx14-118b-5/a119/`（`build-cmake/`、`probe/`、`suite/`、`suite.log`、`ast14.txt`、`audit_ast.py`）。
