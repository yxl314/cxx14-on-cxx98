# cpp-sort 1.17.3 → cxx14_on_cxx98 移植验证报告

- 项目：**cpp-sort 1.17.3**（C++14 基线，最后一条 C++14 线）
- 基线 pin：tag `1.17.3` / commit `54a0587bb87d5345a94b207479ee8e5e026d9966`
  （只读副本：主仓 `example/cpp-sort`）
- 移植副本：worktree `_wt/example-port/example/cpp-sort`（分支 `example/port`）
- 本库：`cxx14_on_cxx98`（`#include <cxx14/...>`，纯 C++98 实现，头文件
  `/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98/include`）
- 验证口径：**消费方继续用 `-std=gnu++14` 编译**；只把 cpp-sort **内部**使用的、
  本库覆盖且语义等价的 std 设施替换为 `cxx14::`；宿主 std 容器/智能指针/比较器
  等保留（见 §5/§6 的边界与缺口）。
- 纪律：未修改 `include/`（本库），未修改测试逻辑，未 `git commit`。

## 0. 结论摘要

| 指标 | 基线（std） | 移植后（cxx14） |
|---|---|---|
| 配置 + 构建（gcc 15.2，`-std=gnu++14`） | 通过 | **通过** |
| 编译 warning 数（cpp-sort 测试 126 个编译单元） | 0 | **0** |
| 编译 error 数 | 0 | **0** |
| `ctest` 结果 | **1356/1356 通过** | **1356/1356 通过** |
| 失败数 | 0 | **0**（未静默跳过任何用例） |

- 替换规模：**131 / 289** 个库头文件；**474 处** std 设施 → `cxx14::`；
  每个被改头文件新增 1 行 `#include <cxx14/cxx14.hpp>`（131 行）。
- patch：`example/port/patches/cpp-sort/0001-internal-std-to-cxx14.patch`
  （131 文件，+590 / −459 行，4820 行；`patch -p1` 可从基线重放，已实测逐字节还原）。
- **本轮真实收获**：发现 1 个本库**覆盖缺口**（`is_integral`/`is_signed`/`is_unsigned`
  不覆盖 C++11 的 `char16_t`/`char32_t`，实测导致 cpp-sort `is_ska_sortable` 3 条断言
  失败，移植中定向回退宿主 `std` trait）；其余 13 项能力边界均给出最小复现并归因
  （`*_t/*_v` alias 缺失、`less<>` 默认模板实参缺失、`integral_constant` 缺 constexpr、
  `begin/end` 依赖嵌套迭代器 typedef、`move/forward` tag 语义、两套 iterator tag 等）。
- 结论：**在“语义等价替换 + 明确的 C++11 语义边界”口径下，本库可作为 C++14 消费方的
  替代设施完成 cpp-sort 全量测试套件验证（0 warning / 0 failure）**；`std::move/forward/
  std::less<>/std::begin` 等 6 类设施因 C++98 基线语义或本库 API 缺口无法“无缝替换”，
  需保留宿主 std（逐条归因见 §5、§6）。

## 1. 环境与工具链

| 项 | 值 |
|---|---|
| OS | Ubuntu（Linux x86_64） |
| 主编译器 | `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0` |
| 交叉验证编译器 | `clang++ 22.1.2`、`g++-11 11.5.0`（语法检查，见 §3.3） |
| CMake | 4.2.3 |
| 构建类型 | 默认（Debug 语义：`CMAKE_BUILD_TYPE` 未设置，同基线命令） |
| 标准 | `-std=gnu++14`（cpp-sort `target_compile_features(cxx_std_14)`） |
| 测试框架 | Catch2 v3.10.0 + RapidCheck（CMake FetchContent 自动下载，网络可用） |
| 本库注入方式 | `-isystem <repo>/include`（第三方头，见 §3.4 告警说明） |

**环境限制（非项目缺陷，2 条）**：

1. **链接器**：cpp-sort 的 `tests/CMakeLists.txt`（第 107–113 行）在
UNIX+GNU 下硬编码 `-fuse-ld=gold`，本机未安装 gold/lld（只有 bfd ld），导致
`collect2: fatal error: cannot find ‘ld’`。验证脚本在
`example/port/logs/ld-shims/` 下生成 `ld.gold -> /usr/bin/ld`（bfd）垫片并前置
`PATH` 解决；**未修改基线源码/CMake**。脚本 `scripts/cpp-sort/build.sh` 已内置该垫片。
2. **依赖下载网络抖动**：Catch2/RapidCheck 由 FetchContent 从 GitHub 拉取，本环境对
   `github.com` 的连接偶发 reset（RapidCheck 还需拉 `ext/googletest`、`ext/catch`
   两个子模块）。实测重跑 1–2 次即可恢复；也可本地 clone 后复用：
   `CATCH2_SRC=/tmp/Catch2 RAPIDCHECK_SRC=/tmp/RapidCheck bash scripts/cpp-sort/build.sh`
   （脚本通过 `FETCHCONTENT_SOURCE_DIR_*` 透传，见 §7）。

## 2. 替换清单

统计口径：`include/cpp-sort/**/*.h`（289 个头文件）中 **std 限定名出现次数**
（注释中的出现也一并替换，保持文档一致）；逐文件明细见
`example/port/logs/cpp-sort-replace-stats.json`。

### 2.1 设施 → 替换处数

| 设施 | 替换处数 | 涉及 | 说明 |
|---|---:|---|---|
| 类型萃取 `std::is_* / remove_* / add_* / decay / conditional / enable_if / common_type ...` | **189**（27 个 trait） | 全库 | 高频：`is_base_of` 57、`is_floating_point` 18、`is_integral` 17、`is_same` 17、`is_empty` 15、`is_arithmetic` 8、`is_trivially_copyable` 6、`is_nothrow_constructible` 5、`is_nothrow_move_constructible` 5、`is_reference` 5、`is_const` 4、`is_volatile` 4、`is_member_object_pointer` 3、`is_trivially_move_assignable` 3，其余各 1–2 |
| `std::next / prev / distance / advance` | **234** | 全库 | next 88、prev 87、distance 51、advance 8 |
| `std::declval` | **31** | 全库 | 未求值语境（`decltype`/`noexcept`/SFINAE） |
| `std::exchange` | **15** | 全库 | 迭代器/指针/整数交换场景 |
| `std::addressof` | **5** | 4 文件 | 绕过重载 `operator&` |
| `#include <cxx14/cxx14.hpp>` | **131** | 131 文件 | 每个被改头文件 1 行伞头 |

合计 **474 处 std 设施替换 + 131 处包含改动**，patch 增删行 +590 / −459。

**定向回退（1 处，3 行）**：`include/cpp-sort/detail/type_traits.h` 的
`is_integral/is_signed/is_unsigned` 包装（`__int128` 扩展点）**基类保留宿主
`std::*`**，原因见 §6 D1（cxx14 对 `char16_t`/`char32_t` 的覆盖缺口）。

### 2.2 被替换文件分布

| 目录 | 文件数 |
|---|---:|
| `include/cpp-sort/detail/**` | 60 |
| `include/cpp-sort/sorters/**` | 27 |
| `include/cpp-sort/adapters/**` | 11 |
| `include/cpp-sort/probes/**` | 11 |
| `include/cpp-sort/utility/**` | 9 |
| `include/cpp-sort/comparators/**` | 8 |
| `include/cpp-sort/metrics/**` | 2 |
| 顶层（`sorter_facade.h`、`sorter_traits.h`、`refined.h`） | 3 |
| **合计** | **131** |

### 2.3 替换规则（可复现）

替换按 `example/port/scripts/cpp-sort/transform.py` 执行（对基线 `include/` 树
原地变换；从基线重跑结果与 patch **逐字节一致**，已实测 `diff -r` 无差异）：

1. `std::<trait>` → `cxx14::<trait>`（61 个 C++14 类别/变换/关系 trait 名单，
   `_t/_v` alias 形式不动，见 D2）；
2. `std::next/prev/distance/advance` → `cxx14::...`；
3. `std::declval` → `cxx14::declval`；`std::exchange` → `cxx14::exchange`；
   `std::addressof` → `cxx14::addressof`;
4. 被改头文件在首个 include 块末尾插入 `#include <cxx14/cxx14.hpp>`。

> 设计取舍：**只替换语义等价的光谱**。`std::move/forward/swap`、`std::less<>/
> greater<>`、`std::begin/end`、`std::iterator_traits`/迭代器 tag、
> `pair/tuple/get`、`unique_ptr/shared_ptr/allocator` 全部保留宿主 std，
> 逐条原因与最小复现见 §5/§6。

## 3. 构建

### 3.1 命令（交付脚本，一键复现）

```bash
cd _wt/example-port
bash example/port/scripts/cpp-sort/build.sh
# 等价于：
cd example/cpp-sort
cmake -S . -B build -DCMAKE_CXX_STANDARD=14 -DCMAKE_CXX_STANDARD_REQUIRED=ON \
      -DCPPSORT_BUILD_TESTING=ON \
      -DCMAKE_CXX_FLAGS="-isystem <repo>/include"          # 本库头文件
cmake --build build -j8
ctest --test-dir build -j8 --output-on-failure
```

日志：`example/port/logs/cpp-sort-{configure,build,ctest}.log`
（基线对照：`baseline-{configure,build,build2,ctest}.log`）。

### 3.2 结果

- 配置：通过（Catch2 v3.10.0、RapidCheck 自动下载；日志末尾
  `Build files have been written to: .../build`）。
- 构建：**0 error / 0 warning**；126 个测试编译单元（`main-tests` 121 + `heap-memory-exhaustion-tests` 5，
  来自 125 个测试 `.cpp`）以及 Catch2/RapidCheck 依赖目标全部编译、链接成功。
  - 日志中 `warning:` 计数 **0**，`error:` 计数 **0**。
- 构建日志：`example/port/logs/cpp-sort-build.log`
  （另存迭代日志 `port-build3.log`（首次全量）、`port-build4.log`（定向回退后增量））。

### 3.3 跨编译器语法检查（抽查）

| 编译器 | TU | 结果 |
|---|---|---|
| `clang++ 22.1.2` | `tests/sorters/ska_sorter.cpp`、`tests/adapters/indirect_adapter.cpp`、`tests/probes/ham.cpp`、`tests/utility/sorting_networks.cpp` | 4/4 `-fsyntax-only` 通过 |
| `g++-11 11.5.0` | 同上 4 个 TU | 4/4 `-fsyntax-only` 通过 |

（全量构建/ctest 只跑了 gcc 15.2；6 平台 × 8 编译器矩阵属 `port/infra` 的 `matrix.sh`
范围，本报告不虚报矩阵结果。）

### 3.4 告警说明（重要集成建议）

- cpp-sort 自身在项目自带的高告警集（`-Wall -Wextra -Wcast-align -Wodr -Wpedantic
  -Wuseless-cast -Wzero-as-null-pointer-constant` 等）下 **0 warning**。
- 本库头文件必须以 **`-isystem`** 注入：若用 `-I`，本库 C++98 写法的实现头在
  cpp-sort 的 `-Wzero-as-null-pointer-constant` 等选项下会产生约 1.3k 条告警
  （均来自 `include/cxx14/**`，如 `detail/container/tree.hpp`、`smart_ptr/
  shared_ptr_base.hpp`、`atomic/atomic.hpp`）。这是“第三方头文件按系统头处理”
  的常规做法，不是 cpp-sort 的告警。建议下游以 `-isystem` / CMake
  `INTERFACE_SYSTEM_INCLUDE_DIRECTORIES` 消费本库。

## 4. 测试结果

| 运行 | 命令 | 用例数 | 通过 | 失败 |
|---|---|---:|---:|---:|
| 基线（未改动） | `ctest --test-dir build -j8 --output-on-failure` | 1356 | 1356 | 0 |
| 移植后 | 同上 | 1356 | **1356** | **0** |

- 基线日志：`example/port/logs/baseline-ctest.log`（`100% tests passed, 0 tests failed out of 1356`）。
- 移植日志：`example/port/logs/cpp-sort-ctest.log`（`100% tests passed, 0 tests failed out of 1356`，3.36 s）。
- 迭代过程中出现的失败**全部**已修复或定向回退，没有“静默跳过”的用例；失败逐条归因见 §5。

## 5. 替换尝试与失败归因（逐条）

“失败”指：把该设施整体替换为 `cxx14::` 后，cpp-sort 测试 TU 编译/测试失败，
因而保留宿主 std（或定向回退）。每项都有最小复现（目录
`example/port/logs/cpp-sort-repros/`，编译方式见该目录 `README.md`）。
归因类别：**A=本库 bug/覆盖缺口**、**B=C++11 语义边界**、**C=缺 API**。

| # | 尝试替换 | 结果 | 归因 | 最小复现 / 证据 |
|---|---|---|---|---|
| 1 | `std::move`（1202 处） | 保留宿主 | **B**：`cxx14::move` 返回 `tag<T>` 载体（类类型），不是 `T&&`；C++14 消费方 `T y(std::move(x))`、把 `std::move(x)` 传给普通按值参数等形态全部不成立 | `r1_move_tag.cpp` |
| 2 | `std::forward`（374 处） | 保留宿主 | **B**：`cxx14::forward` 只做“单跳保类别转发”，无引用折叠；`cxx14::forward<T>(lvalue)` 无匹配 | `r2_forward.cpp` |
| 3 | `std::swap`（11 处） | 保留宿主 | **B/C**：`cxx14::swap` 泛型重载只覆盖类类型（标量/指针请用 `std::swap`）；但 cpp-sort 的 swap 出现在值类型可为标量的算法模板中 | `r10_swap_scalar.cpp` |
| 4 | 透明比较器 `std::less<>`（266 处）/`std::greater<>`（14 处） | 保留宿主 | **C + B**：① `cxx14::less` 无默认模板实参，`cxx14::less<>` 语法不可用（须写 `less<void>`）；② cpp-sort **用宿主 std 类型做“默认比较器哨兵”分派**：`sorter_facade` 的 `std::less<>` 专用重载、`counting_sorter` 的 `std::greater<>` 反向特化、`three_way_compare`/`swap_if`/`branchless_traits` 的 std 特化。换成 `cxx14::less<void>/greater<void>` 后这些分派失配（实测：`counting_sorter` 全部 33 个候选不可用，`ska_sorter` 等只能以默认比较器调用的 sorter 在适配器内部调用点失败） | `r3_less_void.cpp`、`r3b_less_sentinel.cpp`、`comparator-sentinel.log` |
| 5 | `std::begin/std::end`（279 处） | 保留宿主 | **A/C**：`cxx14::begin/end` 的实现要求容器有嵌套 `iterator`/`const_iterator` typedef（C++98 无 `decltype`）；而 `std::begin/end` 接受任何有 `begin()`/`end()` 成员的类型。cpp-sort 公共 API 与测试数据含此类类型（测试工具 `span`、`string_wrapper`、内部 `sized_range`），替换后 22/125 个测试 TU 编译失败 | `r5_begin_member_only.cpp`、`begin-end-span.log` |
| 6 | `std::iterator_traits`（9 处）/迭代器 tag（99 处：random_access 50、forward 26、bidirectional 23） | 保留宿主 | **B/A**：`cxx14::iterator_traits<T*>` 归一出的类别是 `cxx14::random_access_iterator_tag`（与宿主 `std::random_access_iterator_tag` 是两套类型）；cpp-sort 内部按 std tag 分派，混用会失配。本库内部有 `__iterator_category` 归一化，但公开面不承诺双向互操作 | `r6_iterator_category.cpp`（证据）、`r6b_tag_dispatch.cpp` |
| 7 | `std::true_type/false_type/integral_constant`（104 处） | 保留宿主 | **C**：cxx14 的 `integral_constant` 无 `constexpr operator()`/转换（C++98 语法）；cpp-sort 在常量表达式中调用 `Trait{}()`（`detail/checkers.h:51`、`detail/raw_checkers.h:77`），替换后 66 个 TU 编译失败 | `r4_integral_constant.cpp` |
| 8 | `std::pair/tuple/get/tuple_size/tuple_element`（28+19+55 处） | 保留宿主 | **B/C**：① `cxx14::pair`/`tuple` 与宿主 std 是不同类型，`cxx14::get` 不接受 `std::pair`，必须整树成对替换；② cpp-sort 测试**以 `std::pair/std::tuple` 作为被测元素类型**（`ska_sorter` 特化 `is_ska_sortable<std::pair<...>>`），且 `detail/type_traits.h` 的 `is_integral<std::pair>` 等判定依赖宿主类型；③ 无 alias（`std::tuple_element_t` 无法替换，C++98 无 alias template）；④ 缺 `std::tuple_element<cxx14::tuple>` 互操作偏特化 | `r7_alias_template.cpp`、`r8_pair_get.cpp` |
| 9 | `std::unique_ptr`（11 处；cpp-sort 不使用 `std::shared_ptr`） | 保留宿主 | **B/C**：`cxx14::unique_ptr` 的移动入口是 tag 载体，`std::move(uptr)` 不消费；`cxx14::make_unique` 返回 `rvalue<unique_ptr<T>>` 工厂载体而非 `unique_ptr<T>`；cpp-sort 的缓冲区代码大量使用 `std::move` 语义 | `r9_unique_ptr.cpp`、`r11_make_unique_carrier.cpp` |
| 10 | `std::make_reverse_iterator`（1 处） | 回退（仅此 1 处试过） | **B**：`cxx14::reverse_iterator` 是独立类型，与 `std::reverse_iterator` 不互操作；cpp-sort 的 `iter_swap/iter_move` 定制点按 `std::reverse_iterator` 特化，替换后在 `detail/swap_ranges.h:39` 产生 `iter_swap` 重载歧义 | `r14_reverse_iterator_type.cpp`；构建日志 `port-build2.log` |
| 11 | `std::exchange`（15 处） | **已替换** | 通过；但存在 B 类边界：返回按值需 T 可拷贝（move-only 用 tag 入口） | `r12_exchange.cpp`（边界） |
| 12 | `std::declval`（31 处） | **已替换** | 通过；B 类边界：`cxx14::declval<T>()` 返回 `T&`（C++98 近似），C++11 为 `T&&`；仅未求值语境使用故不影响测试 | 见 §6 |
| 13 | `std::is_integral/is_signed/is_unsigned` | 定向回退 3 行 | **A**：cxx14 不覆盖 `char16_t`/`char32_t`（实测 `std=1 / cxx14=0`），导致 `is_ska_sortable<char16_t/char32_t>` 3 条断言失败；`detail/type_traits.h` 包装保留宿主 trait，其余 186 处 trait 替换保留 | `r13_is_integral_char_types.cpp`、`is_integral_probe.txt` |

> 归因说明（按任务分类口径）：
> - **本库 bug / 覆盖缺口（A）**：D1（`char16_t/char32_t` 的 `is_integral`）、D5（`begin/end`
>   依赖嵌套 typedef）、D6 的跨命名空间 tag 双向互操作缺口。D5/D6 部分为 C++98 无
>   `decltype` 的**客观语义边界**，但其“与 std 不完全等价”的表现属于本库公开契约之外。
> - **缺 API（C）**：alias template（`_t/_v`）、`less<>` 默认模板实参、`constexpr
>   integral_constant`、`std::tuple_element` 对 `std::pair` 的互操作 / `cxx14::get`
>   对宿主 std 类型的互操作、`make_unique` 的 `unique_ptr<T>` 返回形态。
> - **C++11 语义边界（B）**：`move/forward/swap` 的 tag 载体、`declval` 左值近似、
>   `exchange` 可拷贝要求、两套迭代器 tag、两套智能指针/迭代器类型身份。

## 6. 本库接口缺陷 / 缺失 API 清单（独立）

> 未修改 `include/`；以下均为消费方视角，每条含最小复现（编译命令：
> `g++ -std=c++14 -isystem <repo>/include -fsyntax-only <文件>`；
> 文件在 `example/port/logs/cpp-sort-repros/`）。

### D1（覆盖缺口，**本库缺陷**）`is_integral/is_signed/is_unsigned` 不覆盖 C++11 字符类型

- 实测（`is_integral_probe.txt`）：`std::is_integral<char16_t>=1`，`cxx14::is_integral<char16_t>=0`；
  `char32_t` 同。
- 影响：C++14 消费方把 `std::is_integral` 换成 `cxx14::is_integral` 会改变行为
  （cpp-sort `is_ska_sortable<char16_t>`、`is_ska_sortable<std::basic_string<char16_t>>`
  实测失败）；`is_signed/is_unsigned` 同源。
- 最小复现：`r13_is_integral_char_types.cpp`（`static_assert` 失败）。
- 建议：若面向 C++14 消费方，`is_integral` 类别判定表补 `char16_t`/`char32_t`
  （C++11 才存在，需 `#if __cplusplus >= 201103L` 守卫；C++98 构建不可见）。

### D2（缺 API）无 alias template / 变量模板：`*_t`、`*_v`

- `cxx14::decay_t`、`cxx14::enable_if_t`、`cxx14::is_same_v` 等不存在（C++98 语法无法定义
  alias template）。C++14 消费方代码若使用这些拼写，必须改写为 `typename cxx14::decay<T>::type`
  / `cxx14::is_same<T,U>::value`（语义等价但**不是无缝替换**）。
- 最小复现：`r7_alias_template.cpp`。

### D3（缺 API）`cxx14::less` 无默认模板实参，`cxx14::less<>` 语法不可用

- `std::less<>` 依赖 `template<class T = void>`（C++11 默认模板实参），cxx14 的
  `less` 无默认值 → 透明比较器必须写 `cxx14::less<void>`。
- 且 cxx14 透明比较器与宿主 `std::less<>` 是不同类型：cpp-sort 以 `std::less<>` 作为
  “默认比较器”哨兵（`sorter_facade` 专用重载、`counting_sorter` 反向特化等）无法无缝替换。
- 最小复现：`r3_less_void.cpp`、`r3b_less_sentinel.cpp`；证据日志 `comparator-sentinel.log`。

### D4（缺 API）`integral_constant` 无 constexpr `operator()` / 转换

- C++14 的 `std::true_type{}()`、`std::integral_constant<bool,b>{}()` 是 constexpr；
  cxx14 版本不是 → 不能替换用于常量表达式。
- 最小复现：`r4_integral_constant.cpp`。

### D5（覆盖缺口）`begin/end` 依赖容器嵌套 `iterator`/`const_iterator` typedef

- `std::begin(c)` 接受任意有 `begin()` 成员、返回类型可推导的类型（C++11 `decltype`）；
  `cxx14::begin` 形参返回类型写成 `typename _Container::iterator`，对“只有 begin() 成员、
  无嵌套 typedef”的类型（如测试工具 `span`、`string_wrapper`、内部 `sized_range`）不成立。
- 影响：cpp-sort 公共 API 的 `std::begin(iterable)`/`std::end(iterable)` 是泛型入口，
  整体替换后 20+ 测试 TU 编译失败（`sorter_facade.h:191` 等）。
- 最小复现：`r5_begin_member_only.cpp`；真实场景证据 `begin-end-span.log`。
- 建议：`begin/end` 增加“成员 begin() 探测”的 SFINAE 兜底（C++98 用 `sizeof` 探针），
  或文档明确“只支持带嵌套迭代器 typedef 的容器”。

### D6（语义边界）`iterator_traits<T*>` 的类别是 cxx14 tag，与宿主 std tag 两套类型

- 证据（`r6_iterator_category.cpp` 编译通过）：`cxx14::iterator_traits<int*>::iterator_category`
  == `cxx14::random_access_iterator_tag`；与 `std::random_access_iterator_tag`
  `is_same=false`、`is_base_of=false`。
- 本库算法内部有 `__iterator_category` 把宿主 std tag 归一到 cxx14 tag（单向），
  但公开面不承诺反向互操作；C++14 消费方若按宿主 std tag 分派（如 cpp-sort 的
  tag dispatch 风格），替换 `iterator_traits` 会失配。
- 最小复现：`r6b_tag_dispatch.cpp`、`r6_iterator_category.cpp`。

### D7（语义边界）`move/forward` 的 tag 载体语义

- `cxx14::move(类类型左值)` 返回 `tag<T>`（显式），不是 `T&&`；`cxx14::forward<T>` 无
  引用折叠/完美转发。这是本库设计（C++98 无右值引用），但对 C++14 消费方是**不可无缝
  替换的语义边界**：`std::move` 的调用点（尤其“移动后按普通值使用”的形态）全部不能直接替换。
- 最小复现：`r1_move_tag.cpp`、`r2_forward.cpp`。

### D8（语义边界 / 缺 API）`swap`/`exchange` 的适用范围偏差

- `cxx14::swap` 泛型重载只对类类型启用（标量/指针需 `std::swap`，否则与 `std::swap`
  二义/无匹配）；`cxx14::exchange(T&, const T&)` 返回按值要求 T 可拷贝（std 只要求可移动，
  move-only 需走 tag 入口）。
- 最小复现：`r10_swap_scalar.cpp`、`r12_exchange.cpp`。

### D9（缺 API）pair/tuple 与宿主 std 的互操作缺失、无 tuple_element 别名

- `cxx14::get` 不接受 `std::pair/std::tuple`（配合“成对替换”约定）；`cxx14::pair` 与
  `std::pair` 之间无转换；无 `std::tuple_element<cxx14::tuple<...>>` / `std::tuple_size`
  互操作偏特化；无 `tuple_element_t` alias。
- 最小复现：`r8_pair_get.cpp`、`r7_alias_template.cpp`。

### D10（语义边界）`unique_ptr`/`make_unique` 的移动/返回形态

- `cxx14::unique_ptr` 的移动构造是 `tag<unique_ptr>` 入口（`std::move` 不消费，拷贝被删除）；
  `cxx14::make_unique<T>(args)` 返回 `rvalue<unique_ptr<T>>` 工厂载体。
- 最小复现：`r9_unique_ptr.cpp`、`r11_make_unique_carrier.cpp`。

### D11（类型身份边界）`reverse_iterator`/`move_iterator` 与宿主 std 同名类型不互操作

- `cxx14::reverse_iterator<It>` 与 `std::reverse_iterator<It>` 是两套类型；cpp-sort 的
  `iter_swap/iter_move` 定制点按 `std::reverse_iterator` 特化 → `make_reverse_iterator`
  替换在 `detail/swap_ranges.h:39` 产生重载歧义（实测构建日志 `port-build2.log`）。
- 证据：`r14_reverse_iterator_type.cpp`。

### D12（建议）`declval` 的返回形态

- `cxx14::declval<T>()` 对非引用 T 返回 `T&`（C++11 为 `T&&`）。在未求值语境中
  仅影响“目标为引用/右值限定成员”的判定；cpp-sort 31 处替换后全量测试通过，
  但作为消费方边界记录（`declval` 的 B 类近似已在库注释中声明）。

## 7. 复现命令

```bash
# 0) 目录
WT=/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98/_wt/example-port
REPO=/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98

# 1) 从基线重建移植树（二选一）
#    A. 直接应用 patch（推荐；在 example/ 目录下，基线先拷贝为 cpp-sort/）
cd $WT/example && rm -rf cpp-sort && cp -r $REPO/example/cpp-sort cpp-sort
patch -p1 < port/patches/cpp-sort/0001-internal-std-to-cxx14.patch
#    B. 或重跑变换脚本（结果与 patch 逐字节一致）
cd $WT/example/cpp-sort && python3 ../port/scripts/cpp-sort/transform.py

# 2) 配置 + 构建 + 测试（自动处理缺失 ld.gold 的垫片）
cd $WT && bash example/port/scripts/cpp-sort/build.sh
#    网络不稳时可先用本地 clone 的依赖（pinned commit 见 tests/CMakeLists.txt）：
#    CATCH2_SRC=/tmp/Catch2 RAPIDCHECK_SRC=/tmp/RapidCheck bash example/port/scripts/cpp-sort/build.sh
#    或手动：
cd $WT/example/cpp-sort
cmake -S . -B build -DCMAKE_CXX_STANDARD=14 -DCMAKE_CXX_STANDARD_REQUIRED=ON \
      -DCPPSORT_BUILD_TESTING=ON -DCMAKE_CXX_FLAGS="-isystem $REPO/include"
PATH=$WT/example/port/logs/ld-shims:$PATH cmake --build build -j8
PATH=$WT/example/port/logs/ld-shims:$PATH ctest --test-dir build -j8 --output-on-failure

# 3) 重新生成 patch（可选）
cd $WT && bash example/port/scripts/cpp-sort/make-patch.sh

# 4) 最小复现
cd $WT/example/port/logs/cpp-sort-repros
for f in r*.cpp; do g++ -std=c++14 -isystem $REPO/include -fsyntax-only "$f"; done
```

## 8. 产物清单

| 产物 | 路径 |
|---|---|
| patch（相对基线，`patch -p1` 可重放） | `example/port/patches/cpp-sort/0001-internal-std-to-cxx14.patch` |
| 构建/测试脚本 | `example/port/scripts/cpp-sort/build.sh` |
| patch 生成脚本 | `example/port/scripts/cpp-sort/make-patch.sh` |
| 变换脚本（= patch 生成过程留档） | `example/port/scripts/cpp-sort/transform.py` |
| 最终构建日志（0 warning / 0 error） | `example/port/logs/cpp-sort-build.log` |
| 最终 ctest 日志（1356/1356） | `example/port/logs/cpp-sort-ctest.log` |
| 基线构建/测试日志 | `example/port/logs/baseline-{configure,build,build2,ctest}.log` |
| 替换统计（逐文件/逐设施） | `example/port/logs/cpp-sort-replace-stats.json` |
| 最小复现 + 证据 | `example/port/logs/cpp-sort-repros/`（见其 `README.md`） |
| 迭代日志（含失败现场） | `example/port/logs/port-build{2,3,4}.log`、`port-ctest2.log` |

## 9. 结论

1. **可行性**：cpp-sort 1.17.3 在保持 C++14 消费方编译的前提下，可把内部
   类型萃取、迭代器工具函数（next/prev/distance/advance）、`declval`、`exchange`、
   `addressof` 共 **474 处**替换为 `cxx14::`，全量测试 **1356/1356 通过、0 warning**，
   与基线行为一致 → 本库这批设施对 C++14 消费方是**可用且等价**的。
2. **不可无缝替换的边界**（保留宿主 std，已逐条复现归因）：`std::move/forward/swap`
   （tag 载体/无引用折叠）、`std::less<>/greater<>`（类型哨兵+`less<>` 拼写）、
   `std::begin/end`（嵌套 typedef 依赖）、`iterator_traits`/tag（两套 tag 类型）、
   `true_type/integral_constant`（缺 constexpr）、`pair/tuple/get`（类型身份+alias 缺失）、
   `unique_ptr/make_unique`（tag 移动/载体返回）。
3. **本库侧最有价值的改进项**（按优先级）：① `is_integral/is_signed/is_unsigned` 补
   `char16_t/char32_t`（真实行为差异，直接导致消费方测试失败）；② `begin/end` 增加
   “仅成员 begin()”的探测兜底；③ 为 `less` 补 `T = void` 默认实参（C++11+ 守卫）；
   ④ 文档化/提供 `tag` 版 `move/unique_ptr` 与 C++14 语义的差异矩阵（便于消费方评估）。
4. 建议下游消费本库时：头文件用 `-isystem` 注入；对上述 7 类设施保留宿主 std 或按
   §6 的复现逐项评估。本次移植**未改本库 include/、未改测试逻辑、未 commit**。

## 10. 统一移植口径符合性审计（2026-12-09 调整）

> 口径（用户确认，所有 example 移植项目一致）：**功能模块使用本库**；
> **移动语义（`std::move`/`std::forward`）与可变参数模板保持宿主 std**。

### 10.1 已替换（功能模块 → cxx14）

| 类别 | 处数 | 说明 |
|---|---:|---|
| type_traits（判定/变换/关系） | 189 | `is_*`、`remove_*`、`add_*`、`conditional`、`enable_if`、`make_unsigned`、`common_type` 等 |
| alias template 拼写改写 | 17 | `enable_if_t`、`conditional_t`、`make_unsigned_t`、`remove_cv_t`、`common_type_t`、`*_v` → `typename cxx14::X<...>::type` / `::value` |
| 迭代器工具 | 234 | `next/prev/distance/advance` |
| 未求值/交换/取址 | 51 | `declval` 31、`exchange` 15、`addressof` 5 |

### 10.2 保留宿主（功能模块但受 C++98/类型身份边界，按口径排除或无法等价）

| 设施 | 原因 |
|---|---|
| `move`/`forward`/`swap` | 移动语义（tag 载体边界），按口径排除 |
| 容器 / `string` / `iostream` / `numeric_limits` | 测试数据或本库未提供 |
| `iterator_traits` / 迭代器 tag | 两套 tag 类型身份（D6） |
| `pair`/`tuple`/`get` | 类型身份 + 无 `std::tuple` 互操作（D9） |
| `unique_ptr` | tag 移动语义（D10，按口径排除移动语义） |
| `less<>`/`greater<>` | 透明比较器类型哨兵 + 缺默认模板实参（D3） |
| `begin`/`end` | 成员-only range 语义缺口（D5/A2） |
| `decay_t` / `remove_reference_t` / `tuple_element_t` | **本轮回退**：本库 `decay/remove_reference` 是 C++98 边界（不处理 `T&&`），`tuple_element` 无 `std::tuple` 互操作 |

### 10.3 本轮调整与验证

- 新增 `port/scripts/cpp-sort/alias_rewrite.py`：可重放地把 alias 拼写改为 `::type/::value`；
  `decay_t`/`remove_reference_t`/`tuple_element_t` 因右值引用/tuple 互操作边界**回退宿主**。
- 调整后复跑：`ctest` **1356/1356 PASS，0 failed**（2.52 s），构建 **0 warning**；
  patch 已重新生成（`patch -p2` dry-run 通过）。
