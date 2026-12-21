# move 模块 1.1.5 属性审计报告（noexcept / throw() / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | **1.1.5** / 异常规范（`noexcept` / `throw()` 申报、无条件与条件 `noexcept`、抛异常传播） |
| 模块 | `include/cxx14/move/**`；`tests/unit/move/**`、`tests/cxx14/move/**`、`tests/negative/move/**`、本报告；只读核对 iterator `move_iterator`、container `iter_swap`/`swap_ranges`、platform `addressof`、algorithm `move`/`move_backward` |
| 参考 | C++14 N4140 `[forward]`、`[utility.swap]`、`[utility.exchange]`、`[move.iterators]`、`[res.on.exception.handling]`；vendored GCC 6.4 `bits/move.h`（`:76/:87/:101/:121/:135/:179-180/:184/:202-206`）、`utility:251-255`、`bits/stl_iterator.h`；宿主 `g++ 13.3.0 -std=c++14` 仅作 `std::` 行为第二观察列；编译器 `g++ 13.3.0` / `clang++ 18.1.3` |
| 结论 | **P0 = 1 类（21 处声明，已修）**：`move` 11 载、`move_if_noexcept` 1、`fwd` 3、`forward` 3、`tag` 载体构造 3 处（值构造/转换构造/内部存储构造，X-1 同源）原均无异常规范；统一补 `CXX14_DETAIL_NOEXCEPT`（C++98 展开 `throw()`，C++11+/MSVC 展开 `noexcept`）。**P1/B = 2**：B-1 `swap`（类/联合、数组）条件 `noexcept` 省略（C++98 不可表达，登记）；B-2 `function` 载体无真实 `T&&` 移构（functional 登记，非 move 修复面）。**P2 = 4（已闭环）**：C++14 对拍测试、C++98 异常传播单测、`exchange`/宿主漂移基线、扩展面说明。**参考边界**：`exchange` 两入口按 C++14/GCC 6.4 无 `noexcept`（不跟随宿主 libstdc++ 13 漂移，标准规定见 §4）。**测试侧零平台/编译器/配置宏、零能力分档、零 `#if`（include guard 除外）、零跳过/放宽。** |
| 测试 | `tests/unit/move` **12 TEST TU + 1 辅助 TU（113 TEST，3,897 行；另有 `support_move_types.hpp` 208 行）**、`tests/cxx14/move` **3 TU（10 TEST，701 行）**、`tests/negative/move` **12 项**；move 模块 15 个目标（12 unit + 3 cxx14）两编译器全过；负向 `--filter move` 28 项 0 FAIL（`move/` 12 PASS） |
| 验证 | `g++ 13.3.0` / `clang++ 18.1.3` 干净严格档（`-std=c++98` 与 `-std=c++14`，`-O2 -Wall -Wextra -Werror -pedantic-errors`）0 告警；探针 `noexcept_matrix` 43 checks（0 mismatch / 8 documented diff）、`propagate_cxx98` 22/22；集成最终全量 ctest **374/374**；新铁面门禁 15 项 0 FAIL；`check_test_includes`/`platform_guard`/`layer_guard`/`check_license_headers`/`check_contract_refs` PASS |

## 1. 审计口径与 P 级

- **P0**：C++14 无条件 `noexcept` 缺失/错误导致 `noexcept(expr)`、`is_nothrow_*`、契约「不抛」误判；`throw()` 体内存在可抛点/用户代码；可抛操作误标无条件规范；`throw()` 包络调用 terminate 风险。
- **P1/B**：C++98 语言不可精确表达（条件 `noexcept` 依赖 `noexcept(expr)`/`is_nothrow_*`）或载体/ABI 形态限制；给出 std 对照与省略理由，登记不伪造、不写会 terminate 的无条件 `throw()`。
- **P2**：测试缺口、文档/注释同步、跨模块移交。
- **声明书写口径（最终态）**：库内无条件不抛声明统一用 `CXX14_DETAIL_NOEXCEPT`（`include/cxx14/detail/platform/compiler/noexcept_spec.hpp`：C++11+/MSVC≥1900 → `noexcept`；纯 C++98 → `throw()`）。C++98 的 `throw()` 等价 C++14 `noexcept(true)`（体内抛出即 `std::terminate`）；C++98 不写规范 = 可抛任意异常。宏只统一直译拼写，不改变 C++98 函数类型与异常语义。
- 测试分层：C++14 对拍统一在 `tests/cxx14/move/`（`noexcept(expr)` 与 std / 标准字面对齐，标准未规定项直接断言并登记）；C++98 unit 用 `throw()` 包络 + 实机 `EXPECT_THROW` 验证传播，零 std oracle、零平台/编译器/配置宏、零能力分档。

## 2. 规范清单与对照（`include/cxx14/move/move.hpp`，1,329 行）

C++14 规范：`move(T&&)`、`forward` 两载、`move_if_noexcept(T&)` 为**无条件 `noexcept`**（`[forward]`）；`swap` 类/联合为 `noexcept(is_nothrow_move_constructible<T>::value && is_nothrow_move_assignable<T>::value)`、数组为 `noexcept(noexcept(swap(*a,*b)))`（`[utility.swap]`）；`exchange` **无** `noexcept`（`[utility.exchange]`）；`move_iterator` 无 `noexcept`（`[move.iterators]`）。GCC 6.4 对照：`move.h:76/87/101/121/135` 无条件；`:179-180/:184/:202-206` 条件；`utility:251-255` 无；`stl_iterator.h` 无。

| # | 家族 / 入口 | 位置（现行号） | C++14 / GCC 6.4 | 修复前 | 修复后（`CXX14_DETAIL_NOEXCEPT`） | 判定 |
|---|---|---|---|---|---|---|
| 1 | `move(T&)` ① 平凡 → `T` | `:726`（体 `:728`） | 无条件 `noexcept`（`move.h:101`） | 无（false） | true | P0→A |
| 2 | `move(T&)` ② 非平凡 → `tag<T>` | `:747` | 同上 | 无 | true | P0→A |
| 3 | `move(const tag<T>&)` ③ | `:756` | 扩展（GCC 源码转调形态） | 无 | true | 扩展，对齐不抛 |
| 4 | `move(const rvalue<T>&)` ④ | `:764` | 扩展 | 无 | true | 扩展，对齐不抛 |
| 5 | `move(T(&)[N])` ⑤ 四 cv 数组 | `:773/:776/:779/:782` | 无条件 `noexcept`（模板覆盖数组） | 无 | true | P0→A |
| 6 | `move(const T&)` ⑥ | `:796` | 扩展近似（std 返回 `const T&&`） | 无 | true | 扩展，对齐不抛 |
| 7 | `move(volatile T&)` ⑦ | `:812` | 扩展近似（std 返回 `volatile T&&`） | 无 | true | 扩展，对齐不抛 |
| 8 | `move(T&)` ⑧ 函数左值 | `:825` | 扩展近似（std 返回 `Fn&&`） | 无 | true | 扩展，对齐不抛 |
| 9 | `move_if_noexcept(T&)` | `:876` | 无条件 `noexcept`（`move.h:121`） | 无 | true | P0→A |
| 10 | `fwd` 三载（tag/rvalue/裸左值） | `:898/:904/:910` | 扩展（`forward` 的 tag/rvalue 形态） | 无 | true | 扩展，对齐不抛 |
| 11 | `forward` 三载 | `:916/:922/:928` | 无条件 `noexcept`（`move.h:76/87`） | 无 | true | P0→A |
| 12 | `swap(T&,T&)` 类/联合 | 声明 `:1185` | 条件 `noexcept`（`move.h:179-180`） | 无（false） | 无（false） | **B-1** |
| 13 | `swap(T(&)[N],T(&)[N])` 数组 | 声明 `:1196` | 条件 `noexcept`（`move.h:184/202-206`） | 无 | 无（false） | **B-1** |
| 14 | `exchange(T&, const T&)` | 声明 `:1212` | **无** `noexcept`（`utility:251-255`） | 无 | 无（false） | A（宿主漂移见 §4） |
| 15 | `exchange(T&, const tag<T>&)` | 声明 `:1311` | 扩展（`std::exchange` 无 tag 重载） | 无 | 无（false） | 扩展（不标，抛透传） |
| 16 | `tag(T&)` 值构造（含函数类型） | `:441` | 扩展（tag 仅取址；`move` 体内调用） | 无 | true | **P0 同源（X-1）** |
| 17 | `tag(const tag<_Up>&)` 转换构造 | `:459` | 扩展（派生→基/cv 转换，仅取址） | 无 | true | **P0 同源（X-1）** |
| 18 | `tag(tag_storage_tag, T*)` 存储构造（protected） | `:469` | 内部（rvalue 载体指向自身存储，存指针） | 无 | true | 配套 |
| 19 | `move_iterator`（iterator 只读） | `iterator.hpp:1214-1421` | 无 `noexcept` | 无 | 无 | A（只读） |
| 20 | `iter_swap`/`swap_ranges`（container 只读） | `detail/container/algorithm.hpp:240/:253` | 无 `noexcept` | 无 | 无 | A（只读） |
| 21 | `addressof`（platform 只读） | `detail/platform/support/addressof.hpp:36` | 无条件 `noexcept`（`move.h:135`） | 有 | 有 | A（只读） |
| 22 | `tag<void>` 惰性特化 | `:486-490` | 扩展占位 | 不可构造 | 不可构造、不加规范 | 不变 |

- 宏命中：`grep -c CXX14_DETAIL_NOEXCEPT include/cxx14/move/move.hpp` = **28 行** = **21 处声明**（`441,459,469,726,747,756,764,773,776,779,782,796,812,825,876,898,904,910,916,922,928`）+ 7 行注释（`33,440,453,468,480,844,895`）；字面 `throw()` 说明符 **0**；`throw;` 仅 `:515`、`:638`（`rvalue` 堆壳回收后重抛，非公开入口，不属本族）。
- `move` 的 11 个声明 = ①1 + ②1 + ③1 + ④1 + ⑤数组 4 + ⑥1 + ⑦1 + ⑧1；加 `move_if_noexcept` 1、`fwd` 3、`forward` 3、`tag` 载体构造 3 = **21 处**。`tag` 无数组/cv/函数独立构造（函数由 `tag_address_of` 特化走内置 `&`，cv/派生由转换构造覆盖）；`tag<void>` 私有默认构造不可构造、不加规范。`rvalue`/`move_traits`/`make_rvalue*` 等扩展面无新增规范，契约 #4–#8 边界不变。

## 3. P0 修复（先红后绿）

1. **现象**：修复前 `move.hpp` 公开面无 `noexcept`/`throw()` 说明符（0 处）→ `noexcept(cxx14::move(x))`、`noexcept(cxx14::move_if_noexcept(x))`、`noexcept(cxx14::forward<T>(...))` 均为 false，而 std 与 GCC 6.4 为 true；`noexcept(tag<T>(x))`、`is_nothrow_constructible<tag<T>, T&>` 亦 false；C++14 泛型代码按 `noexcept(expr)`/`is_nothrow_*` 选路时把本库 move 家族误判为可抛，落入拷贝/保守分支或编译期拒绝。
2. **根因**：1.1.4 头注释“noexcept/constexpr 不模拟”把**无条件 `noexcept`**与**条件 `noexcept`**合并省略；前者是函数体天然不抛、可直接声明的 A 面，后者才是 C++98 不可表达的 B 面。
3. **修法**：仅给 21 处**声明**补 `CXX14_DETAIL_NOEXCEPT`（C++14 档为真实 `noexcept`，C++98 档为 `throw()`），不改函数体、返回类型、重载集合、模板参数、可调用性；数组返回引用声明语法 `inline T (&move(T (&x)[N]) CXX14_DETAIL_NOEXCEPT)[N]` 两档编译通过；同步头注释与 `move_if_noexcept`/`fwd`/`forward`/`tag`/`tag<void>` 注释。未改 `rvalue`、`move_traits`（默认 `nothrow_move` 逻辑）、`make_rvalue*`、`swap`（B-1）、`exchange`（无规范）、`tag<void>`。
4. **`throw()` 安全性（为何不把合法异常引向 terminate）**：21 处函数体逐项核对均只做取址/返回引用/编译期分派/指针复制——`move` ① 返回 `x`；②/④/`fwd`/`forward` 调 `tag<T>(...)`（值/转换/存储构造只做 `tag_address_of` 取址，函数类型走内置 `&`，无分配/无用户代码）；③ 返回 `tag<T>` 副本（单指针隐式拷贝不抛）；⑤ 数组返回引用 no-op；⑥⑦⑧ 返回 const/volatile/函数引用；`move_if_noexcept` 分派读编译期 `move_traits<T>::nothrow_move` 并返回 `tag<T>(x)` 或 `const T&`。`addressof` 已为 `CXX14_DETAIL_NOEXCEPT`（platform `:36`）。C++98 侧由 `run_unconditional_family() throw()`（18 处入口）与 `run_tag_carrier_family() throw()`（3 处 tag 构造）包络实证：若任一抛出即 terminate，实测 PASS。
5. **先红后绿**：修复前下列对拍为红（`false` vs `true`）：`noexcept(move)` 17 项、`noexcept(move_if_noexcept)` 5 项、`noexcept(forward)` 3 项、`fwd`/`forward` 显式 5 项、`tag` 值/转换构造 5 项、X-1 组合式 2 项（`noexcept(CF(cxx14::move(f)))`、`noexcept(f = cxx14::move(f2))`）；修复后全绿，且 `noexcept_matrix` 0 mismatch（8 项 documented diff 均为 B-1/`exchange` 登记项）。负向 12 项复跑全 PASS（`throw()` 不参与 C++98 重载决议/SFINAE，不改变可用性；`tag` 构造仍 explicit：`is_convertible<Tagged&, tag<Tagged>>==0`、`is_constructible==1`）。
6. **X-1 同源（tag 载体构造）**：`functional` 报告 X-1 联调显示 `noexcept(CF(cxx14::move(f)))` 两式根因是 `move(T&)` 缺规范（18 处修复即令两式转 true）；但 `noexcept(cxx14::tag<CF>(f))`、`noexcept(tag<Base>(tag<Derived>(d)))`、`is_nothrow_constructible<tag<CF>, CF&>` 仍 false——`tag` 构造在 `move` 的 `throw()` 函数体内被调用且契约“tag 构造不抛”，故 3 处 `tag` 构造按 P0 同源补齐。组合树（move + functional `610eb51f4`）X-1 式 1/1/1、`is_nothrow_constructible<CF, tag<CF>>` 1/1 与 std 一致；`tag<void>` 仍不可构造、不加。

## 4. P1/B 登记与参考边界

### B-1：`swap` 类/联合与数组的条件 `noexcept` 省略

- C++14：类/联合 `swap` 为 `noexcept(is_nothrow_move_constructible<T>::value && is_nothrow_move_assignable<T>::value)`；数组为 `noexcept(noexcept(swap(*a,*b)))`；GCC 6.4 `move.h:179-180`、`:184/:202-206` 一致。
- cxx14 现状：两重载（声明 `:1185`、`:1196`）不写异常规范 → `noexcept(cxx14::swap(...))` 恒 false；函数体内有可抛点（拷贝回退、`T` 的拷贝/赋值/自定义 swap），异常按契约透传、不 terminate。
- 省略理由：C++98 无 `noexcept(expr)` 与 `is_nothrow_move_*`；`move_traits<T>::nothrow_move` 是逐类人工申报，不能对任意 `T`（数组递归、ADL `swap`、成员 `swap` 优先级）等价推导条件；写无条件 `throw()` 会让抛异常类型的 `swap` 直接 terminate（违反红线）；不写动态 `throw(T…)`。
- 实测（`noexcept(cxx14::swap)` vs `std` 语义）：`NothrowCopy` 类、`NothrowCopy` 数组、`NothrowTagged` 类、`int[3]` 数组 → cxx14 false / std true（4 项 documented diff）；`ThrowingCopy` 类/数组、`Tagged`（tag 移动可抛）→ 双方 false（一致）。
- 风险：保守为 false 方向安全；依赖 `noexcept(swap)` 的泛型分支退到拷贝/移动，不改变 swap 可用性与异常传播；`swap` 标量/指针无重载为既有 C 类 #27（负向 `neg_swap_scalar_rejected` 固化）。

### B-2：`function` 载体无真实 `T&&` 移构（functional 登记，非 move 修复面）

- 组合探针：`is_nothrow_move_constructible<CF>`/`is_nothrow_move_assignable<CF>`/`is_nothrow_constructible<CF, CF&&>` 对 `CF=cxx14::function` 恒 0，`std::function` 为 1；根因是 C++98 无右值引用，`CF&&` 在 C++14 档绑定 `const CF&` 拷贝构造（非 noexcept），`function` 只提供 `tag` 载体构造（1.1.4 契约 #20/#22）。X-1 修复后 `is_nothrow_constructible<CF, tag<CF>>` 与 `noexcept(CF(cxx14::move(f)))` 均为 1。B-2 归 functional 载体形态，move 不新增 B。

### 参考边界：`exchange` 无 `noexcept`（A；宿主漂移已登记）

- C++14 `[utility.exchange]` 与 GCC 6.4 `utility:251-255` 的 `exchange` 均无 `noexcept`（`__exchange` 亦无）；cxx14 两入口（`:1212`、`:1311`）均无规范 → A（与 C++14/GCC 6.4 一致）。
- 宿主漂移：libstdc++ 13.3 `/usr/include/c++/13/utility:97-100` 在 C++14 模式为 `std::exchange` 追加条件 `noexcept(...)`；实测对 `int`、`NothrowCopy`、`NothrowTagged` std 为 true。**口径**：以 C++14 标准 + GCC 6.4 为准，cxx14 保持无规范（false），不跟随宿主；C++14 对拍不与宿主 `std::exchange` 做 `noexcept` 比较，测试直接断言 cxx14 false（探针中 4 项 documented diff = 宿主漂移 3 + `tag`-as-`U` 1）。
- 既有 C 类未变：`swap` 标量/指针（#27）、`exchange` 无 tag std 对应等；本轮无新增 C。

## 5. P2 与测试体系（最终态）

- **P2-1 C++14 对拍（`tests/cxx14/move/`，3 TU / 10 TEST / 701 行）**：
  - `move_cxx14_noexcept_test.cpp`（450 行、**7 TEST**）：`MoveUnconditionalNoexcept`（`move` 17 项、`move_if_noexcept` 5 项、`forward` 3 项与 std 对拍）、`MoveIfNoexceptUnconditionalNoexcept`、`ForwardUnconditionalNoexcept`、`SwapConditionalNoexceptOmitted`（7 组实参直接断言 cxx14 false，登记 B-1）、`ExchangeNoNoexceptPerCxx14`（两入口直接断言 false，不宿主对拍）、`ThrowingOperationsPropagate`（swap 拷贝回退、exchange 拷贝/tag 入口抛传播）、`TagCarrierConstructorsNoexcept`（tag 值/转换构造 5 项、`tag<void>` 不可构造、载体链 5 项、tag 特征 4 项、B-2 载体特征）。
  - `move_cxx14_a_review_test.cpp`（194 行、**2 TEST**）：a_review 严格模板/调用链路复核（`TrivialMoveCopiesAndSourceUnchanged`、`ArrayAndClassSwapMatchStdSwap`）。
  - `move_cxx14_std_swap_test.cpp`（57 行、**1 TEST**，R12）：`using std::swap;` 对本库 `unique_ptr`/`vector` 的 ADL 交换与 `std::swap`/`std::vector`/`std::unique_ptr` 对拍（`UsingStdSwapAdlOnCxx14Lvalues`）。
  - 纯 C++14，零平台/编译器/配置宏、零分档、无 `#if`（include guard 除外）、无跳过/放宽；自检用 C++14 纯语言设施。
- **P2-2 C++98 异常传播单测（`tests/unit/move/exception_propagation_test.cpp`，397 行、5 TEST）**：`throw()` 包络 18 处入口与 3 处 tag 构造；`SwapPropagatesExceptions`、`ExchangePropagatesExceptions`（含 tag 入口）、`MoveIfNoexceptDefersCopyToConsumer`、`UnconditionalEntriesDoNotThrow`、`TagCarrierConstructorsDoNotThrow`；纯 C++98，无 std oracle。
- **P2-3 宿主漂移基线**：见 §4 `exchange`；测试断言 cxx14 false；`tag`-as-`U` 为同一 P2 口径。
- **P2-4 扩展面说明**：`tag` 载体构造 3 处已补规范；`tag<void>` 不加；`rvalue`/`move_traits`/`make_rvalue*` 无 std 对应未加；`rvalue` 的 `throw;`（`:515/:638`）仅堆壳回收后重抛、行为未变；`tag` 构造/赋值契约“不抛”现与声明一致，用户自定义 tag 构造若实际抛出属契约违约。
- **测试计数**：unit/move `12 TEST TU + 1 辅助 TU / 113 TEST / 3,897 行`（另有 support 头 208 行；其中 `exception_propagation_test.cpp` 397 行 5 TEST；其余 11 TEST TU + 1 辅助 TU 108 TEST）；cxx14/move 3 TU/10 TEST/701 行；regression/move 无；negative/move 12 项；模块共 15 目标/123 TEST。
- `tests/unit/move/special_members_test.cpp` 在集成轮小修（自赋值别名直接断言，无断言删减/行为变化）；move 模块测试侧零平台/编译器/配置宏引用、零分档，无 `#if`（include guard 除外）、无跳过/放宽。

## 6. 跨模块发现

1. algorithm X-1（`move` 缺无条件 `noexcept`）/ X-2（`move_if_noexcept` 缺）：本模块已修（18 处），探针两项转 true==true，**关闭**。
2. algorithm X-3（`swap` 条件 `noexcept`）：落为 **B-1**；X-4（`swap` 标量/指针无重载）：既有 C 类 #27，非本轮。
3. functional X-1（`tag` 构造 + move 载体链缺规范）：已修（18+3 处），组合探针与 std 一致，**关闭**（functional `610eb51f4` 修其 `function(tag)` 构造）。
4. functional B-2（`is_nothrow_move_*<CF>`）：载体形态边界，归 functional，非 move 修复面。
5. iterator/container/platform/algorithm 只读核对：`move_iterator`、`iter_swap`/`swap_ranges`、`move`/`move_backward` 均无规范（与 C++14 一致）；`addressof` 有 `CXX14_DETAIL_NOEXCEPT`（原 `throw()`）一致；未改共享文件。

## 7. 验证与证据

- 编译器/环境：`Ubuntu 24.04.5 LTS` aarch64，`g++ 13.3.0`、`clang++ 18.1.3`。
- 声明层：`move.hpp` `CXX14_DETAIL_NOEXCEPT` 28 行（21 声明 + 7 注释）、字面 `throw()` 0、`throw;` 2 处（`:515/:638`）；`detail/platform/compiler/noexcept_spec.hpp` 统一映射；其它模块只读头无本轮改动。
- 行为对拍：`noexcept_matrix` 43 checks → **0 mismatch / 8 documented diff**（B-1 `swap` 4 + `exchange` 宿主漂移/tag-as-U 4）；`propagate_cxx98` **22/22**（包络 1 + move 语义 3 + swap 8 + exchange 8 + move_if_noexcept 回退 2）；X-1 组合探针三式 1/1/1 与 std 一致。
- 单测：unit/move 113/113（含新增 5 TEST）；cxx14/move 10/10；move 模块 16/16；负向 `--filter move` 28 项 0 FAIL（`move/` 12 PASS）；4 组合严格档编译零告警。
- 集成最终：`g++ 13.3.0` 与 `clang++ 18.1.3` 干净严格档全量 ctest **374/374**；门禁 15 项 0 FAIL、`check_test_includes`/`platform_guard`/`layer_guard`/`check_license_headers`/`check_contract_refs` PASS。
- 变更文件：`include/cxx14/move/move.hpp`（21 处 `CXX14_DETAIL_NOEXCEPT` + 注释，现行号见 §2）；`tests/cxx14/move/move_cxx14_noexcept_test.cpp`（新 450 行 7 TEST）；`tests/unit/move/exception_propagation_test.cpp`（新 397 行 5 TEST）；`tests/cxx14/move/move_cxx14_a_review_test.cpp`（194 行 2 TEST，G6 复验/整改）；`tests/cxx14/move/move_cxx14_std_swap_test.cpp`（57 行 1 TEST，R12）。未改其它模块头、契约、负向与测试基建。

## 8. 风险与遗留

- **B-1**：`swap` 条件 `noexcept` 省略（保守 false）；仅影响依赖 `noexcept(swap)` 的泛型分支，不影响可用性与传播；未来若 C++14 档引入条件规范/traits 再评估升级。
- **B-2**（functional）：`function` 载体 `CF&&` 走拷贝构造，`is_nothrow_move_*<CF>` 恒 0；非 move 缺陷，登记保留。
- **宿主漂移**：`std::exchange` 在 libstdc++ 13 下多出条件 `noexcept`，不与 std 直接对拍；cxx14 保持无规范。`is_nothrow_*` 精确性依赖 type_traits 模块 1.1.5 P0 表达式探针档。
- **跨模块汇总**：algorithm §6 X-1/X-2 关闭、X-3=B-1；functional X-1 关闭、B-2 保留；本模块无未决 P0/P1。

## 9. 整改历史（已废止）

- 1.1.5 早期报告中的「worktree `cxx14-115-worktrees/move` / 基线 `84acc17ae`」「`throw()` 单一口径（21 处 `throw()`）」「手工 `-DCXX14_TEST_STD_LEVEL=__cplusplus` 旗标」「旧探针/构建目录」「五机汇总轮补充（2026-12-19）」「铁面测试整改（G6）」「旧计数（441 行/401 行/72 EXPECT/25 EXPECT/14 目标）」等过程记录均已废止，不作为结论依据；旧历史段落已移除。
- 最终口径以正文为准：21 处无条件声明统一 `CXX14_DETAIL_NOEXCEPT`（C++98 `throw()` / C++11+/MSVC `noexcept`）；C++14 对拍统一 `tests/cxx14/move/`（3 TU/10 TEST/701 行）；C++98 单测保留 12 TEST TU + 1 辅助 TU/113 TEST 基础/传播断言；`swap` 条件 noexcept 省略登记 B-1、`exchange` 按 C++14/GCC 6.4 无规范、`functional` 载体 B-2 保留；测试侧零能力/平台/配置宏、零 `#if`（include guard 除外）、零跳过/放宽；旧 `-D` 旗标与旧能力档模拟不再使用。
