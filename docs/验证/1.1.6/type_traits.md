# 1.1.6 验证报告 — type_traits（constexpr / auto / 返回类型）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.6 / **constexpr / auto / 返回类型** |
| 模块 | `include/cxx14/type_traits/type_traits.hpp`、`include/cxx14/detail/type_traits/**`、平台探测头 `include/cxx14/detail/platform/compiler/{type_traits_language,type_traits_probe,traits}.hpp`（只读）；`tests/{unit,regression,cxx14,negative}/type_traits/**`、`docs/test-contract/type_traits.md`、本报告 |
| 参考 | C++14 N4140 [meta.help] / [declval] / [meta.unary.prop] / [meta.rel]；GCC 6.4 libstdc++ `third_party/gcc-6.4/include/c++/6/type_traits`；宿主 `g++ 15.2.0 -std=c++14` / `clang++ 22.1.2 -std=c++14` 的 `std::` 对拍 |
| 结论 | **P0 = 1 类（已修复）**：`integral_constant<T, v>::value` 在 C++11+ 档缺 `constexpr`，导致非整型字面非类型模板实参（指针 / 成员指针 / `nullptr_t` / 引用 / 数组指针 / 函数指针）及 `value` 参与常量表达式的场景在 C++14 下编译失败或不可用。**auto / 尾置返回：公开 API 0 处涉及（N/A，有调用侧与内部探针证据）；返回类型：`integral_constant` 两成员返回 `value_type` 与 std 同型，`declval` 维持既有 B 边界**。**P1/B = 5 类**：B-1 C++98 非整型 NTTP（语言边界）、B-2 `declval` 左值近似（**lead 裁决：1.1.6 维持 A52 近似，排入 1.2.0 总收口评估**）、B-3 既有 1.1.1 P1-1 `integral_constant` 两成员 `noexcept` 缺失（**lead 裁决：1.1.6 收尾修复，task-125**）、B-4 C++98 无 constexpr（语言边界）、B-6 非 const 引用 NTTP 的 GCC 14 实现边界（新 TU 仅用 const 引用 NTTP）。**P2 = 3 项**（契约 A29/A52/§7 登记、新增 TU、本报告；契约最终同步由 worker-7 task-124 统一处理）。 |
| 测试 | 本模块 **30 目标**（unit 14 测试 TU + 1 辅助 TU `constant_test_tu1.cpp`（22 行、0 TEST）/ 97 TEST、regression 2 TU / 8 TEST、cxx14 14 TU / 41 TEST + 1 helper）；负向 **46/46**；新增 `tests/cxx14/type_traits/type_traits_cxx14_constexpr_value_test.cpp`（535 行、6 TEST、74 条可执行 `static_assert`（源文件 75 处含 `:30` 注释）、3 个 `CONTRACT` 标记）；关联 integration **3/3** |
| 验证 | 私有构建 `/tmp/cxx14-116-build-worker1`（Ninja，g++ 15.2.0）：`ctest -R type_traits` **30/30 PASS**；新 TU 另以 `g++`/`clang++` 双编译器 `-std=c++14 -Wall -Wextra -Wpedantic -Werror` 构建并运行 **6/6 PASS**；负向 46/46；关联 integration 3/3；门禁 `test_purity --module type_traits --gate` **16 项 0 FAIL**、`check_contract_refs` **5 项 0 FAIL**、`check_test_includes` **PASS**、`check_license_headers` **bad=0**；C++98 档预处理输出与改造前 **逐字一致（diff 0，B-3 修复前后均验证）**。全部为 worker-1 真实执行，未与其它 worker 共用构建目录。 |

---

## 1. 审计口径与范围

### 1.1 判级标准

- **P0**：C++14 标准要求（本版属性族：constexpr 函数 / 构造 / 静态成员、literal type、`auto` / `decltype(auto)` / 尾置返回 / 顶层 const、返回类型）在当前库上**静默丢失或错误**，可被真实 C++14 代码直接观察到（编译失败、常量表达式失效、类型/返回类型偏离标准）。
- **P1 / B**：① 标准要求但受跨模块/平台/既有版本契约约束，本轮不越界改，登记并由 lead 裁决；② 与 GCC 6.4 参考实现的差异，但标准未强制、或属 C++17 移除项；③ 既有历史 B 边界复核。
- **P2**：测试 / 契约文档 / 报告债；不改运行语义。
- 共享文件（`detail/platform/**`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG、根文档）只读，本轮零改动、零需求。

### 1.2 模块结构与审查面

- 公开头为单文件 `include/cxx14/type_traits/type_traits.hpp`（5,709 行；改动前 5,692 行）；内部辅助目录 `include/cxx14/detail/type_traits/` 仅 `traits_minimal_include.hpp`（供其它模块最小依赖引入）；`detail/platform/compiler/` 三个头只读，其中 `type_traits_language.hpp` 是标准版本探测的唯一归一化点（`CXX14_TT_CXX11` / `CXX14_TT_CXX14` / `CXX14_TT_CXX11_CONSTEXPR`），`type_traits_probe.hpp` 提供 `CXX14_TT_CXX11_EXPR_PROBE` 等表达式探针开关。本头只消费这些宏，不重复定义标准版本分支；B-3 收尾新增模块内 `CXX14_TT_CXX11_NOEXCEPT`（C++11+ 展开 `noexcept`，C++98 为空，不改共享平台头）。
- 公开接口契约 `docs/test-contract/type_traits.md` 共 123 行：**A 53 / B 36 / C 28 / D 6**。纯编译期模板头，无运行时代码。
- 本版属性族逐项审查结果：
  - **constexpr 实体（本模块全部可 constexpr 面）**：
    1. `integral_constant<T, v>::value`（静态成员）——**发现 P0，已修复**；
    2. `integral_constant::operator value_type() const` 与 `operator()() const`——1.1.5 已带 `CXX14_TT_CXX11_CONSTEXPR`（C++98 档为空），复核 constexpr 语义与 GCC 6.4 一致；B-3 收尾按 lead 裁决补 `noexcept`（仅 C++11+ 档，见 §2.2）；
    3. `declval<T>()`、`nothrow_declval<T>()`——仅声明、不定义、只在未求值语境使用；`declval` 返回 `typename detail::declval_result<T>::type`，`nothrow_declval` 带 `CXX14_DETAIL_NOEXCEPT`。
  - **其余 A/B 行**：均为类型/常量 trait（`::type` / `::value`），无函数体，不存在 constexpr 丢失面。
  - **auto / decltype(auto) / 尾置返回**：公开 API **0 处**使用 `auto`、`decltype(auto)` 或尾置返回（`grep -nE "\)\s*->"` 命中 5 行，其中 4 行是 C++11+ 内部表达式探针 `detail::nothrow_ctor0_expr_test`（:3703）、`nothrow_ctor1_expr_test`（:3711）、`nothrow_ctor_multi_expr_test`（:3719）、`nothrow_assign_expr_test`（:3763），1 行是 `->~U()` 析构调用误匹配；`decltype(auto)` 0 处）。内部探针的尾置返回用于 SFINAE，不暴露给用户；本版用新 TU 从**调用侧**覆盖 `auto` / `const auto&` / `decltype(auto)` / `decltype(x)` 推导与 std 同型。
  - **返回类型**：`integral_constant::operator value_type()` 返回 `value_type`，`operator()()` 返回 `value_type`（与 std 一致，`decltype(C()())`、`decltype(static_cast<T>(C()))` 均与 std 同型）；`declval` 返回类型为既有 B 边界（见 §3 B-2）；`nothrow_declval` 返回类型形态与 `declval` 一致。
  - **literal type**：`integral_constant` 对象可作 `constexpr` 变量、可在常量表达式中调用成员；与 `std::is_literal_type` 对拍一致（见 §5.1）。`is_literal_type` 本身属 D02 不提供（C++17 弃用 / C++20 移除，既有负向用例 `neg_is_literal_type_not_provided.cpp` 覆盖，本轮不改）。
  - **C++98 档**：`CXX14_TT_CXX11_CONSTEXPR` 与 B-3 新增的 `CXX14_TT_CXX11_NOEXCEPT` 均为空；`integral_constant::value` 保持 `static const T`（C++98 in-class 初始化仅允许整型/枚举），两成员不引入 `throw()`；预处理输出与改造前逐字一致（§6.3）。

### 1.3 只读审计证据

- 全头 `grep constexpr` / `auto` / `decltype(auto)` / `->` 逐条核对；`integral_constant` 定义与类外定义位于 `include/cxx14/type_traits/type_traits.hpp:112-145`。
- 对照 GCC 6.4：`third_party/gcc-6.4/include/c++/6/type_traits` 中 `template<typename _Tp, _Tp __v> struct integral_constant { static constexpr _Tp value = __v; ... constexpr operator value_type() const noexcept; constexpr value_type operator()() const noexcept; }`，类外定义 `template<typename _Tp, _Tp __v> constexpr _Tp integral_constant<_Tp, __v>::value;`（GCC 6.4 源码，仅作语义参考；GCC 6.4 真实编译器未在本机运行）。
- 宿主 std 对拍（`-std=c++14`）：`std::integral_constant<int*, &obj>` 可编译、`value` 可用于常量表达式，与本库修复后一致。

---

## 2. P0 修复

### 2.1 P0-1 `integral_constant<T, v>::value` 缺 `constexpr`（C++14 标准要求）

**标准要求**：C++14 [meta.help] 规定

```cpp
template <class T, T v>
struct integral_constant {
  static constexpr T value = v;
  typedef T value_type;
  typedef integral_constant<T, v> type;
  constexpr operator value_type() const noexcept;
  constexpr value_type operator()() const noexcept;
};
```

`value` 必须是 `static constexpr`（而非仅 `static const`）：否则 `integral_constant<int*, &obj>::value` 这类非整型字面类型的类内初始化在 C++11/14 下非法，且 `value` 不能作为常量表达式使用；而 `integral_constant<T, v>` 正是 `bool_constant`、`true_type`/`false_type` 及大量 trait 基类的载体。

**现象（修复前）**：

- `integral_constant<int*, &g_target>` 在 `-std=c++14` 下编译失败，GCC 报：

```
include/cxx14/type_traits/type_traits.hpp:120:24: error: 'constexpr' needed for in-class
  initialization of static data member 'int* const cxx14::integral_constant<int*, (& g_target)>::value'
  of non-integral type [-fpermissive]
probe_ic.cpp:11:31: error: non-constant condition for static assertion
probe_ic.cpp:11:31: error: the value of 'cxx14::integral_constant<int*, (& g_target)>::value'
  is not usable in a constant expression
```

- 既有 `tests/cxx14/type_traits/type_traits_cxx14_b5_integral_constant_test.cpp` 只覆盖整型 `integral_constant<int, 3>`（整型 `static const` 可被部分常量表达式接受），因此 P0 在 1.1.5 及以前未被暴露；新增 TU 以旧头编译时报 36 个 error（`constexpr` 缺失、NTTP/常量表达式/取址失败）。
- 宿主 `std::integral_constant` 在同一代码上通过，差异仅来自本库 `value` 缺 `constexpr`。

**根因**：`include/cxx14/type_traits/type_traits.hpp` 中 `value` 与类外定义写的是 `static const T` / `const T`，C++11+ 档缺 `constexpr`；类外定义也需带 `constexpr`（与标准/`GCC 6.4` 同形），否则部分标准模式（如取址/ODR-use 于常量表达式）行为不一致。

**修法**（`include/cxx14/type_traits/type_traits.hpp:112-145`，`CXX14_TT_CXX11_CONSTEXPR` 在 C++11+ 展开为 `constexpr`，C++98 展开为空）：

```diff
 template <typename T, T V>
 struct integral_constant
 {
-	static const T value = V;
+	static const CXX14_TT_CXX11_CONSTEXPR T value = V;
 	typedef T value_type;
 	typedef integral_constant<T, V> type;
@@
 template <typename T, T V>
-const T integral_constant<T, V>::value;
+const CXX14_TT_CXX11_CONSTEXPR T integral_constant<T, V>::value;
```

- P0 阶段不改 `operator value_type()` / `operator()()`（1.1.5 B-5 已带 `CXX14_TT_CXX11_CONSTEXPR`），也不改 `noexcept`（B-3 于 1.1.6 收尾按 lead 裁决修复，见 §2.2）；不改 C++98 档宏展开。
- 注释同步更新为 [meta.help] 口径与 C++98 边界说明（仅注释）。

**修复前后可观察差异**（均为真实执行）：

| 场景（`-std=c++14`） | 修复前 | 修复后 |
|---|---|---|
| `integral_constant<int*, &g_target>` 实例化 | 编译失败（3 error / 新 TU 36 error） | 编译通过（g++ / clang++ rc=0） |
| `IC::value` 作 `static_assert` 条件 / 数组边界 / `constexpr` 变量 | 不可用（`not usable in a constant expression`） | 可用 |
| 指针 / 成员对象指针 / 静态成员指针 / 函数指针 / 数组指针 / `nullptr_t` / `const` 引用 NTTP（非 const 引用见 B-6） | 均失败 | 均通过（`probe_matrix.cpp` 15 种特化 + 引用特化全 `static_assert` 通过） |
| `decltype(IC::value)` 与 std 同型 | 不适用（编译失败） | `same<decltype(C::value), decltype(D::value)>` 通过（含 `int* const`、`int&` 等） |
| `noexcept(C<int,3>()())` / `noexcept(static_cast<int>(C<int,3>()))` | 0 / 0 | P0 阶段 0 / 0；B-3 收尾后 **1 / 1**（与 std 一致，见 §2.2） |
| `noexcept(C<int,3>())`（默认构造） | 1 | 1（与 std 一致） |
| C++98 档预处理输出 | 4,753 行 | 4,753 行，`diff -q` rc=0（逐字一致） |
| C++98 档非整型 NTTP | 不支持（既有边界） | 仍不支持（B-1，C++98 语言限制） |

**代表项**：`probe_ic.cpp`（`integral_constant<int*, &g_target>` 的 `value` 常量表达式）；新 TU 的 `NonIntegralLiteralNonTypeArguments`（16 个 cxx14 特化 + 1 个 std 对拍 × `value`/`value_type`/`type`/调用/转换/字面类型/平凡拷贝/标准布局/取址）；`probe_matrix.cpp` 的 `check_ic<T,V>()` 矩阵（int/bool/char/long/unsigned/枚举/枚举类/`int*`/`const int*`/数组退化指针/字符数组指针/成员对象指针/静态成员指针/函数指针/`const int&` 及引用特化）。

### 2.2 收尾修复：`integral_constant` 两成员 `noexcept`（B-3，1.1.5 P1-1 遗留）

**背景与裁决**：B-3 原属 1.1.1 P1-1 遗留（异常规范不属 1.1.6 属性族，故 P0 阶段只登记不改）。lead 验收 task-112 时裁决：**在 1.1.6 收尾顺带修复**，新建 task-125；要求仅 C++11+ 档补 `noexcept`、C++98 预处理输出逐字不变、补对拍断言并复跑 unit/cxx14/negative/integration 与门禁，且不改 `docs/test-contract/`（契约同步由 worker-7 task-124 统一处理）。

**标准要求**：C++14 [meta.help] 两成员声明为 `constexpr operator value_type() const noexcept;` 与 `constexpr value_type operator()() const noexcept;`；GCC 6.4 同为 `noexcept`。

**修法**（`include/cxx14/type_traits/type_traits.hpp`）：新增模块内宏（不碰共享平台头、不新增标准版本分支——直接消费既有 `CXX14_TT_CXX11`）：

```cpp
/* B-3（1.1.5 P1-1 遗留，1.1.6 收尾）：`integral_constant` 两成员在 C++11+ 档
 * 带 `noexcept`（与 std / GCC 6.4 一致）；C++98 档展开为空，保持 C++98 声明与
 * 预处理输出逐字不变。不复用 CXX14_DETAIL_NOEXCEPT：该宏在 C++98 展开为
 * `throw()`，会改变 C++98 声明（本模块要求 C++98 档逐字不变）。 */
#if CXX14_TT_CXX11
# define CXX14_TT_CXX11_NOEXCEPT noexcept
#else
# define CXX14_TT_CXX11_NOEXCEPT
#endif
```

两成员改为：

```cpp
CXX14_TT_CXX11_CONSTEXPR operator value_type() const CXX14_TT_CXX11_NOEXCEPT
CXX14_TT_CXX11_CONSTEXPR value_type operator()() const CXX14_TT_CXX11_NOEXCEPT
```

注释同步补 B-3 口径；`value` 与类外定义（P0-1）不变；C++98 档宏为空 → 声明与修复前逐字相同。

**修复前后可观察差异**（真实执行，g++ 15.2.0 / clang++ 22.1.2，`-std=c++11` 与 `-std=c++14`）：

| 场景 | 修复前（P0 阶段） | B-3 修复后 | std oracle |
|---|---|---|---|
| `noexcept(IC<int,3>()())` | cxx14=0 | **cxx14=1**（两编译器、c++11/14） | 1（C++14） |
| `noexcept(static_cast<int>(IC<int,3>()))` | cxx14=0 | **cxx14=1**（两编译器、c++11/14） | 1 |
| `noexcept(IC<int,3>())`（默认构造） | 1 | 1 | 1 |
| `noexcept(IC<int,3>::value)`（读取） | 1 | 1 | 1 |
| 指针/布尔/枚举/引用特化两成员 `noexcept` | 0 | **1** | 1 |
| C++98 预处理输出（`probe_hdr98.cpp`，4,753 行） | 与改造前 diff 0 | **与修复前 diff 0（逐字一致）** | — |
| C++11/14 预处理输出 | — | 仅两成员行追加 `noexcept`（diff 2 行），其余不变 | — |

**测试与门禁**：新 TU 新增 `NoexceptSpecificationMatchesStd`（`static_assert` + `EXPECT_EQ` 与 `std::integral_constant` 对拍 int/指针/布尔/枚举/引用特化、默认构造、`value` 读取）；新 TU 6/6 PASS（g++/clang++，`-Werror` 零告警）；`ctest -R type_traits` 30/30；负向 46/46；关联 integration 3/3；`test_purity --gate` 16/0、`check_contract_refs` 5/0、`check_test_includes` PASS、`check_license_headers` bad=0。契约文件本轮未再改动（lead 裁决由 worker-7 task-124 统一同步）。

---

## 3. P1 / B 类边界登记表

| 编号 | 形态 | 标准要求 | 本库处置 | 替代写法 / 证据 |
|---|---|---|---|---|
| **B-1** | C++98 档非整型字面非类型模板实参不可表达：`integral_constant<int*, &obj>`、`integral_constant<nullptr_t, nullptr>`、`integral_constant<int&, ref>`、成员指针等在 `-std=c++98` 下报 `invalid in-class initialization ... non-integral type`（`static const T` 的 C++98 in-class 限制）；C++98 还限制内部链接对象作模板实参 | C++14 [meta.help] 允许任何字面类型 NTTP（指针/成员指针/`nullptr_t`/引用/枚举/整型等）；C++98 无 constexpr，in-class 初始化仅整型/枚举 | **C++11+ 档精确支持**（`static const constexpr T value`）；**C++98 档保持整型/枚举语义**（1.1.5 及以前一致），不伪造 C++98 支持 | C++11+ 编译；`probe98_nonint.cpp` / `probe98_nonint2.cpp` / `probe98_ref.cpp` 记录 C++98 报错；C++98 预处理 diff 0；新 TU 仅在 `-std=c++14` 构建（`tests/cxx14` 规则） |
| **B-2** | `declval<T>()` 返回类型近似（**P0 候选，跨模块**）：标准 [declval] 返回 `add_rvalue_reference<T>::type`（非引用对象类型为 `T&&`）；本库 C++11/14 档仍返回 `T&`（为保持 C++98 单一语义与既有全库 SFINAE 面）；`declval<int>()`：cxx14 `int&` vs std `int&&` | C++14 [declval] 要求 `T&&` 语义（左值引用形态折叠后一致）；`declval` 仅用于未求值语境 | **维持既有 A52 契约与 1.1.5 §7 #16 登记**（不越界改全库探针/20 模块），本轮在 §7 交 lead 裁决是否排入后续版本；公开 `declval` 引用折叠、cv void、函数类型与 std 同型已复核 | 证据：`probe_declval.cpp`（cxx14 `int&` vs std `int&&`；引用/cv void 同型；`noexcept` 一致）、`probe_fn2.cpp`（函数类型：两编译器下 `decltype(std::declval<fn_t>())` 与 cxx14 均 `fn_t&`，同为 `Fn&` 而非 `Fn&&`）；新 TU `DeclvalUnevaluatedContext` 锁定引用/cv void 同型与左值近似 B 边界。替代：对拍/迁移到 `std::declval` 或 `decltype` |
| **B-3** | 既有 1.1.1 P1-1 遗留：`integral_constant` 成员 `operator value_type()` / `operator()()` 无 `noexcept`（GCC 6.4 两成员均 `noexcept`）；修复前 `noexcept(C<int,3>()())` cxx14=0 vs std=1；`noexcept(static_cast<int>(C<int,3>()))` cxx14=0 vs std=1；默认构造 1 vs 1；`value` 读取 1 vs 1 | C++14 [meta.help] 两成员声明 `constexpr ... noexcept` | **1.1.6 收尾已修复（task-125，lead 裁决）**：仅 C++11+ 档两成员加 `noexcept`（模块内 `CXX14_TT_CXX11_NOEXCEPT`，C++98 档为空，不引入 `throw()`）；修复后 `noexcept` 对拍 cxx14=1/std=1（operator()/转换，两编译器、c++11/14），默认构造 1/1、value 读取 1/1；C++98 预处理输出与修复前逐字一致 | 证据：`probe_noexcept_ic.cpp`、`probe_matrix.cpp`、`probe_hdr98.cpp`；新 TU `NoexceptSpecificationMatchesStd`；见 §2.2；契约未改（lead 裁决由 worker-7 task-124 统一同步） |
| **B-4** | C++98 档 `integral_constant` 无 constexpr（语言无 constexpr 关键字；`value` 为 `static const`，两成员非 constexpr）；既有 B-5 边界 | C++98 无 constexpr 语义；C++11+ 标准要求见 §2 | 按语言档归一化：C++98 宏为空（语义与改造前一致），C++11+ 档精确；不引入新版本分支 | 宏展开 `-dM`：c++98 → `CXX14_TT_CXX11 0`、`CXX14_TT_CXX14 0`、`CXX14_TT_CXX11_CONSTEXPR` 空；c++11 → `1/0/constexpr`；c++14 → `1/1/constexpr`；C++98 预处理 diff 0 |
| **B-6** | 非 `const` 引用 NTTP 的现代编译器差异：`integral_constant<int&, g_target>`（`g_target` 为 `static int`）在 macOS Homebrew GCC 14 报 `the value of g_target is not usable in a constant expression`（`int g_target is not const`）；本机 g++ 15.2 / clang++ 22.1 / AppleClang 接受 | C++14 [temp.arg.nontype] 允许引用 NTTP 绑定静态存储期对象；GCC 14 的拒绝属实现边界/已知偏严（非本库可修复；不能靠库代码规避） | 新 TU 仅使用 `const` 引用 NTTP（`static const int g_const_target` + `integral_constant<const int&, g_const_target>`）；删除 `int&` 非 const 引用用例，不伪造该形态的跨编译器通过 | GCC 14 探针 `/tmp/ref_nttp.cpp`：`A<g>` 失败、`B<cg>`/`B<eg>`/`C<&g>` 通过；本机 g++/clang++ 新 TU 编译通过；Mac GCC14 修复后重编通过 |

> 另：`is_literal_type` 属契约 D02 不提供（C++17 弃用 / C++20 移除，1.1.5 既有决定，负向 `neg_is_literal_type_not_provided.cpp` 覆盖），非本轮新增；literal 属性以 `integral_constant` 对象可作 `constexpr` 变量并与 std `is_literal_type` 对拍验证。

---

## 4. P2 处置

| 项 | 处置 | 结果 |
|---|---|---|
| 契约 `docs/test-contract/type_traits.md` | ① A29 备注补「`value` 为 `static constexpr`（`CXX14_TT_CXX11_CONSTEXPR`，1.1.6 修复）；可承载指针/成员指针/`nullptr_t`/引用等非整型字面 NTTP」；② A52 原「登记见 §7 #15」为错指，改为 `§7 #16`；③ §7 #15 补「`value` 为 `static constexpr`（1.1.6 修复）」；④ §7 #16 补「1.1.6 复核维持左值近似，精确 `T&&` 需跨模块裁决（见 `docs/验证/1.1.6/type_traits.md` §7）」；⑤ lead 验收后明确契约同步由 worker-7 task-124 统一收口，worker-1 收尾阶段未再改契约文件 | `check_contract_refs --module type_traits` 改后 **5 项 FAIL 0**；无幽灵标记；标记文件含 `TEST()`；格式合法 |
| 测试债 | 新增 `tests/cxx14/type_traits/type_traits_cxx14_constexpr_value_test.cpp`（535 行、6 TEST、74 条可执行 `static_assert`（源文件 75 处含 `:30` 注释）、3 `CONTRACT` 标记），补 `integral_constant::value` constexpr / 非整型 NTTP / 取址 ODR / 返回类型与 auto 推导 / `declval` 未求值语境 / 两成员 `noexcept` 对拍（B-3 收尾）；既有 30 目标无删改、无跳过、无弱化 | 新 TU g++/clang++ 6/6 PASS；既有 30/30 PASS；负向 46/46 PASS |
| 文档债 | 本报告 `docs/验证/1.1.6/type_traits.md`；不改 `docs/验证/1.1.5/type_traits.md`（历史报告）、不改根 README/CHANGELOG/版本号/平台头/`tests/CMakeLists.txt` | 见 §6 变更文件 |
| 计数登记（不改 1.1.5 报告） | 1.1.5 报告记 cxx14 13 TU / 35 TEST / 4,398 行、unit 97 TEST / 2,343 行、regression 8 TEST / 224 行；1.1.6 后实测：cxx14 14 TU / 41 TEST / 4,942 行（`.cpp`；另 helper `support_strict_checks.hpp` 49 行，合计 4,991 行）、unit 14 测试 TU + 1 辅助 TU `constant_test_tu1.cpp`（22 行、0 TEST）/ 97 TEST / 2,346 行（仅测试 TU 2,324 行）、regression 2 TU / 8 TEST / 234 行；负向 46 文件 | 仅本报告登记，历史报告不动 |

---

## 5. 测试清单与结果

### 5.1 新增 TU

`tests/cxx14/type_traits/type_traits_cxx14_constexpr_value_test.cpp`（535 行；`-std=c++14` 构建；含 `std` 对拍与 `CONTRACT: A29/A31/A52` 标记）：

| TEST | 覆盖点 |
|---|---|
| `IntegralValuesUsableAtRuntimeAndCompileTime` | `integral_constant` 的 `value` 在运行期/常量表达式可用；`operator()`/转换运算符；`constexpr` 对象；`constexpr` 循环与分支（C++14 放宽的 constexpr 体）；与 `std::integral_constant` 值/类型对拍 |
| `NonIntegralLiteralNonTypeArguments` | 16 个 cxx14 特化 + 1 个 std 对拍：`int*`、`const int*`、数组退化指针、字符数组指针、函数指针、成员对象指针、静态成员指针、`const int&`、`nullptr_t`、枚举、枚举类、`char`、`bool`、`LLONG_MIN`、`ULLONG_MAX` 等（非 const 引用 NTTP 见 B-6，不纳入）；`value` 常量表达式、NTTP 承载、数组边界、`value_type`/`type`、字面类型/平凡拷贝/标准布局与 std 对拍 |
| `ValueAddressIsOdrUsable` | `&C::value` 取址与 ODR-use（类外定义存在性，防 `-O0` 链接失败）；引用特化 `value` 的 `decltype` 与地址；绑定 `const T&` 形参/按引用捕获 |
| `ReturnTypesAndAutoDeductionMatchStd` | `decltype(C()())`、`decltype(static_cast<T>(C()))` 与 std 同型；`auto`、`const auto&`、`decltype(auto)`、`decltype(x)` 调用侧推导与 std 同型；顶层 const 行为 |
| `DeclvalUnevaluatedContext` | `declval` 在未求值语境：引用折叠、cv void、函数类型与 std 同型；`nothrow_declval` 的 `noexcept` 形态；B-2 左值近似边界（`declval<int>()` 为 `int&`，与 std `int&&` 不同但用于未求值语境） |
| `NoexceptSpecificationMatchesStd` | B-3 收尾：`integral_constant` 两成员（转换运算符 / `operator()`）`noexcept` 与 std 对拍（int 与指针/布尔/枚举/引用特化）；默认构造与 `value` 读取 `noexcept` 对拍；`static_assert` + `EXPECT_EQ` 双重锁定 |

构建/运行结果：

```
$ /tmp/cxx14-116-build-worker1/tests/cxx14_test_cxx14_type_traits_type_traits_cxx14_constexpr_value_test
[==========] Running 6 tests from 1 test case.
[  PASSED  ] 6 tests.
```

另以 `g++ -std=c++14 -Wall -Wextra -Wpedantic -Werror` 与 `clang++ -std=c++14 -Wall -Wextra -Wpedantic -Werror` 分别独立编译该 TU（含 gtest 源）并运行，均 6/6 PASS、零告警（见 §6.2）。

### 5.2 既有测试与关联测试（全部真实执行）

| 套件 | 结果 | 说明 |
|---|---|---|
| `ctest -R type_traits`（私有构建 `/tmp/cxx14-116-build-worker1`） | **30/30 PASS**（cxx14 14、unit 14、regression 2） | 含新增 TU；既有用例零删改、零跳过 |
| 负向测试 `python3 tools/run_negative_tests.py --repo . --module type_traits --jobs 2` | **46 项，FAIL 0**（A 真实违规 0、C 客观未验证 0、B 已按 owner 规则收口 0） | 46 个负向文件全部按预期拒绝/收口；含 `neg_is_literal_type_not_provided.cpp`、`neg_declval_rvalue.cpp` 等 |
| 关联 integration：`daily_meta_config_test`、`tuple_invoke_test`、`xintegration_utility_traits_variadic_test` | **3/3 PASS** | `ctest -R "integration_(daily_meta_config|tuple_invoke|xintegration_utility_traits_variadic)_test"`；`integral_constant`/type_traits 被 meta/tuple/utility 复用 |
| 全库既有测试 | 未在私有构建全量重跑（由 lead 在 `build-1.1.6` 统一跑）；本模块 30 目标与关联 3 目标已覆盖 type_traits 直接相关面 | 见 §6.3 未执行项 |

### 5.3 探针（真实执行，均位于 `/tmp/cxx14-116-probes/worker1-tt/`）

| 探针 | 目的 | 结果 |
|---|---|---|
| `probe_ic.cpp`（旧头 `oldinc` vs 新头） | 指针 NTTP `integral_constant<int*, &g_target>` 的 `value` 常量表达式 | 旧头 g++ 3 error（见 §2 现象）；新头 g++/clang++ rc=0 |
| `probe_matrix.cpp` | 15 种 NTTP 特化 + 引用特化 × `value`/`value_type`/`type`/调用/转换/字面类型/平凡拷贝/标准布局/取址；`noexcept` 对拍 | 全部 `static_assert` 通过；B-3 修复前 `noexcept` 输出：默认构造 1/1、`operator()` 0/1、转换 0/1、value 读取 1/1；修复后（g++/clang++，c++11/14）：`operator()` 1/1、转换 1/1、默认构造 1/1、value 读取 1/1 |
| `probe_noexcept_ic.cpp` | 默认构造 / 调用 / 转换 / value 读取的 `noexcept` | 修复前 cxx14/std：1/1、0/1、0/1、1/1（两编译器一致）→ B-3；修复后：1/1、1/1、1/1、1/1 |
| `probe_declval.cpp` | `declval<T>()` 返回类型对拍（对象/引用/cv void/`noexcept`） | cxx14 `int&` vs std `int&&`；引用/cv void 同型；`noexcept` 一致 → B-2 |
| `probe_fn2.cpp` | 函数类型 `decltype(std::declval<fn_t>())` | g++/clang 均 `fn_t&`（与 cxx14 同），非 `fn_t&&` |
| `probe_hdr.cpp` / `probe_hdr98.cpp` | 公开头在 C++14 / C++98 下独立包含可编译 | 均 rc=0（clang++ C++98 亦通过）；B-3 修复后复跑 C++98 仍 rc=0 |
| `preb3inc`（改前头备份）+ `b3_hdr.cpp` / `probe_hdr98.cpp` | B-3 修复前后预处理输出对比 | C++98：4,753 行（`probe_hdr98.cpp`）/ 4,752 行（`b3_hdr.cpp`），`diff -q` rc=0 逐字一致；C++11/14：仅两成员行追加 `noexcept`（diff 2 行） |
| `probe98_nonint*.cpp` / `probe98_ref.cpp` | C++98 档非整型 NTTP 边界复现 | 均按 C++98 语言限制报错 → B-1 |
| `probe_nttp2.cpp` | `nullptr_t` / 引用 / 数组指针 / 字符数组指针 NTTP 在 C++11/14、双编译器矩阵 | 全部通过 |
| `probe_matrix.cpp` 等 | 编译期矩阵 + 运行输出 | 见上 |

### 5.4 门禁

| 门禁 | 命令 | 结果 |
|---|---|---|
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module type_traits --gate` | 16 项，FAIL 0（A 0 / C 0 / B 0） |
| 契约引用门禁 | `python3 tools/check_contract_refs.py --repo . --module type_traits` | 5 项，FAIL 0 |
| 测试 include 门禁 | `python3 tools/check_test_includes.py --repo .` | PASS（1211 条 cxx14 include；0 细粒度/detail include；0 detail 测试目录） |
| 许可头门禁 | `python3 tools/check_license_headers.py --repo .` | bad=0 |

### 5.5 未执行项（诚实声明）

- **MSVC 由 lead 三机验证统一执行**：macOS Homebrew GCC 14 预验证暴露 B-6；MSVC x64 预验证 403/403、centos6 GCC 327/327、macOS AppleClang 403/403（最终报告 `docs/验证/1.1.6-three-machine.md` 待生成）；worker-1 本机未单独跑 MSVC。
- **GCC 6.4 真实编译器未运行**（仅阅读 `third_party/gcc-6.4` 源码作语义参考；本机 g++ 15.2.0 / clang++ 22.1.2）。
- **`build-1.1.6` 全量构建/测试未跑**（按 brief 由 lead 统一执行；worker-1 只跑私有构建的 type_traits 30 目标 + 关联 3 目标 + 负向 46 + 门禁）。
- **1.1.6 其它模块的 integration 未跑**（仅 type_traits 关联的 3 个）。
- **新 TU 未单独以 C++11 构建**（新 TU 使用 C++14 放宽的 constexpr 循环/分支与 `decltype(auto)`，按 `tests/cxx14` 规则只以 `-std=c++14` 构建；C++11 档头编译由既有 14 个 cxx14 TU 及 `probe_nttp2.cpp`/`probe_matrix.cpp` 的 `-std=c++11` 探针覆盖）。
- **C++98 档仅做预处理 diff 与独立头编译探针**，未跑 C++98 全量单测（C++98 档语义未变，预处理输出逐字一致）。

---

## 6. 变更文件与验证证据

### 6.1 变更文件

| 文件 | 变更 | 行数 |
|---|---|---|
| `include/cxx14/type_traits/type_traits.hpp` | P0-1：`integral_constant::value` 与类外定义加 `CXX14_TT_CXX11_CONSTEXPR`；B-3 收尾：C++11+ 档两成员补 `noexcept`（模块宏 `CXX14_TT_CXX11_NOEXCEPT`，C++98 档为空）；同步注释 | +28 / −11（5,709 行） |
| `tests/cxx14/type_traits/type_traits_cxx14_constexpr_value_test.cpp` | 新增 cxx14 测试 TU；B-3 收尾新增 `NoexceptSpecificationMatchesStd` | 新增 535 行（6 TEST / 74 条可执行 static_assert（源文件 75 处含 `:30` 注释）/ 3 CONTRACT） |
| `docs/test-contract/type_traits.md` | P2：A29 / A52 / §7 #15 / §7 #16 登记更新；lead 验收后由 worker-7 task-124 统一收口，worker-1 收尾阶段未再改 | +4 / −4（123 行） |
| `docs/验证/1.1.6/type_traits.md` | 本报告 | 新增 |

**未改动**：`detail/platform/**`、`include/cxx14/cxx14.hpp`、`include/cxx14/version.hpp`、`tests/CMakeLists.txt`、根 README/CHANGELOG/根文档、`docs/验证/1.1.5/**`、`docs/test-contract/` 其它模块文件；无共享改动需求。

### 6.2 真实命令与输出摘要

```bash
# 1) 修复前证据（旧头 oldinc = 改造前 type_traits.hpp）
$ g++ -std=c++14 -Ioldinc -Iinclude -fsyntax-only probe_ic.cpp
oldinc/cxx14/type_traits/type_traits.hpp:120:24: error: 'constexpr' needed for in-class initialization of static data member 'int* const cxx14::integral_constant<int*, (& g_target)>::value' of non-integral type [-fpermissive]
probe_ic.cpp:11:31: error: non-constant condition for static assertion
probe_ic.cpp:11:31: error: the value of 'cxx14::integral_constant<int*, (& g_target)>::value' is not usable in a constant expression
# → 3 error

# 2) 修复后
$ g++ -std=c++14 -Iinclude -fsyntax-only probe_ic.cpp; echo rc=$?
rc=0
$ clang++ -std=c++14 -Iinclude -fsyntax-only probe_ic.cpp; echo rc=$?
rc=0

# 3) 私有构建配置与 type_traits 套件
$ cmake -S . -B /tmp/cxx14-116-build-worker1 -G Ninja ...
$ cmake --build /tmp/cxx14-116-build-worker1 --target ...   # 含新 TU
$ ctest --test-dir /tmp/cxx14-116-build-worker1 -R type_traits
100% tests passed, 0 tests failed out of 30

# 4) 新 TU 单独运行
$ /tmp/cxx14-116-build-worker1/tests/cxx14_test_cxx14_type_traits_type_traits_cxx14_constexpr_value_test
[==========] 6 tests from 1 test case ran. (0 ms total)
[  PASSED  ] 6 tests.

# 5) 负向测试
$ python3 tools/run_negative_tests.py --repo . --module type_traits --jobs 2
小结：46 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）

# 6) 关联 integration
$ ctest --test-dir /tmp/cxx14-116-build-worker1 -R "integration_(daily_meta_config|tuple_invoke|xintegration_utility_traits_variadic)_test"
100% tests passed, 0 tests failed out of 3

# 7) 门禁
$ python3 tools/test_purity.py --repo . --module type_traits --gate      # 16 项，FAIL 0
$ python3 tools/check_contract_refs.py --repo . --module type_traits     # 5 项，FAIL 0
$ python3 tools/check_test_includes.py --repo .                          # PASS
$ python3 tools/check_license_headers.py --repo .                        # bad=0

# 8) C++98 档预处理等价（旧头 vs 新头）
$ g++ -std=c++98 -E -P -Ioldinc -Iinclude probe_hdr98.cpp > pre98_old.i   # 4753 行
$ g++ -std=c++98 -E -P -Iinclude probe_hdr98.cpp > pre98_new.i           # 4753 行
$ diff -q pre98_old.i pre98_new.i; echo rc=$?
rc=0

# 9) 宏展开
$ g++ -std=c++98 -dM -E -Iinclude -include cxx14/type_traits/type_traits.hpp -x c++ /dev/null | grep CXX14_TT_CXX11
#define CXX14_TT_CXX11 0        # c++98；c++11 → 1；c++14 → 1

# 10) B-3 收尾（task-125）真实证据（修复前头备份 preb3inc = P0 修复后、B-3 修复前）
$ g++ -std=c++98 -E -P -Ipreb3inc -Iinclude probe_hdr98.cpp > pre98_preb3.i   # 4753 行
$ g++ -std=c++98 -E -P -Iinclude probe_hdr98.cpp > pre98_b3.i               # 4753 行
$ diff -q pre98_preb3.i pre98_b3.i; echo rc=$?
rc=0
$ diff preb3_c++14.i b3_c++14.i
# 仅 2 行变化：两成员 const 后追加 noexcept（其余逐字不变）
$ g++ -std=c++14 -Iinclude probe_matrix.cpp -o pm && ./pm
integral_constant matrix: all static_asserts passed
noexcept(C<int,3>()()): cxx14=1
noexcept(std C<int,3>()()): std=1
noexcept(static_cast<int>(C<int,3>())): cxx14=1 std=1
# clang++ 与 -std=c++11 同（operator()/转换 cxx14=1、std=1）
$ g++ -std=c++14 -Wall -Wextra -Wpedantic -Werror -Iinclude -Ithird_party/googletest/include \
    tests/cxx14/type_traits/type_traits_cxx14_constexpr_value_test.cpp \
    /tmp/cxx14-116-build-worker1/tests/libcxx14_gtest.a \
    /tmp/cxx14-116-build-worker1/tests/libcxx14_gtest_main.a -lpthread -o tt_b3
$ ./tt_b3 | tail -2
[==========] 6 tests from 1 test case ran. (0 ms total)
[  PASSED  ] 6 tests.
# clang++ 独立编译/运行同 6/6 PASS、零告警
$ cmake --build /tmp/cxx14-116-build-worker1 --target <type_traits 30 + integration 3>  # 重编 33 目标
$ ctest --test-dir /tmp/cxx14-116-build-worker1 -R type_traits
100% tests passed, 0 tests failed out of 30
$ ctest --test-dir /tmp/cxx14-116-build-worker1 -R "integration_(daily_meta_config|tuple_invoke|xintegration_utility_traits_variadic)_test"
100% tests passed, 0 tests failed out of 3
$ python3 tools/run_negative_tests.py --repo . --module type_traits --jobs 2
小结：46 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）
$ python3 tools/test_purity.py --repo . --module type_traits --gate      # 16 项，FAIL 0
$ python3 tools/check_contract_refs.py --repo . --module type_traits     # 5 项，FAIL 0
$ python3 tools/check_test_includes.py --repo .                          # PASS
$ python3 tools/check_license_headers.py --repo .                        # bad=0
```

> 说明：`g++`/`clang++` 双编译器 `-Wall -Wextra -Wpedantic -Werror` 独立编译新 TU（含 gtest 源）并运行均 6/6 PASS、零告警；工具链版本：`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`、`cmake version 4.2.3`；私有构建生成器 Ninja、`CMAKE_BUILD_TYPE` 为空、编译器 `/usr/bin/c++`。

### 6.3 证据边界

- 以上所有 PASS/FAIL 计数均来自本机真实执行；未执行项见 §5.5。
- 集成目标构建曾因**其它 worker 正在并发编辑 `smart_ptr`**（`unique_ptr.hpp` 未限定 `_Is_nullptr_t`）出现一次暂时失败；待其修复后重跑 3/3 PASS。该现象与本模块改动无关（`git diff` 未触及 `smart_ptr`），仅记录以说明验证时点。
- C++98 档未跑全量单测，以预处理逐字一致 + 独立头编译 + C++98 边界探针作为回归证据。
- B-3 收尾的回归证据：C++98 预处理输出与修复前逐字一致（`diff -q` rc=0）；C++11/14 预处理 diff 仅两成员行（2 行）；新 TU 6/6（g++/clang++）；type_traits 30/30、关联 integration 3/3、负向 46/46、四项门禁全部通过；契约文件本轮未再改动（lead 裁决由 worker-7 task-124 统一同步）。

---

## 7. 跨模块发现、风险与 1.1.7 交接

1. **`declval<T>()` 返回类型（B-2，P0 候选，跨模块）**：标准要求 `T&&`，本库 C++11/14 档返回 `T&`。影响面是全库 SFINAE 探针与 20 个模块的类型推导；本轮按契约 A52 与 1.1.5 §7 #16 维持左值近似。**lead 裁决（2026-12-21）：1.1.6 维持 A52 左值近似，不修复；排入 1.2.0 总收口评估**（不是 1.1.7——1.1.7 属性族为 virtual/override/final），因需全库 SFINAE 重跑与 A52/新 TU 边界同步。若 1.2.0 排入：建议仅在 C++11+ 档将 `declval_result<T>` 改为 `add_rvalue_reference<T>::type`（C++98 保持 `T&`），并全库重跑 cxx14/unit/negative/integration；现有新 TU 已锁定「引用/cv void 同型」与「左值近似 B 边界」，改时需同步更新该边界断言与契约 A52。
2. **`integral_constant` 成员 `noexcept`（B-3，既有 1.1.1 P1-1 遗留）**：**已按 lead 裁决于 1.1.6 收尾修复（task-125）**：仅 C++11+ 档两成员加 `noexcept`（模块内 `CXX14_TT_CXX11_NOEXCEPT`，C++98 档为空、不引入 `throw()`）；修复后 `noexcept` 对拍 cxx14=1/std=1（operator()/转换，两编译器、c++11/14），默认构造 1/1、value 读取 1/1；C++98 预处理输出与修复前逐字一致；新 TU `NoexceptSpecificationMatchesStd` 锁定对拍（见 §2.2）。建议 1.1.1 历史报告/后续版本说明同步引用本报告（本轮不改 `docs/验证/1.1.5/**`）。
3. **无共享文件改动需求**：本轮未触碰 `detail/platform/**`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、根文档；`CXX14_TT_CXX11_CONSTEXPR` 复用既有平台宏，未新增版本分支。后续无需 lead 为 type_traits 做共享改动。
4. **`is_literal_type` 仍不提供（D02）**：1.1.5 既有决定；本版 literal 属性通过 `integral_constant` 对象 constexpr 使用 + std 对拍覆盖。若后续版本提供，需同时更新 D02 契约、负向用例与报告。
5. **测试依赖说明**：新 TU 用 `std::is_literal_type` 作 C++14 对拍 oracle（`tests/cxx14` 允许以 `std` 为参考）；该 trait 在 C++17 弃用、C++20 移除，但 cxx14 测试固定 `-std=c++14`，未来若提升测试标准需替换为等价断言。
6. **1.1.6 收尾状态**：`type_traits` 模块 P0-1 已修复（task-112）；B-3 已按 lead 裁决于 1.1.6 收尾修复（task-125）；新增 TU（535 行、6 TEST）与 30 目标 / 负向 46 / 关联 integration 3 / 四项门禁全部通过；无遗留 P0。B-1/B-4 为 C++98 语言边界；B-6 为 GCC 14 非 const 引用 NTTP 实现边界；B-2 按 lead 裁决维持 A52 近似并排入 1.2.0 总收口评估；契约同步由 worker-7 task-124 统一处理，worker-1 未再改契约文件。
