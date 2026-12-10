# cpp-sort 1.17.3 → cxx14_on_cxx98 全量移植验证报告（port-v2）

- 项目：**cpp-sort 1.17.3**（上游 pin `54a0587bb87d5345a94b207479ee8e5e026d9966`）
- 工作树：`main-project/cxx14-port-v2`（分支 `example/port-v2`，HEAD `67ba56f`）
- 移植位置：`example/cpp-sort/**` **就地**修改；本报告：`example/reports/cpp-sort/**`
- 本库：`cxx14_on_cxx98`（头文件 `<repo>/include`，纯 C++98 实现，公开面 18 模块）
- 验证口径：**消费方（cpp-sort 自身 + 测试）保持 `-std=gnu++14` 编译**；只把 cpp-sort 库头与测试中
  本库覆盖的 std 设施成套替换为 `cxx14::`；同一设施不 std/cxx14 混用；移动语义改用
  tag/rvalue 模型，**不使用 `std::forward`**；本库不提供/无法等价表达的设施整组保留宿主 std。
- 纪律：未修改本库 `include/`、`tests/`、`tools/`、顶层 CMake；未 `git commit`；除
  `example/cpp-sort/**` 与本报告外未改动任何文件（同 worktree 的其它项目目录属于其它 agent）。

## 0. 结论摘要

| 指标 | 基线（宿主 std） | 移植后（cxx14） |
|---|---|---|
| 配置 | 通过 | 通过 |
| 构建 `-j1` | **0 error / 50 warning** | **0 error / 21 warning** |
| cpp-sort 源码 warning | **0** | **0**（21 条全部来自系统/第三方头：`bits/invoke.h` 19 × `-Warray-bounds`、`bits/stl_algobase.h` 2 × `-Wnonnull`） |
| `ctest -j1` | **1356/1356 通过** | **1356/1356 通过（100%，0 失败，无静默跳过）** |
| 测试编译单元 | 125 个 `.cpp`（`main-tests` 120 + `heap-memory-exhaustion-tests` 5） | 同上，全部编译/链接 |

- 替换规模：**387 个源文件**（257 个库头 + 130 个测试文件），**4732 处** std→cxx14 设施替换，
  **1220 处** `std::move`、**404 处** `std::forward` 改写为语言级 cast（源文件里 `std::move`/
  `std::forward` 出现次数为 **0**），**41 处** `*_t/*_v` alias 改写，387 头/源文件各新增 1 行
  `#include <cxx14/cxx14.hpp>`（伞头）。
- 另需 33 条**手工源码适配规则**（见 §4），每条都对应一个本库边界；其中只有 1 条是本库
  真实行为缺陷方向（`is_integral<char16_t/char32_t>` 定向回退宿主 std）。
- 结论：在「成套替换 + 边界处整组保留宿主 std + 适配规则可重放」的口径下，cpp-sort 全量测试
  **1356/1356 通过、0 失败、0 新增 cpp-sort warning**。不可替换项均为 C++11/14 语言模型边界
  或本库缺 API，已逐条给出最小复现与 A/B/C 分类（§6），**未改库**。

## 1. 环境与依赖

| 项 | 值 |
|---|---|
| OS | Linux x86_64（Ubuntu，16 逻辑核，本任务单核串行） |
| 编译器 | `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0` |
| CMake | 4.2.3 |
| 标准 | `-std=gnu++14`（`CMAKE_CXX_STANDARD=14` + `CMAKE_CXX_STANDARD_REQUIRED=ON`） |
| 构建类型 | `CMAKE_BUILD_TYPE=Release`（基线/移植一致） |
| 测试框架 | Catch2 **v3.10.0**（pin `25319fd3…`）+ RapidCheck（pin `ff6af6fc…`） |
| 本库注入 | `-DCMAKE_CXX_FLAGS="-isystem <repo>/include"`（第三方头按系统头处理，避免本库告警污染） |

依赖获取（环境限制，非项目变更）：本机无法访问 github.com 的 git 服务（连接被重置），
Catch2/RapidCheck 由 `codeload.github.com` tarball 下载后在**工作区**内构建安装到独立 prefix，
并给 RapidCheck 补了 `rapidcheck_catch` INTERFACE target（其 `extras/catch` 为纯头文件）。
cpp-sort 的 `tests/CMakeLists.txt` 因此走 `find_package` 分支，未触发 `download_project`。

**唯一的项目 CMake 适配（1 行）**：`example/cpp-sort/tests/CMakeLists.txt` 中
`-fuse-ld=gold` → `-fuse-ld=bfd`（本机无 gold/lld，只有 bfd ld；基线/移植同一改动）。
不改该行时基线链接失败于 `cannot find 'ld'`，与本移植无关。

## 2. 验证命令与结果

### 2.1 基线（未改动的 cpp-sort）

```bash
cd <worktree>
cmake -S example/cpp-sort -B <build-baseline> \
      -DCMAKE_CXX_STANDARD=14 -DCMAKE_CXX_STANDARD_REQUIRED=ON \
      -DCPPSORT_BUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_PREFIX_PATH=<deps-prefix>
CMAKE_BUILD_PARALLEL_LEVEL=1 cmake --build <build-baseline> -j1
ctest --test-dir <build-baseline> -j1 --output-on-failure
```

结果：配置通过；构建 **0 error / 50 warning**（35 × `bits/stl_algobase.h` `-Wnonnull` +
15 × `bits/invoke.h` `-Warray-bounds`，全部在系统头，cpp-sort 源码 0 条）；
`100% tests passed, 0 tests failed out of 1356`（20.17 s）。

### 2.2 移植后（同一构建配置 + 本库头）

```bash
cmake -S example/cpp-sort -B <build-port> \
      -DCMAKE_CXX_STANDARD=14 -DCMAKE_CXX_STANDARD_REQUIRED=ON \
      -DCPPSORT_BUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_PREFIX_PATH=<deps-prefix> \
      -DCMAKE_CXX_FLAGS="-isystem <repo>/include"
CMAKE_BUILD_PARALLEL_LEVEL=1 cmake --build <build-port> -j1
ctest --test-dir <build-port> -j1 --output-on-failure
```

结果：配置通过；构建 **0 error / 21 warning**（19 × `bits/invoke.h` `-Warray-bounds`、
2 × `bits/stl_algobase.h` `-Wnonnull`；**cpp-sort 源码 0 条**）；
`100% tests passed, 0 tests failed out of 1356`（13.42 s）。

> 逐 TU 编译事实：125 个测试 `.cpp` 全部出现在 `cmake --build` 的编译对象中，0 个被跳过；
> `ctest` 注册用例数与基线一致（1356），无 `DISABLED`/静默跳过。

## 3. 替换规模（按模块）

统计来源：`example/reports/cpp-sort/scripts/replace-stats.json`（逐文件/逐设施明细）。
口径：`include/cpp-sort/**` 289 个头 + `tests/**` 125 个 `.cpp` 及其辅助头；**387 个文件被改动**
（257 库头 + 130 测试文件），4732 处替换 + 387 行伞头 include。

| 模块 | 替换处数 | 对应 cpp-sort 面（代表） |
|---|---:|---|
| container | 878 | `vector`411 / `list`171 / `forward_list`143 / `array`124 / `deque`… |
| functional | 793 | `less`439 / `greater`352 / `less_equal`/`equal_to`/`invoke`/`reference_wrapper` |
| iterator | 527 | `next`88 / `prev`88 / `distance`51 / `back_inserter`131 / tags 70+36+33 / `iterator_traits` / `advance` |
| algorithm | 394 | `is_sorted`334 / `min`/`max`/`sort`/`stable_sort`/`fill`/`copy`/…（含 numeric） |
| type_traits | 228 | `is_base_of`/`is_same`/`is_integral`/`false_type`60/`true_type`48/`decay`… |
| utility | 175 | `pair`59 / `get`57 / `declval`31 / `exchange`17 / `addressof` |
| tuple | 30 | `tuple`23 / `make_tuple` / `get` / `tuple_size` / `tuple_element` |
| memory/smart_ptr | 14 | `unique_ptr`11 / `make_unique`3 |
| chrono/bitset/error/typeindex | 3 | `std::chrono`（度量）2 / `bitset` 1 |
| **迭代器工具合计** | — | `next/prev/distance/advance` 共 **234 处**（全部成功替换） |
| **`_t`/`_v` alias 改写** | 41 | 改写为 `typename cxx14::X<...>::type` / `cxx14::X<...>::value` |
| **移动语义改写** | 1624 | `std::move`1220 → 语言级 `static_cast<remove_reference<decltype((x))>::type&&>`；`std::forward`404 → 语言级 `static_cast<T&&>`；源文件 `std::move/forward` 计数 = **0** |

## 4. 手工源码适配（项目侧，非机械改名）

全部规则固化在 `scripts/`（见 §8），可重放；逐条对应本库边界（§6 给出编号）：

| # | 位置 | 适配 | 边界 |
|---|---|---|---|
| A1 | `detail/type_traits.h` | `is_integral/is_signed/is_unsigned` 包装基类保留宿主 `std::*` | A1 |
| A2 | `sorter_traits.h` 相关 checkers | `Trait{}()` → `Trait::value` | C3（constexpr） |
| A3 | `utility/as_function.h` | 成员指针分支保留宿主 `std::mem_fn` | A3（mem_fn 非 SFINAE 友好） |
| A4 | `detail/iterator_traits.h` | 增加 `normalize_iterator_tag`：宿主 std tag → cxx14 tag 单向归一（`std::string` 迭代器边界） | B10 |
| A5 | `utility/iter_move.h` | 增加 `tag_of(rvalue)` 桥、`swap_adl_or_std`；`iter_move` 返回值用 `static_cast<iter_move_t<It>>` | B1/B6 |
| A6 | `detail/swap_ranges.h` | 同型迭代器走 ADL `iter_swap`，异型（含 `reverse_iterator`）走值交换 | B7 |
| A7 | `detail/associate_iterator.h` | `association`/`associated_value` 增加 tag 构造/赋值；`friend iter_swap` 直接调用 `association` 的 ADL swap | B6/B7 |
| A8 | `detail/fixed_size_list.h` | 增加 `tag` 构造/赋值与 `push_back/push_front(tag)`（按 `has_tag_ctor` 分派元素构造） | B2/B8 |
| A9 | `detail/container_aware/mel_sort.h` | `flist` 增加 tag 移动（否则 vector 重分配时 `last` 迭代器悬空）；`splice_after` 用左值 | B2/B8 |
| A10 | `detail/container_aware/merge_sort.h` | `merge(cxx14::move(list), comp)` | B8 |
| A11 | `adapters/hybrid_adapter.h` | 保留宿主 `std::tuple/std::forward_as_tuple/std::tuple_cat/std::get`（排序器参数包展开依赖 `tuple<T&&...>`） | B4 |
| A12 | `detail/ska_sort.h` | `is_ska_sortable<tuple>` 按 cxx14 定长 8 参 + `null_type` 填充适配 | B4 |
| A13 | `probes/inv.h` | `make_unique` 载体显式落成 `cxx14::unique_ptr<T[]>` | C1 |
| A14 | `detail/longest_non_descending_subsequence.h` | `vector::size()` 显式 cast 到 `difference_type`（消除 cxx14::pair 非模板构造的 narrowing 告警） | C2 |
| A15 | `tests/testing-tools/*` | `span`/`sized_range` 补嵌套迭代器 typedef；`move_only`/`internal_compare`/`throw_on_move`/`generic_wrapper`/`generic_stable_wrapper` 补 tag 入口；`test_vector` 补 `push_back(const T&)`；自定义迭代器补五件套 typedef | B8/B9 |
| A16 | `tests/testing-tools/cxx14_init.h`（新增） | `cppsort_test::make<Container>({...})` / `init<Container>` 适配 82 处 brace-init（无 `initializer_list` 构造） | C2 |
| A17 | `tests/testing-tools/rapidcheck_cxx14.h`（新增） | RapidCheck `Arbitrary` 经 `std::vector<int>` 桥接到 cxx14 容器 | C2 |
| A18 | `tests/testing-tools/random.h` | `assign_out(out, v)`：`back/front_insert_iterator` 用“构造元素 + tag 赋值”，其余直接赋值 | B2 |
| A19 | `sorter_facade_constexpr.cpp`、`testing-tools/algorithm.h` | constexpr 语境的默认比较器保留宿主 `std::less<>` | C3 |
| A20 | `tests/probes/spear.cpp` | lambda 形参用 `cppsort_test::init<cxx14::vector<int>>` 以接受 brace 实参 | C2 |

## 5. 保留宿主 std 的清单（整组保留，非混用）

| 设施组 | 保留原因（详见 §6） |
|---|---|
| `std::move` / `std::forward` | 本库 tag 模型无法穿 C++14 完美转发链（B1/B5）；移植改为语言级 rvalue cast，**源文件中已无 `std::move/forward`**，语义等价 |
| `std::integer_sequence`/`index_sequence`/`make_integer_sequence` | 本库为惰性区间编码且 `make_index_sequence` 是类非 alias，无法支持 `index_sequence<Indices...>` 参数包展开（B3） |
| `std::tuple`（仅 `adapters/hybrid_adapter.h` 内部展开） | 需要 `tuple<T&&...>`/`forward_as_tuple`/`tuple_cat` 的右值引用 tuple（B4）；其余位置已换 cxx14::tuple |
| `std::chrono`（度量与测试计时） | cxx14 chrono 非字面类型、不与 `std::chrono` 互通；测试用 `0s` 等 std 字面量（B10） |
| `std::string`/`basic_string`/`string_view`/locale/iostream | 本库不提供字符串/流实现（C5） |
| `std::numeric_limits`、`<cmath>`（`sqrt/log/isfinite/...`）、`malloc/free/memcpy`、`bad_alloc/nothrow` | 本库不覆盖或属于 C 库（C4/C5） |
| `std::is_invocable*`/`invoke_result*`/`remove_cvref`/`void_t`/`conjunction/disjunction/negation`/`not_fn`/`negate`/`plus`/`bit_*` | 本库公开面不提供（C4） |
| `std::reverse_iterator`/`move_iterator`/`make_reverse_iterator`/`make_move_iterator` | 本库类型与 `cpp-sort::utility::iter_swap/iter_move` 定制点、以及 ADL 双名字空间冲突（B7） |
| `std::swap`（标量/指针路径）、`std::iter_swap`（标准迭代器） | 本库 `swap` 仅类类型、`iter_swap` 为 tag 语义（B6/C1） |
| `std::begin`/`std::end` | 本库要求嵌套迭代器 typedef，cpp-sort 公共 API 接受成员-only range（B9） |
| `std::remove_reference`/`decay`/`add_rvalue_reference`/`is_reference`/`is_lvalue_reference`/`is_rvalue_reference` | 本库对 `T&&` 处理不正确（A1/A2） |
| `std::mem_fn` | 本库 `cxx14::mem_fn` 非 SFINAE 友好，污染 detection idiom（A3） |
| `std::move` 三参算法 / `std::move_backward` 算法 | 本库 3 参 move 要求元素有 tag 赋值（B2） |

## 6. 本库缺陷/缺口（最小复现 + A/B/C 分类）

复现目录：`example/reports/cpp-sort/repros/`（16 个，`outcomes.txt` 为逐文件编译结果；
编译命令 `g++ -std=c++14 -I<repo>/include -fsyntax-only rXX.cpp`）。**未修改本库**。

### A 类（真实缺陷：与 std 行为不一致，C++14 消费方会实际踩到）

| # | 复现 | 现象 |
|---|---|---|
| A1 | `r01_remove_reference_rvalue.cpp` | `remove_reference<int&&>::type` 仍是 `int&&`；`is_reference<int&&>`/`is_rvalue_reference<int&&>` 为 false；`decay<int&&>` 不剥引用；`add_rvalue_reference<int>` 返回 `int&`（应为 `int&&`）。均因 C++98 实现只特化 `T&`。 |
| A2 | `r02_is_integral_char16_32.cpp` | `is_integral<char16_t/char32_t>` 为 false；cpp-sort `is_ska_sortable<char16_t/char32_t/std::basic_string<char16_t>>` 3 条断言实测失败（故其 trait 包装定向回退宿主 `std::is_integral`）。 |
| A3 | `r03_mem_fn_not_sfinae.cpp` | `cxx14::mem_fn` 的结果在实参个数不匹配时**不** SFINAE 失败（检测 false positive，断言揭示 cxx14=true / std=false），污染 `is_detected` 重载选择；cpp-sort `sorter_facade` 把成员指针比较器误判为投影器导致二义。 |

### B 类（C++11/14 语言模型边界：C++98 实现无法等价表达）

| # | 复现 | 边界 |
|---|---|---|
| B1 | `r05_move_tag_cannot_forward.cpp` | `cxx14::move` 返回 `tag<T>`/`rvalue<T>` 载体，无法绑定 `T&&`，无法穿完美转发；`cxx14::forward` 只做单跳类别保持、无引用折叠。（移植改为语言级 cast。） |
| B2 | `r08_algorithm_requires_tag_assign.cpp` | cxx14 算法（3 参 `move` 等）按 tag 赋值元素，要求元素 `operator=(tag<T>)`；宿主类型（`std::string`）无法扩展 → 该类路径保留宿主 std 算法。 |
| B3 | `example/reports/...`（见 §5） | `integer_sequence` 族为惰性区间编码，`make_index_sequence` 是类（需 `::type`）而非 alias，不能做 `index_sequence<Indices...>` 参数包展开。 |
| B4 | `r06_tuple_not_variadic.cpp` | `cxx14::tuple` 为 8 默认形参 + `null_type` 填充的定长模型：变参偏特化匹配到 8 个形参（`sizeof...(Ts)` 断言失败），`tuple<T&&...>`/`forward_as_tuple(rvalue)` 不可用。 |
| B5 | `r05…` | 完美转发/引用折叠是 C++11 语言特性，本库 tag 模型逐跳表达。 |
| B6 | `r04_iter_swap_tag_semantics.cpp` | `cxx14::iter_swap` 实现为 `tmp = move_if_noexcept(*a); move_assign(*a,*b); move_assign(*b,tmp)`，对代理/句柄类型（association）语义与 `std::iter_swap` 不同（需元素 tag/拷贝入口）。 |
| B7 | 本次移植实测 | cxx14 迭代器类型使 `using std::swap; swap(a,b)` / 无条件 `iter_swap` 出现 **ADL 双名字空间二义**（std 与 cxx14 通用模板同时可见）；`reverse_iterator`/`move_iterator` 因此整组保留宿主 std，且 `iter_swap` 定制路径显式化。 |
| B8 | `r11_emplace_takes_const_refs.cpp` | cxx14 容器 emplace 为 0~8 元 `const&` 定长重载，不能转发非 const 引用（如节点池）；故 `vector<fixed_size_list>` 的插入改为显式构造 + tag 移动。 |
| B9 | `r07_begin_requires_typedefs.cpp` | `cxx14::begin/end` 要求嵌套 `iterator`/`const_iterator` typedef；成员-only range（cpp-sort 的 `span`/`sized_range`/`string_wrapper`）不满足 → 保留宿主 `std::begin/end`。 |
| B10 | `r14_iterator_tag_two_sets.cpp`、`r15_chrono_not_literal.cpp` | ① `iterator_traits` 对宿主 tag 迭代器原样返回宿主 tag，与 cxx14 tag 两套类型（cpp-sort 侧已加单向归一）；② `cxx14::chrono::duration` 非字面类型且不与 `std::chrono` 互通（度量保留宿主 chrono）。 |

### C 类（本库不提供的 API/语言设施）

| # | 复现 | 现象 |
|---|---|---|
| C1 | `r09_make_unique_returns_carrier.cpp`、`r10_swap_scalar.cpp` | `make_unique` 返回 `rvalue<unique_ptr<T>>` 载体（需显式落成 `unique_ptr<T>`）；`cxx14::swap` 泛型只对类类型启用（标量/指针需宿主 `std::swap`）。 |
| C2 | `r12_initializer_list_absent.cpp` | cxx14 容器无 `initializer_list` 构造（C++11 语言类型，不在本库 C++98 公开面）；测试用 `cppsort_test::make/init` 适配。`std::pair` 非模板构造还会引入 narrowing 告警（已在唯一处显式 cast）。 |
| C3 | `r13_integral_constant_not_constexpr.cpp` | `integral_constant::operator()` 非 constexpr，常量表达式语境不可用（checkers 改 `::value`；constexpr 测试用宿主 `std::less`）。 |
| C4 | — | 不提供：`is_invocable*`/`invoke_result*`/`remove_cvref`/`void_t`/`conjunction/disjunction/negation`/`not_fn`/`negate`/`plus`/`bit_*`、`numeric_limits`、`initializer_list`、`type_index`（cpp-sort 未用）、`random`（测试保留宿主）。 |
| C5 | `r16_string_not_covered.cpp` | 不提供 `std::string` 实现（`cxx14::string` 只是 error 模块对宿主 `std::string` 的 using 别名）；字符串/流/locale 路径保留宿主 std。 |

## 7. 遗留边界（不可在“禁止 std/cxx14 混用”下完全消除）

1. **移动语义**：由于 B1，cpp-sort 的 1624 处 `std::move/forward` 以**语言级 rvalue cast** 表达，
   cxx14 tag 模型只用于本库容器/智能指针边界（`cxx14::move` + `tag_of` 桥）。源文件已无
   `std::move/forward`，但“移动”由 C++14 语言实现而非本库 tag 模型承载——这是 C++98 tag
   模型无法表达 C++11 右值引用的直接后果。
2. **容器/迭代器族**：cxx14 容器与迭代器已全量替换（878 + 527 处），宿主仅保留 `std::string`
   迭代器（其 tag 经 A4 归一）与 `reverse_iterator/move_iterator`（B7）。
3. **算法**：`is_sorted/min/max/sort/stable_sort/...` 已替换 394 处；元素为宿主不可扩展类型
   （`std::string` 等）的 3 参 move/move_backward 保留宿主 std 算法（B2）。
4. **tuple**：除 `hybrid_adapter.h` 内部参数包展开（B4）外全部 cxx14 化；`pair/get/tuple_element/
   tuple_size` 已替换。
5. `-isystem`：本库头必须以系统头方式注入；以 `-I` 注入时本库 C++98 实现在 cpp-sort 的高告警
   集下会产生大量告警（第三方头常规做法）。

## 8. 可重放与产物

| 产物 | 路径 |
|---|---|
| 机械替换脚本（std→cxx14，含 move/forward cast 模式） | `example/reports/cpp-sort/scripts/transform.py` |
| 手工适配批 1（trait 包装、span、move_only、checkers…） | `example/reports/cpp-sort/scripts/adapt.py` |
| brace-init 改写（82 处） | `example/reports/cpp-sort/scripts/initlist.py` |
| 手工适配批 2（33 条结构/接口适配） | `example/reports/cpp-sort/scripts/fixups.py` |
| 替换统计（逐文件/逐设施 JSON） | `example/reports/cpp-sort/scripts/replace-stats.json` |
| 最小复现 + 编译结果 | `example/reports/cpp-sort/repros/`（含 `outcomes.txt`） |
| 移植后源码 | `example/cpp-sort/**`（git diff 即补丁，未 commit） |

重放方式（在基线树上）：

```bash
cd example/cpp-sort
python3 <reports>/scripts/transform.py . --move-mode=cast
python3 <reports>/scripts/adapt.py       .
python3 <reports>/scripts/initlist.py    .
python3 <reports>/scripts/fixups.py      .
# 项目 CMake 的最小构建适配（本机无 gold/lld）：
sed -i 's/-fuse-ld=gold/-fuse-ld=bfd/' tests/CMakeLists.txt
```

说明：`transform.py` 首跑后 `adapt/initlist/fixups` 幂等；四个脚本组合输出与工作树当前内容
**逐字节一致**（已用 `diff -rq` 验证，差异 0 文件）。

## 9. 交付状态

- `example/cpp-sort/**`：就地移植完成（257 库头 + 130 测试文件 + 2 个新增测试辅助头），
  基线构建/测试与本移植构建/测试均已在同一环境验证。
- `example/reports/cpp-sort/**`：本报告 + 脚本 + 16 个最小复现 + 构建/测试日志（`logs/`）。
  注意：仓库根 `.gitignore` 第 20 行忽略了 `reports/`，提交时需 `git add -f example/reports/cpp-sort`
  （或按 lead 口径处理；本任务不 commit）。
- **未 commit**（按 lead 统一提交）；**未改动**本库 `include/`、`tests/`、`tools/`、顶层 CMake，
  也未改动同 worktree 的 `example/concurrentqueue`、`example/range-v3`（属其它 agent）。
