# 移植后测试运行与本库缺陷/接口缺口调研（2026-12-09）

> 对象：`example/port/` 中两个真实项目（cpp-sort 1.17.3、moodycamel::ConcurrentQueue v1.0.5）
> 的移植副本；本库 = `cxx14_on_cxx98`（`include/cxx14/**`，纯 C++98 实现，按 C++14/C++11
> 消费方编译）。本报告全部结论均来自**本次独立复跑 + 最小复现**，未修改 `include/`。

## 0. 结论摘要

| 类别 | 数量 | 代表项 |
|---|---|---|
| **A. 本库真实缺陷/覆盖缺口**（会改变消费方行为，应修） | 4 | `is_integral/is_unsigned` 缺 `char16_t/char32_t`；`begin/end` 不接受「仅成员 begin()」的 range；伞头 `-Wconversion` 3 条告警；`atomic.hpp:600` gcc15 `-O2` 误报 |
| **B. 与 std 语义背离**（C++98 设计边界，需文档化/适配） | 8 | `move/forward` 的 tag 载体、迭代器 tag 两套类型、`swap` 无标量重载、`exchange` 要求可拷贝、`declval` 左值形态、`unique_ptr` tag 移动、`reverse/move_iterator` 类型身份、`pair/tuple` 类型身份 |
| **C. 该提供而未提供的接口**（API 缺口） | 7 | alias template `*_t/*_v`、`less<>` 默认模板实参、`integral_constant` 的 `constexpr operator()`、`make_unique` 返回类型、`memory_order` 弱序枚举/fence、`tuple_element`/`get` 与宿主互操作、`wait_*_timed` 的 chrono 形参 |

## 1. 移植后运行他们的测试：效果

### 1.1 cpp-sort 1.17.3（C++14，Catch2 3.10）

```bash
cd _wt/example-port/example
bash port/scripts/cpp-sort/build.sh
```

- 构建：**0 warning / 0 error**（g++ 15.2，`-std=gnu++14`；本机缺 `ld.gold` 用垫片）。
- 测试：**1356/1356 PASS，0 failed，2.63 s**（`ctest` 退出码 0）。
- 与未移植基线一致（基线同样 1356/1356）。

### 1.2 moodycamel::ConcurrentQueue v1.0.5（C++11 单头）

```bash
cd _wt/example-port/example
bash port/scripts/concurrentqueue/build.sh -a     # 矩阵+基线+TSan+closure
```

- `RESULT: PASS (failures=0)`；矩阵 6 组合（g++15 / g++-11 / clang++-22 × c++11/c++14）
  全部 **45/45 PASS**。
- 基线对照：同样 45/45；warnings 与基线逐条一致（g++ 2 条 `-Wself-move`、
  clang 60 条测试脚手架 `-Wsign-conversion`），**本库/适配头 0 条**。
- TSan（clang++-22）：`tsan_reports=3`，均为测试脚手架 `std::vector<bool>` 竞态
  （基线与同源，行号差 +9），无本库/队列栈帧。
- closure：宿主 `<atomic>/<thread>/<mutex>/<condition_variable>/<chrono>/<memory>`
  传递包含 = **0**。

**运行效果结论**：两份移植在 gcc15 上全绿；cpp-sort 全量 1356 用例、CQ 6 组合矩阵
+ TSan + closure 均通过。移植本身没有引入失败。

## 2. A 类：本库真实缺陷/覆盖缺口（会改变消费方行为）

### A1（**确认缺陷**）`is_integral`/`is_unsigned` 不覆盖 `char16_t/char32_t`

```cpp
#include <cxx14/cxx14.hpp>
#include <type_traits>
static_assert(cxx14::is_integral<char16_t>::value, ""); // 失败
static_assert(cxx14::is_unsigned<char16_t>::value, ""); // 失败
```

- 实测（`port/scripts/findings/p1_char_traits.cpp`、`p7_unsigned.cpp`）：
  `is_integral<char16_t>`：cxx14=**0** / std=**1**；`char32_t` 同；
  `is_unsigned<char16_t>`：cxx14=**0** / std=**1**（`char32_t` 同）。
- 影响：C++14 消费方把 `std::is_integral` 换成 `cxx14::is_integral` 会**改变行为**；
  cpp-sort 的 `is_ska_sortable<char16_t>` / `is_ska_sortable<std::basic_string<char16_t>>`
  实测 3 条断言失败，移植时只能把 `detail/type_traits.h` 的包装**定向回退宿主 std**。
- 建议：`include/cxx14/type_traits/type_traits.hpp` 的整型判定表补
  `char16_t`/`char32_t`（C++11 才存在，须 `#if __cplusplus >= 201103L` 守卫；
  C++98 构建不可见，不影响默认口径）。

### A2（**确认缺陷/接口语义**）`begin/end` 不接受「仅成员 `begin()`」的 range

```cpp
struct R { int a[3]; int* begin(); int* end(); };
R r; cxx14::begin(r);   // 无匹配
```

- 实测（`p3_begin.cpp`）：`no matching function for call to 'begin(MemberOnlyRange&)'`。
- 原因：`cxx14::begin` 形参返回类型写成 `typename _Container::iterator`（C++98 无
  `decltype`），要求容器提供嵌套 `iterator/const_iterator` typedef；C++11 `std::begin`
  接受任何有 `begin()` 成员、返回类型可推导的类型。
- 影响：cpp-sort 公共 API 的 `std::begin(iterable)` 是泛型入口，整体替换后 **22/125 个
  测试 TU 编译失败**（`sorter_facade.h:191` 等；测试工具 `span`、`string_wrapper`、
  内部 `sized_range` 都只有成员 `begin()`）。
- 建议：`begin/end` 增加「成员 `begin()` 探测」的 SFINAE 兜底（C++98 用 `sizeof`
  探针或重载分派），或公开文档明确「只支持带嵌套迭代器 typedef 的容器」。

### A3（**质量缺陷**）伞头在 `-Wconversion` 下有 3 条自身告警

```bash
g++ -std=c++14 -Iinclude -Wall -Wextra -Wconversion -fsyntax-only p11_warn_umbrella.cpp
```

- 实测（`p11_warn_umbrella.cpp`）：
  - `include/cxx14/detail/container/hashtable_policy.hpp:541`：`long double` → `double`；
  - `include/cxx14/smart_ptr/shared_ptr_base.hpp:410`、`:452`：`long int` → `_Atomic_word`。
- 影响：用 `-Wconversion -Werror` 的消费方无法包含伞头；CQ 移植只能用 `-isystem`
  隔离才得到 0 告警。

### A4（**质量缺陷/误报**）`atomic.hpp:600` 在 gcc15 `-O2` 触发 `-Wstringop-overflow`

- 证据：CQ 移植 Release 构建日志（`port/logs/concurrentqueue/build-g__c_11-release.log`）：
  `include/cxx14/atomic/atomic.hpp:600:24: warning: '__atomic_load_8' writing 8 bytes into
  a region of size 0 overflows the destination [-Wstringop-overflow=]`。
- 独立最小 TU（`p12_atomic.cpp`）未复现 → 属**上下文相关**的 gcc 深度内联误报；
  未移植基线同构建无此告警。
- 建议：确认 `atomic.hpp:600` 的 load 包装是否可改写为不触发别名分析的形态，
  或局部 `#pragma GCC diagnostic` 抑制（需带注释与最小复现）。

## 3. B 类：与 std 语义背离（C++98 设计边界，需文档化）

| # | 设施 | 实测背离 | 证据 |
|---|---|---|---|
| B1 | `move/forward` | `cxx14::move` 返回 tag 载体，**不是 `T&&`**（`static_assert` 实测失败）；无引用折叠/完美转发 | `p16_move_type.cpp` |
| B2 | `begin/end` | 依赖嵌套 `iterator/const_iterator` typedef（见 A2） | `p3_begin.cpp` |
| B3 | 迭代器 tag | `cxx14::iterator_traits<int*>::iterator_category` 是 `cxx14::random_access_iterator_tag`；与宿主 `std::random_access_iterator_tag` **`is_same`/`is_base_of` 全 false**（两套类型） | `p4_tags.cpp` |
| B4 | `swap` | `cxx14::swap(int&,int&)` **无匹配**（泛型重载只对类类型启用；标量/指针需宿主 `std::swap`） | `p20_swap.cpp` |
| B5 | `exchange` | `cxx14::exchange(T&, const T&)` 返回按值要求 **T 可拷贝**；move-only 类型编译失败（std 只要求可移动） | `p9_exchange.cpp` |
| B6 | `declval` | `decltype(cxx14::declval<T>())` 对非引用 T 是 **`T&`**（C++11 为 `T&&`） | `p24_declval.cpp` |
| B7 | `unique_ptr` | 移动入口是 `tag<unique_ptr>` 载体：`cxx14::move` 可经 tag 构造消费（`p14` 编译通过），但宿主 `std::move(uptr)` 的调用点不成立；`make_unique` 返回工厂载体而非 `unique_ptr<T>` | `p14_uptr.cpp`、`p19_make_unique.cpp` |
| B8 | `reverse_iterator`/`move_iterator` | 与宿主 `std::reverse_iterator` 是**不同类**（cpp-sort 的 `iter_swap/iter_move` 定制点按 std 特化 → 重载歧义） | `p23_rev_identity.cpp` |
| B9 | `pair/tuple` | `cxx14::pair/tuple` 与宿主 std 类型不同；`cxx14::get` 不接受 `std::pair`；无 `tuple_element` 互操作偏特化 | `p10_pair.cpp` |

## 4. C 类：该提供而未提供的接口（API 缺口）

| # | 缺口 | 实测 | 说明/建议 |
|---|---|---|---|
| C1 | alias template `*_t`、变量模板 `*_v`（`decay_t`、`enable_if_t`、`is_same_v`…） | `p5_alias.cpp`：`cxx14::decay_t` 不存在 | C++98 语法**无法**定义 alias template；C++14 消费方需改写成 `typename cxx14::decay<T>::type`。属语言级不可提供，文档化 |
| C2 | `less<>`/`greater<>` 默认模板实参（透明比较器） | `p2_less.cpp`：`wrong number of template arguments (0, should be 1)` | 可加 `#if __cplusplus >= 201103L` 的 `template<class T = void>` 守卫默认实参（C++98 不可见）；且与宿主 `std::less<>` 是不同类型，无法替换「按 std 类型分派」的代码 |
| C3 | `integral_constant` 的 `constexpr operator()`/转换 | `p6_integral_constant.cpp`：`constexpr bool b = cxx14::true_type{}();` 编译失败 | C++98 无 `constexpr`；可提供 `static const bool value` 已存在，`operator()` 仅能非 constexpr（语义不等价），文档化 |
| C4 | `make_unique` 返回类型 | `p19_make_unique.cpp`：`decltype(make_unique<int>())` **不是** `unique_ptr<int>`（是工厂载体） | 建议 C++11 守卫下提供 `make_unique` 返回 `unique_ptr<T>` 的形态（C++98 下保留 tag 载体） |
| C5 | `memory_order` 弱序枚举 / `atomic_thread_fence` / `atomic_signal_fence` | `p18_missing.cpp`：`memory_order_relaxed`、`atomic_thread_fence` 不存在 | 本库 T1「单一强序」策略**有意删除**（文档已声明 C 类不提供）；消费方需保留宿主 `std::memory_order_*` 或接受 seq_cst |
| C6 | `tuple_element`/`tuple_size` 对宿主 `std::pair/std::tuple` 的互操作、`get` 接受宿主类型 | `p10_pair.cpp`：`cxx14::get<0>(std::pair<int,int>&)` 无匹配 | 可增加对 `std::pair/std::tuple` 的 `get`/`tuple_element` 偏特化（C++11 守卫），降低混用成本 |
| C7 | `wait_*_timed` 的 chrono 形参 | CQ 移植报告：形参为 `cxx14::chrono::duration`，与 `std::chrono` **无隐式转换**，消费方 4 处调用点需迁移 | 可提供 `std::chrono` ↔ `cxx14::chrono` 的转换构造函数（C++11 守卫），或文档化 |

其余（`array`、`numeric_limits`、`condition_variable`、`hash` 等）实测**存在**
（`p21_array_limits.cpp`、`p22_wait.cpp` 编译通过），不属于缺口；`bad_alloc` 公共类型
不存在（`p18_missing.cpp`），但仅在异常路径需要，记为边界。

## 5. 修复优先级（建议）

| 优先级 | 项 | 原因 |
|---|---|---|
| P0 | A1 `is_integral/is_unsigned` 补 `char16_t/char32_t`（C++11 守卫） | 行为错误，真实消费方已踩（cpp-sort 3 条断言） |
| P1 | A2 `begin/end` 成员探测兜底 | 影响泛型消费方 22/125 TU |
| P1 | A3 伞头 `-Wconversion` 3 条 | `-Werror` 消费方无法包含 |
| P2 | C2 `less<>` 默认实参、C4 `make_unique` 返回类型、C7 chrono 转换 | C++11 守卫下可无损提供 |
| P2 | C6 `get`/`tuple_element` 宿主互操作 | 降低混用成本 |
| P3 | A4 `atomic.hpp:600` 告警抑制、B 类文档化（§2/§3 表格） | 质量/可移植性 |

> 以上修复均**未在本轮改动** `include/`（保持 v8.3.0 冻结）；建议作为 v8.3.1 或
> v8.4.0 的接口收口项，并补对应负向/正向用例。

## 6. 复现命令

```bash
REPO=/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98
cd $REPO/_wt/example-port/example/port/scripts/findings
for f in p*.cpp; do
  echo "== $f"; g++ -std=c++14 -I"$REPO/include" -fsyntax-only "$f" 2>&1 | head -5
done
```

- 测试复跑：`bash port/scripts/cpp-sort/build.sh`；`bash port/scripts/concurrentqueue/build.sh -a`
- 证据日志：`example/port/logs/`（cpp-sort build/ctest、concurrentqueue 矩阵/TSan/closure）
- 移植报告：`example/port/reports/{cpp-sort,concurrentqueue,review,infra}.md`

## 7. 补充：统一口径审计新发现（2026-12-09）

### A5（**已修复**，commit `cadd60b`）`remove_reference`/`decay` 不处理 C++11 右值引用

- 实测：`typename cxx14::remove_reference_t<short&&>` 不存在；`cxx14::remove_reference<short&&>::type`
  仍是 `short&&`（本库仅有 `T&` 偏特化，无 `T&&`；`decay` 依赖它同样失败）。
- 影响：cpp-sort 把 `std::remove_reference_t<...>`/`std::decay_t<...>` 换成 cxx14 后
  **288 个编译错误**（`temporary_buffer<short&&>` 无法取 `data()`），本轮只能回退宿主
  `std::remove_reference_t`/`std::decay_t`。`is_rvalue_reference`/`add_rvalue_reference`
  同样按 C++98 口径恒 false / 返回左值引用。
- 建议：若面向 C++11+ 消费方，在 `#if __cplusplus >= 201103L` 守卫下补
  `remove_reference<T&&>`、`add_rvalue_reference<T&&/T&>`、`is_rvalue_reference<T&&>`
  （C++98 构建不可见，不影响默认口径）。
- **修复（v8.3.1，`cadd60b`，A8）**：按建议补齐 `T&&` 偏特化与正确
  `add_rvalue_reference`（引用折叠/abominable function）；`decay` 连带修正。
  复现 r02 现 PASS。

### C8（缺 API）`tuple_element`/`tuple_size` 无宿主 `std::tuple` 互操作

- 实测：`typename cxx14::tuple_element<0, std::tuple<int>>::type` 为 incomplete
  （本库只特化 `cxx14::tuple`）；cpp-sort `pack_element` 替换后 2 个 TU 编译失败。
- 建议：增加 `std::tuple`/`std::pair` 的 `tuple_element`/`tuple_size` 偏特化（C++11 守卫），
  或文档明确「tuple_element 仅用于 cxx14::tuple」。

### C9（缺 API）`void_t` / `invoke_result` / `is_invocable*`

- C++17 设施，本库未提供（`std::void_t`、`std::invoke_result_t`、`std::is_invocable*_v`
  在 cpp-sort 中保留宿主）；属 C++14 子集之外的合理边界，文档化即可。

### A6（**已修复**）`is_nothrow_move_constructible`/`is_nothrow_move_assignable` 误判 move-only 类型

- 发现场景：range-v3 `test/view/zip.cpp` 的 `static_assert(noexcept(iter_move(it)))` 失败
  （元素为 `std::unique_ptr`）。
- 根因：本库按 C++98「移动即拷贝」把 `is_nothrow_move_constructible<T>` 委托给
  `is_nothrow_copy_constructible<T>`；对 move-only 的宿主类型（`std::unique_ptr`）拷贝
  ctor 被删除 → 返回 **false**，而宿主 std 为 **true**，破坏 `noexcept` 传播。
- 最小复现：
  ```cpp
  cxx14::is_nothrow_move_constructible<std::unique_ptr<int>>::value // 0（std 为 1）
  cxx14::is_nothrow_move_assignable<std::unique_ptr<int>>::value     // 0（std 为 1）
  ```
- 修复（主仓 commit `5a3d849`）：`#if __cplusplus >= 201103L` 守卫下改用
  `is_nothrow_constructible<T, T&&>` / `is_nothrow_assignable<T&, T&&>`；C++98 行为不变；
  `tests/unit/type_traits/construct_test.cpp` 补 C++11+ 回归断言。

### A7（**已修复**）`cxx14::declval` 未声明 noexcept

- 发现场景：range-v3 `test/view/zip.cpp` 的 `static_assert(noexcept(iter_move(it)))`
  失败（iter_move/invoke 链路有多处 `noexcept(declval...)`）。
- 根因：C++11 的 `std::declval` 声明为 `add_rvalue_reference<T>::type declval() noexcept`；
  本库只有普通声明，导致 `noexcept(cxx14::declval<int&>())` 恒为 **false**（std 为 true），
  任何出现在 `noexcept(...)` 里的 declval 都翻成 false。
- 最小复现：
  ```cpp
  static_assert(noexcept(cxx14::declval<int &>()), "");  // 修复前失败
  static_assert(noexcept(cxx14::declval<int>()), "");     // 修复前失败
  ```
- 修复（主仓 commit `e2b5b94`）：C++11+ 守卫下加 `noexcept`，C++98 模式用 `throw()`
  等价；`tests/unit/type_traits/construct_test.cpp` 补 C++11+ 回归断言。

### A8（**已修复**，分支 `fix/trait-cxx11`）右值引用形态 trait 覆盖扩展（range-v3 r02）

A5 的进一步确认与扩展（range-v3 移植实测）：

| trait | `T = int&&` 时 cxx14 | std |
|---|---|---|
| `remove_reference<T>` | 仍是 `int&&` | `int`（连带 `decay` 错） |
| `decay<T>` | 仍是 `int&&` | `int` |
| `is_reference<T>` / `is_rvalue_reference<T>` | false / false | true / true |
| `is_function<T>` | true | false |
| `add_lvalue_reference<T>` / `add_pointer<T>` | 与 std 不一致 | — |
| `add_rvalue_reference<int>` | `int&` | `int&&` |

影响：**所有以 C++11+ 编译的消费方**；本次曾使 range-v3 `concepts::common_type` 产出
`unsigned long&&` 打挂 `conversion.hpp`。建议 `#if __cplusplus >= 201103L` 守卫下补
`T&&` 偏特化（C++98 构建不可见）。最小复现：`example/port/logs/range-v3/repros/r02*`。

### A9（**已修复**，分支 `fix/trait-cxx11`）`is_nothrow_destructible` 对「非平凡但 noexcept」析构判 false（range-v3 r01）

- 实测：`struct S { ~S() {} };` → `std::is_nothrow_destructible<S>::value = 1`，
  `cxx14::is_nothrow_destructible<S>::value = 0`（GCC 无 `__is_nothrow_destructible` 时
  走 `__has_trivial_destructor` 近似）。
- 影响：range-v3 `destructible` 概念判假；建议加 `noexcept(declval<T&>().~T())` 探针分档。
- 最小复现：`example/port/logs/range-v3/repros/r01*`。

### A8/A9 修复与验证（2026-12-09，分支 `fix/trait-cxx11`）

- **修复**：`#if __cplusplus >= 201103L` 守卫下补 `remove_reference<T&&>`、`is_reference<T&&>`、
  `is_lvalue_reference<T&&>`、`is_rvalue_reference<T&&>`、正确的 `add_rvalue_reference`
  （含引用折叠/abominable function）；`is_nothrow_destructible`/`is_destructible` 改为
  析构表达式 SFINAE 探针（私有析构→false、非平凡 noexcept→true）。C++98 行为不变。
- **验证**：C++98 全量 `ctest` PASS；`cpp-sort` 1356/1356 PASS；CQ 6 组合 45/45 PASS；
  `doc_block_guard`/`conformance_guard` PASS；`a8_probe` 与 std 全项一致。

## 8. 筛选结论（v8.3.1 收口，2026-12-09）

按「会改变 C++11+ 消费方行为且可无损实现 → 吸收；语言不可表达/类型身份/有意设计
→ 不吸收」的口径，对 cpp-sort、ConcurrentQueue、range-v3 三份移植的全部 A/B/C
发现逐条筛选，结论与证据见 [`triage-v8.3.1.md`](triage-v8.3.1.md)：

- **已吸收**：A1–A9 全部 + C2 透明比较器默认实参（修复均在
  `CXX14_LANG_VERSION >= 201103L` 守卫内，C++98 口径不变；回归证据：
  `logs/range-v3/repros` r01–r05、`scripts/findings/p1/p2/p3/p7/p11/p12`）；
- **不吸收**：B1–B12（C++98 语言/类型身份/设计策略）、C1/C3–C9（缺 API 或有意不做），
  逐条给适配建议；
- 本文件 §7 A5 与 `range-v3.md` §0/§7 的“仍开放”为 v8.3.0 时点快照，现状以本结论为准。
