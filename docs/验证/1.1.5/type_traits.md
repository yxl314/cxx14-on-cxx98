# 1.1.5 属性修复验证 · type_traits（异常规范 / noexcept / throw() / is_nothrow_*）

> 版本轮次：**1.1.5 / noexcept / throw() / 动态异常规范 / is_nothrow_* 一致性**
> worktree：`/home/honor/桌面/tmp/cxx14-115-worktrees/type_traits`（分支 `ver115/type_traits`，基线 `84acc17ae`）
> 模块：`include/cxx14/type_traits/**`、`detail/type_traits/**`、`detail/platform/compiler/{type_traits_language.hpp,type_traits_probe.hpp,traits.hpp}`、`tests/unit/type_traits/**`、`tests/cxx14/type_traits/**`
> 审计口径：`docs/1.1.5计划书.md` + `接口属性审查范围.md` + C++14 标准 [meta.unary.prop] / [meta.rel] / [except.spec] + GCC 6.4 `libstdc++`（`third_party/gcc-6.4/include/c++/6/type_traits` 与 `bits/`）实现
> 探针目录（不随库提交）：`/home/honor/桌面/tmp/cxx14-115-probes/type_traits/`（`probe_cxx14.cpp`、`probe_fb98.cpp`、`tt_types115.hpp`）
> 构建目录：`/home/honor/桌面/tmp/cxx14-115-builds/type_traits`（Ninja `-j2`，串行）
> 本机环境：`g++ 13.3.0`、`clang++ 18.1.3`（**本机无真实老编译器**，本轮不 ssh；GCC 5–9 / GCC 10–12 档以同一头 + 平台能力宏模拟（`-D__has_builtin(x)=0` + `CXX14_TT_*` 宏集）核对；真实老编译器实测留待三机/九机验证轮）

## 1. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0（库）** | **1（已修复）** | **GCC 5–12 C++11+ 档的 `is_nothrow_*` 家族缺少精确判定**：GCC 5–9（CLASSIC 回退档：有 `__is_constructible`/`__is_assignable`，无 `__is_nothrow_constructible`/`__is_nothrow_assignable`）与 GCC 10–12（CONSTRUCTIBLE/ASSIGNABLE=1、IS_CONVERTIBLE=0 的中间档）都没有 nothrow 内建，旧实现只用经典 `__has_nothrow_constructor/copy/assign` 近似，且 `is_nothrow_assignable<T,U>` 在无 `__is_nothrow_assignable` 时**恒假**：`is_nothrow_constructible<T,A1>` 对 explicit/move-only/`T&&`/多参等成片假阴性、`is_nothrow_assignable<T&,T>`/move 赋值/`is_nothrow_copy_assignable`/`is_nothrow_move_assignable` 成片假阴性（模拟矩阵 base→fixed：**168 → 9**（GCC5–9）、**168 → 0**（GCC10–12））。1.1.5 新增 `CXX14_TT_NOTHROW_EXPR_PROBE` 档：在安全表达式 SFINAE + `noexcept` 可用的 C++11+ 模式（GCC 5–12）用 `noexcept(T(declval<Args>()...))` / `noexcept(declval<T>() = declval<U>())` 精确判定（口径同 GCC 6.4 libstdc++）；公开 trait 仍与 `is_constructible`/`is_assignable` 取交；内建档（Clang/MSVC/GCC 13+）与 C++98/CLASSIC 旧近似档不受影响（0 回归） |
| **P0（测试）** | 0 | 新增测试在 C++98（g++/clang 严格档）与 C++14（g++/clang 严格档 + GCC5–9/GCC10–12 模拟档）全部通过；未修改/弱化既有断言 |
| P1 / B（登记，不改） | 4 类 | 见 §5：B-1 C++98/CLASSIC 档 `is_nothrow_destructible` 以 `__has_trivial_destructor` 近似（非平凡 `throw()` 析构判假）；B-2 GCC 5–9 多实参 `is_constructible` 假阴性连带 `is_nothrow_constructible` 2–8 元 9 项差异；B-3 GCC 4.4–4.9 无表达式 SFINAE 仍走旧近似；B-4 C++98 模式 `is_nothrow_assignable` 恒假（1.1.4 已登记，本轮不扩 C++98 表达式探针） |
| P2 | 1 | 平台层无新增能力宏需求：`CXX14_TT_NOTHROW_EXPR_PROBE` 复用既有 `CXX14_TT_EXPR_SFINAE_SAFE && CXX14_TT_CXX11`（业务头只消费平台归一化宏，未改 `detail/platform` 文件，未引入原始平台宏）；`type_traits_probe.hpp` 的旧注释（`CXX14_TT_CONSTRUCT_EXPR_SFINAE` 描述）仍属 P2 历史项 |

源码改动：`include/cxx14/type_traits/type_traits.hpp`（+205/−9；main 注释 + 表达式探针档 + 分派 + 公开注释）。测试：新增 `tests/unit/type_traits/nothrow_exception_spec_test.cpp`（215 行 / 6 TEST / 21 断言）、`tests/cxx14/type_traits/type_traits_cxx14_a5_nothrow_expr_test.cpp`（354 行 / 1 TEST / 69 项 std 对拍）；报告：本文件。

**has_nothrow_\* 核对**：公开头无 `has_nothrow_*` trait（C++14 标准亦无；`has_nothrow_*` 是 TR1/部分旧库私有/试验性名称，C++11 起统一为 `is_nothrow_*`，GCC 6.4 `type_traits` 中仅余 `__has_nothrow_*` 内建与 `__bool_constant<__has_nothrow_*>` 旧 helper，标准库公开接口为 `std::is_nothrow_*`）；本库按标准不新增 `has_nothrow_*`，仅保留 detail 中 `__has_nothrow_*` 回退消费。

## 2. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/type_traits/type_traits.hpp` | 修改（+205/−9） | `CXX14_TT_NOTHROW_EXPR_PROBE` 能力宏（0/1 归一化，第 84–86 行附近）；`nothrow_ctor_expr_probe` / `nothrow_assign_expr_probe` 表达式探针（约 3619–3749 行）；0 元/1 元/多参构造、赋值、copy/move 各档分派接线（约 3750–4035、4298、4733–4830 行）；`is_nothrow_constructible`/`is_nothrow_assignable`/`is_nothrow_default_constructible`/`is_nothrow_copy_constructible`/`is_nothrow_move_constructible`/`is_nothrow_copy_assignable`/`is_nothrow_move_assignable` 公开注释同步（约 5160–5330 行） |
| `tests/unit/type_traits/nothrow_exception_spec_test.cpp` | 新增（215 行，6 TEST，纯 C++98，GLOB 自动注册） | 跨档规格锁定：`throw()` / `throw(int)` 动态异常规范对 `is_nothrow_default_constructible`/`is_nothrow_copy_constructible`/`is_nothrow_constructible`/`is_nothrow_assignable`/`is_nothrow_copy_assignable`/`is_nothrow_destructible` 的传播；`throw()` 正值、`throw(int)` 负值；`is_nothrow_*` ⇒ 对应 `is_*` 可用性蕴含；CLASSIC 近似档不锁不可靠的正值（改锁关系断言） |
| `tests/cxx14/type_traits/type_traits_cxx14_a5_nothrow_expr_test.cpp` | 新增（354 行，1 TEST / 69 项对拍） | C++14 标准模式 `cxx14` vs `std` 全矩阵（能力门控 `A4_NOTHROW_EXACT`/`A4_MOVE_EXACT`/`CXX14_TT_NOTHROW_EXPR_PROBE`；覆盖 0/1 元、显式、`noexcept(false)`、move-only、拷贝、赋值、成员指针、数组、引用、`void`/函数、抽象类、私有拷贝、聚合、枚举、`=delete` 析构/成员、`is_nothrow_assignable` 成员指针/多参形态）；遵循 `tests/cxx14/README.md` 只经公开聚合头、无 `main`、无标准分支 `#if` |
| `docs/验证/1.1.5/type_traits.md` | 新增 | 本报告 |

未改动：`detail/platform/compiler/*`、`tests/CMakeLists.txt`、`tests/cxx14/README.md`、`detail/type_traits/**`、版本/伞头/CHANGELOG/根文档（GLOB 自动收录新测试，配置输出确认单元 TU 256→257、C++14 TU 13→14）。

## 3. P0 修复清单

### 3.1 P0-1：GCC 5–12 C++11+ 档 `is_nothrow_*` 表达式探针档缺失

**现象（base `84acc17ae`，GCC 5–9 / 10–12 能力档模拟 `probe_cxx14.cpp`，535 项 cxx14 vs std）**

| 档 | base 差异 | fixed 差异 | 剩余构成 |
|---|---|---|---|
| GCC 5–9（CLASSIC 回退档，`__has_builtin=0`） | **168** | **9** | 仅 2–8 元 `is_nothrow_constructible<MultiCtor/Multi2, ...>`（B-2 连带） |
| GCC 10–12（CONSTRUCTIBLE=1, ASSIGNABLE=1, IS_CONVERTIBLE=0） | **168** | **0** | — |
| GCC 13+ / Clang 18（内建档） | 0 | 0 | — |

base 的 168 项失配全部为假阴性，按 trait 分布：`is_nothrow_assignable` 59、`is_nothrow_constructible` 51（含 1 元 `T&&`/explicit/move-only 及多参）、`is_nothrow_move_constructible` 28、`is_nothrow_move_assignable` 28、`is_nothrow_copy_constructible` 1、`is_nothrow_default_constructible` 1。

**根因**：GCC 5–12 的 C++11+ 模式不提供 `__is_nothrow_constructible`/`__is_nothrow_assignable` 内建（GCC 13 起才按 `CXX14_TT_NOTHROW_*` 提供；Clang/MSVC 早期即有），平台层 `CXX14_TT_NOTHROW_CONSTRUCTIBLE`/`CXX14_TT_NOTHROW_ASSIGNABLE` 为 0。旧实现：
- 1 元 `nothrow_construct1_approx` 仅认拷贝形态 `A1 == const T& / T&`，其他（`T&&`、explicit、多参）判假；
- 2–8 元 `nothrow_construct_impl_2..8` 恒假；
- `nothrow_assign_impl` 恒假 → `is_nothrow_assignable` 恒假、移动/拷贝赋值连带假阴性；
- 0 元 `is_nothrow_default_constructible` 依赖 `__has_nothrow_constructor`（近似，explicit/默认成员等可失配）。

**修复（最小、跨平台、无新平台宏）**：
1. 能力宏 `CXX14_TT_NOTHROW_EXPR_PROBE`（`type_traits.hpp` 约 64–86 行）：`CXX14_TT_EXPR_SFINAE_SAFE && CXX14_TT_CXX11`，恒定义为 0/1。该档精确对应 GCC 5–12：`EXPR_SFINAE_SAFE` 在 `CONSTRUCT_EXPR_SFINAE` 或（CLASSIC && CONSTRUCTIBLE && !IS_CONVERTIBLE）下为 1；GCC 5–9 平台层 `CONSTRUCTIBLE=0`，probe 头据 `!CONSTRUCTIBLE && __GNUC__>=5` 自动打开 `CXX14_TT_CONSTRUCT_EXPR_SFINAE`（真实 GCC5+ 与本模拟皆然）→ 1；GCC 10–12 平台层 `CONSTRUCTIBLE=1`、`IS_CONVERTIBLE` 未定义，由第二支 → 1；GCC 13+/Clang 有 `IS_CONVERTIBLE` 或内建 `NOTHROW_*`（不依赖此档）；`CXX14_TT_CXX11` 排除 C++98/CLASSIC 旧档。
2. 表达式探针（约 3619–3749 行）：
   * `nothrow_declval<T>` / `nothrow_declval()`：`declval` 在 C++11 下本就可用，此处仅以 `detail` 别名封装；
   * 构造：`noexcept(T())`（0 元）、`noexcept(static_cast<T>(declval<A1>()))`（1 元，涵盖 explicit 与 `T&&`）、`noexcept(T(declval<A1>(), ..., declval<AN>()))`（2–8 元）；
   * 赋值：`noexcept(declval<T>() = declval<U>())`；
   * 用函数模板尾置返回类型 SFINAE 包装：不可构造/不可赋值/私有/删除/抽象/`void`/数组/函数等形态折叠为 `false_type`，不产生硬错误（与 1.1.4 既有表达式探针同门槛）；数组特化 `T[N]` 递归元素探针、`T[]` 判假。
3. 分派接线：`nothrow_default_ctor_impl`、`nothrow_copy_ctor_impl<T,true>`、`nothrow_copy_assign_impl<T,true>`、`nothrow_construct1_approx`、`nothrow_construct_impl_0..8`、`nothrow_assign_impl` 在 `CXX14_TT_NOTHROW_EXPR_PROBE` 档改走表达式探针，其余档（内建/MSVC/CLASSIC/C++98/4.4–4.9）逐字保持原分支。
4. 公开 trait 仍取交：`is_nothrow_constructible<T, Args...> = is_constructible<...> && nothrow_construct_impl_N`、`is_nothrow_assignable<T,U> = is_assignable<T,U> && nothrow_assign_impl`、`is_nothrow_copy/move_*` 与对应 `is_copy/move_*` 取交，维持「不抛 ⇒ 可用」契约与既有 1.1.3 防假阳性语义（GCC5–9 的 `is_constructible` 对多参保守假 → nothrow 仍保守假，不引入假阳性）。

**口径依据（GCC 6.4 libstdc++ `type_traits`）**：`__is_nothrow_constructible`/`__is_nothrow_assignable` 内建不可用时的标准要求是 `is_nothrow_constructible<T,Args...>` = `is_constructible` 且 `noexcept(T(declval<Args>()...))`（[meta.unary.prop]），`is_nothrow_assignable<T,U>` = `is_assignable` 且 `noexcept(declval<T>() = declval<U>())`（[meta.rel]）；GCC 6.4 的 `std::is_nothrow_constructible`/`is_nothrow_assignable` 直接依赖编译器内建 `__is_nothrow_constructible`/`__is_nothrow_assignable`（`bits/cpp_type_traits.h`），编译器未提供时该版标准库即退化为近似；本库表达式探针档给出与标准/内建一致的精确语义，并已与 libstdc++ GCC 13（内建）对拍 0 差异。

## 4. 审计范围与方法

- **实现逐项核对**（`type_traits.hpp` 约 3611–5330 行 + `type_traits_probe.hpp`）：
  * `is_nothrow_default_constructible`（5240 行附近）= `is_default_constructible && is_nothrow_constructible<T>`；0 元 `nothrow_construct_impl_0`：内建 `__is_nothrow_constructible(T)` → 探针档 `nothrow_ctor_expr_probe<T>` → CLASSIC `__has_nothrow_constructor(T)`；
  * `is_nothrow_copy_constructible`（5251）= `is_copy_constructible && nothrow_copy_ctor_impl<T>`；`copy_arg<T>` 为 `const T&`（类/数组等退化规则同 1.1.4）；`nothrow_copy_ctor_impl<T,true>`：内建 `__is_nothrow_constructible(T,const T&)` → 探针档 `nothrow_ctor_expr_probe<T, copy_arg<T>::type>` → CLASSIC `__has_nothrow_copy(T)`；
  * `is_nothrow_move_constructible`（5266）= `is_move_constructible && nothrow_move_ctor_impl<T>`（C++98/无右值档退化为 `is_nothrow_copy_constructible`）；探针档 `nothrow_ctor_expr_probe<T, T&&>`（`T&` 补 `remove_reference` 后的形态见实现）；
  * `is_nothrow_constructible<T,A1..A8>`（5183 起 9 个偏特化）= `is_constructible<T,A...> && nothrow_construct_impl_N<T,A...>`；
  * `is_nothrow_assignable<T,U>`（5286）= `is_assignable<T,U> && nothrow_assign_impl<T,U>`；探针档 `nothrow_assign_expr_probe<T,U>`（4161 行附近接线）；
  * `is_nothrow_copy_assignable`（5297）= `is_copy_assignable && nothrow_copy_assign_impl<T,true>`；探针档 `nothrow_assign_expr_probe<lref_arg<T>::type, copy_arg<T>::type>`；
  * `is_nothrow_move_assignable`（5310）= `is_move_assignable && nothrow_move_assign_impl<T>`；无右值档退化为 `is_nothrow_copy_assignable`；
  * `is_nothrow_destructible`（5324）= `nothrow_dtor_impl`（内建 `__is_nothrow_destructible` → C++11 表达式探针 `noexcept(declval<T&>().~T())` 安全档 → CLASSIC `__has_trivial_destructor` 近似 → 非类/非 void 保守）；本轮未改其行为，探针对拍 0 失配（GCC13/Clang18 内建或 C++11 表达式档）；
  * 分档核对：Clang 3+（`__has_builtin` 探测；旧 clang 3.8 五项为 0 走回退）/GCC 10+（`__has_builtin` 精确探测；GCC 10–12 无 `__is_nothrow_*` → 1.1.5 探针档；GCC 13+ 内建）；GCC 5–9（CLASSIC + 1.1.4 表达式探针能力，无 nothrow 内建 → 1.1.5 探针档）；GCC 4.4–4.9（CLASSIC 无表达式 SFINAE → 旧近似）；MSVC 19.x（`CXX14_COMPILER_MSVC` 全量内建 `NOTHROW_CONSTRUCTIBLE=1`/`NOTHROW_ASSIGNABLE=1`，不进新档）；`__underlying_type` clang 3.8 逻辑未触碰（`type_traits_probe.hpp` 零改动）。
- **C++14 标准模式对拍**（`g++ -std=c++14` / `clang++ -std=c++14`，535 项探针 + 69 项 gtest 断言）：
  * `probe_cxx14.cpp` **535 项**：35 个类型（`Empty/Pod/UserRet/NxDefault/ThrDefault/NxCopy/ThrCopy/NxAssign/ThrAssign/NoDef/NoCopy/PrivDef/PrivDtor/Abstract/NxPoly/ThrPoly/NxBase/NxDerived/ThrBase/ThrDerived/NxMember/ThrMember/NxMover/ThrMover/Multi2/Multi2Thr/ArrHolder/U/E/DeleDtor + int/CInt/VInt/IntPtr` + 引用/数组/`void`/函数/成员指针专项）各跑 14 项 nothrow/construct/assign 对拍，另加 0–8 元构造、成员指针赋值、赋值形态等；覆盖无抛/可抛构造、显式/隐式、多参、数组/引用/函数/`void`/成员指针、cv、抽象类、`=delete`、聚合、枚举、`noexcept(false)`、`throw()`/`throw(int)`。
  * `tests/cxx14/type_traits/type_traits_cxx14_a5_nothrow_expr_test.cpp` **69 项**（与本模块 C++14 测试套件同风格的 gtest 静态断言，库内常驻回归）。
  * 档位模拟对拍：GCC 5–9 宏集（CLASSIC、无 CONSTRUCTIBLE/ASSIGNABLE、`__has_builtin(x)=0`）与 GCC 10–12 宏集（+CONSTRUCTIBLE/ASSIGNABLE）下重编 `probe_cxx14.cpp` 与 C++14 gtest 对拍。
- **C++98 档核对**（`probe_fb98.cpp`，24 项，`__has_nothrow_*` 经典近似 FP/假阴性检查，C++14 std 作 oracle）：
  * g++ C++98：base 与 fixed 均为 1 项差异（`is_nothrow_destructible<NxDtorMember>`：cxx14=0 / std=1，因 NxDtorMember 含非平凡但 `throw()` 析构，CLASSIC 用 `__has_trivial_destructor` 近似判假，B-1 既有档位边界）；
  * 其余 23 项（默认/拷贝/赋值 `throw()` vs `throw(int)` 基类/成员/虚基/数组传播、`__has_nothrow_*` 无假阳性）base/fixed 一致且与 C++14 std 一致；
  * Clang C++98：`probe_fb98` 及新单测在 clang++ 18 `-std=c++98` 下通过；旧 clang（3.4/3.8）行为按宏分档逻辑与 1.1.4 实测结论不变（本机无旧 clang）。
- **旧编译器档边界**：GCC 4.4.7/4.8.5 无表达式 SFINAE/无 `__is_constructible`（CLASSIC + 旧近似），本轮新逻辑全在 `CXX14_TT_NOTHROW_EXPR_PROBE` 门内（4.4–4.9 该宏=0）→ 保持 1.1.4 已实测行为（旧近似，B-3）；GCC 5.4/7.5/9.5 为探针档（模拟 168→9）；GCC 11.5 为探针档（模拟 168→0）；Clang 3.4/3.8/MSVC 走既有内建/回退路径不变。
- **既有相关测试回归**（`/home/honor/桌面/tmp/cxx14-115-builds/type_traits`）：`construct_test` 11/11、`assign_destruct_test` 14/14、`a3_destructible_test` 4/4、`a4_move_test` 3/3、`infra_test` 2/2 全部 PASS。

## 5. 残余 B 类边界（登记，不伪造/不硬错误化）

| # | 形态 | 修复后表现 | 依据/处置 |
|---|---|---|---|
| B-1 | C++98/CLASSIC 档 `is_nothrow_destructible` 用 `__has_trivial_destructor` 近似 | 非平凡但 `throw()` 析构的成员类（`NxDtorMember`）判 0（std/内建档为 1；`probe_fb98` 唯一 1 项差异）；可抛析构成员类（`ThrDtorMember`）判 0 与 std 一致 | C++98 无 `noexcept` 表达式探针、无 `__is_nothrow_destructible`；`__has_trivial_destructor` 只看平凡性无法识别 `throw()` 析构，1.1.4 已登记保守边界，本轮未改（无假阳性） |
| B-2 | GCC 5–9 多实参 `is_nothrow_constructible` 保守假阴性 | 模拟矩阵剩 9 项：`MultiCtor` 2–8 元全假（8 项）+ `Multi2` 2 元（1 项）等；GCC 10–12 起为 0 | 根因是 GCC 5–9 的 `is_constructible` 2–8 元无内建恒假（1.1.3 已登记 B）；公开 `is_nothrow_constructible` 取交 `is_constructible`，因此连带保守假（不伪造假阳性）。GCC 5–9 若要精确需同时扩 `is_constructible` 多参探针（超出本轮 nothrow 主题，留待后续） |
| B-3 | GCC 4.4–4.9 非表达式档 nothrow/构造近似 | 与 base 完全一致（无内建、无表达式 SFINAE；只认拷贝形态 1 元等），旧近似行为未变差 | 语言/前端能力边界（1.1.3/1.1.4 登记），本机无法实测，仅按宏分档确认不进新档 |
| B-4 | C++98 模式 `is_nothrow_assignable` 恒假、`is_nothrow_constructible<T,A>` 非拷贝形态假阴性 | 与 base 一致（`CXX14_TT_NOTHROW_EXPR_PROBE=0`）；旧档条件表达式探针不适用（无 `noexcept`/右值引用），保持保守 | 1.1.4 已登记 C++98 边界；C++14 模式下由新出现式探针精确 |

## 6. 验证证据

### 6.1 C++14 标准模式对拍矩阵（`probe_cxx14.cpp`，535 项；base vs fixed）

| 编译器/能力档 | base 差异 | fixed 差异 | 备注 |
|---|---|---|---|
| `g++ 13.3.0 -std=c++14`（内建档：`__is_nothrow_constructible`/`__is_nothrow_assignable` 可用） | 0 | **0** | 535/535 全一致 |
| `clang++ 18.1.3 -std=c++14`（内建档） | 0 | **0** | 535/535 全一致 |
| GCC 5–9 档模拟（CLASSIC、无 CONSTRUCTIBLE/ASSIGNABLE、`__has_builtin=0`） | 168 | **9** | 剩余 9 项全为 2–8 元 `is_nothrow_constructible<MultiCtor/Multi2,...>`（B-2） |
| GCC 10–12 档模拟（+CONSTRUCTIBLE=1/ASSIGNABLE=1） | 168 | **0** | 535/535 全一致 |

- 编译严格档：`probe_cxx14.cpp` 在 g++/clang++ `-std=c++14 -Wall -Wextra -pedantic-errors -Werror` 下 0 告警。
- 新增 C++14 gtest `type_traits_cxx14_a5_nothrow_expr_test.cpp`：g++13 构建运行 **PASSED**；clang++18 严格档（`-pedantic-errors -Wall -Wextra -Werror`）编译通过；GCC5–9 模拟档（`A4_MOVE_EXACT=0`/`A4_NOTHROW_EXACT=0`/expr 探针=1）与 GCC10–12 模拟档（`A4_MOVE_EXACT=1`/`A4_NOTHROW_EXACT=0`）均 **PASSED**。

### 6.2 C++98 档对拍（`probe_fb98.cpp`，24 项，oracle=C++14 std）

| 编译器 | base 差异 | fixed 差异 | 差异明细 |
|---|---|---|---|
| `g++ 13.3.0 -std=c++98` | 1 | 1 | `nx_dtor<NxDtorMember>`（B-1）；其余 23 项 0 差异、无假阳性 |
| `clang++ 18.1.3 -std=c++98` | — | 0 硬错误（见 §6.3 单测） | 旧 clang 3.4/3.8 走同一 CLASSIC 逻辑，未改分支 |

### 6.3 单元测试（新增 + 严格档）

| 项 | 结果 |
|---|---|
| `nothrow_exception_spec_test.cpp`（6 TEST / 21 断言，纯 C++98） | g++13 C++98 **6/6 PASSED**；clang++18 C++98 **6/6 PASSED** |
| 严格编译 `-std=c++98 -pedantic-errors -Wall -Wextra -Werror`（g++13、clang++18） | 均 0 告警通过 |
| `type_traits_cxx14_a5_nothrow_expr_test.cpp` 严格编译 `-std=c++14 -pedantic-errors -Wall -Wextra -Werror`（g++13、clang++18） | 均 0 告警通过 |
| 既有相关测试回归（同一构建目录） | `construct_test` 11/11、`assign_destruct_test` 14/14、`a3_destructible_test` 4/4、`a4_move_test` 3/3、`infra_test` 2/2 PASS |
| CMake 自动收录 | 配置日志：单元 TU 257（+1）、C++14 TU 14（+1）；未改 `tests/CMakeLists.txt` |

> 测试清单：`nothrow_exception_spec_test` 6 项 = `DefaultCtorRespectsThrowSpec`、`CopyCtorRespectsThrowSpec`、`CopyAssignRespectsThrowSpec`、`ConstructibleFromIntRespectsThrowSpec`、`DestructibleRespectsThrowSpec`、`NothrowImpliesUsable`；C++14 测试 1 项 `NoexceptSpecMatrix`（69 个 `CXX14_STD14_VALUE_EQ_IF` 档位门控断言）。

### 6.4 探针/脚本清单（不随库提交）

- `probe_cxx14.cpp`：cxx14 vs std 535 项 nothrow 矩阵（含 0–8 元、数组/函数/`void`/成员指针/引用/抽象/`=delete`/聚合/枚举）；`tt_types115.hpp`：夹具类型。
- `probe_fb98.cpp`：C++98 回退档 `__has_nothrow_*` 近似 FP 检查（`-DORACLE_STD` 编译 std 版作 oracle，逐行 diff）。
- 模拟档命令行（`/home/honor/桌面/tmp/cxx14-115-probes/type_traits/`）：
  `COMMON="-DCXX14_TT_CLASSIC=1 -DCXX14_TT_TRIVIAL=1 -DCXX14_TT_STANDARD_LAYOUT=1 -DCXX14_TT_TRIVIALLY_COPYABLE=1 -DCXX14_TT_TRIVIALLY_CONSTRUCTIBLE=1 -DCXX14_TT_TRIVIALLY_ASSIGNABLE=1 -DCXX14_TT_UNDERLYING_TYPE=1 -DCXX14_TT_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE=1 -DCXX14_TT_DEFAULT_CONSTRUCT_PROBE=1 -D__has_builtin(x)=0"`；
  GCC5–9 = `g++ -std=c++14 -w $COMMON -I <include>`；GCC10–12 = 再加 `-DCXX14_TT_CONSTRUCTIBLE=1 -DCXX14_TT_ASSIGNABLE=1`。

## 7. 未纳入本轮 / 后续建议

- **真实老编译器实测**：本机无 g++-4.4/4.8/5/7/9/11 与旧 clang，GCC 5–9 / 10–12 档仅用能力宏模拟核对；建议三机验证轮在真实 GCC 5.4/7.5/9.5/11.5 上重跑 `probe_cxx14` 与新增 C++14 测试（本机模拟明确标为模拟，不冒充实测）。
- **B-2（GCC 5–9 多实参构造）**：根因 `is_constructible` 2–8 元无内建；若要一并精确化，可在表达式 SFINAE 档给 `is_constructible` 扩多参探针（属 `is_constructible` 主题而非 nothrow 单点；本轮保持「不抛 ⇒ 可用」取交以免假阳性）。
- **B-1（C++98 析构 nothrow 近似）**：C++98 无法表达/探测 `throw()` 析构的成员传播；保留保守假阴性。
- **MSVC**：新逻辑全在 `CXX14_TT_NOTHROW_EXPR_PROBE` 门内（`CXX14_TT_EXPR_SFINAE_SAFE` 由平台宏 `CXX14_TT_CLASSIC && CXX14_TT_CONSTRUCTIBLE && !IS_CONVERTIBLE` 等在 MSVC 不成立；MSVC 另有 `NOTHROW_*` 内建直接进内建档）；本机无 MSVC，由三机验证确认。
- **P2**：`detail/platform/compiler/type_traits_probe.hpp` 旧注释（`CXX14_TT_CONSTRUCT_EXPR_SFINAE` 描述）仍为 1.1.4 遗留 P2，本轮未改平台头；`CXX14_TT_NOTHROW_EXPR_PROBE` 定义在业务头并仅消费平台归一化宏，未违反分层/平台门禁约束（未跑完整门禁，仅静态核对无原始平台宏）。

## 8. 铁面测试整改（1.1.5 G6，2026-12-19）

依据 `docs/铁面测试规范.md` 与 lead 裁决（m02533）：C++98 测试不得引用能力/档位/平台/配置宏与 `CXX14_TT_*` 分支；依赖精确类类型路径的 trait 断言迁入 `tests/cxx14/type_traits/` 做 C++14 严格 std 对拍；宿主 std 分裂项不做对拍、直接锁本库保守判定并登记。

### 8.1 口径与迁移

- **unit（C++98）**：只保留 C++98 可严格判定的基础类型（标量/数组/函数/引用/void/枚举）与语言契约断言；删除 `support/cxx14_trait_exact.hpp` 与 `CXX14_TT_EXACT_OR`/`CXX14_EXPECT_TRAIT_*`/`CXX14_TT_CXX11` 等门控及对应类类型夹具（`assign_destruct`、`construct`、`special_member_access` 等大幅瘦身；`special_member_access` 保留访问控制/派生/私有析构不变量；`unit/type_traits` TEST 数 104 → 103）。
- **cxx14（C++14）**：新增精确类类型矩阵 `type_traits_cxx14_class_matrix_test.cpp`（2,519 行、2,389 条 `STRICT_*` static_assert、2 TEST）覆盖 B01–B36 的类/枚举/函数/数组/引用/void/`std::type_info` 精确面（`ttfix::` 夹具与 `support_type_traits_fixtures.hpp` 共享）；另 11 个既有 cxx14 type_traits 文件全部改为无条件 std 对拍（去 `CXX14_STD14_VALUE_EQ_IF` 等：a5 69 处、a4 28 处、a3 22 处、composite 2 处；a2 去旧 libstdc++ 5.x 条件分支；infra 改纯 C++14 语言设施自检；a_review 本地宏改名）。
- **测试侧残留宏**：`tests/cxx14/type_traits`、`tests/unit/type_traits`、`tests/regression/type_traits` 内 `CXX14_TEST_*`/`CXX14_TT_*`/`CXX14_EXPECT_*`/`CXX14_STD14_*` 出现次数 369 → **0**。

### 8.2 C 组 P0（引用目标 `is_trivially_constructible`）闭环

- 库侧修复已由 lead 落 integration `37bc6e0ad`（`type_traits.hpp` 新 `trivial_construct_ref_binding<T, A1>`：非类分支对 `is_reference<T>` 按引用绑定判据）；本分支已 rebase `54c3a77ea`。
- 矩阵 C 组 11 行 std 对拍：`MutableBox&, MutableBox&`、`const MutableBox&, MutableBox&`、`const Base98&, Derived98&`、`Base98&, Derived98&`、`const MutableBox&, const MutableBox&`、`const MutableBox&, MutableBox`、`int&, int&`、`const int&, int&`（均 true）与 `int, HasOp`、`const MutableBox&, ConvToBox`、`const MutableBox&, HasOp`（均 false）；g++13.3 与 clang18 的 std 真值一致、cxx14 修后一致（修前 12 处偏离）。

### 8.3 宿主 std 分裂项（A/B 组；不判 P0，直接断言）

- **A 组（4 行）**：cv 限定（abominable）函数类型 → 函数指针 `is_convertible`（`ConstVoidFn`/`VolatileVoidFn`/`ConstVolatileVoidFn` → `void(*)()`、`ConstIntFn` → `int(*)(int)`）：libstdc++13 std=1、libc++/clang std=0，本库保守取 0；`HostSplitAbominableAndArrayCasesAreConservative` 直接 `EXPECT_FALSE`。
- **B 组（2 行）**：`PrivDtor[2]` 默认构造/构造性（数组元素析构不可访问）：libstdc++13 std=1、libc++/clang std=0，本库取 0；直接 `EXPECT_FALSE`；标量 `PrivDtor` 两编译器 std 均 0，保留对拍。
- 上述 A/B 项按 B 类登记，不在严格对拍中断言标准强制值。

### 8.4 其他修正

- `tests/unit/type_traits/explicit_safe_bool_conv_test.cpp`：原门控下两处与 std 相反的旧断言改正（`is_convertible<int(*)(int), void(*)()>` 应为 false；`is_convertible<int&, int>` 应为 true）。
- `tests/unit/type_traits/nothrow_exception_spec_test.cpp`：`is_nothrow_constructible<int&, int&>` 应为 true（引用绑定不抛）。
- `tests/unit/type_traits/special_member_access_test.cpp`：`is_constructible<int&, int&>` 应为 true。
- `tests/regression/type_traits/hunt_r4_tt_01_test.cpp` 重写（去 `CXX14_TT_*` 分支与 `std::strcmp` oracle；5 TEST 保留公开可移植回归断言，精确类类型面见矩阵）；`hunt_r2_tt_common_type_enum_test.cpp` 仅注释去能力宏名。
- 新增 `tests/cxx14/type_traits/support_strict_checks.hpp`（49 行；`same_type` + `STRICT_TYPE_EQ`/`STRICT_VALUE_EQ`，无任何配置/平台宏）。

### 8.5 验证

- g++ 13.3.0：G6 范围 **94/94 用例通过**（unit/regression/cxx14 × type_traits/typeindex/move/smart_ptr/cxx14，`-j2`；`/home/honor/桌面/tmp/cxx14-iron-g6-build/ctest_g6_final.log`）；type_traits 模块 29 项（unit 15 + regression 2 + cxx14 12）全绿，含本模块矩阵 2/2。
- clang++ 18.1.3：同 94 目标构建（224 步，0 失败）+ ctest **94/94 通过**（`/home/honor/桌面/tmp/cxx14-iron-g6-clang-build/ctest_g6_clang.log`）。
- 探针：`/tmp/g6_probe.cpp`（A/B/C 组 std 值，g++13 与 clang18）、`/tmp/g6_chk.cpp`（`int&`→`int` 等真值）。
- 门禁：`test_purity.py --gate` 8 项 0 FAIL；`check_test_includes.py` PASS（1116 条 cxx14 include，0 细粒度/detail）；`platform_guard --gate` 10 项 0 FAIL；`layer_guard --gate` PASS（159 头/625 边/0 违规）；`check_license_headers.py` bad=0；`check_contract_refs.py` 仅 1 项与本模块无关（`tests/unit/chrono/hooks_test.cpp:59` 指向 `chrono:40` 幽灵标记，属 chrono 分支）。
- 未跑：全量 349 项 ctest（仅构建/运行 G6 范围 94 目标）；五机。

### 8.6 严格告警清理（lead 追加，2026-12-19）

- `tests/unit/type_traits/aligned_test.cpp`：补 `EXPECT_TRUE(sizeof(storage_4_default) >= 4);`，消除 `-Werror=unused-local-typedefs` 并保留 `aligned_storage<4>` 默认对齐形态覆盖。
- `tests/cxx14/type_traits/type_traits_cxx14_class_matrix_test.cpp`：C++14 下的动态异常规范 `throw()` / `throw(int)`（13 + 6 处）改为 `noexcept` / `noexcept(false)`，消除 `-Werror=deprecated`（C++14 测试语义不变：不抛 vs 可抛）。
- 全量扫描 G6 改动的 40 个测试文件（`tests/unit/{type_traits,typeindex,move,smart_ptr,cxx14}`、`tests/regression/{type_traits,cxx14,smart_ptr}`、`tests/cxx14/{type_traits,smart_ptr,move,typeindex}`）：`g++ -std=c++98|c++14 -Wall -Wextra -Werror -pedantic-errors -fsyntax-only` 全部通过（`warn_sweep.log`）。
- 复验：g++13.3 与 clang18 下 4 个目标（aligned、class_matrix、compare_order、constructible）重建并运行 **23/23** 通过；clang18 全 smart_ptr/cxx14 子集 **45/45** 通过（`ctest_fix_gpp.log` / `ctest_fix_clang.log` / `clang_ctest_e.log`）。
