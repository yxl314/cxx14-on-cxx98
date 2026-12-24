# 1.1.10 / cstddef 验证报告（类型 / 成员 / 模板属性）

| 项 | 内容 |
| --- | --- |
| 版本 / 属性族 | 1.1.10 / 类型 · 成员 · 模板属性（类型属性、成员属性、模板属性审查） |
| 模块 | cstddef（协作模块；公开头 `cstddef.hpp` 与平台后端 `detail/platform/compiler/stddef.hpp`，本轮只读审计、零改动） |
| 任务 | task-249（owner `w118b-1`，分支 `ver1110/integration`） |
| 审查日期 | 2026-12-24 |
| 结论 | **P0 = 0 / P1 = 0 / P2 = 3 / B 新增 1 项（B-16）/ C、D 不变**；未改任何源码/平台头；`cxx14.md` 增量以 §6 精确文本交付 lead/umbrella 合并 |
| 测试 | 新增 `tests/cxx14/cstddef/cstddef_cxx14_type_attrs_test.cpp`（1 TU / 7 TEST / 128 `static_assert` / 8 标记）+ 4 条 C++14 负向 `neg_cstddef_*`；cstddef 全量 ctest 13/13 |
| 验证 | 独立 CMake/Ninja build + ctest 13/13；g++ 15.2.0 / clang++ 22.1.2 严格档 C++14 7/7、C++98 38/38、既有 cxx14 22/22；负向 20/20（cstddef 目录 3/3）；契约/纯净度/包含/许可/层/平台门禁全 PASS；i386 `-m32` ABI 探针 |
| 独立构建/探针目录 | `/home/wpx/桌面/tmp/cxx14-1110-cstddef-w118b-1/`（`build/`、`gt/`、`p_attr*`、`p_misc*`、`u98-*`、`x14-*`） |

## 0. 结论摘要

| 项 | 数值 | 说明 |
| --- | --- | --- |
| P0（模块内修） | **0** | 无声明/定义不符、无 ODR/链接缺陷、无强制可观察类型属性错误；`cstddef` 两个头本轮零改动 |
| P1（修） | **0** | 无 |
| P2（同步） | **3** | ① 新增 C++14 类型属性正测试（1 TU / 7 TEST / 128 `static_assert`）② 新增 4 条 C++14 负向 ③ 报告与 `cxx14.md` 精确增量（§6） |
| B（登记） | **+1**（B-16） | cstddef 1.1.10 类型属性锁 GCC 6.4 的 ABI/宿主漂移边界 |
| C / D | 不变 | `cxx14::nullptr_t`（C）、`byte`（C，C++17）、`is_pod`/`is_literal_type`/`is_final`（type_traits 的 D/C 类，不在 cstddef） |
| 测试 | +1 TU（7 TEST）、+4 负向 | cstddef：cxx14 `5+1 TU / 22 TEST` → `6+1 TU / 29 TEST`；`tests/negative/cxx14/` 16 → 20 条；负向总数 cstddef 相关 23 条（cxx14 20 + cstddef 3） |

关键判断：`cstddef` 的公开面在 1.1.10 未被改动（`include/cxx14/cstddef.hpp` 52 行、`include/cxx14/detail/platform/compiler/stddef.hpp` 72 行，`git status` 无改动）。审计与实测确认：`cxx14::size_t`/`cxx14::ptrdiff_t` 与宿主 `::std::size_t`/`::std::ptrdiff_t` **同型**（`using` 转发）；`cxx14::max_align_t` 为 4 公开成员的 POD 聚合（平凡、标准布局、字面类型、非多态、无用户构造函数、对齐 16 且不弱于任何受支持标量/指针/成员指针/函数指针）；`offsetof` 仍为宿主 C 宏转发（B-13 不变）；不提供 `cxx14::nullptr_t`/`byte`（C 类不变）。类型属性矩阵与负向用例已把上述语义固化。

## 1. 范围、口径与基线

- **写域对照**（`接口属性审查范围.md` §7.4 与任务写域）：`include/cxx14/cstddef.hpp`、`detail/platform/compiler/stddef.hpp`（共享平台头，**只读**）、`tests/unit/cxx14/cstddef_*`、`tests/cxx14/cstddef/**`、`tests/negative/cxx14/neg_cstddef_*`（与其它模块共享目录，只增 cstddef 文件）、`tests/negative/cstddef/**`（既有 3 条，未改）、`docs/test-contract/cxx14.md`（共享契约，本轮**不直接改**，增量见 §6）、`docs/验证/1.1.10/cstddef.md`（本报告）。未触碰其它模块与共享平台头、未 commit/切分支/push。
- **唯一基准**：`third_party/gcc-6.4/`（`include/c++/6/cstddef`、`include/aarch64-linux-gnu/c++/6/bits/c++config.h`、`include/c++/6/stddef.h` 等）。宿主 `std::` 仅作标准强制可观察语义的对照（x86-64 Ubuntu g++ 15.2.0 / clang++ 22.1.2 + 宿主 libstdc++）。
- **审查口径**：`接口属性审查范围.md` §7.2 A–E（类型属性 / 成员属性 / 模板属性 / 声明与成员面 / 跨模块）；P 级定义按 §7.3（P0 = 违反 C++14 强制可观察属性或声明链接缺陷；P1 = 可在模块内修复的实现/移植问题；P2 = 测试/契约/报告同步；B = 登记边界）。测试遵守 `docs/铁面测试规范.md` R1–R16。
- **环境**：Linux 7.0.0-31 x86_64，8 逻辑核；g++ 15.2.0、clang++ 22.1.2、cmake 4.2.3、ninja 1.13.2、googletest 1.8.1（`third_party/googletest`）；同机写命令以 `flock /home/wpx/桌面/tmp/cxx14-build.lock -c ...` 串行、`-j2`。

## 2. 审计：类型 / 成员 / 模板属性与 C++14 规范对照

### 2.1 源码审计（只读）

| 头 | 行数 | 结构 | 审查结论 |
| --- | --- | --- | --- |
| `include/cxx14/cstddef.hpp` | 52 | `#include <cstddef>` + `#include <cxx14/detail/platform/compiler/stddef.hpp>`；`using ::std::ptrdiff_t; using ::std::size_t; using detail::max_align_t;`；`offsetof` 为宿主 C 宏（不命名空间化） | 仅 include + using 转发（0 可执行行）；无模板/静态成员/变量模板/默认实参/friend/匿名命名空间；无 `nullptr_t`/`byte` |
| `include/cxx14/detail/platform/compiler/stddef.hpp` | 72 | `#if CXX14_COMPILER_MSVC struct max_align_t #else struct __attribute__((aligned)) max_align_t #endif`；4 个公开成员：`long double __cxx14_max_align_long_double; long long __cxx14_max_align_long_long; void *__cxx14_max_align_void_pointer; void (*__cxx14_max_align_function_pointer)();` | 平台后端（允许 `__attribute__((aligned))` 扩展）；无模板/静态成员/变量模板；成员名 `__cxx14_max_align_*` 为既有 1.1.7/1.1.9 设计（`neg_cstddef_offsetof_not_namespaced.cpp` 引用），本轮未改 |

- 四个对齐来源：`long double`（x86 扩展精度）、`long long`（经 `compiler::long_long`）、`void*`（数据指针）、函数指针（代码 ABI 对齐）。GNU/Clang 用无参 `__attribute__((aligned))`（取目标任何数据类型最大对齐）；MSVC 用成员自然对齐（x86/x64 = 8，与 MSVC `std::max_align_t` 一致）。与 C++14 标准要求（`max_align_t` 为对齐不弱于任何标量类型的 POD 载体）相符，属 B 类近似（对齐可更严、布局实现定义，见 §5 B-16）。
- 模板/成员属性：cstddef 公开面无模板、无静态数据成员、无变量模板、无默认模板实参、无友元、无 `final`/`override`/`[[...]]` 消费点 → 无 1.1.10 模板属性项可审（grep 证据：两文件无 `template`/`static`/`friend`/`final` 公开声明）。
- 声明与链接：`using` 转发不产生新实体；`offsetof` 宏转发与 1.1.9 一致；无 `extern "C"`、无 `extern template`/显式实例化、无静态数据成员类外定义需求（B-13/B-15 不变）。

### 2.2 实测属性矩阵（C++14 严格档，探针 `p_attr_g` / `p_attr_clang__` / `p_attr_g____m32` / `p_attr_clang____m32` / `p_misc_g`）

| 项 | x64 g++ | x64 clang++ | i386 g++ (`-m32`) | i386 clang++ (`-m32`) |
| --- | --- | --- | --- | --- |
| `sizeof(cxx14::size_t)` / 与 `std::size_t` 同型 | 8 / 是 | 8 / 是 | 4 / 是 | 4 / 是 |
| `sizeof(cxx14::ptrdiff_t)` / 与 `std::ptrdiff_t` 同型 | 8 / 是 | 8 / 是 | 4 / 是 | 4 / 是 |
| `sizeof(cxx14::max_align_t)` / `alignof` | 48 / 16 | 48 / 16 | 32 / 16 | 32 / 16 |
| `sizeof(std::max_align_t)` / `alignof`（宿主 oracle） | 32 / 16 | 32 / 16 | 48 / 16 | 24 / 8 |
| 最大标量对齐（`long double`） | 16 | 16 | 4 | 4 |
| `max_align_t`：triv/tc/sl/pod/lit/agg | 1/1/1/1/1/1 | 1/1/1/1/1/1 | 1/1/1/1/1/1 | 1/1/1/1/1/1 |
| empty / polymorphic / final | 0/0/0 | 0/0/0 | 0/0/0 | 0/0/0 |
| default/copy ctor、copy assign、dtor 平凡且 `nothrow` | 1 | 1 | 1 | 1 |
| `is_constructible<M, 4 args>` / `{}` 与满参聚合 | 0 / 1、1 | 0 / 1、1 | 0 / 1、1 | 0 / 1、1 |
| `M` 对齐 `>=` 全部标量/指针/成员指针/函数指针/`max_align_t` | 全 1 | 全 1 | 全 1 | 全 1 |
| `M` 成员偏移（ld/ll/vp/fp） | 0/16/24/32 | 同左 | — | — |

- 与宿主 `std::max_align_t` 的关系：标准强制项（平凡、标准布局、POD、字面、非多态、对齐不弱于标量、聚合、无用户构造函数、可聚合初始化、`>= long long`）**逐项一致**；`sizeof`/成员布局/成员数**不作 parity**（标准未规定，见 B-16）；i386 clang 上宿主对齐 8 < 本库 16（本库更严，过对齐对 POD 载体安全）。
- `cxx14::type_traits` 不提供 `is_pod`/`is_literal_type`/`is_final`（grep `struct is_pod|struct is_literal_type|struct is_final` 无匹配）→ 正向测试用宿主 `std::` oracle（C++14 层允许），负向只用语言级设施（`decltype`/`sizeof`/`alignof`/`static_assert`/聚合），不引 `<type_traits>`。
- 负向锁定的语义：`size_t`/`ptrdiff_t` 不可伪造为独立新类型；`max_align_t` 不可带用户（括号）构造函数；`max_align_t` 对齐不得弱于 `long long`。

## 3. P0 判定与修复

**P0 = 0（无修复）。** 判定依据：

1. 声明与定义：两公开头仅 `using` 转发与 `struct` 定义，无声明/定义不符、无缺类外定义、无默认实参/默认模板实参问题。
2. 链接/ODR：既有 2-TU 测试 `tests/cxx14/cstddef/cstddef_cxx14_odr_link_test.cpp` + `_tu2.cpp`（4 TEST）与 `tests/unit/cxx14/cstddef_odr_link_test*.cpp`（4 TEST）在 1.1.10 严格档重跑 PASS；`using` 不产生新实体。
3. 属性：`max_align_t` 在 C++14 下满足 POD/标准布局/字面/非多态/最大对齐/聚合/无用户构造函数，无强制属性错误；`size_t`/`ptrdiff_t` 与宿主同型。
4. 头文件零改动：`git status --porcelain` 中无 `include/cxx14/cstddef.hpp` 与 `detail/platform/compiler/stddef.hpp`。
5. 审计点 A–E 均无 P0 证据（见 §2）。

## 4. 新增测试与负向用例

### 4.1 新增 C++14 正测试

`tests/cxx14/cstddef/cstddef_cxx14_type_attrs_test.cpp`（497 行；7 TEST；128 `static_assert`；28 `EXPECT_*`/`ASSERT_*`；`CONTRACT: cxx14:19` 标记 8 处；只 include `<cxx14/cstddef.hpp>` + std oracle `<cstddef>/<cstdint>/<type_traits>` + `<gtest/gtest.h>`）：

| TEST | 锁定内容 |
| --- | --- |
| `SizeTypesAreHostAliasesWithScalarAttributes` | `size_t`/`ptrdiff_t` 与 `::std::` 同型；整型/有符号/标量/POD/字面/非类/非空/非多态/非 final/特化 `numeric_limits`；`decltype(sizeof(n))`、`decltype((int*)0-(int*)0)`、运行期算术 |
| `MaxAlignIsPodLiteralStandardLayoutAndNonPolymorphic` | `max_align_t` 为 trivial/tc/sl/pod/literal/agg，非空/非多态/非抽象/非 final；`is_constructible<M,4 args>` 假；`{}` 与满参聚合；空派生 `DerivedFromMaxAlign` 对齐不弱于基类 |
| `MaxAlignTypeAttributeMatrixMatchesStd` | 与 `std::max_align_t` 逐项 parity（属性、构造/拷贝/移动/析构、`trivially_*`、`nothrow_*`） |
| `MaxAlignCoversScalarAndPointerAlignments` | 全部标量/数据指针/函数指针/成员指针/成员函数指针/`nullptr_t` 对齐 `>=`；`>= alignof(long double)`；2 的幂；`alignas(cxx14::max_align_t)` 局部结构体与数组 |
| `MaxAlignAggregateInitializationAndValueSemantics` | `{}`/满参聚合/拷贝/赋值/2 元素数组 stride/地址对齐；`!is_convertible<long double, M>`；`decltype(M())` 为 M；零初始化成员值 |
| `OffsetofHolderAndAlignmentRequirements` | `OffsetHolder{char; M; char;}` 标准布局 + `offsetof` 偏移对齐/覆盖 + `decltype(offsetof)==std::size_t` + 对象/成员/数组地址对齐 |
| `MaxAlignCvQualifiedFormsKeepPodsAndAlignment` | const/volatile 形态保持 POD/平凡/标准布局/字面/对齐/size；const 不可赋值可拷贝；运行期 const/volatile 对象地址对齐 |

排障记录：含 padding 的聚合**不做整对象 `memcmp`**（g++ `-O2` 下 `left=full; right=full` 与 `array[1]=full` 字节不一致：首轮 132，二轮 8 / -148，因 padding 不参与值语义、编译器拷贝范围不同）→ 删除全部 memcmp/字节扫描，改为 traits/constexpr/地址/size/stride 观察；删除恒真断言；文件级 `volatile` 未用变量被 clang `-Werror,-Wunneeded-internal-declaration` 拒绝 → 改用运行期局部 `volatile CxMaxAlign`。

### 4.2 新增负向用例（4 条，全部 C++14，`NEG-STD: c++14`+`NEG-EXPECT`+`NEG-LINE`；均 5 行许可头 + 契约注释块）

| # | 用例文件 | 契约点 | NEG-EXPECT（措辞无关正则） | 结果 |
| --- | --- | --- | --- | --- |
| 17 | `tests/negative/cxx14/neg_cstddef_size_t_not_distinct_type.cpp`（39 行） | `cxx14::size_t` 与 `::std::size_t` 同型（不另立新类型；§1 #19） | `static assertion failed\|static_assert failed\|static_assertion<false>` | 编译失败 ✓ |
| 18 | `tests/negative/cxx14/neg_cstddef_ptrdiff_t_not_distinct_type.cpp`（41 行） | `cxx14::ptrdiff_t` 与 `::std::ptrdiff_t` 同型（§1 #19） | 同上 | 编译失败 ✓ |
| 19 | `tests/negative/cxx14/neg_cstddef_max_align_t_no_parenthesized_ctor.cpp`（26 行） | `max_align_t` 为聚合、无用户构造函数（不可括号 4 参构造；§1 #19） | `no matching function\|no matching constructor\|no overloaded function takes\|no suitable constructor\|cannot convert\|C2661\|C2664\|C2440` | 编译失败 ✓ |
| 20 | `tests/negative/cxx14/neg_cstddef_max_align_t_not_weaker_than_long_long.cpp`（22 行） | `max_align_t` 对齐不弱于 `long long`（§1 #19） | `static assertion failed\|static_assert failed\|static_assertion<false>` | 编译失败 ✓ |

- 负向初版用 `std::is_same`/`std::is_standard_layout`/`std::is_trivially_copyable` + `<type_traits>` 被 `test_purity.py --module cxx14` 判 R10/R11（C++14 测试禁 oracle 语义/禁 oracle 标准头）→ 重写为纯语言级（本地 `same_type` 模板、`decltype(sizeof(0))`、`decltype((int*)0-(int*)0)`、聚合括号构造、`alignof`），不引 `<type_traits>`。
- 未新增 C++98 unit/regression 用例：本轮无头改动；C++98 侧既有 38 个 unit TEST 已覆盖（含 `max_align_t` 特殊成员/聚合/`offsetof`），且 C++14 类型属性仅能在 `cxx14` 层可观察。

## 5. P1 / B 类边界与 C/D 类登记

### 5.1 新增 B-16（cstddef 1.1.10 类型属性锁 GCC 6.4 的 ABI/宿主漂移边界）

- **B-16**：`max_align_t` 的聚合形状（4 公开成员与成员名 `__cxx14_max_align_*`）及 `sizeof`/`alignof` 随 ABI 变化（实测 x64 g++/clang++ `48/16`；i386 g++ `32/16`；i386 clang++ `32/16`）；宿主 `std::max_align_t` 布局不同（x64 `32/16`、i386 g++ `48/16`、i386 clang++ `24/8`）；i386 clang 上本库对齐 16 比宿主 8 更严（过对齐对 POD 载体安全）；`is_pod`/`is_literal_type`/`is_final` 不在 `cxx14` 提供（type_traits 的 D/C 类）→ 正向测试以宿主 `std::` oracle 对拍标准强制属性，负向只用语言级设施。标准只强制“最大对齐的 POD 载体”，故列 B 类实现定义/宿主漂移边界；GCC 6.4 基准的语义（对齐不弱于任何标量）由测试锁定。
- **P1**：无（模块内无可修的实现/移植问题；头未改）。

### 5.2 C / D 类（不变）

- C 类：`cxx14::nullptr_t`（C++98 无 `nullptr`，虚假模拟不提供）、`cxx14::byte`（C++17）、`aligned_storage_t` 等（type_traits 侧）。
- D 类：`is_pod`/`is_literal_type`/`is_final` 等（type_traits 侧不提供，见 §8）。
- 既有 B-11/B-13（对齐口径、`offsetof` 宏/声明链接边界）不变，本报告不改其文本，仅在 §6 给 #19 证据补强与 B-16。

## 6. P2 与契约增量（`docs/test-contract/cxx14.md` 精确增量；本轮不直接改共享契约，由 lead/umbrella 合并）

> 说明：`cxx14.md` 属共享写域（umbrella 收口），本任务只读并在此给出**精确增量**；下方文本可直接合入。

1. **§0 模块概览 · 测试目录行**（1.1.10 增量，按本轮落盘统计）：
   - `tests/cxx14/` 模块自有目录：`14 TU / 58 TEST` → **`15 TU / 65 TEST`**（cstddef `5+1 / 22` → **`6+1 / 29`**；其余模块本轮未计入，最终以 lead 统一扫描为准）；
   - `tests/negative/cxx14/`：`16 条` → **`20 条`**（1.1.10 新增 4 条 cstddef 类型属性负向）；
   - `tests/negative/cstddef/`：仍 3 条（未改）。
2. **§0 维护记录**：追加一行 1.1.10 条目：`1.1.10 类型/成员/模板属性：cstddef 新增 cxx14 正测试 1 TU/7 TEST（128 static_assert）、C++14 负向 +4（16→20）、B-16；公开头/宏/别名零变化；增量由 task-249 交付（docs/验证/1.1.10/cstddef.md §6）`。
3. **§1 #19 行**：
   - `证据` 栏追加：`、`cxx14/cstddef/cstddef_cxx14_type_attrs_test.cpp` 7 TEST（128 `static_assert`）`;
   - `边界` 栏追加：`1.1.10 类型属性锁定：`max_align_t` 4 成员 POD 聚合、无用户构造函数、对齐 >= 全部标量/指针/成员指针/函数指针（`alignof` x64/i386=16，`sizeof` x64=48、i386 g++=32/clang++=32；宿主 `std::max_align_t` 布局不同：x64 32/16、i386 g++ 48/16、clang++ 24/8，不参与布局对拍）；`size_t`/`ptrdiff_t` 与宿主同型；4 条负向锁定同型/聚合/对齐不弱；`nullptr_t`/`byte` 仍 C 类不提供；`is_pod`/`is_literal_type`/`is_final` 属 type_traits D/C 类不提供（见 B-16）`。
4. **§4 负向清单**：标题 `（16 条，全部 PASS）` → **`（20 条，全部 PASS）`**；表尾追加第 17–20 行（即 §4.2 表内容）；说明段改为：`本目录 20 条（1.1.6 基线 8 + 1.1.7 新增 5 + 1.1.8 新增 1 + 1.1.9 新增 2 + 1.1.10 新增 4）`；cstddef 目录 3 条不变。
5. **§7 已知边界与已登记残留**：追加 **B-16** 行（文本见 §5.1；建议列：`B-16 | cstddef 1.1.10 类型属性锁 GCC 6.4 边界：… | 实现定义/宿主漂移；标准只强制 POD+最大对齐 | cxx14/cstddef/cstddef_cxx14_type_attrs_test.cpp + 4 负向`）。
6. **§14 之后追加 `## 15. 1.1.10 类型 / 成员 / 模板属性（cstddef 增量）`**：内容可含：公开头/宏/别名零变化；新增 cxx14 测试 1 TU/7 TEST（128 `static_assert`、8 标记）；负向 16→20；B-16；验证口径（见 §7）；未执行声明（见 §9）。

## 7. 验证命令与结果（真实执行，2026-12-24）

| # | 命令 | 结果 |
| --- | --- | --- |
| 1 | `cmake -S /home/wpx/桌面/tmp/cxx14-111-base -B /home/wpx/桌面/tmp/cxx14-1110-cstddef-w118b-1/build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCXX14_BUILD_TESTS=ON` | rc=0（Configuring 1.7s / Generating 0.3s） |
| 2 | `ninja -C .../build -j2`（仅 cstddef 相关 13 目标） | rc=0，36 步，0 warning；13 目标 = unit 7 + cxx14 6；CMake 测试旗标 unit `-O3 -DNDEBUG -std=c++98`、cxx14 `-O3 -DNDEBUG -std=c++14`（不含 `-Wall/-Werror`，故严格告警另以手工命令取证） |
| 3 | `ctest --test-dir .../build -R cstddef --output-on-failure` | **13/13 PASS**（unit 7、cxx14 6） |
| 4 | 严格档新测试：`g++/clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -isystem third_party/googletest/include tests/cxx14/cstddef/cstddef_cxx14_type_attrs_test.cpp gt/libgtest_main-*.a gt/libgtest-*.a` | g++ `[ PASSED ] 7 tests.`；clang++ `[ PASSED ] 7 tests.`；`-O0` 同（7/7 ×2） |
| 5 | 严格档既有 cxx14 cstddef：`cstddef_constexpr_auto_cxx14_test` 6、`cstddef_cxx14_a5_nothrow_test` 4、`cstddef_cxx14_align_attr_tls_test` 5、`cstddef_cxx14_virtual_final_test` 3、`cstddef_cxx14_odr_link_test`+`_tu2` 4 | 22/22 PASS ×2 编译器 |
| 6 | 严格档 C++98 unit：`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests`；`cstddef_const_test` 6、`cstddef_implicit_test` 5、`cstddef_nothrow_test` 5、`cstddef_ref_test` 9、`cstddef_special_members_test` 5、`cstddef_test`(+host_first+lib_first) 4、`cstddef_odr_link_test`(+tu2) 4 | 38/38 PASS ×2 编译器 |
| 7 | `python3 tools/run_negative_tests.py --repo . --module cxx14 --cxx g++` / `--cxx clang++` | **20/20 PASS** 两次（新增 4 条在内）；`--module cstddef` 3/3 PASS 两编译器 |
| 8 | `python3 tools/check_contract_refs.py --repo . --module cxx14` | 5 项 PASS（A/B 行 17、B 边界行 0、标记 155 个 / 38 文件） |
| 9 | `python3 tools/test_purity.py --repo . --module cxx14 --gate` 与 `python3 tools/test_purity.py --repo . --gate`（默认含 `tests/cxx14/cstddef`） | 均 16/16 PASS |
| 10 | `python3 tools/check_test_includes.py --repo .` | PASS（1594 include / 21 头） |
| 11 | `python3 tools/check_license_headers.py --repo .` | `total=1275 derived=68 self=1207 bad=0` |
| 12 | `python3 tools/layer_guard.py --repo .` | PASS（162 头，违规 0） |
| 13 | `python3 tools/platform_guard.py --repo .` | 10 项，FAIL 0 |
| 14 | `git diff --check` | rc=0 |
| 15 | i386 探针（`-m32`，本机可运行）：`p_attr_g____m32` / `p_attr_clang____m32` | 数字见 §2.2（`M` 32/16；宿主 `SM` 48/16 与 24/8；`size_t`/`ptrdiff_t`=4 同型；`M>=SM`=1） |
| 16 | 探针 `p_misc_g`：`alignof(M)=16 alignof(SM)=16 sizeof(M)=48 sizeof(SM)=32`；偏移 `ld=0 ll=16 vp=24 fp=32`；构造/赋值/转换/`nothrow`/平凡标志 | 数字见 §2.2 与记录 |

- 说明：`tests/unit/cxx14/cstddef_test.cpp` 严格编译需 `-Itests`（include `unit/cxx14/support_cstddef.hpp`）；`tests/cxx14/cstddef/` 命名注意 `cstddef_constexpr_auto_cxx14_test.cpp`（非 `cstddef_cxx14_constexpr_*`）。
- 未新增/修改 CMake、未改 `include/**` 源码；工作树仅新增：`tests/cxx14/cstddef/cstddef_cxx14_type_attrs_test.cpp`、`tests/negative/cxx14/neg_cstddef_size_t_not_distinct_type.cpp`、`neg_cstddef_ptrdiff_t_not_distinct_type.cpp`、`neg_cstddef_max_align_t_no_parenthesized_ctor.cpp`、`neg_cstddef_max_align_t_not_weaker_than_long_long.cpp`。

## 8. 跨模块风险与遗留

- **共享写域协调**：`tests/cxx14/cstddef/`、`tests/negative/cxx14/`、`tests/unit/cxx14/` 为多模块共享目录；本轮只新增 `cstddef_*`/`neg_cstddef_*` 文件，未改 cstdint/cxx14 其它模块文件。`docs/test-contract/cxx14.md` 未改（§6 增量交 lead/umbrella 收口）；`docs/验证/1.1.10/README.md` 索引未改（由 lead/w118b-3 收口）。
- **type_traits 边界**：`is_pod`/`is_literal_type`/`is_final` 在 `cxx14::type_traits` 不提供（D/C 类）；本任务测试以宿主 `std::` oracle 对拍强制的类型属性、负向用语言级设施。若 type_traits 1.1.10 决定补 `is_pod` 等，可再迁移 oracle，非必须。
- **平台头**：`detail/platform/compiler/stddef.hpp` 属共享平台后端（lead/T0 维护），本轮只读；其 `max_align_t` 对齐口径（GNU 无参 `__attribute__((aligned))`、MSVC 自然对齐）与 B-16 一致；本轮未发现需修改点。
- **i386 证据口径**：i386 ABI 探针在本机以 `-m32`（Ubuntu g++/clang++ 32 位目标）运行，未在 centos6 或其它三元组上重复；只作 ABI 值参考，不替代三机验证。
- **遗留**：无 P0/P1；B-16 已登记；契约增量待合并；1.1.10 三机/发布验证未执行（见 §9）。

## 9. 未执行声明与结论

- **未执行**：win11 4 配置（MSYS2 GCC/Clang、MSVC x64/x86）真实运行；macOS AppleClang/Homebrew GCC；centos6 GCC/Clang；三机 8 配置全量 ctest（1.1.10 尚未打 tag，按范围 §7.4 打 tag 前才做三机）；MSVC 行为未实测（含 C4324/C2718/C2719/C4244 类宿主告警，本模块未触达）；`docs/API分析/` 与 API 清单未检查/未更新；`cxx14.md` 未直接修改（增量见 §6）；`docs/验证/1.1.10/README.md` 未更新。
- **结论**：cstddef 1.1.10 **P0=0 / P1=0 / P2=3 / 新增 B-16**；公开头零改动，类型属性矩阵与 4 条 C++14 负向将 `size_t`/`ptrdiff_t` 同型、`max_align_t` 聚合/POD/对齐不弱、不可括号构造等语义锁定；GCC 6.4 基准与宿主漂移已登记；全部本机真实命令结果如上（§7）。
