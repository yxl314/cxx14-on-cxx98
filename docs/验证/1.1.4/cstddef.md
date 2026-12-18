# 1.1.4 cstddef：explicit / safe-bool / 隐式转换 / move-only 审计

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.4 第一轮（explicit、safe-bool、隐式转换、move-only） |
| 模块 | cstddef（公开头 `include/cxx14/cstddef.hpp`；实现 `include/cxx14/detail/platform/compiler/stddef.hpp`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-114-worktrees/cstddef` / `ver114/cstddef`（基于 1.1.3 集成 `4a0f6002` 新建 worktree） |
| 对照参考 | vendored GCC 6.4 `<cstddef>`（`-nostdinc++` 双编译，列 `std64`）；C++14 [cstddef.syn]；宿主 C stddef.h（GCC 15，x86_64 LP64） |
| 审计维度 | `explicit`（`max_align_t` 无构造函数/转换运算符 → 仅聚合初始化）；safe-bool / 布尔转换；隐式转换（`size_t`/`ptrdiff_t` 整型转换、`NULL`/`0`→指针、`offsetof` 结果、聚合括号省略、`max_align_t` 无隐式转换）；move-only（无 move-only 类型；C++98 载体边界） |
| 结论 | **P0 = 0**，**P1 = 0**。cstddef 公开面 = 2 个宿主整型别名 + 1 个聚合 POD + 宿主宏，**无构造函数/转换运算符/成员函数/多态**：无 explicit 实体、无 safe-bool 载体、无 move-only 类型。50 case 隐式转换/布尔/聚合矩阵中，C++14 模式 **44 对齐 / 6 差异**（4 项 `max_align_t` 布局导致窄化/成员数差异 = 既有 B13；1 项 `max_align_t` tag 移动载体 = B；1 项 `nullptr_t` = C 类）；其余（`size_t`/`ptrdiff_t` 全部整型转换、`NULL`/`0`→指针/布尔、`offsetof` 结果、括号省略、`max_align_t` 无 bool/int/指针转换）全部与 `std64` 逐项一致 |
| 源码改动 | **无**（P0=0；不做伪修复：窄化/成员数差异源自 B13 布局实现定义，`nullptr_t`/`byte` 为既有 C 类政策，`max_align_t` 的 tag 移动载体需破坏聚合性） |
| 测试 | 新增 `tests/unit/cxx14/cstddef_implicit_test.cpp`（5 TEST，纯 C++98，GLOB 自动注册） |
| 结果 | cstddef 测试 **5/5 PASS**（新增 TU 5/5）；全量 ctest **308/308 PASS**；purity 8/8、契约 5/5、include 粒度/license(827, bad=0)/layer/layout 全绿；新 TU 在 g++-15/clang++ `-std=c++98 -Wall -Wextra -Werror` 与 g++-4.8 `-Wall -Werror` 下 0 告警 |

## 1. 审计口径

- **P 级定义（本轮）**
  - **P0**：`explicit` 属性与 C++14 参考矛盾（C++14 拒绝而 cxx14 接受 / 反之）；safe-bool 或隐式转换方向错误（如容器类错误获得 bool 转换、隐式转换被 explicit 误禁）；move-only 类型被隐式拷贝或合法移动入口缺失。
  - **P1/B**：C++98 语言载体边界（无右值引用/无 move ctor/无 `nullptr` 关键字）或实现定义布局（B13）导致的差异；登记不改。
  - **P2**：文档化边界、诊断差异、测试/契约缺口。
  - **A / B / C / N/A**：A = 与 C++14/GCC 6.4 一致；B = C++98 载体或实现定义布局边界；C = 既有 C 类不提供；N/A = C++14 公开面无此属性。
- **对照方式（三轨）**
  1. **C++14 语言模式矩阵**：50 case（explicit/聚合初始化、bool 转换、`size_t`/`ptrdiff_t` 隐式转换、`NULL`/`0`→指针/布尔、`offsetof` 结果转换、`max_align_t` 聚合/窄化/成员数、move 载体、`nullptr_t`/`byte`），`std64` vs cxx14 逐项 `ACCEPT/REJECT`；
  2. **C++98 目标档**：同矩阵在 `g++-4.8`、`g++-15`、`clang++` `-std=c++98` 三档验证；
  3. **trait 对拍**：`is_convertible` 10 项（`int ↔ size_t`、`void* ↔ size_t`、`size_t → bool`、`int/void*/bool ↔ max_align_t`、`max_align_t → max_align_t`）在 g++4.8/15、clang++ C++98 三编译器输出完全一致。
- **探针位置**（桌面 tmp，只读审计资产，不入库）：
  - `/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.4-cstddef/`
    - `run_implicit_matrix.py` + `cases/`（50 case 源）+ `results.json`
    - `cvt.cpp`（`is_convertible` 对拍）
    - `build114cs.log` / `ctest114cs.log`

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 无 explicit/隐式转换/safe-bool/move-only 缺陷：`size_t`/`ptrdiff_t` 为宿主整型别名（全部标准转换与 std 同一）；`max_align_t` 无用户构造/转换运算符（`is_convertible<int, max_align_t>` / `→int` / `→bool` / `→void*` 全假，仅同型拷贝为真）；`NULL`/`0`→指针/布尔、`offsetof` 结果转换与 std 一致 |
| P1 | **0** | 无「可修属性缺失」；实现定义布局差异与 C++98 载体边界归 B/C（§5） |
| P2 | 1 | explicit/隐式转换/safe-bool/move-only 专项测试缺口（1.1.3 已覆盖类型属性/`=delete`/`=default`/访问控制/聚合，未成组锁定「无隐式转换」「整型/指针/offsetof 隐式转换」「NULL/0 指针转换」）→ **本轮补**（§6） |
| B 边界（保持） | 4 类 | ① `max_align_t` 聚合窄化差异（`{1.5}`/`{1.5L}`：std 首成员 `long long` → C++14 窄化拒绝；cxx14 首成员 `long double` → 接受）——B13 布局/成员类型，仅 C++14 模式可见；② `max_align_t` 成员数导致多元素聚合初始化差异（`{0,0,0}`/`{0,0,0,0}`：std 2 成员拒绝、cxx14 4 成员接受；`{0,0,0,0,0}` 两侧拒绝）——B13；③ `max_align_t b(cxx14::move(a))` 不可用（C++98 无 move ctor；`cxx14::move` 对类返回 tag，`max_align_t` 保聚合无 tag 构造）→ 用拷贝（平凡可拷贝，语义等价）；④ `nullptr` 关键字在 C++98 目标档不存在（C++14 模式两侧均接受 `max_align_t* p = nullptr;`）——语言级 B |
| C 边界（既有） | 2 类 | ① `nullptr_t` 按 C 类政策不提供（std64 ACCEPT / cxx14 REJECT；`neg_nullptr_t_not_exported.cpp` 固化）；② `byte`（C++17）两侧均无（C++14 面一致） |
| N/A | 3 类 | `explicit` 构造函数/转换运算符（cstddef 无类成员）、safe-bool 载体（无 `operator bool`/转换运算符；`max_align_t` 布尔上下文两档均拒绝）、move-only 类型（无；`max_align_t` 平凡可拷贝、`size_t`/`ptrdiff_t` 标量） |

## 3. 审计矩阵

> 等级：**A** = 与 C++14/GCC 6.4 一致；**B** = 实现定义布局 / C++98 载体边界；**C** = 既有 C 类；**N/A** = C++14 面无此属性。

### 3.1 explicit（无实体）与聚合初始化

| # | 场景 | `std64`（C++14） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | cstddef 公开面构造函数/转换运算符 | 无（类型别名 + POD 聚合 + 宏） | 无（`cstddef.hpp` 仅 include + 3 `using`；`max_align_t` 无用户成员函数） | N/A（与 std 同） | 源码审查；1.1.3 报告 §3 |
| 2 | `max_align_t m = {};` / `= max_align_t();` | ACCEPT | ACCEPT | A | `ma_agg_empty`、`ma_value_init` |
| 3 | `max_align_t m = 0;`（隐式转换） | REJECT | REJECT | A | `ma_from_int_copyinit`；`is_convertible<int, MA>` = 0 |
| 4 | `max_align_t m = {0};` / `{1}` / `{0, 0};` | ACCEPT | ACCEPT | A | `ma_agg_one`、`ma_agg_one_1`、`ma_agg_two` |
| 5 | `max_align_t m = {1.5};` / `{1.5L};` | **REJECT**（首成员 `long long` → 窄化） | **ACCEPT**（首成员 `long double`） | **B1**（B13） | `ma_agg_double`、`ma_agg_ldouble` |
| 6 | `max_align_t m = {0,0,0};` / `{0,0,0,0};` | **REJECT**（std 2 成员） | **ACCEPT**（cxx14 4 成员） | **B2**（B13） | `ma_agg_three`、`ma_agg_four` |
| 7 | `max_align_t m = {0,0,0,0,0};` | REJECT | REJECT | A | `ma_agg_five` |
| 8 | `max_align_t b = a;` / `b(a);`（同型拷贝初始化/直接初始化） | ACCEPT | ACCEPT | A | `ma_copyinit`、`ma_copy_direct` |
| 9 | `struct S { max_align_t m; }; S s = {0};`（括号省略） | ACCEPT | ACCEPT | A | `ma_brace_elision` |
| 10 | `struct S { char c; max_align_t m; }; S s = {'a', {0}};` / `{'a', 0};` | ACCEPT | ACCEPT | A | `ma_struct_agg`、`ma_struct_elision` |
| 11 | 按值传参/返回 `max_align_t` | ACCEPT | ACCEPT | A | `ma_func_arg` |

### 3.2 safe-bool / 布尔转换

| # | 场景 | `std64` | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 12 | `if (m)`（`max_align_t` 布尔上下文） | REJECT | REJECT | A | `ma_if_bool`；`is_convertible<MA, bool>` = 0 |
| 13 | `bool b = m;` / `int i = m;`（`max_align_t` 隐式转换） | REJECT | REJECT | A | `ma_bool_init`、`ma_int_init` |
| 14 | `is_convertible<MA, int>` / `<MA, void*>` / `<void*, MA>` | 0 | 0 | A | `cvt.cpp`（三编译器一致） |
| 15 | `if (s)` / `bool b = s;`（`size_t` 整型上下文） | ACCEPT | ACCEPT | A | `size_if_bool`、`size_bool_init`、`ptrdiff_bool_init` |
| 16 | `bool b = NULL;`（空指针常量 → bool） | ACCEPT | ACCEPT | A | `null_bool_init` |

> **safe-bool 判定**：cstddef 没有类类型带 `operator bool` 或转换运算符；`max_align_t` 无 bool 转换
> （#12/#13 与 std 一致），`size_t`/`ptrdiff_t` 的布尔上下文是整型标准转换（非 safe-bool 议题）。
> 故 cstddef 无 safe-bool 实体（N/A），无需改动。

### 3.3 隐式转换（整型 / 指针 / offsetof / 聚合）

| # | 场景 | `std64` | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 17 | `int → size_t`、`size_t → int`、`size_t ↔ ptrdiff_t`、`double → size_t` | ACCEPT（同一宿主类型） | ACCEPT | A | `size_from_int`、`int_from_size`、`ptrdiff_from_size`、`size_from_ptrdiff`、`size_from_double`；`is_convertible` 全 1 |
| 18 | `size_t s = -1;`（有符号→无符号标准转换） | ACCEPT | ACCEPT | A | `size_from_neg` |
| 19 | `void* ↔ size_t` 隐式转换 | REJECT | REJECT | A | `is_convertible` 全 0；`size_ptr_conv` 仅显式转换 |
| 20 | `void* p = 0;` / `= NULL;`；`int* p = NULL;`；`max_align_t* p = 0/NULL;` | ACCEPT | ACCEPT | A | `ptr_from_zero`、`ptr_from_null`、`intptr_from_null`、`ma_ptr_from_zero`、`ma_ptr_from_null` |
| 21 | `int i = NULL;`（空指针常量→int，GCC/LP64 语义） | ACCEPT | ACCEPT | A | `int_from_null`（两档同宿主宏） |
| 22 | `void* p = NS::size_t(0);`（非字面量 0 的常量表达式） | ACCEPT（GCC 扩展） | ACCEPT | A（两侧同编译器） | `ptr_from_size_zero`、`ma_ptr_from_sizezero` |
| 23 | `max_align_t* p = nullptr;`（C++14 语言模式） | ACCEPT | ACCEPT | A | `ma_ptr_from_nullptr` |
| 24 | `offsetof(S, x)` → `size_t` / `int` / `bool` / 算术 / 按值传参 `size_t` | ACCEPT | ACCEPT | A | `off_to_size`、`off_to_int`、`off_bool_ctx`、`off_conv_func` |
| 25 | 含 `max_align_t` 成员的结构 `offsetof(S, m)` → `size_t` | ACCEPT | ACCEPT | A | `off_from_ma` |
| 26 | `&a[2] - &a[0]` → `ptrdiff_t` | ACCEPT | ACCEPT | A | `ptrdiff_diff` |
| 27 | `is_convertible<int, max_align_t>` / `max_align_t→max_align_t` | 0 / 1 | 0 / 1 | A | `cvt.cpp`；`MaxAlignHasNoImplicitConversions` |

### 3.4 move-only / 移动载体

| # | 场景 | `std64`（C++14） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 28 | cstddef move-only 类型 | 无 | 无（`max_align_t` 平凡可拷贝，1.1.3 `tcc/tmc/tca/tma=1`；`size_t`/`ptrdiff_t` 标量） | N/A | 1.1.3 报告 `tp_std64/tp_c14` |
| 29 | `max_align_t b(a);` / `b = a;`（拷贝构造/赋值） | ACCEPT | ACCEPT | A | `ma_copy_direct`、`ma_copyinit`；`CstddefImplicit` 测试 |
| 30 | `max_align_t b(NS::move(a));` | ACCEPT（隐式 move ctor） | **REJECT**（`cxx14::move` 对类返回 tag；`max_align_t` 保聚合无 tag ctor） | **B3**（C++98 载体） | `ma_move_cxx14` |
| 31 | 标量 `size_t` 的 `cxx14::move`（① 平凡路径返回副本） | —（scalar move = copy） | 可用（`size_t b(cxx14::move(a))` 走 ① 返回副本） | A（语义等价） | move.hpp ①；1.1.2 ref 轮 B |
| 32 | `nullptr` 关键字（C++98 目标档） | — | REJECT（C++98 无 `nullptr` 语法；用 `0`/`NULL`） | **B4**（语言级） | `ma_ptr_from_nullptr`、`nullptr_keyword_ma_ptr` c98 列 |
| 33 | `max_align_t` 作为参数/返回值按值传递（隐式拷贝） | ACCEPT | ACCEPT | A | `ma_func_arg`；`CstddefImplicit` 测试 |

### 3.5 差异汇总（50 case）

- **C++14 模式**：44 对齐 / 6 差异 = B1（2：`{1.5}`、`{1.5L}`）+ B2（2：`{0,0,0}`、`{0,0,0,0}`）+ B3（1：`max_align_t` tag move）+ C（1：`nullptr_t`）。
- **C++98 目标档**：额外 2 项 `nullptr` 关键字差异（B4，语言级；C++14 模式对齐）；B1/B2 在 C++98 档两侧均 ACCEPT（C++98 无窄化检查 / 无成员数检查）→ C++98 档仅 `nullptr` 语法与 `nullptr_t` C 类差异。
- **trait 对拍**：`is_convertible` 10 项在 g++-4.8 / g++-15 / clang++ C++98 三编译器输出完全一致（`int→size_t=1, size_t→int=1, void*→size_t=0, size_t→void*=0, int→MA=0, MA→int=0, MA→bool=0, MA→MA=1, size_t→bool=1, int→MA*=0`）。

## 4. P0 判定依据

- **explicit**：cstddef 公开面无构造函数/转换运算符（类型别名 + 聚合 POD + 宏）→ 无 explicit 实体可错；
  `max_align_t` 仅聚合初始化（`= {}`/`= {…}`/值初始化/拷贝初始化），`= 0` 等隐式转换两档均拒绝（#3）。
  聚合初始化的差异仅来自成员类型/数量（B13 布局，B1/B2），非 explicit 属性缺陷。
- **safe-bool**：无 `operator bool`/转换运算符；`max_align_t` 布尔上下文两档均拒绝（#12/#13）；标量布尔
  上下文是整型标准转换（#15）；`NULL→bool` 两侧一致（#16）。无 safe-bool 缺陷。
- **隐式转换**：`size_t`/`ptrdiff_t` 为宿主类型 `using` 别名（与 std 同一类型）→ 整型转换、指针差、
  `offsetof` 结果转换与 std 逐项一致；`NULL`/`0` 指针转换（宿主宏）一致；`max_align_t` 无隐式转换
  （`is_convertible` 10 项三编译器一致）。无 P0。
- **move-only**：无 move-only 类型可被错误拷贝；`max_align_t` 拷贝/移动语义平凡（1.1.3 已锁定）；
  唯一差异为 C++98 无 move ctor 的 tag 载体边界（B3，用拷贝等价）。
- **结论：P0 = 0；`include/cxx14/cstddef.hpp` 与 `detail/platform/compiler/stddef.hpp` 零改动。**

## 5. P1/B/C 登记（本轮不修）

### 5.1 B1 / B2：`max_align_t` 布局导致的聚合初始化差异（B13，实现定义）

| 项 | `std64`（GCC 6.4 C++14） | cxx14 |
|---|---|---|
| 成员 | `long long` + `long double`（2 个；i386 另有 `__float128`） | `long double` + `long long` + `void*` + 函数指针（4 个） |
| `= {1.5}` / `= {1.5L}` | REJECT（C++14 列表初始化窄化到 `long long`） | ACCEPT（首成员 `long double`） |
| `= {0,0,0}` / `= {0,0,0,0}` | REJECT（超过 2 成员） | ACCEPT（4 成员） |
| C++98 目标档 | `{1.5}`/`{0,0,0,0}` 均 ACCEPT（无窄化/成员数检查） | ACCEPT |
| 判定 | 既有 **B13** 布局登记（对齐不更小；`sizeof` 48 vs 32；成员集四类 ABI 对齐来源）。C++14 列表初始化对成员类型的窄化/成员数是成员布局的直接后果；标准只约束 POD + 对齐，不约束成员。**不修**（改布局会破坏四类 ABI 对齐来源或对齐契约）。 | 同左 |
| 证据 | `results.json` `ma_agg_double/ldouble/three/four`；1.1.3 报告 §5.1 |

### 5.2 B3：`max_align_t` 的 tag 移动载体不可用（C++98 无 move ctor）

C++14 `max_align_t b(std::move(a));` 走隐式 move 构造（等价于拷贝）；C++98 无右值引用/move ctor，
`cxx14::move` 对类类型返回 `tag<T>`，而 `max_align_t` 为保持聚合性没有 tag 构造 → `max_align_t b(cxx14::move(a))`
不可用（探针 `ma_move_cxx14`：std64 ACCEPT / cxx14 REJECT）。移植写法：`max_align_t b(a);`（平凡可拷贝，
语义等价）。标量 `size_t` 的 `cxx14::move` 走「平凡类型返回副本」路径可用。1.1.2 ref 轮已登记
「C++14 `&&` 绑定在 C++98 不可表达」的 B 边界，本条是其具体表现。**不修**（为 `max_align_t` 加 tag 构造
会破坏聚合性，代价大于收益）。

### 5.3 B4：C++98 目标档无 `nullptr` 关键字（语言级）

`max_align_t* p = nullptr;` 在 C++14 语言模式两侧均 ACCEPT（语言关键字，不依赖 `cxx14::nullptr_t`
类型）；C++98 目标档语法错误（用 `0`/`NULL`）。属语言差异，非 cstddef 接口缺陷。

### 5.4 C：`nullptr_t` / `byte`

- `nullptr_t`：C++14 `<cstddef>` 提供 `std::nullptr_t`；C++98 无 `nullptr` 关键字，按 C 类政策不提供
  （`nullptr_t_absent`：std64 ACCEPT / cxx14 REJECT；既有负向 `neg_nullptr_t_not_exported.cpp`；契约 #20）。
- `byte`：C++17 类型，C++14 面两侧均无（`byte_absent` 双 REJECT）。

## 6. P2（本轮处置）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | explicit/隐式转换/safe-bool/move-only 专项测试缺口：1.1.3 已覆盖类型属性/`=delete`/`=default`/访问控制/聚合，未成组锁定「`max_align_t` 无隐式转换（`is_convertible`）」「`size_t`/`ptrdiff_t` 整型隐式转换与布尔上下文」「`NULL`/`0` 指针转换」「`offsetof` 结果转换」「聚合全成员/括号省略/拷贝初始化」 | **本轮修复**：新增 `tests/unit/cxx14/cstddef_implicit_test.cpp`（5 TEST） |
| P2-2 | C++14 模式下的窄化/成员数差异（B1/B2）与 `max_align_t` tag 移动（B3）无法在 C++98 单元测试中表达 | 以 50 case 探针矩阵 + 报告固化（§3/§9） |
| P2-3 | 契约 `docs/test-contract/cxx14.md` #19 可补充 B13 的聚合窄化/成员数边界 | 写范围外，记录于 §5.1 |

## 7. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/cxx14/cstddef_implicit_test.cpp` | 新增 | 5 TEST：`size_t`/`ptrdiff_t` 隐式整型转换与布尔上下文（含 `is_convertible` 10 项）；`max_align_t` 无隐式转换（`is_convertible` 7 项）；`max_align_t` 聚合/值/拷贝初始化与嵌套聚合；`NULL`/`0`→指针转换；`offsetof` 结果隐式转换（→`int`/→`bool`/算术/按值传参） |
| `docs/验证/1.1.4/cstddef.md` | 新增 | 本报告 |

> `include/cxx14/cstddef.hpp`、`include/cxx14/detail/platform/compiler/stddef.hpp` **零改动**：P0 = 0。

## 8. 测试与门禁结果

构建目录：`/home/wpx/桌面/tmp/cxx14-114-cstddef-build`（`cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`，`cmake --build . -j3`，测试串行）。

| 项 | 命令 | 结果 |
|---|---|---|
| cstddef 测试（5 TU） | `ctest -R cstddef --output-on-failure` | **5/5 PASS**（新增 TU 5/5） |
| 全量单元+集成+回归+std14 | `ctest` | **308/308 PASS** |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module cxx14 --gate` | 8 项，FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module cxx14` | 5 项，FAIL 0 |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（986 条 cxx14 include，0 细粒度/detail） |
| license | `python3 tools/check_license_headers.py --repo .` | total=827 bad=0 |
| include 层叠 | `python3 tools/layer_guard.py --repo . --gate` | PASS（158 头，违规 0，悬空 0） |
| 布局 | `python3 tools/check_layout.py --repo .` | PASS |
| 严格档（新 TU，g++-15/clang++ `-Wall -Wextra -Werror`；g++-4.8 `-Wall -Werror`） | `g++ -std=c++98 …` | 0 告警（`= {}` 在 g++-4.8 `-Wextra` 下同既有 1.1.2 测试一样触发 `-Wmissing-field-initializers`；仓库构建不带 `-Wextra`，g++-4.8 `-Wall -Werror` 干净） |

## 9. 复现（关键探针）

```sh
P=/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.4-cstddef
REPO=/home/wpx/桌面/tmp/cxx14-114-worktrees/cstddef
G64=$REPO/third_party/gcc-6.4/include/c++/6
G64A=$REPO/third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6

# 1) 50 case 显式/隐式/布尔/聚合/move 矩阵：std64 vs cxx14（C++14 模式 + C++98 目标档）
python3 $P/run_implicit_matrix.py
# 预期 C++14 差异仅：ma_agg_double/ldouble/three/four（B1/B2，B13 布局）、
#   ma_move_cxx14（B3，tag 载体）、nullptr_t_absent（C 类）；
#   C++98 另有 nullptr 关键字语法差异（B4）；其余 43 项全对齐。

# 2) is_convertible 对拍（g++-4.8/15、clang++ C++98 三编译器一致）
for cc in g++-15 g++-4.8 clang++; do
  $cc -std=c++98 -w -I $REPO/include $P/cvt.cpp -o /tmp/cvt && /tmp/cvt
done
```
