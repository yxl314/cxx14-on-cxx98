# 1.1.5 cstddef：noexcept / throw / 异常规范审计

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.5 / **noexcept / throw / 异常规范** |
| 模块 | cstddef（公开头 `include/cxx14/cstddef.hpp`；平台头 `include/cxx14/detail/platform/compiler/stddef.hpp`；依赖 `type_traits` 的 `is_nothrow_*` 分档） |
| 基线 / worktree / 分支 | `84acc17ae` / `/home/honor/桌面/tmp/cxx14-115-worktrees/cstddef` / `ver115/cstddef` |
| 参考 | vendored GCC 6.4 `<cstddef>`（`third_party/gcc-6.4/include/c++/6/cstddef`）；C++14 [cstddef.syn]/[meta.unary.prop]/[meta.rel]；宿主 libstdc++（g++ 13.3.0、clang++ 18）`std::max_align_t` 与 `std::is_nothrow_*`；1.1.4 `type_traits` 回退档实测（`docs/验证/1.1.4/type_traits.md` §5 B-1） |
| 审计范围 | `include/cxx14/cstddef.hpp`、`include/cxx14/detail/platform/compiler/stddef.hpp`、`tests/unit/cxx14/cstddef*`、`tests/cxx14/cstddef*`、`tests/negative/cxx14/cstddef*`、本报告 |
| 结论 | **P0 = 0，P1 = 0，P2 = 2**。cstddef 公开面是宿主 C 头透传 + 1 个聚合 POD + 2 个标量别名 + 宏，**无用户声明的函数/构造函数/析构函数/赋值运算符** → 无 `noexcept`/`throw()` 异常规范载体可错。`max_align_t` 的全部隐式特殊成员平凡且 `noexcept(true)`，C++14 模式与 `std::is_nothrow_*` 对拍 42/42 一致；`size_t`/`ptrdiff_t` 为宿主标量别名、不抛族一致；`nullptr_t`/`byte` 为既有 C 类不提供（负向固化） |
| 源码改动 | **无**（P0=0，不改 `cstddef.hpp` / `stddef.hpp`，不触碰 type_traits 与其它模块头） |
| 新增测试 | ① `tests/cxx14/cstddef/cstddef_cxx14_a5_nothrow_test.cpp`（C++14 标准模式对拍，4 TEST）；② `tests/unit/cxx14/cstddef_nothrow_test.cpp`（纯 C++98 跨档稳定值，5 TEST）；③ `tests/negative/cxx14/neg_cstddef_nullptr_t_not_exported.cpp`；④ `tests/negative/cxx14/neg_cstddef_byte_not_exported.cpp` |
| 验证结果 | ctest `-R cstddef` **7/7 PASS**（含新增 2 个 target：#111 5 tests、#317 4 tests）；负向运行器 `--filter cstddef` **2/2 PASS（FAIL 0）**；探针 p1 42/42（g++13 与 clang18 输出一致）、p2 正常档 0 差异 / CLASSIC 模拟 3 项 B-1 差异；purity(cxx14) 8/8、license `bad=0`、include 粒度 PASS、contract(cxx14) 5/5；严格旗标语法检查 0 告警 |
| 跨模块 | GCC 5–12 回退档 `is_nothrow_move_*` / `is_nothrow_assignable` 保守假阴性属 type_traits 1.1.4 已登记 B-1；本模块 C++14 测试按 `CXX14_TEST_TT_A4_NOTHROW_EXACT` 能力档降级（见 §7） |

## 1. 审计口径与 P 级定义

- **重点（本模块）**：`max_align_t` 的异常规范（隐式默认/拷贝/移动构造、拷贝/移动赋值、析构）、聚合与 `constexpr`；`size_t`/`ptrdiff_t`/`nullptr_t`/`byte` 的公开面与异常规范；`offsetof`/`NULL` 宏；C++14 `std::is_nothrow_*` 对拍；旧编译器能力分档真实性。
- **P 级（本版口径）**
  - **P0**：trait 声称 nothrow 而实际可抛（或反之）；析构/move/赋值异常规范错误；`noexcept`/`throw()` 边界使真实异常穿透/终止；C++14 下公开面与标准矛盾。
  - **P1/B**：C++98 语言载体边界（无 `noexcept` 关键字/右值引用）、实现定义布局（B13）、type_traits 回退档已登记的近似（B-1 等）；登记不改本模块头。
  - **P2**：专项测试缺口、能力分档证据/报告补全、负向固化。
- **对照方式（四轨）**
  1. **源码与语义审查**：cstddef 公开面无用户函数 → 无异常规范声明；`max_align_t` 为 4 个公开标量成员的聚合（无用户构造/析构/赋值）→ 隐式特殊成员全部平凡且 `noexcept(true)`（C++11+；C++98 无 `noexcept` 关键字，语义为不抛）。
  2. **C++14 标准模式对拍**：本机 g++ 13.3 / clang++ 18 `-std=c++14`，探针 p1 与 C++14 gtest TU 对 `std::is_nothrow_*` 逐值 + `noexcept(...)` 表达式 + `constexpr` 对象。
  3. **C++98 跨档**：纯 C++98 单测锁定跨档稳定值；探针 p2 在 C++98 模式对拍内建/经典回退；CLASSIC 模拟（`__has_builtin=0` + `CXX14_TT_CLASSIC`）核对近似方向。
  4. **负向**：`nullptr_t`、`byte` 名不得出现在 `cxx14::` 作用域（必须编译失败）。
- **探针位置**（桌面 tmp，不入库）：`/home/honor/桌面/tmp/cxx14-115-probes/cstddef/`（`p1_cxx14_matrix.cpp`、`p2_cxx98_traits.cpp`、`strict_hdr.cpp` 及 `p1_g++.out`/`p1_clang++.out`/`p2_*.out`）；构建目录 `/home/honor/桌面/tmp/cxx14-115-builds/cstddef`。

## 2. C++14 规范清单与对照表

### 2.1 公开面与异常规范载体盘点

| 公开实体 | 形态 | 用户声明的异常规范 | C++14 语义 | 等级 |
|---|---|---|---|---|
| `cxx14::max_align_t` | 4 公开标量成员的聚合（`long double`/`long long`/`void*`/函数指针），隐式特殊成员 | **无**（无用户声明函数） | 默认/拷贝/移动构造、拷贝/移动赋值、析构全部隐式、平凡、`noexcept(true)`；聚合初始化/值初始化不抛 | A |
| `cxx14::size_t` / `cxx14::ptrdiff_t` | 宿主 `std::size_t`/`std::ptrdiff_t` 的 `using` 别名（`std::is_same` 为真） | 无（标量） | 标量类型，平凡；四类构造/赋值/析构不抛 | A |
| `cxx14::nullptr_t` | **不提供**（C 类政策，1.1.4 登记；C++14 `std::nullptr_t` 由 std 提供） | — | 负向用例锁定不可见 | C |
| `cxx14::byte` | **不提供**（C++17 设施，超出 C++14 目标） | — | 负向用例锁定不可见 | C |
| `offsetof` / `NULL` / `offsetof` 类宏 | 宿主 C 头宏透传（测试可选 `CXX14_TEST_HOST_FIRST`/`LIB_FIRST`） | 无（宏） | 与宿主 std 宏同源 | A |

> cstddef 没有类外函数声明 → 无 `throw()` 动态异常规范、无 `noexcept(false)` 析构、无 `=delete` 成员、无移动/交换/分配器函数可审。这些形态的异常规范审计归 `type_traits` 与其它模块（§7 跨模块）。

### 2.2 `max_align_t`：C++14 nothrow 族对拍（cap=1 实测）

| # | trait / 表达式（`M = cxx14::max_align_t`） | cxx14 | `std` 同类项 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | `is_nothrow_default_constructible<M>` | 1 | 1 | A | p1、C++14 TU、C++98 单测 |
| 2 | `is_nothrow_copy_constructible<M>` | 1 | 1 | A | 同上 |
| 3 | `is_nothrow_move_constructible<M>` | 1 | 1 | A（cap=1；cap=0 见 §5 B-1） | p1、C++14 TU gated |
| 4 | `is_nothrow_copy_assignable<M>` | 1 | 1 | A | p1、C++14 TU、C++98 单测 |
| 5 | `is_nothrow_move_assignable<M>` | 1 | 1 | A（cap=1；cap=0 见 B-1） | p1、C++14 TU gated |
| 6 | `is_nothrow_destructible<M>` | 1 | 1 | A | p1、C++14 TU、C++98 单测 |
| 7 | `is_nothrow_constructible<M>` / `<M, const M&>` | 1 / 1 | 1 / 1 | A | p1、C++14 TU |
| 8 | `is_nothrow_constructible<M, M>` / `<M, M&>` | 1 / 1 | 1 / 1 | A（cap=1；cap=0 为 B-1） | C++14 TU gated |
| 9 | `is_nothrow_constructible<M, int>` / `<M, long double>` / `<M, const M&, int>` / `<M, long double, long long, void*, fnptr>` | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | A | C++14 聚合不能括号构造，与 std C++14 一致 |
| 10 | `is_nothrow_assignable<M&, const M&>` / `<M&, M&>` / `<M&, M>` | 1 / 1 / 1 | 1 / 1 / 1 | A（cap=1；cap=0 为 B-1） | p1、C++14 TU gated |
| 11 | `is_nothrow_assignable<M&, int>` | 0 | 0 | A | p1、C++14 TU |
| 12 | `is_nothrow_assignable<M, const M&>`（右值目标；类赋值运算符可被右值调用） | 1 | 1 | A（cap=1；cap=0 为 B-1） | C++14 TU gated；std 同为 1 |
| 13 | 平凡/布局家族 `is_trivial` / `is_standard_layout` / `is_trivially_copyable` 与可用性族 `is_default_constructible`/`is_copy_constructible`/`is_move_constructible`/`is_copy_assignable`/`is_move_assignable`/`is_destructible` | 全 1 | 全 1 | A | p1、C++14 TU、既有 1.1.3/1.1.4 单测 |
| 14 | 析构族数组/cv/引用/指针/函数指针：`is_nothrow_destructible<M[2]>`、`<const M>`、`<volatile M>`、`<M&>`、`<M*>`、`<void(*)()>` | 全 1 | 全 1 | A（A3 exact 档） | C++14 TU（按 `CXX14_TEST_TT_A3_EXACT` 分档） |
| 15 | 标量别名：`size_t`/`ptrdiff_t` 默认/拷贝构造、拷贝赋值、析构 | 全 1 | 全 1 | A | C++14 TU、C++98 单测（§2.4） |

### 2.3 `constexpr` / 聚合初始化 / `noexcept(...)` 表达式

| 场景 | 结果 | 等级 |
|---|---|---|
| `noexcept(M{})`、`noexcept(M())`、`noexcept(M{1.0L, 2LL, nullptr, nullptr})` | 均 `true` | A |
| `noexcept(M(declval<const M&>()))`、`noexcept(M(declval<M&>()))`、`noexcept(declval<M&>() = declval<const M&>())`、`noexcept(declval<M&>() = declval<M&>())`、`noexcept(declval<M&>().~M())` | 均 `true` | A |
| `constexpr M empty = {};`、`constexpr M full = {1.0L, 2LL, nullptr, nullptr};` | 严格旗标下编译通过（字面类型、常量初始化可用） | A（GCC 6.4 / C++14 std 同口径；C++98 无 `constexpr` 关键字，为语言边界） |
| 运行期 `M{}` / `M()` / 拷贝构造 / 赋值 / 析构 | `EXPECT_NO_THROW` 全通过；`noexcept` 表达式 `true`，与 trait 声称一致 | A |
| 对齐载体：`alignof(M) >= alignof(long double/long long/void*/fnptr/std::max_align_t)` | 全部成立（实测 `alignof M=16`，`sizeof M=48`） | A（语义）；布局差异见 B-2 |

### 2.4 标量别名（`size_t` / `ptrdiff_t`）

- `std::is_same<cxx14::size_t, std::size_t>`、`std::is_same<cxx14::ptrdiff_t, std::ptrdiff_t>` 为真；`remove_cv` 类型对拍一致（C++14 TU）。
- 标量不抛族：默认构造、拷贝构造、拷贝赋值、析构在 g++13/clang18 C++14 与 C++98 单测全为 1；移动构造/移动赋值在 C++14 cap=1 为 1（cap=0 回退档为 B-1，按 `CXX14_TEST_TT_A4_NOTHROW_EXACT` 分档），在 C++98 档「移动即拷贝」为 1（契约 B12/B21，与 `is_nothrow_copy_*` 同值）。
- 与 `std` 对拍：p1 中 `size_t`/`ptrdiff_t` 6 族与 std 逐值一致；`std::is_nothrow_*<std::max_align_t>` 与 cxx14 同值（均 trivial → 全 1）。

### 2.5 旧编译器能力分档（真实档位与实测/依据）

| 档位 | 判定依据（`type_traits_probe.hpp`） | cstddef 相关语义 | 证据 |
|---|---|---|---|
| Clang 3+ / GCC 10+（`__has_builtin` 逐项）；GCC 13+/Clang + MSVC | `__is_nothrow_constructible`/`__is_nothrow_assignable` 等内建可得（GCC 13 实测全量 1，MSVC 全量内建）；MSVC 19.x 恒现代集 | C++14 精确（A3=1/A4 nothrow=1）；cstddef C++14 TU cap=1 路径 | p1（g++13/clang18 42/42）；CMake 探针 `A3=1 A4_move=1 A4_nothrow=1` |
| **GCC 5–9**（无 `__has_builtin`，经典 `__has_nothrow_*` 回退） | `CXX14_TT_CLASSIC=1`；`NOTHROW_CONSTRUCTIBLE`/`NOTHROW_ASSIGNABLE` 未定义 | 默认/拷贝构造、拷贝赋值、析构不抛判定精确；`is_nothrow_move_*`、非拷贝形态 `is_nothrow_constructible`、全部 `is_nothrow_assignable` 保守假阴性（type_traits 1.1.4 **B-1**） | 1.1.4 `type_traits` 报告 §5 B-1（g++5/7/9 实测 main 65–68 项 nothrow_move）；p2 CLASSIC 模拟 3 项差异（§2.6） |
| **GCC 10–12**（`__has_builtin` 有 `__is_constructible`/`__is_assignable`，无 `__is_nothrow_*`） | `CXX14_TT_CONSTRUCTIBLE=1`/`ASSIGNABLE=1`，`NOTHROW_*` 未定义（g++11.5 实测 `NOTHROW_CONSTRUCTIBLE=0`） | 同上：C++14 仅 nothrow_move 族保守（1.1.4 实测 g++11.5 main 68 项全为 nothrow_move），多实参构造精确；本模块 C++14 TU 按 `A4_NOTHROW_EXACT=0` 降级 | `docs/验证/1.1.4/type_traits.md` §5 B-1、`tests/cxx14/README.md`（g++11.5 A4 nothrow=0） |
| **GCC 4.4–4.9 / Clang 3.4/3.8（C++98 档）** | `CXX14_TT_CLASSIC=1`（GCC4.x 无表达式探针；Clang 旧 `__has_builtin` 对类型 trait 返回 0，走经典回退/`__is_*` 关键字） | C++98 无 `noexcept` 关键字；不抛族按 `__has_nothrow_constructor/copy/assign` + 平凡析构近似。cstddef **跨档稳定值**：默认/拷贝/移动（=拷贝）构造、拷贝/移动（=拷贝）赋值、析构、`is_nothrow_constructible<M>`、`<M, const M&>` 为 1；`<M,int>`、`<M, long double>` 为 0；标量 6 族为 1 | 纯 C++98 单测 `cstddef_nothrow_test.cpp`（5 TEST）只锁稳定正值/负值，不锁 B-1 近似项；p2 CLASSIC 模拟与 normal 仅 3 项差异（下述） |
| 任意 C++98（含 g++13/clang18 `-std=c++98`） | 无 `noexcept`/`decltype` 表达式探针（`CXX14_TT_CXX11=0`）；C++14 测试目录不注册（g++4.9 `__cplusplus` 为 201300L 等，见 `tests/cxx14/README.md`） | move 族=copy 族（契约 B12/B21）；`is_nothrow_destructible` 经典档按平凡析构近似（非平凡但 noexcept 的类会假阴性，属 type_traits 既有 B 类边界） | 纯 C++98 单测实际构建运行（g++13 `-std=c++98`）；p2 normal |

### 2.6 C++98 探针 p2 与 CLASSIC 模拟差异

`p2_cxx98_traits.cpp`（C++98 目标，29 行输出：sizeof/align、别名同型、21 项 trait）：normal 档 g++13 与 clang18 **0 差异**（`diff` 空）。CLASSIC 回退模拟（`CXX14_TT_CLASSIC=1`、`__has_builtin=0`）相对 normal 仅 3 项差异，均为**保守假阴性**（cxx14=0，std C++14 对应值为 1）：

| 项 | normal | CLASSIC 模拟 | 方向 / 等级 |
|---|---|---|---|
| `is_nothrow_constructible<M, M&>` | 1 | 0 | 保守假阴性；B-1（1 元近似仅认 `const M&` 拷贝形态） |
| `is_nothrow_assignable<M&, const M&>` | 1 | 0 | 保守假阴性；B-1（无 `__is_nothrow_assignable` 时恒 false） |
| `is_nothrow_assignable<M&, M&>` | 1 | 0 | 保守假阴性；B-1 |

其余 18 项 trait（含默认/拷贝/移动构造、拷贝/移动赋值、析构、`is_nothrow_constructible<M>`/`<M,const M&>`、负值 `<M,int>`、`<M&,int>`）与 normal 一致；**无任何假阳性**（trait 声称不抛但实际可抛）。

## 3. P0 判定：0 项（无修复）

- **异常规范载体**：cstddef 公开面无用户声明函数 → 不存在 `noexcept`/`throw()` 声明与实现不一致；`max_align_t` 隐式特殊成员按 C++14 全为平凡且 `noexcept(true)`。
- **trait 声称 nothrow ⇒ 可用且不抛**：`is_nothrow_*` 公开 trait 均与可用性族取交（源码审查 `type_traits.hpp` 公开定义：`is_nothrow_default_constructible = is_default_constructible && ...`、`is_nothrow_copy_* = is_copy_* && ...`、`is_nothrow_assignable = is_assignable && ...`；纯 C++98 单测 `NothrowClaimsImplyUsability` 锁定不变量）；`noexcept(...)` 表达式全部 `true` 与 trait 全 1 一致；C++14 对拍 42/42 无假阳性。
- **移动/析构**：隐式移动=拷贝（平凡），`is_nothrow_move_*` 在 cap=1/现代档为 1；C++98 档 move=copy 语义等价（契约 B12/B21）；析构 `noexcept(true)`、`is_nothrow_destructible<M>` 全档 1。
- **`throw()` 边界**：cstddef 无 `throw()` 函数声明（宿主头仅宏/typedef/聚合）；不存在 `throw()` 内可抛调用。
- 结论：cstddef **无 P0**；不修改任何公开头/平台头。

## 4. P1 / B 登记边界（登记不改）

| 编号 | 边界 | 说明 / 方向 |
|---|---|---|
| **B-1** | GCC 5–12 回退档 nothrow move / nothrow assignable 保守假阴性 | type_traits 1.1.4 已登记（`docs/验证/1.1.4/type_traits.md` §5 B-1）：无 `__is_nothrow_constructible/_assignable` 内建时 `nothrow_assign_impl` 恒 false、1 元近似只认 `const M&`。cstddef C++14 TU 用 `CXX14_TEST_TT_A4_NOTHROW_EXACT` 分档降级（cap=0 不锁正值、不硬编码）；C++98 单测只锁跨档稳定值。type_traits 1.1.5 分支已补 `noexcept` 表达式探针使 GCC 5–12 精确（§7 跨模块） |
| **B-2** | `max_align_t` 布局与 std 不同（B13） | 宿主 g++13：`sizeof(cxx14::max_align_t)=48`、4 成员（首成员 `long double`）vs `sizeof(std::max_align_t)=32`、2 成员；`alignof` 均 16；不抛语义不受影响。实现定义布局，非异常规范缺陷 |
| **B-3** | C++98 无 `noexcept` 关键字/表达式/`constexpr` | C++98 档不写 `noexcept(...)` 对拍（探针与 C++14 测试仅在 C++14 模式运行）；C++98 单测以旧内建/平凡性近似及运行期可用性锁定。C++98 析构保守近似（非平凡但 noexcept 的析构判假）属 type_traits 既有 B 类边界 |
| **B-4** | `constexpr` 聚合对象仅在 C++14 可写 | C++98 无 `constexpr`（语言级）；C++98 单测对应项为运行期聚合初始化/值初始化/拷贝/赋值/析构 |
| **C-1** | `cxx14::nullptr_t` 不提供 | 1.1.4 既有 C 类政策（cstddef 契约 #20）；C++11+ 标准模式由宿主 `std::nullptr_t` 提供的 `nullptr` 语义不受影响；负向用例固化 |
| **C-2** | `cxx14::byte` 不提供 | C++17 设施，超出 C++14 目标；负向用例固化 |
| N/A | 抽象类析构、`noexcept(false)` 析构、`=delete` 成员、显式构造、枚举、函数指针成员、不完整类型 | cstddef 公开面均无对应实体；`type_traits` 1.1.5 审计覆盖（§7） |

## 5. P2 与测试补充

| 编号 | 内容 | 处置 |
|---|---|---|
| **P2-1** | 1.1.4 未成组锁定 `max_align_t` 的 nothrow 族、`noexcept(...)` 表达式、`constexpr` 聚合、标量别名 nothrow、`nullptr_t`/`byte` 不可导出 | 本轮新增 4 文件：C++14 对拍 TU（4 TEST）、纯 C++98 单测（5 TEST）、2 个负向用例 |
| **P2-2** | 旧编译器回退档（GCC 5–12）的 C++14 能力分档证据 | C++14 TU 以 `CXX14_TEST_TT_A3_EXACT`/`CXX14_TEST_TT_A4_NOTHROW_EXACT` 常量分档（不写 `#if`/平台分支、不硬编码近似值），与 `tests/cxx14/README.md` 及 1.1.4 type_traits B-1 实测对齐；本机仅 g++13/clang18（两档 cap=1），**cap=0 降级路径为代码审查 + 1.1.4 实测依据，未在本机重跑真实 GCC 5–12**，已在 §6 如实记录（跨机矩阵时复核） |

### 新增/修改文件清单

| 文件 | 说明 |
|---|---|
| `tests/cxx14/cstddef/cstddef_cxx14_a5_nothrow_test.cpp` | 新增；C++14 标准模式；`CstddefCxx14A5` 4 TEST：`NothrowSpecsOfMaxAlignMatchStd`、`AggregateConstructionAssignmentAndDestroyAreNoexcept`、`CvArrayReferencePointerFormsFollowStd`、`SizeAndPtrdiffAliasesAreScalarNothrow`；含 25 条 VALUE_EQ + 18 条能力分档 VALUE_EQ_IF + 2 条 TYPE_EQ + 33 条 static_assert（合计 78 条编译期断言）与 4 个运行期 TEST |
| `tests/unit/cxx14/cstddef_nothrow_test.cpp` | 新增；纯 C++98；`CstddefNothrow` 5 TEST：`MaxAlignNothrowSpecialMemberTraitsAreTrue`、`MaxAlignNothrowConstructibleTraitsFollowAvailability`、`NothrowClaimsImplyUsability`、`ScalarAliasNothrowFamiliesAreTrue`、`MaxAlignSpecialMembersAreUsableAtRuntime` |
| `tests/negative/cxx14/neg_cstddef_nullptr_t_not_exported.cpp` | 新增负向；`cxx14::nullptr_t` 必须编译失败（NEG-EXPECT 命中未声明/非成员诊断，NEG-LINE 同源） |
| `tests/negative/cxx14/neg_cstddef_byte_not_exported.cpp` | 新增负向；`cxx14::byte` 必须编译失败 |
| `docs/验证/1.1.5/cstddef.md` | 本报告 |

> 负向文件采用既有 `neg_*` 命名约定（目录 `tests/negative/cxx14/`，模块首段 `cxx14` 与既有 `neg_apply_not_provided.cpp` 等一致）；目标范围 `tests/negative/cxx14/cstddef*` 以语义对应的 `neg_cstddef_*` 命名，如 lead 要求字面前缀可无痛改名。

## 6. 验证命令与结果（本机：Ubuntu 24.04 aarch64，g++ 13.3.0，clang++ 18）

```bash
# 配置（新构建目录，位于桌面 tmp，不入库）
cmake -S /home/honor/桌面/tmp/cxx14-115-worktrees/cstddef \
      -B /home/honor/桌面/tmp/cxx14-115-builds/cstddef -G Ninja \
      -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_COVERAGE=OFF \
      -DCXX14_ENABLE_API_GUARD=OFF -DCXX14_ENABLE_INFRA_TESTS=OFF
# → C++14 标准模式测试注册 14 个 TU；精确性探针：A3=1 A4_move=1 A4_nothrow=1

# 构建并运行 cstddef 全部 7 个 target（5 既有 + 新增 unit + 新增 cxx14）
ninja -C /home/honor/桌面/tmp/cxx14-115-builds/cstddef -j2 \
  tests/cxx14_test_unit_cxx14_cstddef_const_test \
  tests/cxx14_test_unit_cxx14_cstddef_implicit_test \
  tests/cxx14_test_unit_cxx14_cstddef_nothrow_test \
  tests/cxx14_test_unit_cxx14_cstddef_ref_test \
  tests/cxx14_test_unit_cxx14_cstddef_special_members_test \
  tests/cxx14_test_unit_cxx14_cstddef_test \
  tests/cxx14_test_cxx14_cstddef_cstddef_cxx14_a5_nothrow_test
ctest --test-dir /home/honor/桌面/tmp/cxx14-115-builds/cstddef -R cstddef --output-on-failure
# → 7/7 PASS（#111 unit nothrow 5 tests；#317 cxx14 A5 4 tests；其余 5 既有 PASS）

# 负向
cd /home/honor/桌面/tmp/cxx14-115-worktrees/cstddef
python3 tools/run_negative_tests.py --filter cstddef
# → 2 项 PASS，FAIL 0（neg_cstddef_byte_not_exported.cpp、neg_cstddef_nullptr_t_not_exported.cpp）

# 严格旗标语法检查（新增 TU；gtest include 为 third_party/googletest/include）
g++ -std=c++14 -Wall -Wextra -Werror -pedantic-errors -I include -I tests -I third_party/googletest/include \
    -fsyntax-only tests/cxx14/cstddef/cstddef_cxx14_a5_nothrow_test.cpp      # 0 诊断
clang++ -std=c++14 -Wall -Wextra -Werror -pedantic-errors ... 同上          # 0 诊断
g++/clang++ -std=c++98 ... tests/unit/cxx14/cstddef_nothrow_test.cpp        # 0 诊断

# 仓库门禁（与本模块/涉及目录相关）
python3 tools/test_purity.py --repo . --module cxx14        # 8 项，FAIL 0
python3 tools/check_license_headers.py --repo .             # total=856 ... bad=0
python3 tools/check_test_includes.py --repo .               # PASS
python3 tools/check_contract_refs.py --repo . --module cxx14 # 5 项，FAIL 0
```

- **探针对拍**（`/home/honor/桌面/tmp/cxx14-115-probes/cstddef/`）：
  - `p1_cxx14_matrix.cpp`（g++13/clang18 `-std=c++14`）：`total=42 fails=0`；两编译器输出逐字节一致；布局行 `sizeof M=48 S=32 alignof M=16 S=16`。
  - `p2_cxx98_traits.cpp`（g++13/clang18 `-std=c++98`）：normal 输出 0 差异；CLASSIC 模拟 3 项保守差异（§2.6）。
  - `strict_hdr.cpp`：公开头严格模式组合 6/6 零诊断。
- **构建环境限制**：本机无真实 GCC 4.4/4.8/5.4/7/9/11 与 MSVC；旧档结论基于 1.1.4 实测记录（g++ 多档）与模拟档，未在本机重新实测；C++14 TU 在 GCC 5–12 上按 `CXX14_TEST_TT_A4_NOTHROW_EXACT=0` 降级的运行期行为待跨机矩阵复核（预期 PASS：cap=0 正值断言均带 `cap==0 ||` 守卫，静态对拍退化为恒真）。

## 7. 跨模块发现与风险

1. **type_traits 回退档 B-1（最重要）**：cstddef worktree 基线 type_traits 为 1.1.4（GCC 5–12 无 `__is_nothrow_*` 内建 → `is_nothrow_move_constructible/assignable`、非拷贝形态 `is_nothrow_constructible`、全部 `is_nothrow_assignable` 保守假阴性）。本模块 C++14 TU 按能力宏分档，当前基线 cap=0 时仅验证降级路径不硬编码。type_traits 1.1.5 分支（`ver115/type_traits`）已新增 C++14 表达式探针 `nothrow_ctor_expr_probe`/`nothrow_assign_expr_probe` 并在 GCC 5–12 启用；**合并后 CMake 探针 `CXX14_STD14_A4_NOTHROW_EXACT` 在 GCC 5–12 上变 1，本模块 C++14 TU 将自动收紧为全量精确对拍（无需改测试）**，请在集成构建时确认 GCC 5/7/9/11 上 `cstddef_cxx14_a5_nothrow_test` 全绿。
2. **布局 B13 与 `max_align_t` 成员数**：cxx14 为 4 成员（`sizeof=48`），std 为 2 成员（`sizeof=32`），`alignof` 均 16；与 std 对拍时只比较异常规范/平凡性/对齐，不比较 `sizeof`/成员数；C++14 括号多参构造判定（`is_nothrow_constructible<M, long double,...>`）两侧均为 0，不受布局影响。
3. **`noexcept` 表达式对 `std::declval` 的 clang 告警**：clang `-Wunevaluated-expression` 对 `noexcept(declval<size_t&>() = declval<size_t>())` 报错（内置标量赋值有副作用），C++14 TU 已删除该条标量 `noexcept` 赋值断言（由 trait 对拍与运行期可用性覆盖）；类类型赋值/析构表达式 clang 无告警。其它模块若写 `noexcept(declval<标量&>() = ...)` 需注意同一告警。
4. **负向命名**：见 §5 注（`neg_cstddef_*` vs 范围字面 `cstddef*`），仅命名约定事项。
5. **C++14 测试目录自动注册**：新增 `tests/cxx14/cstddef/` 由 `tests/CMakeLists.txt` GLOB_RECURSE 自动注册（CTest #317），无需改 CMake；旧编译器（g++4.9 等）自动不注册 C++14 目录，不引入新红。

> **五机汇总轮补充（2026-12-19，MSVC x86）**：`CstddefConst.MaxAlignObjectAddressSatisfiesAbiAlignment` 的栈上 `max_align_t buffer[2]` 在 MSVC x86 上地址仅 4 字节对齐（宿主 x86 栈仅保证 4 字节，非库缺陷；静态存储数组与堆分配按对象对齐）。已改为堆分配 `new cxx14::max_align_t[2]` 验证对齐（并释放），静态 const 数组检查保留；断言不变。
