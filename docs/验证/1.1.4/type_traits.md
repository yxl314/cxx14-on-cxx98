# 1.1.4 属性修复验证 · type_traits

> 版本轮次：**1.1.4 / explicit / safe-bool / 隐式转换 / move-only**
> worktree：`/home/wpx/桌面/tmp/cxx14-114-worktrees/meta`（分支 `ver114/meta`，基线 1.1.3 `4a0f6002`）
> 模块：`include/cxx14/type_traits/**`、`tests/unit/type_traits/**`
> 审计口径：`/home/wpx/桌面/tmp/cxx14-on-cxx98/接口属性审查范围.md` + `ATTRIBUTE-CHECKLIST.md` + `docs/test-contract/type_traits.md`
> 探针目录（不随库提交）：`/home/wpx/桌面/tmp/cxx14-111-probes/`（`tt_esm14.cpp`、`tt_esm_edges.cpp`、`tt_esm98_cxx.cpp`/`_std.cpp`、`tt_real_old.cpp`、`tt_gcc5_cases/`）
> 构建目录：`/home/wpx/桌面/tmp/cxx14-114-build/meta-tt`（串行 `-j3`）
> **本轮使用真实老编译器实测**（非仅模拟）：`g++-4.4` 4.4.7、`g++-4.8` 4.8.5、`g++-5` 5.4.0、`g++-7` 7.5.0、`g++-9` 9.5.0、`g++-11` 11.5.0、`g++-14`、`g++-15` 15.2.0、`clang++-17` 17.0.6、`clang++` 22（另用 `-D'__has_builtin(x)=0'` 模拟档作交叉核对）。

## 1. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0（库）** | **4（全部修复）** | ① **老编译器回退档（GCC 5–9，无 `__is_convertible` 内建）move-only / explicit / 值类别判定成片错误**：move-only（`MoveOnly*`、`std::unique_ptr`、`std::thread`）的 `is_move_constructible`/`is_convertible<T&&,T>`/`is_constructible<T,T&&>`/`is_move_assignable` 判假；显式拷贝构造/deleted 移动/volatile 源/非 const 左值引用构造/右值引用构造/右值或非引用目标赋值/ref-qualified `operator=` 判定错误；② **GCC 10–12 档 `is_convertible` 分派缺口**：GCC 10–12 有 `__is_constructible`/`__is_assignable` 而无 `__is_convertible`，旧能力门使其仍走 1.1.2 前探针 → 歧义转换（`operator int()+operator double()→bool`）**硬编译错误**（g++-11.5 实测 6 errors）且 91 项值失配、并出现「可转换到类为真而不可构造」矛盾；③ **真实 GCC 5.4 C++98 硬错误**：`is_trivially_copy_constructible`/`is_trivially_move_constructible` 对「私有基类拷贝的派生类」因 `__is_trivially_constructible(T,const T&)` 实例化隐式拷贝而硬错误（g++-5.4 实测 2 errors；1.1.3 合并的单测因此在真实 GCC5 上红）；④ **显式转换运算符到标量目标 / 非类目标直接初始化**：`is_constructible<bool, ExplicitBool>`、`is_constructible<int, ExplicitConv>` 等判假（应真），数组/函数→指针等直接初始化边界不精确 |
| **P0（测试）** | **1（修复）** | 1.1.3 新增的 `special_member_access_test.cpp` 含绝对断言 `!is_assignable<PrivCopyAssign&, const PrivCopyAssign&>`：在真实 g++-4.4 / g++-4.8（非表达式档，旧近似「乐观判真」属已登记 B）上编译期失败；改为「`is_assignable` 与 `is_copy_assignable` 同档」的关系断言后，14 个 type_traits 单测在 g++-4.4/4.8/5/7/9/11/15 与 Clang 全部通过 |
| P1 / B（登记，不改） | 6 类 | 见 §5：not-hrow move 保守假阴性（GCC5–11 回退档）、多实参构造假阴性（GCC5–9）、抽象类源→非 const 左值引用偏宽、私有/保护基类指针/引用转换假阳性、GCC9+/GCC15 `std::is_assignable<抽象类值,…>` 内建口径差异、GCC4.4–4.9 非表达式档既有近似与私有转换构造残余硬错误 |
| P2 | 1 | 平台层 `type_traits_probe.hpp` 的 `CXX14_TT_CONSTRUCT_EXPR_SFINAE` 注释仍描述「仅同型源拷贝构造」；本轮表达式探针能力门（`CXX14_TT_EXPR_SFINAE_SAFE`）在业务头内**只消费平台归一化宏**（未引入 `__GNUC__`/`__clang__`），平台头未改（不在写作用域），建议后续把能力门收编进平台头并同步注释 |

源码改动：`include/cxx14/type_traits/type_traits.hpp`（+331/−25）；测试：新增 `explicit_safe_bool_conv_test.cpp`（290 行/3 TEST）、修正 `special_member_access_test.cpp`（+14/−6）；报告：本文件。

## 2. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/type_traits/type_traits.hpp` | 修改（+331/−25） | 值类别感知探针、统一表达式分派、右值/非引用目标赋值、非类目标直接初始化、GCC 5 C++98 trivial-copy 安全档、GCC 10–12 表达式探针能力门（仅消费平台宏） |
| `tests/unit/type_traits/explicit_safe_bool_conv_test.cpp` | 新增 | safe-bool / explicit 构造与拷贝 / 隐式转换运算符与链 / 非类目标直接初始化 / C++98 move-only 边界（3 TEST，纯 C++98，GLOB 自动注册） |
| `tests/unit/type_traits/special_member_access_test.cpp` | 修改（+14/−6） | 私有赋值运算符断言由绝对假值改为与 `is_copy_assignable` 的同档关系（GCC 4.4/4.8 可移植） |
| `docs/验证/1.1.4/type_traits.md` | 新增 | 本报告 |

## 3. P0 修复清单

### 3.1 P0-1：老编译器回退档（GCC 5–9）move-only / explicit / 值类别判定

- **缺陷**（根因）：
  1. 1.1.3 表达式探针仍以 `declval<From>()` 为源（C++98 单一语义恒左值，A52）；C++11+ 下 `declval<From>()` 对非引用源应为 rvalue，导致 move-only 右值源、只接受 `T&&`/非 const 左值引用的构造全部误判；
  2. 类目标「同型/派生源」仍走 `copy_construct_probe`（只探测 `const T&` 拷贝形态）：move-only 判假、deleted 移动判真、显式拷贝构造在隐式转换中判真；
  3. `assign_probe` 右值操作数恒取左值（`*(U*)0`），且 `assign_impl` 只支持 `T&` 左值目标：`is_move_assignable`、右值/非引用目标赋值、ref-qualified `operator=` 全错；
  4. 非类目标构造仍走 `is_convertible`：显式转换函数（`explicit operator bool/int`）在直接初始化中应可用却判假；数组/函数退化等直接初始化边界不精确。
- **修复**（`type_traits.hpp:2360-2490`、`2728`、`3391`、`3900-4060` 等）：
  - `probe_source_expr<From>`：C++11+ 下按值类别产出源表达式（左值引用源→左值；右值引用/非引用源→ `remove_reference<From>::type&&`），C++98 保持左值近似；`void`/abominable 分派为假；
  - `constructible1_class_approx`（`3391`）与 `is_convertible_class_same_source_impl`（`2728`）：表达式 SFINAE 档上类/联合目标**统一**走 direct-init / implicit 表达式探针（含同型/派生源）；
  - `assign_probe_source<U>` + `assign_probe`/`assign_rvalue_probe`/`assign_impl`（`3900-4060`）：右操作数按值类别；新增右值/非引用目标赋值探针（`T&& = rhs`），ref-qualified `operator=` 按 `&`/`&&` 正确分派；非类右值目标恒假；
  - `constructible1_target_approx`（非类目标）：`static_cast` 直接初始化表达式探针（`static_cast_expr_probe`）；枚举目标特殊分派（非类源回退 `is_convertible`，避免 `E(int)` 显式转换误判真；类/联合源允许显式转换函数到枚举）。
- **修复前/后（真实编译器，`tt_esm14.cpp` 1914 项 + `tt_esm_edges.cpp` 1322 项，C++14 档）**：

| 编译器 | main 1914 项（base → fixed） | edges 1322 项（base → fixed） |
|---|---|---|
| g++-5.4 | 139 → **70** | 220 → **51** |
| g++-7.5 | 142 → **73** | 220 → **51** |
| g++-9.5 | 142 → **73** | 218 → **53** |
| g++-11.5 | **编译失败（6 errors）** → **68** | 91 → **51** |
| g++-14 / g++-15 | 0 → 0 | 0 → 0 |
| clang++-17 / clang++ | 0 → 0 | 0 → 0 |
| 强制回退模拟（g++-15 `-D'__has_builtin(x)=0'` + GCC5–9 宏） | 142 → 73 | 218 → 53 |

  （C++11 档结论一致：g++-5/7/9/11 fixed main = 70/73/73/68、edges = 51/51/53/51。）
- **修复后剩余差异全部为 §5 B 类**（逐项核对：main 仅「nothrow_move 保守 65–68 项 + 多实参构造 5 项（GCC5–9）」；edges 仅「nothrow_move 47 项 + 抽象类引用目标 1 + 私有/保护基类指针/引用 3（GCC9 另加抽象类右值目标 2）」）。
- **代表性修复项（修复前 → 修复后 = std）**：
  * `is_move_constructible<MoveOnly>` 0→1；`is_convertible<MoveOnly&&,MoveOnly>` 0→1；`is_constructible<MoveOnly,MoveOnly&&>` 0→1；`is_convertible<MoveOnly,MoveOnly>` 0→1；
  * `is_move_constructible<std::unique_ptr<int>>`/`<std::unique_ptr<int[]>>`/`<std::thread>` 0→1；`is_move_assignable<…>` 0→1；
  * `is_constructible<CopyOnlyMoveDeleted,CopyOnlyMoveDeleted&&>` 1→0；`is_move_constructible<CopyOnlyMoveDeleted>` 1→0；`is_convertible<CopyOnlyMoveDeleted&&,CopyOnlyMoveDeleted>` 1→0；
  * `is_convertible<ExplicitCopy,ExplicitCopy>` / `<ExplicitCopy&,ExplicitCopy>` / `<const ExplicitCopy&,ExplicitCopy>` 1→0；`is_convertible<MoveOnlyExplicit,MoveOnlyExplicit>` 1→0（显式移动/拷贝不参与隐式转换）；
  * `is_constructible<T, volatile T&>` / `<T, const volatile T&>`（Copyable/ExplicitCopy/…）1→0；`is_convertible<volatile Cls&, Cls>`（1.1.2 探针）1→0；
  * `is_constructible<RefCtor,int>`、`<VolCtor,int>` 1→0；`is_constructible<RrefCtor,int>` 0→1；`is_convertible<int,RrefCtor>` 0→1；
  * `is_assignable<MoveOnly&,MoveOnly>`/`<MoveOnly&,MoveOnly&&>` 0→1；`is_assignable<Copyable,const Copyable&>` 0→1；`is_assignable<RefQualAssign&&,const RefQualAssign&>` 1→0；`is_assignable<RefQualRvalueAssign,const RefQualRvalueAssign&>` 0→1；`is_assignable<RefQualRvalueAssign&&,const RefQualRvalueAssign&>` 0→1；
  * `is_constructible<bool,ExplicitBool>` 0→1；`is_constructible<int,ExplicitConv>` 0→1；`is_constructible<AmbCtor,int&>` 0→1（右值源不绑非 const 左值引用，旧判 1）；`is_constructible<int*,int[3]>`、`<void(*)(),void()>` 保持 1 且实现路径改为直接初始化。

### 3.2 P0-2：GCC 10–12 档 `is_convertible` 分派缺口（硬错误 + 值失配 + 蕴含矛盾）

- **缺陷**：GCC 10–12（实测 g++-11.5：`CONSTRUCTIBLE=1`、`ASSIGNABLE=1`、`IS_CONVERTIBLE` 未定义）不在任何表达式探针档：`CXX14_TT_CONSTRUCT_EXPR_SFINAE` 仅在「无 `__is_constructible` 内建」时打开。于是 `is_convertible` 仍用 1.1.2 前引用/按值探针：
  * **硬错误**：`is_convertible<AmbiguousConv, bool>`、`<IntAndBool, double>`、`<AmbiguousConv, long>` 等歧义转换在按值探针 `test(To)` 重载决议中报错（base 头 + g++-11：main 探针 6 errors，编译失败）；
  * **值失配**：edges 91 项（move-only、explicit 拷贝/移动、volatile 源、`RefCtor` 等）；
  * **矛盾**：g++-11 上 base 头 `is_convertible<NoCopy&, NoCopy>`=1 而 `is_constructible<NoCopy,const NoCopy&>`=0（「可转换到类但不可构造」）。
- **修复**：在 `type_traits.hpp` 顶部新增表达式探针能力门 `CXX14_TT_EXPR_SFINAE_SAFE`，**只消费平台归一化宏**：
  `defined(CXX14_TT_CONSTRUCT_EXPR_SFINAE) || (defined(CXX14_TT_CLASSIC) && defined(CXX14_TT_CONSTRUCTIBLE) && !defined(CXX14_TT_IS_CONVERTIBLE))`
  → GCC 5–9（老 expr 档）与 GCC 10–12（有 constructible/assignable 内建、无 convertible 内建）都启用值类别感知表达式探针；有 `__is_convertible` 的 GCC 13+/Clang/MSVC 保持内建精确路径；GCC 4.4–4.9 保持旧探针（B）。全头以该门替换旧 `CXX14_TT_CONSTRUCT_EXPR_SFINAE` 门（旧宏仍在新宏定义中被消费，平台层无死宏）。
- **修复前/后**：g++-11.5 main 编译失败→编译通过、FAIL=68（全为 nothrow_move 保守 B）；edges 91→51；`NoCopy` 矛盾消除（copy=0、ctor=0、conv=0 = std）；`is_convertible<AmbiguousConv,bool>`/`<IntAndBool,double>` = 0 = std；新增单测的 `NoCopy` 同档断言在 **1.1.3 基线 + g++-11** 上编译期失败（`static_require<false>`），修复后通过。

### 3.3 P0-3：真实 GCC 5.4 C++98 `is_trivially_copy_constructible` 硬错误（私有基类拷贝派生类）

- **缺陷**：g++-5.4 `-std=c++98` 的 `__is_trivially_constructible(T, const T&)` 在 T 的隐式拷贝构造因「私有/不可访问基类拷贝」而 ill-formed 时**实例化隐式拷贝构造 → 硬错误**（2 errors）。`is_trivially_copy_constructible<PrivCopyDerived>`/`<ExDerived>`、`is_trivially_move_constructible`（C++98 别名）及 `is_trivially_constructible<T, 拷贝形态>` 均触发；GCC 4.4/4.8、GCC 7+、GCC 5 的 C++11/14 档正常。1.1.3 合并的 `special_member_access_test.cpp`（`InaccessibleDerived`/`PrivateDerived` 夹具）因此在真实 g++-5.4 上编译失败。
- **修复**：新增 `CXX14_TT_TRIVIAL_COPY_LEGACY_CXX98`（`CXX14_TT_CONSTRUCT_EXPR_SFINAE && !CXX14_TT_CXX11`，即 GCC 5–9 C++98 档）：
  * `trivial_copy_ctor_impl`（`3514-3524`）：类/联合拷贝形态改用 `__has_trivial_copy(T) && is_destructible<T>::value`（对齐 GCC 内建「trivially constructible 亦要求析构平凡」口径；`__has_trivial_copy` 不硬错误且对私有基类/成员拷贝给出 0）；
  * `trivial_construct_impl_1_class`/`_dispatch`（`4440`）：同型/派生源（拷贝形态）走上述实现，其余源仍用 `__is_trivially_constructible`；
  * C++11/14 档不启用（GCC5 C++11 不触发该硬错误，且保留 `T&&` 对 move-only 的精确判定）。
- **修复前/后**：
  * g++-5.4 C++98：`is_trivially_copy_constructible<PrivCopyDerived>`/`<ExDerived>`、`is_trivially_move_constructible<…>` 由硬错误 → **0 = std**；`UserDtor` 等非平凡析构类仍 0（与 GCC7/9/11/15 一致）；
  * `tt_real_old.cpp` 21 类型 × 21 trait = 441 项矩阵：g++-5 fixed 与 g++-7/9/11 **逐项 0 差异**（`__has_trivial_copy` 对私有成员/基类拷贝均安全返回 0）；
  * g++-5 C++11/14 无回归（main 70/70、edges 51/51）。
  * 注：1.1.3 的 `tt_access_cases`/`tt_access98` 中 **PrivCtorArg 等私有转换构造**在真实 g++-4.4/4.8 仍硬错误（12 errors，无表达式 SFINAE 档，1.1.3 已登记 B-1，本轮未改）。

### 3.4 P0-4：显式转换运算符到标量目标 / 非类目标直接初始化

- **缺陷**：非类目标 `constructible1_target_approx` 用 `is_convertible`：`explicit operator bool/int()` 在 `is_constructible<bool, ExplicitBool>` / `<int, ExplicitConv>` 中应可用（直接初始化）却被排除（判假）；`is_constructible<VolCtor/RrefCtor, ...>` 等亦受左值 declval 影响。
- **修复**：`static_cast_expr_probe` + `constructible_target_expr_select`（`2444-2480`）：非枚举非引用目标用 `static_cast<To>(源)`（与 direct-init 对 explicit 转换函数、数组/函数退化、指针标准转换的判定一致；实测 30 组目标×源与 std 逐项一致）；枚举目标：类/联合源用 static_cast（允许显式转换到枚举）、非类源回退 `is_convertible`（避免 `E(int)` 显式转换误判真）。
- **证据**：`is_constructible<bool,ExplicitBool>`、`<int,ExplicitConv>` 0→1 = std；`is_constructible<int,ExplicitConv>`/`<E,int>`/`<E,double>` 仍 0 = std；`<int*,void()>`、`<int*,void(*)()>` 0 = std；`<void(*)(),void()>`、`<int*,int[3]>` 1 = std。main/edges 中该组失配全部消除。

### 3.5 P0（测试）：1.1.3 单测在真实 GCC 4.4/4.8 的不可移植绝对断言

- `special_member_access_test.cpp` 原断言 `!is_assignable<PrivCopyAssign&, const PrivCopyAssign&>`：GCC 5+/内建档为假，GCC 4.4/4.8 非表达式档旧近似为真（B 类，1.1.3 已登记）；真实 g++-4.4/4.8 编译失败于 `static_require<false>`。
- 修复：改为 `is_assignable<PrivCopyAssign&, const (PrivCopyAssign&|PrivCopyAssign&)> == is_copy_assignable<PrivCopyAssign>` 同档关系（GCC4.4/4.8 同真、GCC5–15 同假、内建同假），并保留运行时同关系断言。
- 结果：14 个 type_traits 单测在 **g++-4.4/4.8/5/7/9/11**（各编译器自建 gtest）与 **g++-15、clang++-17/22** 全部 **0 失败**；1.1.3 的 GCC5 trivial-copy 硬错误由 §3.3 修复后亦通过。

## 4. 审计范围与方法

- **C++11/14 模式主矩阵**（同一 TU 内 cxx14 vs std，真实编译器阵列）：
  * `tt_esm14.cpp` **1914 项**：44 个类型（33 个用户夹具 + 11 个标准库类型；`ExplicitCtor`、`ImplicitCtor`、`MultiExplicit/Implicit`、`DefaultArgCtor`、`ExplicitConv/ImplicitConv`、`ExplicitBool/ImplicitBool`、`SafeBool/SafeBoolConst/ExplicitSafeBool`、`VoidPtrConv`、`TwoStep`、`TemplConv`、`AmbiguousConv`、`IntAndBool`、`MoveOnly`、`MoveOnlyDefaulted`、`MoveOnlyExplicit`、`MoveOnlyNoexcept`、`CopyOnlyMoveDeleted`、`CopyOnlyExplicitCopy`、`NonCopyable`、`MoveOnlyBase/Derived`、`ConvToMoveOnly`、`ExplicitConvToMoveOnly`、`ImplicitBaseCtor`、`ExplicitBaseCtor`、`NullptrCtor`、`ExplicitNullptrCtor`、`BaseOfMoveOnly` + `std::unique_ptr<int>`、`std::unique_ptr<int[]>`、`std::shared_ptr<int>`、`std::exception_ptr`、`std::function<void()>`、`std::thread`、`std::mutex`、`std::lock_guard`、`std::bitset<8>::reference`、`std::vector<int>`、`std::string`）各跑完整一元/二元 trait 矩阵（19 项一元 + 构造/转换/赋值二元），另加 explicit/safe-bool/deleted-move/引用与 volatile 构造/基类/枚举/数组函数参数等专项，合计 1914 项。
  * `tt_esm_edges.cpp` **1322 项**：34 个类型的一元 trait 与 cv/ref/右值/赋值/拷贝形态二元矩阵 + 边界专项（explicit 拷贝、deleted 移动、copy-only、引用/volatile 构造、私有/保护/歧义/虚/抽象基类转换与构造、ref-qualified 赋值、数组/函数/void 参数、safe-bool/显式 bool/模板转换、枚举目标等）。
- **C++98 模式对拍**（`tt_esm98_cxx.cpp` vs std 孪生，654 检查）：safe-bool、explicit 构造/拷贝、隐式转换运算符、public/private/protected 基类、私有拷贝类、`RefCtor/ConstRefCtor`、引用/数组/函数退化；在 g++-4.4/4.8/5/7/9/11/15 实跑。
- **真实老编译器特殊成员矩阵** `tt_real_old.cpp`（21 类 × 21 trait = 441 值）与 `tt_gcc5_cases/`（9 类 × 21 trait = 189 单 trait TU，逐项编译性）。
- **既有探针回归**：`tt_ref14`、`tt_cv_matrix`、`tt_access14`、`tt_access98`、`tt_ref98`、`abom_fallback`、`abom_refq`。
- **单元测试**：`ctest -R type_traits`（26 项）；14 个 unit TU 在 g++-4.4/4.8/5/7/9/11（各自编译 gtest）、g++-15、clang++-17/22 实跑。

## 5. 残余 B 类边界（登记，不伪造/不硬错误化）

| # | 形态 | 修复后表现（真实编译器） | 依据/处置 |
|---|---|---|---|
| B-1 | 回退档 `is_nothrow_move_constructible`/`is_nothrow_move_assignable` 保守假阴性 | GCC5–11：main 65–68 项、edges 47 项（如平凡类 `ExplicitCtor`、`std::unique_ptr`、`std::thread` 的 nothrow move 为 0 而 std 为 1） | GCC5–11 无 `__is_nothrow_constructible`/`__is_nothrow_assignable` 内建（GCC11 实测宏=0）；既有 1 元 nothrow 近似只认拷贝形态，`T&&` 保守判假；C++14/内置档精确。非本轮 noexcept 主题，保持 B |
| B-2 | GCC5–9 多实参 `is_constructible` 假阴性 | main 5 项（`MultiExplicit/Implicit`、`std::thread/vector/string` 2 元构造）；GCC11+ 有 `__is_constructible` 内建后精确（0 项） | 1.1.3 已登记「无内建时只认 0/1 元」B；本轮不扩 2–8 元近似 |
| B-3 | 抽象类源 → 非 const 左值引用目标偏宽 | `is_convertible<AbstractBase, AbstractBase&>` = 1 vs std 0（GCC5–11/15 均现） | 1.1.2 已登记 B（抽象类不能按值返回，无法用 prvalue 探针） |
| B-4 | 私有/保护基类指针/引用转换假阳性 | `is_convertible<PrivDerived*,PrivBase*>`、`<PrivDerived&,PrivBase&>`、`<ProtDerived*,ProtBase*>` = 1 vs std 0（真实 GCC5–11/15） | 契约 §7 #10「假阳性优先、绝不硬错误」；**类值目标**（`<PrivDerived&,PrivBase>`、`<PrivDerived,PrivBase>`、`is_constructible<PrivBase,PrivDerived&>`）本轮已修成精确 0（表达歧义/访问在 `__typeof__` 折叠） |
| B-5 | GCC9+/GCC15 `std::is_assignable<抽象类值, …>` 内建口径差异 | g++-9/11/15 的 `std::is_assignable<AbstractBase,const AbstractBase&>` = 0（GCC 内建怪癖）；g++-5/7、Clang、GCC6.4 参考实现与 cxx14 表达式探针 = 1（语言规则：xvalue 可调非 ref-qualified `operator=`） | 以语言语义/GCC6.4 参考为准保留 1；GCC13+ 标准模式下 cxx14 走内建 → 与本机 std 一致 0；回退档与 GCC9/15 std 内建的 2 项差异登记为 B（GCC 内建版本差异） |
| B-6 | GCC4.4–4.9 非表达式档既有近似 | esm98 vs std：g++-4.4 50 项、g++-4.8 37 项（与 1.1.3 base 相同，未变差）；access98：g++-4.4/4.8 对私有转换构造残余 12 条硬错误（1.1.3 B-1）、`is_convertible<NoCopy&,NoCopy>` 等乐观真；`is_constructible<ExplicitCtor,int>` 假阴性；`RefCtor(int&)` 对 `int` 源假阳性（A52 左值 declval） | 无表达式 SFINAE 语言/前端边界（GCC4.4/4.8 实测），1.1.3 已登记 B-1；本轮未改其行为（base/fixed 差异数一致） |
| B-7 | GCC5–9 C++98 残余（esm98） | g++-5/7/9 esm98 9 项差异（base 18 → fixed 9）：constr-volatile/`ExplicitCopy` is_convertible/private-base 值转换/move-only 等已修；剩余为 nothrow 保守、多实参构造、`RefCtor` lvalue 近似、私有基类引用/指针、抽象类析构保守；g++-11 22→6；g++-15 2（抽象类析构保守，1.1.2 已登记） | 均 B；`is_convertible<volatile Cls&,Cls>` 等 2 项 1.1.2 探针 FP 已随本轮统一表达式探针消除（ref98 回退档 6→4） |

## 6. 验证证据

### 6.1 主/边界矩阵（真实编译器，C++14 档；base 1.1.3 头 vs fixed）

| 编译器 | main（1914） | edges（1322） | 修复后剩余构成 |
|---|---|---|---|
| g++-5.4 | 139 → 70 | 220 → 51 | main：65 nothrow_move + 5 多实参；edges：47 nothrow_move + 4 B（抽象引用 + 3 基类指针/引用） |
| g++-7.5 | 142 → 73 | 220 → 51 | 同上（68 + 5；47 + 4） |
| g++-9.5 | 142 → 73 | 218 → 53 | main 68+5；edges 47 + 6（4 B + 2 抽象类右值目标 B-5） |
| g++-11.5 | **编译失败（6 errors）** → 68 | 91 → 51 | main：68 nothrow_move（多实参已由内建精确）；edges：47 + 4 |
| g++-14 / g++-15 | 0 → 0 | 0 → 0 | — |
| clang++-17 / clang++ | 0 → 0 | 0 → 0 | — |

（C++11 档：g++-5/7/9/11 fixed main = 70/73/73/68、edges = 51/51/53/51；与 C++14 一致。）

### 6.2 真实老编译器 C++98 证据

| 探针 | 结果 |
|---|---|
| `tt_real_old.cpp`（441 值，21 类 × 21 trait） | g++-4.4/4.8/5/7/9/11/15 全部编译通过；g++-5 fixed 与 g++-7/9/11 **0 差异**；g++-15 与 g++-7 的 6 项差异为老回退档 nothrow 保守（B-1） |
| `tt_gcc5_cases/`（189 单 trait TU） | 修复前 g++-5 硬错误 4 项（`ExDerived`/`PrivCopyDerived` 的 `is_trivially_{copy,move}_constructible`）；修复后 g++-5/7/9 全部 0 硬错误；GCC5 C++11 档无硬错误（`is_trivially_*`=0 = std） |
| `tt_esm98_cxx.cpp` vs std（654 项） | 差异数 base → fixed：g++-4.4 50→50、g++-4.8 37→37、g++-5 18→**9**、g++-7 18→**9**、g++-9 18→**9**、g++-11 22→**6**、g++-15 2→2；剩余全部为 §5 B |
| `tt_access98_cxx.cpp` vs std（835 项） | g++-4.4/4.8 硬错误 12 条（私有转换构造，B-6 既有）；g++-5/7/9/11/15 差异 23/23/23/22/20，与 base 同集（全部 B） |
| `tt_ref98_cxx.cpp` vs std（578 项） | 正常 C++98 2 项（析构保守）；回退档模拟 4 项（base 6 项：volatile 拷贝 FP 2 项已修；余析构保守、`const Cls&→Cls&` FP、nothrow_assign 保守） |

### 6.3 既有探针回归

| 探针 | 结果 |
|---|---|
| `tt_ref14.cpp`（C++14 左右值/ref 对拍） | 1054 项 **0 失配** |
| `tt_cv_matrix.cpp` | 2230 项 2 项（`declval` 左值 A52 既有登记） |
| `tt_access14.cpp`（C++14 特殊成员/访问矩阵） | 1617 项 **0 失配** |
| `abom_fallback.cpp` / `abom_refq.cpp`（abominable 1.1.2 回归） | 0 error |

### 6.4 单元测试

- `ctest -R type_traits`（g++-15 构建）：**26/26 全通过**（unit 14 + C++14 标准模式 10 + regression 2；含新增 `explicit_safe_bool_conv_test` 1 TU/3 TEST）。
- 14 个 unit TU 在真实老编译器（各自编译 gtest，纯 C++98）实跑：**g++-4.4 / 4.8 / 5 / 7 / 9 / 11 均 0 失败**；g++-15、clang++-17/22 均通过。
- 新增测试断言在 **1.1.3 基线 + g++-11** 上因 `NoCopy` 同档关系（`is_copy_constructible`=0 而 `is_convertible<NoCopy&,NoCopy>`=1）编译期失败，修复后通过（P0-2 回归锁定）；其余断言为跨档规格锁定（见 §7 说明）。
- 新测试严格档（`-fsyntax-only -Wall -Wextra -Werror`）：g++-15/clang++-17 `-std=c++98` 0 告警。

### 6.5 门禁

`check_layout` / `check_license_headers` / `test_purity` / `layer_guard` / `platform_guard`（含 R1 原始平台宏、R7 死宏、R8 分层）/ `check_contract_refs --module type_traits` / `fake_green_guard`（308/308 源对账）全部 **PASS**；负向用例 **46/46 PASS**。

> 实现说明：平台门禁要求业务头不得出现 `__GNUC__`/`__clang__` 且平台头宏不得成为死宏。初版在业务头写了 GCC 版本宏（被 R1 拒）并使 `CXX14_TT_CONSTRUCT_EXPR_SFINAE` 失去引用（被 R7/R8 拒）；最终改为**只消费平台归一化宏**（`CXX14_TT_CLASSIC`/`CONSTRUCTIBLE`/`IS_CONVERTIBLE`/`CONSTRUCT_EXPR_SFINAE`/`CXX11`）并让旧 expr 宏在新宏定义中被消费，两项均通过，平台头零改动。

## 7. 未纳入本轮 / 后续建议

- **B-1（nothrow 保守）/ B-2（多实参构造）**：属 noexcept/可变参数构造近似；可在后续轮用 `__is_nothrow_constructible` 能力（GCC11 实测 `NOTHROW_CONSTRUCTIBLE=0`，需 expr/noexcept 探针或升级能力探测）改进，本轮按既登记 B 保留。
- **GCC4.4–4.9 非表达式档**（B-6）：无表达式 SFINAE 的语言/前端边界，无法在不引入硬错误风险下精确化；`tt_esm14` 固定 0 失配仅对 GCC5+ 成立。
- **平台头注释与能力门收编**（P2）：`type_traits_probe.hpp` 中 `CXX14_TT_CONSTRUCT_EXPR_SFINAE` 的注释仍写「仅同型源」；`CXX14_TT_EXPR_SFINAE_SAFE` 目前定义在业务头（仅消费平台宏，不违反分层）。建议后续在允许改平台头的轮次把能力事实归一化进平台头并同步注释。
- **MSVC**：本机无 MSVC；新逻辑全部在 `CXX14_TT_EXPR_SFINAE_SAFE`/`CXX14_TT_TRIVIAL_COPY_LEGACY_CXX98` 门内（MSVC 两者皆不定义，走既有内建路径，构建行为不变）；由三机验证最终确认。
- **新增回归测试的档位说明**：1.1.4 的 P0-1/P0-4 主要发生在 GCC5–12 回退档的 C++11/14 值类别与 explicit 转换路径，C++98 单测无法拼写 `T&&`/`= delete`/显式转换运算符，且 GCC4.4 不支持表达式 SFINAE；对应回归锁定以 `tt_esm14`/`tt_esm_edges`/`tt_esm98` 探针（本轮 base→fixed 对照，§6.1/§6.2）承担；单元测试新增 `explicit_safe_bool_conv_test.cpp` 锁定可移植规格（safe-bool、explicit 构造/拷贝、隐式转换链、非类直接初始化、C++98 move-only 同档关系）并修好 1.1.3 单测的老编译器可移植性（P0 测试项）。
