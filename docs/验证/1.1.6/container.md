# 1.1.6 container 审计与整改报告（constexpr / auto / 返回类型）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.6（constexpr / auto / 返回类型） |
| 模块 | container（公开头 17 个 + 支撑层 `include/cxx14/detail/container/` 13 个；本轮改 `include/cxx14/container/array.hpp`（438 行，+36/−21）与 `include/cxx14/detail/container/algorithm.hpp`（753 行，+8/−4），并新增 C++14 测试 TU 与本报告） |
| 任务 | `task-104`（owner worker-7，1.1.6 审查线程池） |
| 参考 | C++14 N4140 [array.overview]/[array.access]/[array.tuple]/[array.special]、[alg.min.max]、[container.requirements]/[sequence.reqmts]；GCC 6.4 `third_party/gcc-6.4/include/c++/6/array:52-298`、`bits/stl_algobase.h:193/217/241/263`；libstdc++ 15 `/usr/include/c++/15/array:194-273,392-424`；libc++ 21 `/usr/lib/llvm-21/include/c++/v1/array:55-62,105-110` |
| 结论 | **P0 = 3**（A-CONTAINER-1.1.6-001/002/003，均已修复并测试锁定）；P1-B 无新增（沿用既有边界，新增 `get(array&&)` tag 载体 constexpr 边界登记）；P2：新 TU、契约文档计数滞后登记、本报告 |
| 测试 | 新增 `tests/cxx14/container/container_cxx14_constexpr_test.cpp`（1 TU / 5 TEST / 39 条可执行 `static_assert`，源文件 40 处含 `:13` 注释）；`tests/cxx14/container/` 合计 2 TU / 9 TEST；`tests/unit/container/` 36 TU / 405 TEST 未改动 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：新 TU 5/5 PASS（两编译器 0 告警）；既有 cxx14 noexcept TU 4/4 PASS（两编译器）；C++98 36 TU / 405 TEST 全 PASS；负向 37/37 PASS；契约/purity/include/license/layer/platform 门禁全 PASS（§6） |

> 说明：本机为 Ubuntu 26.04.1 LTS x86_64（g++ 15.2.0 / clang++ 22.1.2，clang 默认使用 libstdc++ 15）；GCC 6.4 仅作仓库内源码对照（`third_party/gcc-6.4/`），未在本机编译运行；MSVC 与多机数据不在本轮 worker 范围。本轮结论只基于本机真实执行的命令；1.1.5 报告中的五机数据不在本轮复测范围。

## 1. 审计口径与范围

- 审计对象：
  - 公开头 17 个：`include/cxx14/container/{array,container,deque,forward_list,list,map,multimap,multiset,priority_queue,queue,set,stack,unordered_map,unordered_multimap,unordered_multiset,unordered_set,vector}.hpp`（聚合头 `container.hpp` 另计）。
  - 支撑层 13 个：`include/cxx14/detail/container/{algorithm,allocated_ptr,allocator,functional,functional_hash,hashtable,hashtable_policy,iterator,memory,pair,string_hash,throw_helpers,tree}.hpp`。其中 `pair.hpp`（utility worker-3）、`functional.hpp`（functional worker-1）在本轮由对应模块 owner 修改，`allocator.hpp`/`functional_hash.hpp` 按写域约定不由本任务修改；本轮 container 仅改 `array.hpp` 与 `algorithm.hpp`。
- 判定口径（1.1.6 brief）：
  - **P0**：C++14 标准要求 `constexpr`（或实现本可常量求值）却缺失/被静默去掉；标准无 `constexpr` 而实现多标；`auto`/尾置返回类型使公开返回类型与标准/GCC 6.4 不一致；返回类型被简化/改变但不影响 ABI 或语义。
  - **P1-B**：标准无 `constexpr`，但实现依赖宿主扩展或标准档位行为，需登记边界。
  - **P2**：文档（契约/报告）与测试缺口。
- 标准与参考实现基线：
  - **C++14 [array.overview]/[array.access]**：`size()/max_size()/empty()` 为 `constexpr`；`const` 版 `operator[]/at/front/back` 为 `constexpr`；`begin/end/rbegin/rend/cbegin..crend/data`（含 const `data()`）与非 const 访问器在 C++14 **不是** `constexpr`（C++17 才加）。
  - **C++14 [array.tuple]**：三个 `get` 重载均为 `constexpr ... noexcept`：`T& get(array&)`、`T&& get(array&&)`、`const T& get(const array&)`（`const array&&` 为 libstdc++ 15/libc++ 21 的 C++17+ 扩展，C++14 基线为 3 个）。
  - **C++14 [alg.min.max]**：`min(a,b)`、`max(a,b)`、`min(a,b,comp)`、`max(a,b,comp)` 四个重载为 `constexpr`，返回 `const T&`；相等时返回第一实参。
  - **C++14 [container.requirements]/[sequence.reqmts]**：表 96–101 对容器无任何 `constexpr` 要求；C++14 容器中仅 `array` 有 `constexpr` 成员。
  - **GCC 6.4**：`array` 中 `__array_traits::_S_ref/_S_ptr`（`:52,56,66,70`）为 `static constexpr`；`size/max_size/empty`（`:170-176`）、const `operator[]/at/front/back`（`:184,198,214,222`）、三个 `get`（`:280-298`，均 `constexpr ... noexcept`）为 `_GLIBCXX14_CONSTEXPR`；`begin/end/data` 与非 const 访问器无 `constexpr`。`bits/stl_algobase.h:193/217/241/263` 的四个 `min/max` 为 `_GLIBCXX14_CONSTEXPR`。
  - **libstdc++ 15 / libc++ 21**：constexpr 面与 C++14 基线一致（`size/max_size/empty`、const `operator[]/at/front/back`、`get` 为 constexpr；`begin/end/data` 与非 const 访问器到 C++17 才 constexpr；libc++ 21 注释明确标注 "constexpr in C++14/17"）。
- 属性族基线：`CXX14_DETAIL_CONSTEXPR` 在 C++14+ 展开为 `constexpr`，C++98/C++11 档为空（见 `include/cxx14/detail/platform/compiler/constexpr_spec.hpp`，1.1.6 共享平台宏）；`array.hpp` 已 include `detail/platform/compiler/noexcept_spec.hpp`，间接带入 `constexpr_spec.hpp`；`algorithm.hpp` 经 `functional.hpp` 已带入 `constexpr_spec.hpp`。

## 2. 规范清单与 API 矩阵

### 2.1 `array`（`include/cxx14/container/array.hpp`，438 行）

| 接口（行号） | C++14 标准 / GCC 6.4 形式 | 当前实现 | constexpr 适用性 | 返回类型 / auto 核对 | 结论 |
|---|---|---|---|---|---|
| `__array_traits::_S_ref/_S_ptr`（`:94,99,112,119`，内部） | GCC 6.4 `:52-70` 为 `static constexpr` | `static CXX14_DETAIL_CONSTEXPR _Tp& _S_ref(...)` / `_Tp* _S_ptr(...)`；N=0 特化同标 | 是（支撑 const 访问器与 `get` 常量求值） | `_Tp&`/`_Tp*`，与 GCC 6.4 一致 | **P0-1 已修** |
| `size()/max_size()/empty()`（`:237-251`） | `constexpr size_type ... const noexcept` | 三者均 `CXX14_DETAIL_CONSTEXPR ... CXX14_DETAIL_NOEXCEPT` | 是 | `size_type`/`bool`，与标准一致 | **P0-1 已修** |
| `const operator[]`（`:262-264`） | `constexpr const_reference operator[](size_type) const noexcept` | `CXX14_DETAIL_CONSTEXPR const_reference operator[](size_type) const CXX14_DETAIL_NOEXCEPT` | 是 | `const_reference`（`const T&`） | **P0-1 已修** |
| `const at`（`:276-283`） | `constexpr const_reference at(size_type) const` | `CXX14_DETAIL_CONSTEXPR const_reference at(size_type) const`；越界 `throw_out_of_range`（C++14 允许 constexpr 函数体含 if/throw，常量求值不越界即可） | 是 | `const_reference` | **P0-1 已修** |
| `const front/back`（`:290-294, :302-306`） | `constexpr const_reference ... const noexcept` | `CXX14_DETAIL_CONSTEXPR const_reference ... const CXX14_DETAIL_NOEXCEPT` | 是 | `const_reference` | **P0-1 已修** |
| 非 const `operator[]/at/front/back`（`:257-275, :284-288, :296-300`） | C++14 非 `constexpr`（C++17 才加） | 保持非 constexpr | 否 | `reference`（`T&`） | 一致（不标） |
| `begin/end/rbegin/rend/cbegin..crend`（`:165-231`）、`data()`（`:309-317`） | C++14 非 `constexpr`（C++17 才加） | 保持非 constexpr，仅 `noexcept` | 否 | 指针/反向迭代器 | 一致（不标） |
| `fill/swap` | C++14 非 `constexpr`（C++20 才加） | 保持非 constexpr | 否 | `void` | 一致（不标） |
| `get<I>(array&)`（`:408-412`） | `constexpr T& get(array&) noexcept` | `CXX14_DETAIL_CONSTEXPR inline _Tp& ... CXX14_DETAIL_NOEXCEPT`；实现直取 `_AT_Type::_S_ref(__arr._M_elems, _Int)` | 是 | `T&`，与 `std::get` 对拍 | **P0-1/P0-2 已修** |
| `get<I>(const array&)`（`:416-420`） | `constexpr const T& get(const array&) noexcept` | `CXX14_DETAIL_CONSTEXPR inline const _Tp& ... CXX14_DETAIL_NOEXCEPT`；直取 `_S_ref` | 是 | `const T&`，与 `std::get` 对拍 | **P0-1/P0-2 已修** |
| `get<I>(const tag<array>&)`（`:428-433`，右值载体） | C++14 标准为 `constexpr T&& get(array&&) noexcept`；本库以 `tag<T>` 近似 | 标 `CXX14_DETAIL_NOEXCEPT`；**不标** constexpr（tag 构造/解引用非 constexpr，move 模块明文不模拟 constexpr） | 否（B 类） | `tag<T>`（1.1.2 载体约定） | **P0-2 已修**；constexpr 能力 B-1 登记 |
| `tuple_size`/`tuple_element`/关系比较 | 非 constexpr（关系比较 C++20 才 constexpr） | 保持原样 | 否 | 类型/常量/`bool` | 一致（不标） |

### 2.2 容器支撑层 `min/max`（`include/cxx14/detail/container/algorithm.hpp`，753 行）

| 接口（行号） | C++14 标准 / GCC 6.4 形式 | 当前实现 | 返回类型 / auto 核对 | 结论 |
|---|---|---|---|---|
| `min(a,b)`（`:384-388`） | `constexpr const T& min(const T&, const T&)` | `CXX14_DETAIL_CONSTEXPR inline const _Tp& (min)(...)` | `const T&`，与 `std::min` 对拍 | **P0-3 已修** |
| `max(a,b)`（`:377-381`） | 同上 | `CXX14_DETAIL_CONSTEXPR inline const _Tp& (max)(...)` | `const T&`，与 `std::max` 对拍 | **P0-3 已修** |
| `min(a,b,comp)`（`:398-403`） | 同上 | `CXX14_DETAIL_CONSTEXPR inline const _Tp& (min)(..., _Compare)` | `const T&` | **P0-3 已修** |
| `max(a,b,comp)`（`:391-396`） | 同上 | `CXX14_DETAIL_CONSTEXPR inline const _Tp& (max)(..., _Compare)` | `const T&` | **P0-3 已修** |

- 本头其余算法（`copy`/`fill`/`equal`/`lexicographical_compare`/`lower_bound`/`upper_bound`/`binary_search`/堆算法等）在 C++14 标准中均**不是** `constexpr`（C++20 才逐步加），保持不加；`minmax` 不在本头（在 `include/cxx14/algorithm/algorithm.hpp`，由 algorithm worker-2 处理）。
- `algorithm.hpp` 通过 `include/cxx14/container/container.hpp:26` 被聚合头包含，故 `<cxx14/container/container.hpp>` 直接公开 `cxx14::min`/`max`；本测试仅经公开聚合头断言。

### 2.3 其余容器与 `auto`/尾置返回类型审计

- 其余 16 个公开容器头（`vector/deque/list/forward_list/map/multimap/multiset/set/unordered_*/stack/queue/priority_queue`）及 `detail/container/` 除 `allocator.hpp` 外：全文检索无 `constexpr` 代码标注（仅注释）、无 `auto` 变量/返回、无尾置返回类型、无 `decltype` 代码使用（`grep -rn` 复核）；符合 C++14 [container.requirements] 无 constexpr 要求的基线，未引入多标。
- 公开容器头中 `auto`/尾置返回仅 2 处，均为 **MSVC 专用分支**：
  - `include/cxx14/container/vector.hpp:216-218`：`#if !CXX14_COMPILER_HAS_DEPENDENT_SFINAE_IN_PARAMETER` 下 `static auto test(int) -> decltype(*(_Up*)0 = *(const cxx14::tag<_Up>*)0, __tag_assign_yes());`（默认 GCC/Clang 分支用 `char(*)[sizeof(...)]` 形参 SFINAE，无 `auto`/尾置返回）；
  - `include/cxx14/container/deque.hpp:183-185`：同构 MSVC 分支。
  - 这两处是 1.1.5 既有 MSVC 兼容边界（与 `move/move.hpp` 的 `has_tag_ctor` 同口径），仅在 MSVC 宏开启时参与编译，不影响 GCC/Clang 公开返回类型；本轮未改，登记为既有 B 边界（§4）。
- `include/cxx14/detail/container/allocator.hpp:633-843` 的 `static auto _S_test(...) -> decltype(...)` 为 `#if CXX14_COMPILER_MSVC` 专用探测（LWG2070 construct/destroy 分派），属 memory 模块写域（本任务写域明确排除 `allocator.hpp`），本轮未改，移交 memory/1.1.6 总表登记。
- 返回类型核对：`array` 各访问器返回 `reference`/`const_reference`/`pointer`/`const_pointer`，`get` 返回 `T&`/`const T&`/`tag<T>`，`min/max` 返回 `const T&`，均与标准/GCC 6.4 一致，无简化或漂移；无 `decltype(auto)`/`auto` 返回的公开 API。

## 3. P0 判定与修复

本轮共 3 项 P0，编号沿用 1.1.5 的 `A-CONTAINER-<版本>-<序号>` 命名；均已在 `include/cxx14/container/array.hpp` 与 `include/cxx14/detail/container/algorithm.hpp` 修复，并由新 TU 锁定。

### 3.1 P0-1 / A-CONTAINER-1.1.6-001：`array` 的 C++14 `constexpr` 面整体缺失

- **缺陷**：修改前 `array.hpp` 全文 0 处 `constexpr`（`grep` 证实仅注释提及）。C++14 [array.overview]/[array.tuple] 与 GCC 6.4 要求 `size/max_size/empty`、const `operator[]/at/front/back` 与 `get(array&)`/`get(const array&)` 可常量求值；`std::array` 对拍下 `static_assert(g_cxx[0] == 10)`、`static_assert(g_cxx.at(0) == ...)`、`static_assert(cxx14::get<0>(g_cxx) == 10)` 均不可编译。
- **修复**：
  1. `__array_traits` 的 `_S_ref/_S_ptr`（含 N==0 特化）加 `static CXX14_DETAIL_CONSTEXPR`（`:94,99,112,119`）；
  2. `size/max_size/empty`、const `operator[]/at/front/back` 加 `CXX14_DETAIL_CONSTEXPR`（`:237,243,249,262,276,290,302`）；
  3. `get(array&)` 与 `get(const array&)` 加 `CXX14_DETAIL_CONSTEXPR`（`:408,416`），并把实现由 `return __arr[_Int];` 改为直取 `array<_Tp,_Nm>::_AT_Type::_S_ref(__arr._M_elems, _Int)`：因 C++14 的非 const `operator[]` 不是 `constexpr`，经其转发会使 `get(array&)` 在常量表达式中失效（GCC 6.4 同样直取 `_M_elems`）；
  4. 文件头注释（`:10-16`）与 `get` 区段注释（`:394-404`）写明 constexpr 面与不标清单（`begin/end/data`、非 const 访问器、`fill/swap` 在 C++14 非 constexpr；`get(array&&)` tag 载体不标，B 类）。
- **测试锁定**：新 TU §2/§3：`size/max_size/empty`、const `operator[]/at/front/back`、`get<0..2>(const array&)`、`get(array&)` 可写引用（`constexpr int cxx_get_lvalue_and_write()`，`get<1>(a)=99; get<0>(a)+=1;` 结果 104）均在 `static_assert` 中常量求值；零长数组 `size/max_size/empty` 常量求值；`is_literal_type` 保持。
- **未多标**：标准/C++14 非 constexpr 的接口（`begin/end/data`、非 const 访问器、`fill/swap`、关系比较）保持非 constexpr，无反向 P0。

### 3.2 P0-2 / A-CONTAINER-1.1.6-002：`get` 三个重载缺 `noexcept`（1.1.5 族补遗）

- **缺陷**：C++14 [array.tuple] 三个 `get` 重载均 `noexcept`（GCC 6.4 `:280-298` 一致），但 1.1.5 的 array noexcept 审计（`docs/验证/1.1.5/container.md:107-110`，23 处，hunks 156–306）只覆盖成员迭代器/观察器/访问器，未含 `get`；修改前 `noexcept(cxx14::get<0>(arr)) == false`，与 `std::get` 不一致。同库 `utility` 的 pair `get`/tag `get` 已在 1.1.5 标 `CXX14_DETAIL_NOEXCEPT`（`include/cxx14/utility/utility.hpp:226-276`），`tests/cxx14/utility/utility_cxx14_noexcept_test.cpp:73-87` 有断言，属同族遗漏。
- **修复**：`get(array&)`（`:409`）、`get(const array&)`（`:417`）、`get(const tag<array>&)`（`:430`）统一加 `CXX14_DETAIL_NOEXCEPT`；注释（`:400-403`）写明 `[array.tuple]` 与 1.1.5 补遗来源。`tag` 构造（`include/cxx14/move/move.hpp:434` `explicit tag(_M_value_type&) CXX14_DETAIL_NOEXCEPT`）与解引用均为不抛操作，载体 `get` 标 noexcept 安全（C++98 档展开为 `throw()`）。
- **测试锁定**：新 TU 三条 `static_assert` 对拍：`noexcept(get(array&))`、`noexcept(get(const array&))` 与 `::std::get` 对应重载一致；`noexcept(get(const tag<CxxArray3>&))` 与 `::std::get<0>(StdArray3&&)` 一致（均为 true）。
- **注**：1.1.5 报告为历史交付，未回改；本报告登记为 1.1.6 补遗，并在 §7 通知 lead。

### 3.3 P0-3 / A-CONTAINER-1.1.6-003：`cxx14::min`/`max` 四个重载缺 `constexpr`

- **发现途径**：worker-2（task-109 algorithm）与 lead 跨模块登记：`include/cxx14/detail/container/algorithm.hpp:374-400` 的四个 `min/max` 重载缺 `CXX14_DETAIL_CONSTEXPR`，其探针 `static_assert(cxx14::min(a,b)==1)` 在 `g++ -std=c++14` 报 `call to non-'constexpr' function`。该文件属 container 写域，由本任务修复；algorithm 侧 `minmax/min_element/max_element/minmax_element` 由 worker-2 处理，本任务未触碰 algorithm 写域文件。
- **修复**：`min(a,b)`、`max(a,b)`、`min(a,b,comp)`、`max(a,b,comp)` 四载加 `CXX14_DETAIL_CONSTEXPR`（`:378,385,392,399`，形如 `CXX14_DETAIL_CONSTEXPR inline const _Tp &`）；文件头注释补 1.1.6 依据（GCC 6.4 `stl_algobase.h:193/217/241/263` 的 `_GLIBCXX14_CONSTEXPR` 与 C++14 [alg.min.max]）。`constexpr_spec.hpp` 已由同文件 include 的 `functional.hpp` 带入，无需新增 include。
- **测试锁定**：新 TU §3b：`min(3,7)==3`、`max(3,7)==7` 常量求值并与 `::std::min/max` 对拍；带比较器 `less<int>`/`greater<int>` 两载常量求值；`decltype(min/max)` 与 `std::min/max` 一致（`const T&`）；运行期 `MinMaxRuntimeSemanticsMatchStd` 对拍同一性（相等返回第一实参）与比较器语义。
- **对 worker-2 复现探针的独立复核**：`/tmp/cxx14-116-worker7/minmax_probe.cpp`（`static_assert(cxx14::min(2,1)==1); static_assert(cxx14::max(2,1)==2);`）以 `g++ -std=c++14 -Wall -Wextra -Werror -pedantic-errors -Iinclude -fsyntax-only` 编译 → **OK**。

## 4. P1-B 登记

- **新增 B-1（`get(array&&)` 常量求值能力）**：C++14 [array.tuple] 的 `get(array&&)` 为 `constexpr`；本库以 `tag<T>` 载体近似（1.1.2 约定，无右值引用），而 `tag` 构造/解引用不模拟 `constexpr`（`include/cxx14/move/move.hpp` 明文），故 `get(const tag<array>&)` 不标 `CXX14_DETAIL_CONSTEXPR`。标准常量求值能力登记为 B 类差异；新 TU 不对其做 constexpr 断言（只断言返回类型、值与 noexcept 对齐）。
- **C++11 属性档边界**：`CXX14_DETAIL_CONSTEXPR` 在 C++98/C++11 档为空、C++14+ 为 `constexpr`（1.1.6 共享平台约定）；GCC 6.4 对 array/min/max 同样使用 `_GLIBCXX14_CONSTEXPR`，C++11 档不提供 constexpr。C++11 模式下 `array` 的 constexpr 退化属属性档位边界，非本模块可修项。
- **沿用既有 B 边界（未改）**：
  - MSVC 专用 SFINAE 分支使用 `auto`/尾置返回类型：`vector.hpp:216-218`、`deque.hpp:183-185`（与 `move/move.hpp` 的 `has_tag_ctor` 同口径，仅 MSVC 宏开启时参与编译；GCC/Clang 分支无 `auto`）；
  - `array::swap` 的条件 noexcept（1.1.5 B-1，`docs/验证/1.1.5/container.md:89`）与其余条件 noexcept 接口保持 1.1.5 口径；
  - 本库 `tag` 载体语义、`initializer_list` 构造/赋值不提供（C 类）等既有边界不变。
- `allocator.hpp` 的 MSVC `static auto _S_test -> decltype`（`allocator.hpp:633-843`）属 memory 模块写域，本轮未改，登记交接（§7）。

## 5. P2 与测试整改

- **新增** `tests/cxx14/container/container_cxx14_constexpr_test.cpp`（280 行，GLOB 自动注册，只经公开聚合头 `<cxx14/container/container.hpp>`，含 `static_assert` 39 条可执行（源文件 40 处含 `:13` 注释）+ 5 个 TEST）：
  - §1 零长/非零数组字面量与 `tuple_size/tuple_element` 对拍；§2 const 访问器常量求值；§3 `get` 两标准重载常量求值、可写引用、返回类型（`T&`/`const T&`）与 `noexcept` 对拍；§3b `min/max` 四载常量求值与返回类型对拍；§4 `is_literal_type` 保持；§5 运行期对拍。
  - 5 个 TEST：`ArrayObserversMatchStdAtRuntime`、`ArrayConstAndMutableAccessMatchStd`、`ArrayGetReturnsWritableReference`、`ZeroLengthArrayRuntimeContract`、`MinMaxRuntimeSemanticsMatchStd`。
  - 自检式：`constexpr int cxx_get_lvalue_and_write()` 经 `static_assert(... == 104)` 实际求值，避免 constexpr 声明未被常量求值（clang 的 unused 告警亦被 `-Werror` 挡住）。
- **既有测试未改、未弱化、未跳过**：
  - `tests/cxx14/container/container_noexcept_cxx14_a_review_test.cpp`（4 TEST，1.1.5 A 复审）原样通过；
  - `tests/unit/container/` 36 TU / 405 TEST 原样通过（C++98）；
  - `tests/negative/container/` 37 条负向用例原样通过（未改任何负向文件）。
- **P2 登记（契约文档滞后；task-124 同步 array 与测试计数，task-152 补齐其余行数基线）**：
  - `docs/test-contract/container-sequences.md` 原记 `array.hpp（392 行）`、`tests/unit/container/ 30 个 TU / 357 个 TEST`、负向 22 条且未收录 `tests/cxx14/container/`；`docs/test-contract/container-associative.md` §0 计数同样滞后。task-124 已同步：`array.hpp` 438 行、unit 36 TU / 405 TEST、cxx14 2 TU / 9 TEST、负向 37 条、序列 125 行（A 104 / B 14 / C 7 / D 0）与关联 39 行（A 30 / B 1 / C 4 / D 4），并登记 1.1.6 constexpr/get noexcept 条目（`check_contract_refs` PASS：A/B 146 行、标记 288 个/31 文件）。**注意：task-124 时仅 array 行数与测试计数对齐，其余 16 个容器公开头（vector/deque/list/forward_list + 关联/无序/adapters 11 头）的行数基线仍停留在旧值**；task-152（worker-7，2026-12-21）已按当前工作树 `wc -l` 实测同步：
    - 序列 5 头 + 聚合头：vector 4633、deque 3913、list 2409、forward_list 2584、container.hpp 75；
    - 关联 11 头 + 聚合头：map 1260、multimap 917、set 1050、multiset 1096、unordered_map 1001、unordered_multimap 940、unordered_set 1012、unordered_multiset 1049、queue 438、priority_queue 423、stack 433、container.hpp 75；
    - 本轮仅改行数基线，未改两契约 §1 契约行、测试证据与其它口径。
  - 该两文件不在本报告任务写域（`docs/验证/1.1.6/container.md` 之外），由 worker-7 的 task-124 与 task-152 契约同步落实；除上述行数基线已由 task-152 补齐外，本报告无其它遗留待办。
- **1.1.5 报告补遗**：`docs/验证/1.1.5/container.md` 的 array noexcept 审计未含 `get`；历史报告未回改，以本报告 §3.2 记录。

## 6. 验证与证据

- 环境：`Ubuntu 26.04.1 LTS` x86_64；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`（clang 默认使用 libstdc++ 15）。独立构建路径 `/tmp/cxx14-116-worker7/`（gtest 对象 `gtest-all.o`/`gtest_main.o` 为本 worker 独立产物）；未触碰、未并发跑全量 `build-1.1.6`。
- 新 TU（g++，0 告警）：
  - `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -isystem third_party/googletest/include -Itests tests/cxx14/container/container_cxx14_constexpr_test.cpp /tmp/cxx14-116-worker7/gtest-all.o /tmp/cxx14-116-worker7/gtest_main.o -o /tmp/cxx14-116-worker7/container_constexpr_gcc -pthread && /tmp/cxx14-116-worker7/container_constexpr_gcc` → **5/5 PASS**（exit 0）。
- 新 TU（clang++，0 告警）：同命令换 `clang++`，输出 `container_constexpr_clang` → **5/5 PASS**（exit 0）。
- 既有 cxx14 noexcept TU（g++ / clang++，C++14，严格档）→ 各 **4/4 PASS**。
- worker-2 复现探针（g++ C++14 `-fsyntax-only`，`-Werror -pedantic-errors`）→ **OK**。
- C++98 兼容回归：
  - `bash /tmp/cxx14-116-worker7/build_unit_container.sh`：`tests/unit/container/*.cpp` 36 TU，`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -isystem third_party/googletest/include -Itests` 编译运行 → **36 TU / 405 TEST 全 PASS，`DONE fail=0`**（日志在 `/tmp/cxx14-116-worker7/unit_container/*.{build,run}.log`）。
  - `/tmp/cxx14-116-worker7/array_cxx98_probe.cpp`（聚合初始化、访问器、`get` 左值/const/tag、零长、比较/swap/tuple_size）→ `array_cxx98_probe OK`；`tests/unit/container/seq_array_test.cpp` C++98 → **8/8 PASS**。
  - 聚合头全档：`/tmp/cxx14-116-worker7/all_headers.cpp`（仅 `#include <cxx14/container/container.hpp>`）g++ `-std=c++98/11/14/17/20` 与 clang++ `-std=c++98/11/14` 均 `-fsyntax-only` **OK**（`-Wall -Wextra -Werror -pedantic-errors`）。
- 负向门禁：`python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 4 --module container --gate` → **37 项 PASS、FAIL 0**（A=0/C=0/B=0，exit 0）。
- 仓库门禁（真实执行，rc=0）：
  - `python3 tools/test_purity.py --repo . --module container --gate` → 16 项、FAIL 0（R1..R16 违规均 0）；
  - `python3 tools/check_contract_refs.py --repo . --module container` → 6 项 PASS、FAIL 0（契约标记 288 个/31 文件）；
  - `python3 tools/check_test_includes.py --repo .` → PASS（1205 条 include、允许 21 头、0 条细粒度/detail）；
  - `python3 tools/check_license_headers.py --repo .` → `total=926 derived=68 self=858 bad=0`（并发 worker 增删文件时总数会变动，以执行时输出为准）；
  - `python3 tools/layer_guard.py --repo . --gate` → PASS（头文件 160、include 边 636、违规 0、悬空 0）；
  - `python3 tools/platform_guard.py --repo . --gate` → 10 项、FAIL 0。
- **未执行**：全量 `ctest`/全量 `build-1.1.6`（留给 lead 统一集成，避免与其它 worker 争用）；`tools/coverage_report.py`、`fake_green_guard.py`、`probe_std_deps.py`；MSVC/多机矩阵；GCC 6.4 实机编译（仅源码对照）；1.1.5 五机数据复测。
- 变更文件：
  - `include/cxx14/container/array.hpp`（+36/−21）；
  - `include/cxx14/detail/container/algorithm.hpp`（+8/−4）；
  - 新增 `tests/cxx14/container/container_cxx14_constexpr_test.cpp`（280 行）；
  - 新增本报告 `docs/验证/1.1.6/container.md`。
  - 未改：`detail/platform/**`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG、`docs/test-contract/**`、`tests/negative/**`、algorithm 写域文件。

## 7. 跨模块、风险与交接

- **跨模块 P0（min/max）**：由 worker-2（task-109 algorithm）与 lead 登记，已在本任务内修复 `include/cxx14/detail/container/algorithm.hpp` 四载；`cxx14::min/max` 经 `container.hpp` 公开，algorithm 侧 `minmax/min_element/max_element/minmax_element` 与对应测试仍归 worker-2，本任务未改 algorithm 写域文件。已同步 lead/worker-2（见完成回报）。
- **get noexcept 补遗**：1.1.5 族遗漏由本任务修复并测试锁定，已同步 lead；1.1.5 报告不回改。
- **并发改动边界**：`detail/container/functional.hpp`（worker-1 functional）与 `detail/container/pair.hpp`（worker-3 utility）在工作树中已有并发修改；本任务未触碰。`container.hpp` 经 `detail/container/functional.hpp` 顶层 using 引入 `greater/equal_to/plus/...`，`cxx14::less` 仍由 functional 模块提供，本测试用 `cxx14::container::less<int>`（契约内 owner 名字）与 `cxx14::greater<int>`，两处经 g++/clang++ C++14 验证可用。
- **合并注意**：
  1. 新 TU 依赖 GLOB 自动注册；集成前重新 configure 即出现 `cxx14_test_cxx14_container_container_cxx14_constexpr_test` 目标；
  2. 契约文档计数滞后（§5 P2）已由 worker-7 task-124 同步 `docs/test-contract/container-*.md`（无遗留）；
  3. `allocator.hpp` 的 MSVC `auto` 探测与 `vector/deque` 的 MSVC 分支需在 MSVC 验证轮确认（本轮未实机验证 MSVC）；
  4. 勿在 C++14 基线之外给 `array` 的 `begin/end/data`、非 const 访问器、`fill/swap` 误加 `constexpr`；勿给 `get(array&&)` tag 载体强标 constexpr（会破坏 C++98 编译）。
- **1.1.7 线索**：container 公开面 constexpr/auto/返回类型面已闭合（P0=0 剩余）；遗留为 B 类（tag 载体、C++11 档、MSVC 分支、条件 noexcept）与 P2（契约文档计数已同步、1.1.5 get noexcept 补遗记录）；`detail/container/allocator.hpp` 的 MSVC `auto` 探测已由 memory 报告审计确认（`allocator.hpp` 10 处 + `allocator_traits.hpp` 2 处，内部 SFINAE 探针、不改；1.1.5 五机报告记 MSVC 19.52.37032 x64/x86 805 目标/382 测试通过）。

## 8. 整改历史

- 本轮（1.1.6）首次交付：
  - 审计 container 公开头 17 个 + 支撑层 13 个；确认 C++14 容器 constexpr 仅 array，支撑层仅 min/max 四载；`auto`/尾置返回仅 MSVC 分支（vector/deque）与 allocator（memory 写域）。
  - 修复 P0-1（array 13 处 constexpr + get(array&) 直取 `_S_ref`）、P0-2（get 三载 noexcept，1.1.5 补遗）、P0-3（min/max 四载 constexpr，跨模块登记）。
  - 新增 `tests/cxx14/container/container_cxx14_constexpr_test.cpp`（5 TEST / 39 条可执行 `static_assert`，源文件 40 处含 `:13` 注释）；契约文档计数滞后原登记 P2，已由 worker-7 task-124 同步。
  - 上述编译、运行、负向与门禁命令均在本机真实执行，结果见 §6。
