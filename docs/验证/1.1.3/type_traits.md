# 1.1.3 属性修复验证 · type_traits

> 版本轮次：**1.1.3 / 特殊成员（=delete / =default / 访问控制 / 显式性 / 析构）**
> worktree：`/home/wpx/桌面/tmp/cxx14-113-worktrees/meta`（分支 `ver113/meta`，基线 1.1.2 `53e99d18`）
> 模块：`include/cxx14/type_traits/**`、`tests/unit/type_traits/**`
> 审计口径：`/home/wpx/桌面/tmp/cxx14-on-cxx98/接口属性审查范围.md`（P0/P1/P2 判级）+ `ATTRIBUTE-CHECKLIST.md` + `docs/test-contract/type_traits.md`
> 探针目录（不随库提交）：`/home/wpx/桌面/tmp/cxx14-111-probes/`（`tt_access14.cpp`、`tt_access98_cxx.cpp`/`_std.cpp`、`tt_access_cases/`）
> 构建目录：`/home/wpx/桌面/tmp/cxx14-113-build/meta-tt`（`-j3` 串行构建）

## 1. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **3（全部修复）** | ① `is_trivially_destructible` 对 **deleted / 不可访问的默认化析构**（及其已知界数组）判真，与 `is_destructible` 自相矛盾、与 C++14 std 相反（C++14 标准模式 GCC 实测 6 项失配；GCC legacy `__has_trivial_destructor` 对 deleted/private-defaulted dtor 返回真，Clang 内建路径正常）；② 老编译器回退档（GCC 5–9，无 `__is_constructible` 内建、`CXX14_TT_CONSTRUCT_EXPR_SFINAE` 档）上**私有/受保护转换构造函数与转换运算符**使 `is_constructible`/`is_convertible`/`is_assignable` **硬编译错误**（31 个访问形态用例中 16 个硬错误，违反 N1/N2「假阳性优先、绝不硬错误」策略）；③ 同档上 `is_trivially_*`/`is_nothrow_*` 构造/赋值判定与对应 `is_*` **相矛盾**（`PrivDtor` nothrow copy=1 而 copy=0；`Abstract` nothrow default/copy=1 而 default/copy=0；`int[3]` nothrow assign=1 而 assignable=0），违反 std「trivial/nothrow ⇒ 可行」定义 |
| P1 / B（登记，不改） | 4 类 | ① GCC 4.4–4.9（无 `CXX14_TT_CONSTRUCT_EXPR_SFINAE`）残余：私有转换构造/转换运算符仍可能硬错误、`explicit` 构造 `is_constructible` 假阴性（语言/前端边界，表达手段不足）；② C++98 无 deleted 函数：派生类隐式拷贝构造因私有基类拷贝而不可用时 `is_constructible<Derived,const Derived&>` 判真（BUG-TT-003 家族）；③ 老编译器回退档既有 B 近似（非平凡类可析构保守假、const/引用成员赋值假阳性、私有/保护基类转换假阳性、`declval` 左值近似导致 `is_constructible<RefMember,int>` 假阳性）；④ 无界数组 `is_trivially_destructible<int[]>` 按契约 §2.3 保持判真（std UB 域） |
| P2 | 1 | `include/cxx14/detail/platform/compiler/type_traits_probe.hpp` 中 `CXX14_TT_CONSTRUCT_EXPR_SFINAE` 的注释仍写「仅用于同型源拷贝构造近似」——本轮把该能力扩展到跨类型源直接初始化/隐式转换探针，注释建议在允许改平台头的轮次同步（本任务写作用域不含该头） |

源码改动集中在 `include/cxx14/type_traits/type_traits.hpp`（+252/−49）；新增 1 个单元测试 TU（4 TEST）；探针与实测证据见 §4–§6。

## 2. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/type_traits/type_traits.hpp` | 修改（+252/−49） | 见 §3 修复清单（1 处前向声明、4 组探针/实现、2 组公共 trait 取交） |
| `tests/unit/type_traits/special_member_access_test.cpp` | 新增 | 特殊成员/访问控制/析构判定的 12 项蕴含关系 + 稳定形态断言（4 TEST，纯 C++98，GLOB 自动注册，无 CMake 改动） |
| `docs/验证/1.1.3/type_traits.md` | 新增 | 本报告 |

## 3. P0 修复清单

### 3.1 P0-1：`is_trivially_destructible` 与可析构性取交 + 数组按元素递归

- **缺陷**：`trivial_dtor_impl` 仅取 `__is_trivially_destructible`（Clang/MSVC 档）或 GCC legacy `__has_trivial_destructor`（GCC 档），未要求 `is_destructible`。C++14 `[meta.unary.prop]`：`is_trivially_destructible<T>` = `is_destructible<T>` 为真且析构平凡。GCC 的 `__has_trivial_destructor` 对 `~T() = delete` 与「私有/受保护 `= default` 析构」返回**真**（实测 GCC 15：`__has_trivial_destructor(DelDtor)=1`、`std::is_trivially_destructible<DelDtor>=0`）。
- **修复**（`type_traits.hpp:124` 前向声明 `is_destructible`；`3396-3435` `trivial_dtor_impl_base` + `trivial_dtor_dispatch`；`4653` 公共 trait 改接 dispatch）：
  - 类/联合：`(!(is_class||is_union) || is_destructible<T>::value) && 平凡析构内建`；
  - 已知界数组：`trivial_dtor_dispatch<T[N]> : trivial_dtor_dispatch<T>`（元素递归；修正 `DelDtor[2]`、`PrivDefaultedDtor[2]` 判真）；
  - 无界数组：按契约 §2.3 登记保持判真（UB 域，未改）；非类/标量语义不变。
- **修复前/后**（`tt_access14.cpp`，同一 TU 对拍 std，1617 项；g++ 15 `-std=c++11/14`）：

| 表达式 | 修复前 cxx14 | std（g++15） | 修复后 cxx14 |
|---|---|---|---|
| `is_trivially_destructible<DelDtor>`（`~DelDtor() = delete`） | **1** | 0 | 0 |
| `is_trivially_destructible<DelDtorPub>` | **1** | 0 | 0 |
| `is_trivially_destructible<DelDtor[2]>` | **1** | 0 | 0 |
| `is_trivially_destructible<PrivDefaultedDtor>`（私有 `= default` 析构） | **1** | 0 | 0 |
| `is_trivially_destructible<ProtDefaultedDtor>` | **1** | 0 | 0 |
| `is_trivially_destructible<PrivDefaultedDtor[2]>` | **1** | 0 | 0 |

修复前 g++ 1617 项中 6 项失配（clang 0 项，因 Clang 内建对 deleted 返回假）；修复后 **g++/clang × C++11/C++14 四组均 0 失配**。C++98 可表达面：私有/受保护析构（非平凡）各档仍判假，`is_destructible`/平凡析构形态由新增单元测试锁定。

### 3.2 P0-2：老编译器回退档的私有转换构造函数/转换运算符硬错误

- **缺陷**：`constructible1_class_approx`（目标类、源不同型）与 `is_convertible_class_same_source_impl`（源不同型）使用 `constructible_ref_probe_safe`（`test(const To&)` 引用绑定探针）。当转换为**私有/受保护转换构造函数**，或源类有**私有/受保护转换运算符**（`is_convertible<PrivConvOp,int>` 走 `is_convertible_probe` 的 `test(To)` 按值探针）时，重载决议中的访问错误在 GCC 5–9 回退档**不参与替换失败 → 硬编译错误**。实测 31 个访问/特殊成员单测用例中 **16 个硬错误**（修复前；GCC 5–9 回退档模拟）。修复前 1.1.2 基线同样硬错误（本缺陷为既有缺陷，非本轮回归）。
- **修复**（`type_traits.hpp:2308-2402` 新增探针；`2545` 值目标选择；`2610`/`3253` 接线）：
  - 新增 `constructible1_direct_init_expr`：`__typeof__(To(declval<From>()))` 直接初始化表达式 SFINAE（explicit 构造参与、访问错误在 `__typeof__` 直接上下文为替换失败）→ `is_constructible` 语义；
  - 新增 `is_convertible_implicit_expr`：`__typeof__(implicit_conversion_sink<To>(declval<From>()))`（实参按值传递 = 复制初始化：explicit 构造不参与、访问检查参与）→ `is_convertible` 语义；
  - `is_convertible_value_probe`：非「非 const 左值引用」目标统一走隐式表达式探针（覆盖类/标量/指针/成员指针目标；`const T&` 目标同走）；引用目标的右值/左值分派保持既有机制不变；
  - 两个新探针均保留 `is_abominable_function<From>` 安全分派为假（1.1.2 修复不回退）；无 `CXX14_TT_CONSTRUCT_EXPR_SFINAE` 档回退旧引用/按值探针。
- **修复前/后**（`tt_access_cases/` 31 个单 trait TU，GCC 5–9 回退档模拟；修复前 16 个编译失败）：

| 用例（修复前硬错误 → 修复后值 = std） | std | 修复前 | 修复后 |
|---|---|---|---|
| `is_constructible<PrivCtorArg,int>` / `<PrivCtorArg,long>` | 0 | 硬错误 | 0 |
| `is_constructible<PrivCtorFromDouble,double>` / `<...,int>` | 0 | 硬错误 | 0 |
| `is_convertible<int,PrivCtorArg>` / `<int,PrivCtorFromDouble>` | 0 | 硬错误 | 0 |
| `is_convertible<PrivConvOp,int>` / `<PrivConvOp,double>` / `<PrivConvOp&,int>` / `<ProtConvOp,int>` | 0 | 硬错误 | 0 |
| `is_constructible<int,PrivConvOp>` / `<double,PrivConvOp>` | 0 | 硬错误 | 0 |
| `is_assignable<int&,PrivConvOp>` | 0 | 硬错误 | 0 |
| `is_constructible<PrivCharPtr,const char*>`、`is_convertible<const char*,PrivCharPtr>`、`is_convertible<char[3],PrivCharPtr>` | 0 | 硬错误 | 0 |

修复后该 31 用例：**硬错误 0**；与 std 的差异仅 3 项（均为已登记 B：`is_constructible<DerivedCopy,const DerivedCopy&>` C++98 无 deleted 边界 1 项；私有/保护基类指针转向量 2 项，契约 §7 #10）。C++14 标准模式 31 例全部与 std 一致（0 失配）。附带收益：GCC 5–9 回退档 `is_constructible<ExplicitCtor,int>` 由假阴性 0 变为精确 1（修复前 0 → 修复后 1 = std），`is_convertible<int,ExplicitCtor>` 仍为 0。

### 3.3 P0-3：`trivially_*`/`nothrow_*` 构造/赋值必须蕴含对应 `is_*` 可行判定

- **缺陷**：`is_trivially_*`/`is_nothrow_*` 直接取 legacy 内建（`__has_trivial_*`/`__has_nothrow_*`）或 builtin，未与对应可行判定取交。std 定义：`is_{trivially,nothrow}_constructible<T,Args>` = `is_constructible<T,Args>` &&（平凡/不抛）；赋值、`is_default/copy/move_*` 同。GCC 5–9 回退档实测矛盾（修复前）：

| 表达式 | 修复前 cxx14 | 对应可行判定 | std | 修复后 |
|---|---|---|---|---|
| `is_nothrow_copy_constructible<PrivDtor>` | **1** | `is_copy_constructible` = 0 | 0 | 0 |
| `is_nothrow_default_constructible<Abstract>` | **1** | `is_default_constructible` = 0 | 0 | 0 |
| `is_nothrow_copy_constructible<Abstract>` | **1** | `is_copy_constructible` = 0 | 0 | 0 |
| `is_nothrow_copy_assignable<int[3]>` | **1** | `is_assignable<int(&)[3],const int(&)[3]>` = 0 | 0 | 0 |

- **修复**（公共 trait 层取交，构造族 `type_traits.hpp:4568,4579,4741,4752` 及 0–8 元特化；赋值族 `4611,4622,4785,4795` 及 move 分支）：
  - `is_trivially_constructible<T,A...>`、`is_nothrow_constructible<T,A...>`（0–8 元全部特化）：AND 对应 `is_constructible<T,A...>`；
  - `is_trivially_{default,copy,move}_constructible`、`is_nothrow_{default,copy,move}_constructible`：AND 对应 `is_{default,copy,move}_constructible`（C++98 档 move 与 copy 同值继承）；
  - `is_trivially_assignable<T,U>`、`is_nothrow_assignable<T,U>` 及 copy/move 变体：AND 对应 `is_assignable` / `is_{copy,move}_assignable`；
  - `is_trivially_destructible`/`is_nothrow_destructible` 已在 P0-1 / 既有数组分派中满足蕴含（本轮由蕴含测试统一锁定）。
- **修复后**：上述矛盾全部消失；全量 835 项 C++98 对拍矩阵中无「trivial/nothrow 真而可行假」的内部矛盾；老回退档剩余差异均为已登记 B 类近似（§5）。

## 4. 审计范围与方法

- **类型夹具**（C++14 标准模式，`tt_access14.cpp`）：`= delete` 默认/拷贝/移动/赋值/析构（含 public/私有、virtual 变体）、`= default` 全特殊成员/析构、私有/受保护默认/拷贝/移动/赋值/析构/带参构造、`explicit` 构造/转换/拷贝/移动、抽象类（默认/受保护/私有构造）、虚析构、`noexcept(false/true)` 析构、引用/const 成员、move-only/copy-only、私有/受保护/歧义/虚基派生、union with deleted member、私有虚拟/删除虚拟析构，共 42 个基础对拍类型 + 补充夹具（私有/受保护默认析构、删除析构数组元素等）。
- **判定项**（1617 检查 = 42 类型 × 27 项一元 + 42 类型 × 11 组二元 + 21 组跨类型/基类/转换函数/数组专项）：27 项一元 trait（`is_{default,copy,move}_constructible`、`is_{copy,move}_{assignable}`、`is_destructible` 及对应 `nothrow`/`trivially` 变体、`is_trivially_copyable`、`is_standard_layout`、`is_trivial`、`is_empty`、`is_polymorphic`、`is_abstract`、`has_virtual_destructor`、`is_class`、`is_union`）。
- **C++98 对拍**（`tt_access98_cxx.cpp` vs `tt_access98_std.cpp`，同一 C++98 夹具的 C++14 std 孪生）：36 个夹具类型、**835 项**（一元 22 项/类型 + 二元 8 组/类型 + 跨类型/基类/私有访问专项）；正常 C++98 与 GCC 5–9 回退档模拟（`-D'__has_builtin(x)=0'` + `CLASSIC/TRIVIAL/STANDARD_LAYOUT/TRIVIALLY_*/TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE/UNDERLYING_TYPE/DEFAULT_CONSTRUCT_PROBE`，对齐真实 GCC 5–9 能力宏集）各跑一遍。
- **访问形态矩阵**（`tt_access_cases/`）：31 个单 trait TU，分别在 C++14 标准模式、正常 C++98、GCC 5–9 回退档模拟下对 1.1.2 基线头与修复头两两对照（值 + 编译性）。
- **蕴含关系单元测试**：`special_member_access_test.cpp`（12 项蕴含 × 24 夹具 + 稳定绝对形态 + 有界数组递归），在 g++/clang C++98、GCC 5–9 模拟、CLASSIC 档下验证，并在 1.1.2 基线头上验证"修复前失败"。

## 5. 残余 B 类边界（登记，不伪造/不硬错误化）

| # | 形态 | 修复后表现 | 依据/处置 |
|---|---|---|---|
| B-1 | GCC 4.4–4.9（无 `CXX14_TT_CONSTRUCT_EXPR_SFINAE`）的私有转换构造/转换运算符 | 新探针回退旧引用/按值探针 → 访问错误仍可能硬错误；`is_constructible<ExplicitCtor,int>` 仍假阴性 | 能力头注释已登记「访问性错误在 GCC 4.4.7/老 Clang 上仍可能硬错误，按 B 类近似登记」；无表达式 SFINAE 无法安全消除。本机 GCC 15 无法模拟「无 expr SFINAE」档，故此档仅按宏回退路径静态核对（`is_convertible_value_probe` 的 `#else` 分支），未实测 4.4 机器 |
| B-2 | `is_constructible<DerivedCopy,const DerivedCopy&>`（基类拷贝私有） | C++98（正常与回退档）判 1，std 判 0 | C++98 无 deleted 函数/隐式删除语义（BUG-TT-003 家族，契约 §7 #4）；C++14 标准模式判 0 精确 |
| B-3 | 私有/受保护基类的指针/引用转换（回退档） | 判 1（假阳性），std 判 0 | 契约 §7 #10「假阳性优先、绝不硬错误」；正常 C++98（GCC 13+ 内建）与 C++14 标准模式精确判 0 |
| B-4 | `is_constructible<RefMember,int>`（回退档） | 判 1，std 判 0 | 本轮直接初始化表达式探针沿用 `declval<T>()` 左值近似（契约 A52/§7 #15）：`int&` 可绑 `int&` 成员；正常/内建档精确判 0 |
| B-5 | 非平凡类可析构/不抛析构（C++98 档） | 保守假阴性（如 `VirtualDtor`/`NonTrivialDtor` 的 `is_destructible`=0） | 契约 §2.1 #3（GCC C++98 档无析构表达式探针）；C++14 标准模式精确 |
| B-6 | const/引用成员类赋值（C++98 档） | `is_copy_assignable` 假阳性 1、`is_trivially_copyable` 保守 0 | BUG-TT-003/§2.1 #2/#4 已登记方言边界；本轮取交不改变该 FP（`is_assignable` 仍为 1） |
| B-7 | 无界数组 `is_trivially_destructible<int[]>` / `<int[][4]>` | 保持判真（std 判 0） | 契约 §2.3 UB 域登记行为，未改；`is_destructible<int[]>` 保持假（与 std 一致） |
| B-8 | QoI：GCC C++98 档 `__is_trivially_copyable(RefMember/ConstMember)` 为 0（C++14 档内建为 1） | `is_trivially_copyable` 跟随内建判 0，std C++14 判 1 | 编译器内建按语言模式取值差异（实测 GCC 15：C++98 0 / C++14 1），非本库逻辑；C++14 标准模式精确 |

## 6. 验证证据

### 6.1 对拍矩阵

| 矩阵 | 修复前 | 修复后 |
|---|---|---|
| `tt_access14.cpp`（C++14 标准模式，1617 项，g++/clang × C++11/14） | g++ 6 项失配（均为 `is_trivially_destructible` deleted/私有默认析构）；clang 0 | **0 失配（四组）** |
| `tt_access98_cxx.cpp` vs std（835 项，正常 C++98） | — | 20 项差异，全部为 §5 已登记 B（析构保守、const/引用成员赋值 FP、trivially_copyable 编译器档、DerivedCopy） |
| 同上，GCC 5–9 回退档模拟 | 硬错误（私有转换构造/转换运算符）；`oldvals` 示 4 项矛盾（PrivDtor nothrow_copy、Abstract nothrow_default/copy、int[3] nothrow_assign） | 编译通过；23 项差异全部为 §5 已登记 B；无内部矛盾 |
| `tt_access_cases/`（31 项单 trait TU）GCC 5–9 回退档 | **16 项硬错误** | 硬错误 0；3 项 B 类值差异（DerivedCopy、私有/保护基类指针转向量） |
| `tt_access_cases/` C++14 标准模式 | — | **31/31 与 std 一致** |

### 6.2 1.1.2 修复回归（不回退）

| 探针 | 结果 |
|---|---|
| `tt_ref14.cpp`（C++14 左右值/ref 对拍） | 1054 项 **0 失配** |
| `tt_cv_matrix.cpp`（cv 矩阵） | 2230 项 2 项（`declval` 左值，A52 既有登记） |
| `abom_fallback.cpp`（abominable 硬错误回归，GCC 回退档） | 0 error（1.1.2 修复有效） |
| `abom_refq.cpp`（ref 限定 abominable，`-std=c++11` 回退档） | 0 error |
| `tt_ref98_cxx.cpp` vs std（578 项） | 正常 C++98：2 项（多态类析构保守，既有登记）；回退档模拟：6 项（均为 §5 类 B 近似） |

### 6.3 新单元测试回归证明

`tests/unit/type_traits/special_member_access_test.cpp`（4 TEST，12 项蕴含 × 24 夹具 + 稳定形态 + 有界数组）：

| 配置 | 修复头 | 1.1.2 基线头 |
|---|---|---|
| g++ 15 `-std=c++98` 正常 | PASS（4/4） | PASS（4/4；C++98 正常档走内建/精确路径，缺陷不显现） |
| clang 22 `-std=c++98` 正常 | PASS（4/4） | — |
| GCC 5–9 回退档模拟 | **PASS（4/4）** | **FAIL**：编译期断言 `static_require<false>` 于 `check_special_member_invariants<PrivDtor>()`（`is_nothrow_copy_constructible`=1 而 `is_copy_constructible`=0）；`int[3]` 赋值蕴含同样违反 |
| CLASSIC 档（去掉 GCC5 版本宏，保留表达式 SFINAE） | PASS（4/4） | — |

> 说明：C++98 单元测试无法拼写 `= delete`/`= default` 析构，P0-1 的 deleted/私有默认析构形态由 §6.1 的 C++14 标准模式探针锁定；P0-2 的私有转换构造/转换运算符在 GCC 4.4–4.9 无表达式 SFINAE 档仍为残余硬错误，若在单元测试无条件实例化会破坏 GCC 4.4 支持矩阵，故其回归证据由 §6.1 回退档矩阵（16 硬错误 → 0）与 §6.1 逐例对照承担。建议后续轮在 `tests/cxx14/type_traits/` 增加标准模式回归（本任务写作用域不含 `tests/cxx14`）。

## 7. 构建与测试（串行，`-j3`）

```bash
cmake -S /home/wpx/桌面/tmp/cxx14-113-worktrees/meta \
      -B /home/wpx/桌面/tmp/cxx14-113-build/meta-tt \
      -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-113-build/meta-tt -j3 \
      --target <type_traits 全部 unit/std14/regression 目标 + 新增 special_member_access_test>
ctest -R "type_traits" --output-on-failure
```

结果：**ctest -R type_traits 25 项全通过**（unit 13 + C++14 标准模式 10 + regression 2；含新增 `special_member_access_test` 1 TU / 4 TEST）。新测试在 g++/clang C++98 与两档回退模拟下 0 告警/0 失败。

门禁：`check_layout` / `check_license_headers` / `test_purity` / `layer_guard` / `platform_guard` / `check_contract_refs --module type_traits` / `fake_green_guard`（288/288 源对账）全部 PASS；负向用例 **46/46 PASS**。

## 8. 未纳入本轮 / 后续建议

- **GCC 4.4–4.9 残余访问硬错误**（§5 B-1）：无表达式 SFINAE 的语言/前端边界，无法在保持 C++98 兼容下安全消除；若后续提升最低 GCC 到 5 可自然关闭。
- **`tests/cxx14/type_traits` 标准模式回归**：P0-1（deleted/私有默认析构）与 P0-2（旧回退档私有转换构造）最直接的回归载体在标准模式/回退档；本任务写作用域仅 `include/cxx14/type_traits`、`tests/unit/type_traits`、`docs/验证/1.1.3`，未新增 `tests/cxx14` 文件。
- **能力头注释同步**（P2）：`type_traits_probe.hpp` 的 `CXX14_TT_CONSTRUCT_EXPR_SFINAE` 注释仍描述「仅同型源」，应更新为「同型源拷贝构造 + 跨类型源直接初始化/隐式转换探针」；该头不在本任务写作用域。
- **B-7 无界数组 UB 域行为**、**B-8 GCC C++98 内建取值差异**：保持登记，不改。
