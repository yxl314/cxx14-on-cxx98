# 1.1.6 variadic 审计与整改报告（constexpr / auto / 返回类型）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.6（constexpr / auto / 返回类型） |
| 模块 | variadic（公开头 2 个：`include/cxx14/variadic/variadic.hpp` 928 行、`include/cxx14/variadic/typelist.hpp` 376 行，**本轮未修改**；`detail/variadic_pp_include.hpp` 11 行不计公开面） |
| 参考 | C++14 N4140 [temp.variadic] 14.5.3、[meta] 20.15.1–20.15.2、[expr.const]；GCC 6.4 `third_party/gcc-6.4/include/c++/6/tuple:1224-1243`（`tuple_element`/`tuple_size` 定义）、libstdc++ 15 `/usr/include/c++/15/tuple:2404-2419`、libc++ 21 `/usr/lib/llvm-21/include/c++/v1/tuple:154-159`；本模块为纯扩展模块（`docs/API分析/api-comparison/variadic.md`：A=0/B=0/C=0/D=159），仅以 `<tuple>` 的 `tuple_size`/`tuple_element` 作语义参照 |
| 结论 | **P0 = 0**（两个公开头 0 处 `constexpr` / `auto` / `decltype` / 尾置返回；常量成员均可在 C++14 常量表达式求值且声明类型与 std 同形；`apply`/`in_place` 0~8 元返回类型精确为 `T*`）；P1-B 无新增，复核既有 2 项边界（`new` 不可 constexpr、`tuple_size<null_type>::value` 不可 odr-use）；P2：新增 C++14 对拍 TU、契约同步、本报告 |
| 测试 | 新增 `tests/cxx14/variadic/variadic_cxx14_constexpr_auto_test.cpp`（1 TU / 3 TEST / 83 处静态断言 [51 直接 + 32 经断言助手宏展开] / 7 个契约标记）；`tests/cxx14/variadic/` 合计 2 TU / 4 TEST |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：新 TU 3/3 PASS（两编译器 0 告警，g++ `-O2` 亦 PASS）；既有 cxx14 noexcept TU 1/1 PASS；C++98 兼容探针 PASS；contract/purity/include/license/negative 五项门禁全 PASS（§6） |

> 说明：本机为 Ubuntu 26.04.1 LTS x86_64（`Linux 7.0.0-31-generic`；g++ 15.2.0 / clang++ 22.1.2）；GCC 6.4 仅作仓库内源码对照（`third_party/gcc-6.4/`），未在本机运行；1.1.5 报告中的五机数据不在本轮复测范围，本轮结论只基于本机真实执行的命令。

## 1. 审计口径与范围

- 审计对象：`include/cxx14/variadic/variadic.hpp`（928 行）、`include/cxx14/variadic/typelist.hpp`（376 行）；`detail/` 不在公开面。
- 判定口径（1.1.6 brief）：
  - **P0**：C++14 标准要求 `constexpr`（或实现本可常量求值）却缺失/被静默去掉；标准无 `constexpr` 而实现多标；`auto`/尾置返回类型使公开返回类型与标准/GCC 6.4 不一致；返回类型被简化/改变但不影响 ABI 或语义。
  - **P1-B**：标准无 `constexpr`，但实现依赖宿主扩展或标准档位行为，需登记边界。
  - **P2**：文档（契约/报告）与测试缺口。
- 标准与参考实现事实：
  - 本模块是 C++98 载体对 [temp.variadic] 14.5.3 的 scoped 模拟 + [meta] 20.15 类型表算法语义参照（契约 #1~#34）；std 无 `cxx14::typelist`/`construct` 同名设施。
  - GCC 6.4 `<tuple>`：`tuple_size<tuple<...>>` 继承 `integral_constant<std::size_t, sizeof...(_Elements)>`（`:1242-1243`），`tuple_element` 递归偏特化（`:1224-1236`）；`constexpr` 仅用于 tuple 构造/访问器（`:58-68,201-230,1257-1272`），与本模块常量成员的对照口径是"整型常量成员的声明类型与常量表达式可用性"（`std::integral_constant` 的 `value` 为 `const T`），不是函数 `constexpr`。libstdc++ 15（`:2404,2419`）与 libc++ 21（`:154-159`）同形。
  - `apply`/`in_place` 对应 `new T(args...)` / placement `new`；C++14 [expr.const] 禁止把 `new` 表达式作为常量表达式，g++/clang++ 均拒绝在 `constexpr` 函数体内调用 `operator new`（探针见 §6）。
  - `tuple_size<null_type>::value` 是全特化类的 `static const` 成员，header-only C++98 下无法给类外定义（多 TU 会重复定义），`typelist.hpp:343-351` 已声明其只可作常量表达式使用、不可 odr-use（取地址/绑引用），属既有 B 类边界。
- 属性族基线（实测）：
  - `grep -nE 'constexpr|\bauto\b|decltype|->' include/cxx14/variadic/variadic.hpp include/cxx14/variadic/typelist.hpp` → **0 行命中**；`constexpr` 计数 0、`auto` 计数 0；无尾置返回类型。
  - 因此不存在"漏标/多标 constexpr"或"auto/尾置返回偏移"的候选；本轮审计重点转为：类型表常量成员的常量表达式可用性与声明类型、cv 转发、`tuple_element` 类型结果、`apply`/`in_place` 返回类型精确性与调用侧 `auto`/`decltype(auto)` 推导、以及不可 constexpr 的客观边界证据。
  - 未引入 1.1.6 新增平台宏 `CXX14_DETAIL_CONSTEXPR`（`include/cxx14/detail/platform/compiler/constexpr_spec.hpp`）依赖；公开头保持 0 改动。

## 2. 规范清单与 API 矩阵

逐接口核对（行号为当前 `typelist.hpp` / `variadic.hpp` 行号）：

| 接口（契约行） | C++14 标准 / 参考事实 | 当前实现 | 常量表达式 / auto / 返回类型核对 | 结论 |
|---|---|---|---|---|
| `tuple_size<null_type>::value`（#3） | [meta] 20.15.1：整型常量成员；std 为 `const std::size_t` | `typelist.hpp:95-99`，`static const ::std::size_t value = 0;` | 可用作 `static_assert`/`constexpr` 变量/非类型实参；声明类型 `const std::size_t` 与 `std::tuple_size<std::tuple<int,const char*>>::value` 同形 | 一致 |
| `tuple_size<typelist<H,T>>::value`（#3） | 同上，N 元 = N | `:101-105`，`1 + tuple_size<T>::value`；类外定义 `:353-354` | `constexpr` 求值 2；可安全 odr-use（探针 exit 10） | 一致 |
| `tuple_size<cv TL>::value`（#4） | cv 转发不变 | `:108-120` 继承 `tuple_size<TL>` | `const/volatile/const volatile` 均可得常量 2；`const null_type` 同样仅常量表达式可用（继承基类同一边界） | 一致 |
| `tuple_element<I, TL>::type`（#5） | [meta] 20.15.2：第 I 元；越界无特化 | `:125-136`（`0` 与 `I-1` 递归） | 纯类型结果，无运行期返回；`decltype` 下 `int`/`const char*` 正确 | 一致 |
| `tuple_element<I, cv TL>::type`（#6） | cv 表元素加相同顶层 cv；元素已有 cv 幂等 | `:141-158`（`add_const`/`add_volatile`/`add_cv`，`:70-85`） | `const cv_list` 第 0 元 `const int`、第 1 元 `const double`、第 2 元 `const volatile char`；函数类型元素不加 cv（C++98 限制，见契约 §6） | 一致 |
| `contains<TL, T>::value`（#7/#8） | 本库 scoped 承诺 | `:165-201`，命中即止 | `const bool` 同形；`static_assert`/`constexpr`/odr-use 均可用（exit 10） | 一致 |
| `index_of<TL, T>::value`（#9/#11） | 首次出现下标；未命中=表长（哨兵非 -1）；空表 0 | `:212-265`；类外定义 `:365-372` | `const std::size_t` 同形；命中/未命中/cv 表均常量；odr-use 可用 | 一致 |
| `index_of<TL, T>::npos`（#10） | 恒等于表长 | `:215-225`（`null_type`/命中/未命中三个特化声明+类外定义） | 命中与未命中分支都是常量 2；`const std::size_t` 同形；cv 表转发 `npos` 亦常量、可 odr-use | 一致 |
| `construct::apply()` 0 元（#17） | 等价 `new T()` | `variadic.hpp:283-286`，`static T* apply()` | 返回 `T*`；函数体含 `new`，不可 constexpr（§4） | 一致 |
| `construct::apply(a1..aN)` 1~8 元（#18） | 等价 `new T(args...)` | `:308/:369/:433/:500/:572/:647/:725/:806`（8 个元数特化），形参经 `detail::construct_param` | 返回 `T*` 逐元数精确；无 `auto`/尾置返回 | 一致 |
| `construct::in_place(storage, ...)` 0~8 元（#19） | 等价 placement `new(storage) T(...)` | `:290/:313/:374/:438/:505/:578/:653/:731`（内联） | 返回 `T*`（与 `storage` 同址）；含 placement `new`，不可 constexpr | 一致 |
| 左值族重载 `apply(_P1&...)`/`in_place(void*, _P1&...)`（#18/#19 边界） | 既有 B 边界（C++14 转发引用近似） | 各元数私有 `_M_lvalue_ok` + `enable_if<..., T*>::type` 公共重载，如 `:339-354`、`:401-416` | 左值族为函数模板；显式模板实参后函数指针类型为 `T*(int&...)` / `T*(void*, int&...)`（1 元与 8 元实测）；`Derived&` 绑定 `Base&` 返回 `T*` | 一致 |
| 元数宏族 `CXX14_TYPELIST_1..8` / `CXX14_TYPELIST(...)`（#28~#31） | 本库预处理便利层 | 宏展开为 `cxx14::typelist<...>` | 纯预处理/类型层，无 constexpr/返回类型问题；1.1.6 未改动 | 不适用（无属性族面） |
| `construct` 元信息 / 类型表变换（#20、#12~#15） | 本库 scoped 承诺 | `value_type`/`arity`/`paramN`；`push_front`/`push_back`/`concat` | 纯类型/常量层，非 1.1.6 审计面；无 auto/尾置返回 | 不适用/一致 |

补充核对：

- 三个 `apply`/`in_place` 族（0 元、1~8 元右值族、1~8 元左值族）的返回类型都显式写 `T*`，无 `auto` 推断、无尾置返回；`_M_lvalue_ok` 是 `enable_if` 条件，不改返回类型。
- 调用侧 `auto`/`decltype(auto)` 推导：`apply()`、左值族 `apply(x)`、`in_place(storage, 21)`、8 元 `in_place(...)`、派生到基类左值 `apply(d)` 全部推导为 `T*`（新 TU 第三个 TEST 的 8 条块内 `static_assert`）。
- 类型表常量成员的声明类型与 std 对拍：`tuple_size::value` 对 `std::tuple_size<std::tuple<int,const char*>>::value`；`contains::value` 对 `std::integral_constant<bool,true>::value`；`index_of::value` 与 `index_of::npos` 对 `std::integral_constant<std::size_t,...>::value`，均 `std::is_same` 成立。

## 3. P0 判定与修复

- **P0 = 0，两个公开头未修改**。逐项理由：
  1. `constexpr`：两个公开头 0 处 `constexpr`。类型表常量成员是 `static const` 整型常量，本就能用于 C++14 常量表达式（`static_assert`/`constexpr` 变量实测通过），无需也不应给类型/别名模板加 `constexpr`；`apply`/`in_place` 体内含动态/placement `new`，C++14 禁止在常量表达式中调用 `operator new`（g++ 报 `call to non-‘constexpr’ function ‘void* operator new(long unsigned int)’ [-Werror=invalid-constexpr]`，clang++ 报 `constexpr function never produces a constant expression [-Winvalid-constexpr]` + `dynamic memory allocation is not permitted in constant expressions until C++20`），若强行标注 constexpr 会导致所有正常使用编译失败——标注即破坏，不标注是唯一正确形态。
  2. `auto`/尾置返回：两个公开头 0 处 `auto`/`decltype`/`->`；`apply`/`in_place` 返回类型均显式 `T*`，左值族仅用 `enable_if<..., T*>::type` 做 SFINAE 分派，返回类型仍精确为 `T*`。
  3. 返回类型一致性：`apply` 返回 `new` 表达式类型 `T*`；`in_place` 返回 `::new (storage) T(...)` 的 `T*`；与参考语义（等价 `new T(args...)` / placement new）一致，无简化或签名漂移。
- 排除项：`typelist` 的常量成员是 C++98 载体下的 `static const` 写法（非 `constexpr`），但满足 C++14 常量表达式要求，且 `std::integral_constant` 对照类型一致，不属 P0；`tuple_size<null_type>::value` 不可 odr-use 为既有 B 边界，非 1.1.6 引入。

## 4. P1-B 登记

- **无新增 P1-B**；复核并登记 2 项既有/客观边界（非缺陷，不修库）：
  1. **`apply`/`in_place` 不可 `constexpr`**：函数体含 `new` / placement `new`，C++14 [expr.const] 与 g++/clang++ 均禁止；调用侧只能在运行期得到 `T*`。契约 #17~#19 语义为运行期堆/就地构造，不承诺常量求值；探针 `new_constexpr_probe.cpp` 双编译器均拒绝（§6）。
  2. **`tuple_size<null_type>::value`（及 `tuple_size<const/volatile/const volatile null_type>::value`）不可 odr-use**：全特化类在 header-only C++98 下无类外定义，取地址/绑定 `const&` 会链接失败（`undefined reference to cxx14::tuple_size<cxx14::null_type>::value`）；仅可作常量表达式使用。`typelist.hpp:343-351` 注释已注明；模板特化（`tuple_size<typelist<...>>`、`contains`、`index_of`）的 `value` 均有类外定义，可安全 odr-use（§6 探针 exit 10 / C++98 exit 6）。
- 沿用契约既有 B 边界（1.1.6 未改动）：0~8 元上限（#16/#30）、值/引用/函数/数组/volatile/成员指针/tag 转发近似（#21~#27）、宏族依赖 `__VA_ARGS__` 与 typedef 中转（#29/#32）、`reverse` 不在公开面（#34）、`tuple_size<null_type>` 常量只读（上述第 2 项）。
- 说明：`CXX14_DETAIL_CONSTEXPR` 在 C++98/C++11 档为空、C++14+ 为 `constexpr`（`constexpr_spec.hpp`，lead 1.1.6 平台改动）；本模块无适用 API，不构成依赖。

## 5. P2 与测试整改

- 新增 `tests/cxx14/variadic/variadic_cxx14_constexpr_auto_test.cpp`（553 行，GLOB 自动注册，标签沿用 CMake 对 `tests/cxx14/<module>/` 的 `cxx14_public;cxx14_std14;cxx14_module_variadic`；只 include `<cxx14/variadic/variadic.hpp>`、标准头与 gtest；`CXX14_TYPELIST_*` 为模块公开宏，非测试注入宏）：
  - 83 处静态断言（51 处直接 `static_assert` + 32 处经断言助手宏 `VARIADIC_RET_ASSERT_APPLY`/`VARIADIC_RET_ASSERT_INPLACE` 展开；助手宏仅包裹 `static_assert`，无变参空调用）：
    - 类型表常量：`tuple_size` 6 条（空表、`cv` 三限定、2 元表）、`contains` 4 条、`index_of::value` 5 条、`index_of::npos` 4 条（命中/未命中/空表/cv 表）；
    - 声明类型与 std 对拍 4 条（`std::is_same<decltype(...), decltype(std::tuple_size<...>::value)>` 等）；
    - `constexpr` 变量读取 6 条（`k_size`/`k_has_int`/`k_hit`/`k_miss`/`k_npos`/`k_empty_size` 各配 1 条 `static_assert`，证明常量成员可用于 C++14 常量求值上下文）；
    - `tuple_element` 5 条（plain 2 + `const cv_list` 3，含 cv 幂等与并集）；
    - `apply`/`in_place` 0 元返回 `T*` 2 条（直接断言）；
    - 1~8 元返回类型矩阵 32 条（每元数 4 条：`apply` 右值/左值族、`in_place` 右值/左值族，`decltype` 精确 `T*`）；
    - 左值族函数指针/派生到基类绑定 7 条（`&apply<int>`→`T*(int&)`、`&in_place<int>`→`T*(void*, int&)`、8 元 `apply`/`in_place` 函数指针、`&apply<Derived>`/`&in_place<Derived>`、`decltype(apply(declval<Derived&>()))`）；
    - 调用侧 `auto`/`decltype(auto)` 推导 8 条（第三个 TEST 内）。
  - 3 个 TEST（7 个 `CONTRACT: variadic:*` 标记，覆盖 #3/#4/#5/#6/#17/#18/#19）：
    - `VariadicCxx14ConstexprAuto.MetaConstantsAreUsableInConstantExpressions`（#3/#4/#5/#6）：空表/`cv` 表的 `tuple_size`、`contains`、`index_of::value`/`npos`、`tuple_element` 运行期读取与 std 类型对拍；`tuple_size<null_type>::value` 用一元 `+` 强制立即左值到右值转换、避免绑定引用的 odr-use（与 §4 边界一致）。
    - `VariadicCxx14ConstexprAuto.ConstructReturnTypesAreTargetPointer`（#17/#18/#19）：0/1/3/8 元 `apply` 与 0/8 元 `in_place` 返回 `T*` 指向正确对象/`storage` 同址、析构正确；`Derived` 左值族绑定 `Base&` 返回 `BaseRefTarget*`。
    - `VariadicCxx14ConstexprAuto.AutoAndDecltypeAutoDeduceTargetPointer`：`auto`/`decltype(auto)` 对 0 元 `apply`、左值族 `apply`、1 元/8 元 `in_place`、派生到基类 `apply` 的类型推导与运行期值验证。
  - 负向/既有测试未改未删：`tests/negative/variadic/` 7 条、`tests/unit/variadic/` 14 TU / 79 TEST、`tests/cxx14/variadic/variadic_cxx14_noexcept_test.cpp` 1 TU / 1 TEST 保持原样。
- 契约同步 `docs/test-contract/variadic.md`（P2 文档）：
  - 公开头行数 477/405 → 928/376（合计 882 → 1304，与实际 `wc -l` 对齐）；测试目录补 `tests/cxx14/variadic/`（2 TU / 4 TEST）并把 `tests/unit/variadic/` 校正为 14 TU / 79 TEST；
  - 完成状态新增 1.1.6 交付摘要；§1 表格上方新增「1.1.6 属性族审计」说明；#3~#6、#17~#19 的测试证据列追加新 TU 用例；§8 验收清单新增 1.1.6 条目（历史条目保留）。
- 本报告：`docs/验证/1.1.6/variadic.md`。

## 6. 验证与证据

- 环境：`Ubuntu 26.04.1 LTS x86_64`；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`（clang 默认使用 libstdc++ 15）。独立路径 `/tmp/cxx14-116-worker2/`：自建 gtest 静态库 `/tmp/cxx14-116-worker2/gtest_build/libgtest116w2.a`（由 `third_party/googletest` 源码以 g++ C++98 构建 `gtest-all.o` + `gtest_main.o`）；未触碰 `build-1.1.6`，未与其它 worker 并发跑全量构建。
- 新 TU（g++，严格档）：`g++ -std=c++14 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Ithird_party/googletest/include tests/cxx14/variadic/variadic_cxx14_constexpr_auto_test.cpp /tmp/cxx14-116-worker2/gtest_build/libgtest116w2.a -pthread -o /tmp/cxx14-116-worker2/run/variadic_new_gcc && /tmp/cxx14-116-worker2/run/variadic_new_gcc` → **3/3 PASS**（exit 0，0 告警）。
- 新 TU（clang++，同严格档）：同命令换 `clang++` → **3/3 PASS**（exit 0，0 告警）。
- 新 TU（g++ `-O2`）：加 `-O2` → **3/3 PASS**（exit 0）。
- 既有 `tests/cxx14/variadic/variadic_cxx14_noexcept_test.cpp`（g++ 严格档）→ **1/1 PASS**（未跳过、未弱化）。
- C++98 兼容探针 `/tmp/cxx14-116-worker2/variadic98_probe.cpp`（经聚合头用 `typelist`/`tuple_size` 常量检查 + 2 元 `construct::apply`/`in_place` 运行期验证）：`g++`、`clang++` 的 `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude` → 编译并运行均 exit 0。
- 属性族/边界探针（真实执行）：
  - `/tmp/cxx14-116-worker2/variadic_attr_probe.cpp`（`static_assert` 常量成员 + `constexpr` 变量 + `decltype` 返回 `T*`）：g++/clang++ C++14 严格档 → exit 0。
  - `/tmp/cxx14-116-worker2/new_constexpr_probe.cpp`（`constexpr int* alloc_one(){return new int(1);}`）：g++ `-std=c++14 -Werror -c` → exit 1（`error: call to non-‘constexpr’ function ‘void* operator new(long unsigned int)’ [-Werror=invalid-constexpr]`）；clang++ 同命令 → exit 1（`error: constexpr function never produces a constant expression [-Winvalid-constexpr]`，note `dynamic memory allocation is not permitted in constant expressions until C++20`）。
  - `/tmp/cxx14-116-worker2/variadic_odr_probe.cpp`（模板常量成员绑 `const&`）：g++ `-O0`/`-O2`、clang++ `-O2` → 链接并运行 exit 10；`/tmp/cxx14-116-worker2/var98_odr.cpp`（同类，C++98）：g++ `-std=c++98 -O2` → exit 6。
  - `/tmp/cxx14-116-worker2/null_odr.cpp`（`tuple_size<null_type>::value` 绑 `const&`）：g++ `-std=c++14 -O2` → 链接失败 `undefined reference to cxx14::tuple_size<cxx14::null_type>::value`（既有 B 边界，如实复现，未修库）。
- 门禁（仓库工具真实执行）：
  - `python3 tools/check_contract_refs.py --repo . --module variadic` → 5 项 PASS、0 FAIL；契约标记 149 个（15 个文件），其中新 TU 7 个。
  - `python3 tools/test_purity.py --repo . --module variadic --gate` → 16 项 PASS、0 FAIL（R1..R16 均 0）；扫描 gtest TU 16 个、负向 7 个、合计 28 个测试源文件。
  - `python3 tools/check_test_includes.py --repo .` → PASS（1203 条 cxx14 include，0 条细粒度/detail）。
  - `python3 tools/check_license_headers.py --repo .` → `total=923 derived=68 self=855 bad=0`。
  - `python3 tools/run_negative_tests.py --repo . --module variadic --cxx g++ --cxxflags="-Wall -Wextra"` → 7/7 PASS、0 FAIL。
- **未执行**：全量 ctest / 全量构建（留给 lead 统一集成，避免与其它 worker 争用 `build-1.1.6`）；MSVC/五机验证不在本轮 worker 范围；GCC 6.4 源码对照未实机编译运行。
- 变更文件：新增 `tests/cxx14/variadic/variadic_cxx14_constexpr_auto_test.cpp`、`docs/验证/1.1.6/variadic.md`；修改 `docs/test-contract/variadic.md`；**`include/cxx14/variadic/**` 0 改动**。

## 7. 跨模块、风险与交接

- 无共享平台头/根文档改动；未触碰 `detail/platform/**`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG；未 git commit/切分支/改版本。
- 合并注意：
  1. 新 TU 依赖 `tests/CMakeLists.txt` 的 GLOB 自动注册，集成前重新 configure 即可出现 `cxx14_test_cxx14_variadic_variadic_cxx14_constexpr_auto_test` 目标；若 lead 固定目标清单，需在集成时确认。
  2. 新 TU 用 `CXX14_TYPELIST_1..8` 公开宏构造类型表（`CXX14_TYPELIST(...)` 依赖 `__VA_ARGS__`），不使用裸逗号模板实参，也不使用 `CXX14_DETAIL_*`/`cxx14::detail::`；不依赖 `constexpr_spec.hpp`。
  3. 测试显式规避 `tuple_size<null_type>::value` 的 odr-use（一元 `+`）；若未来 C++98 头为全特化补类外定义会改变该边界，届时可简化该处但不需回退。
  4. 不比较项：`tuple_size<null_type>` 与 std 的 odr 行为（既有 B 边界）；不测试 `cxx14::detail::reverse`（黑盒不测 detail）；宏族 `CXX14_TYPELIST(...)` 的 `__VA_ARGS__` 扩展依赖由 `variadic_macro_test.cpp` 既有覆盖承担。
- 1.1.7 线索：`variadic` 的 constexpr/auto/返回类型面已闭合（P0=0）；遗留仅既有 B 边界（0~8 元上限、`new` 不可 constexpr、`null_type` 常量不可 odr-use、不模拟转发引用），无新增待办。

## 8. 整改历史

- 本轮（1.1.6）首次交付：审计完成、P0=0、公开头未改；新增 C++14 属性族对拍 TU（1 TU / 3 TEST / 83 处静态断言 / 7 契约标记）、契约同步、本报告；上述命令全部在本机真实执行。
