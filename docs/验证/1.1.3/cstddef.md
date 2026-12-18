# 1.1.3 cstddef：类型 / 特殊成员 / 访问控制审计

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.3 第一轮（特殊成员 `=delete`/private 未定义/`=default`/拷贝移动析构/trivial/访问控制/move-only） |
| 模块 | cstddef（公开头 `include/cxx14/cstddef.hpp`；实现 `include/cxx14/detail/platform/compiler/stddef.hpp`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-113-worktrees/cstddef` / `ver113/cstddef`（基于 1.1.2 集成 `53e99d18` 新建 worktree） |
| 对照参考 | vendored GCC 6.4 `<cstddef>`（`-nostdinc++` 双编译，列 `std64`）；C++14 [cstddef.syn]；宿主 C stddef.h（GCC 15，x86_64 LP64） |
| 审计维度 | 公开类型（`size_t`/`ptrdiff_t`/`max_align_t`）的特殊成员（`=delete`/private 未定义/隐式 `=default`/拷贝·移动·析构）、trivial/standard-layout、聚合性与公开成员访问、`nullptr_t`/`byte` 的 C 类边界、move-only（无此类类型） |
| 结论 | **P0 = 0**；**P1 = 0**（本轮维度无「可修属性缺陷」）。cstddef 公开面 = 2 个宿主类型别名 + 1 个 POD 结构 + 宿主宏，**无类成员函数/无 `=delete`/无 private 封印/无 move-only 类型**；`size_t`/`ptrdiff_t`/`max_align_t` 的 15 项特殊成员 trait 在 `std64` 与 cxx14（C++14 模式）**逐值一致**（仅 `sizeof(max_align_t)` 32 vs 48 为既有 B13 实现定义差异）；C++98 目标档三编译器（g++4.8/15、clang++）输出一致；聚合/公开成员访问/非 final/offsetof 全部对齐 |
| 源码改动 | **无**（P0=0；不做伪修复：`sizeof`/成员数属实现定义 B13，不能以破坏 POD/对齐的方式强行对齐宿主布局；`nullptr_t`/`byte` 为既有 C 类政策） |
| 测试 | 新增 `tests/unit/cxx14/cstddef_special_members_test.cpp`（5 TEST，纯 C++98，GLOB 自动注册） |
| 结果 | cstddef 测试 **4/4 PASS**（新增 TU 5/5）；全量 ctest **288/288 PASS**；purity 8/8、契约 5/5、include 粒度/license(803, bad=0)/layer/layout 全绿；新 TU 在 g++-15/clang++ `-std=c++98 -Wall -Wextra -Werror` 与 g++-4.8 `-Wall -Werror` 下 0 告警 |

## 1. 审计口径

- **P 级定义（本轮）**
  - **P0**：公共类型的特殊成员/平凡性/聚合性/访问控制与 C++14 参考矛盾且可修（如本应隐式平凡的特殊成员被用户定义、本应公开的成员被 private/protected、`=delete` 失效、move-only 变可拷贝、聚合性丢失）。
  - **P1**：实现定义的类型属性差异（`sizeof`/布局/成员数依赖 ABI 与实现）或跨模块近似边界；登记不改（不伪造布局/非平凡）。
  - **P2**：文档化边界、诊断差异、测试/契约缺口。
  - **A / B / C / N/A**：A = 与 C++14/GCC 6.4 一致；B = 既有 C++98/实现定义载体边界；C = 既有 C 类不提供政策；N/A = C++14 公开面无此属性。
- **对照方式（四轨）**
  1. **特殊成员 trait 矩阵**：`size_t` / `ptrdiff_t` / `max_align_t` / `const max_align_t` × 18 项（trivially-copyable / copy·move ctor·assign / dtor / trivial / standard-layout / destructible / empty / polymorphic / abstract / default·copy·move constructible·assignable / sizeof），`std64` vs cxx14 C++14 模式；
  2. **C++98 目标档**：同一矩阵在 g++-4.8 / g++-15 / clang++ `-std=c++98` 三编译器输出对拍（跨编译器稳定性）；
  3. **聚合 / 访问 / 特殊成员可用性矩阵**：18 个编译 case（`{}` / `{0}` / `{0,0}` / `{0,0,0,0}` 聚合初始化、值初始化、默认初始化、拷贝构造/赋值、数组、派生类、指针、`offsetof`、`NULL`、`size_t`/`ptrdiff_t`、`nullptr_t`/`byte` 缺席）；
  4. **成员访问**：两侧各自成员名探针（std64 的 `__max_align_ll` / cxx14 的 `__cxx14_max_align_long_double`）确认成员均 public。
- **探针位置**（桌面 tmp，只读审计资产，不入库）：
  - `/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.3-cstddef/`
    - `traits_probe.cpp` + `tp_std64.txt`、`tp_c14.txt`、`tp_c98_g15.txt`、`tp_c98_g4.8.txt`、`tp_c98_clang.txt`
    - `access_probe.py` + `access_results.json` + `csd_*.cpp`（18 个编译 case 源）

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现特殊成员/平凡性/聚合性/访问控制缺陷：`size_t`/`ptrdiff_t` 为宿主平凡整型别名；`max_align_t` 为隐式特殊成员齐全的平凡标准布局聚合（公开成员、可作基类、非 final）；无 `=delete`/private 封印；`nullptr_t`/`byte` 为既有 C 类 |
| P1 | **0** | 本轮无「可修属性缺失」；实现定义布局差异归 B（§5） |
| P2 | 1 | 特殊成员 / 聚合·公开成员访问 / 派生·offsetof 专项测试缺口（1.1.1 覆盖 POD+const、1.1.2 覆盖 ref，未成组锁定特殊成员可用性与聚合/访问面）→ **本轮补** `cstddef_special_members_test.cpp`（5 TEST） |
| B 边界（保持） | 3 类 | ① `max_align_t` 的 `sizeof`/布局/成员数（std64 32 / cxx14 48；2 vs 4 成员）——实现定义，标准只约束 POD + 对齐，既有 B13；② `nullptr_t` C 类不提供（C++11 类型；C++98 无 `nullptr`，虚假模拟被禁止）；③ `byte` C++17 不提供 |
| N/A | 3 类 | `=delete`/private 封印（cstddef 公开面无类成员/拷贝封印）；move-only 类型（无）；`mutable`/ref-qualified 成员（无成员函数） |

## 3. 审计矩阵

> 等级：**A** = 与 C++14/GCC 6.4 一致；**B** = 既有实现定义/载体边界；**C** = 既有 C 类政策；**N/A** = C++14 面无此属性。

### 3.1 特殊成员 / trivial 对拍（`std64` vs cxx14 C++14 模式，18 项）

| # | 类型 | `std64`（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | `size_t` | `tc=1 tcc=1 tmc=1 tca=1 tma=1 td=1 triv=1 sl=1 des=1 emp=0 poly=0 abs=0 defc=1 cc=1 ca=1 mc=1 ma=1 sz=8` | 逐值相同 | A | `tp_std64.txt` 第 1 行 vs `tp_c14.txt` 第 1 行 |
| 2 | `ptrdiff_t` | 同上（sz=8） | 逐值相同 | A | 第 2 行 |
| 3 | `max_align_t` | `tc=1 tcc=1 tmc=1 tca=1 tma=1 td=1 triv=1 sl=1 des=1 emp=0 poly=0 abs=0 defc=1 cc=1 ca=1 mc=1 ma=1` | 逐值相同（**仅 `sz=48` vs `32`**） | A（B13 布局） | 第 3 行 |
| 4 | `const max_align_t` | `tc=1 tcc=1 tmc=1 tca=0 tma=0 td=1 triv=1 sl=1 des=1 cc=1 ca=0 mc=1 ma=0` | 逐值相同 | A | 第 4 行 |
| 5 | 隐式特殊成员是否被用户声明 | `max_align_t` 为聚合（无用户构造/析构/赋值），特殊成员全部隐式且平凡 | 一致（`struct` 4 个公开标量成员，无任何用户声明特殊成员） | A | 源码 `detail/platform/compiler/stddef.hpp:81-90`；`traits_probe.cpp` |
| 6 | C++98 目标档跨编译器稳定性 | — | g++-15 / g++-4.8 / clang++ 三份输出**完全一致**（`const max_align_t` 的 `tc` 在 g++-4.8 为 0 属旧编译器 `__has_trivial_copy(const T)` 近似，见 §5.4；非 cstddef 缺陷） | A | `tp_c98_g15.txt` / `tp_c98_g4.8.txt` / `tp_c98_clang.txt` |

> 注：`tc/tcc/tmc/tca/tma/td/triv/sl/des/emp/poly/abs/defc/cc/ca/mc/ma` 依次为
> `is_trivially_copyable / trivially_copy_constructible / trivially_move_constructible /
> trivially_copy_assignable / trivially_move_assignable / trivially_destructible /
> is_trivial / is_standard_layout / is_destructible / is_empty / is_polymorphic /
> is_abstract / is_default_constructible / is_copy_constructible / is_copy_assignable /
> is_move_constructible / is_move_assignable`。

### 3.2 聚合性 / 公开成员访问 / 特殊成员可用性（编译矩阵）

| # | 场景 | `std64`（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 7 | `max_align_t a = {};`（空聚合初始化） | ACCEPT | ACCEPT | A | `access_results.json` `aggregate_empty_init` |
| 8 | `max_align_t a = {0};` | ACCEPT | ACCEPT | A | `aggregate_one_init` |
| 9 | `max_align_t a = {0, 0};` | ACCEPT | ACCEPT | A | `aggregate_two_init` |
| 10 | `max_align_t a = {0, 0, 0, 0};` | **REJECT**（std 仅 2 成员） | ACCEPT（cxx14 4 成员） | B（成员数实现定义，§5.1） | `aggregate_four_init` |
| 11 | 值初始化 `max_align_t a = max_align_t();` | ACCEPT | ACCEPT | A | `value_init_temp` |
| 12 | 默认初始化 `max_align_t a;`（平凡默认构造，成员未初始化） | ACCEPT | ACCEPT | A | `default_init` |
| 13 | 拷贝构造 + 拷贝赋值 + 析构 | ACCEPT | ACCEPT | A | `copy_ctor_assign`；`NoDeletedOrPrivateSpecialMembers` |
| 14 | 数组 `max_align_t arr[2] = {};` | ACCEPT | ACCEPT | A | `array_of_max_align` |
| 15 | 派生类 `struct D : max_align_t {};`（非 final、可作基类） | ACCEPT | ACCEPT | A | `derived_from_max_align` |
| 16 | 指针 / 成员访问：两侧各自成员名均可直接读写（**成员 public**） | ACCEPT（`__max_align_ll`） | ACCEPT（`__cxx14_max_align_long_double`） | A | `member_access_std` / `member_access_cxx` |
| 17 | 含 `max_align_t` 成员的结构 `offsetof(S, m)` | ACCEPT | ACCEPT | A | `offsetof_struct`；`OffsetofAndNullForwarded` |
| 18 | `NULL` 宏全局可用 | ACCEPT | ACCEPT | A | `null_macro` |
| 19 | `size_t` / `ptrdiff_t` 默认/拷贝/赋值/析构 | ACCEPT | ACCEPT | A | `size_t_aggregate` / `ptrdiff_aggregate` |
| 20 | `nullptr_t` 存在性 | ACCEPT（C++14 `<cstddef>` 有 `std::nullptr_t`） | **REJECT**（C 类不提供） | C（既有政策） | `nullptr_t_absent`；`neg_nullptr_t_not_exported.cpp`；契约 #20 |
| 21 | `byte` 存在性 | REJECT（C++17 才有） | REJECT | A（C++14 面一致） | `byte_absent` |

> 说明：`= {}` / `{0}` / `{0,0}` 能编译的前提是「无用户声明构造函数」且「无非 public 非静态数据成员」
> （C++98 8.5.1 / C++11 [dcl.init.aggr] 的聚合定义）；`= {0,0,0,0}` 进一步证明 cxx14 的 4 个
> 成员全部 public 且可聚合初始化。`max_align_t` 的成员名/数量属实现细节，测试不命名内部成员。

### 3.3 `=delete` / private 未定义 / move-only

| # | 场景 | C++14/GCC 6.4 | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 22 | `cstddef` 公开面 `= delete` / private 未定义封印 | C++14 `<cstddef>` 无类、无函数、无 deleted 成员（类型别名 + POD 类型 + 宏） | `cstddef.hpp` = `<cstddef>` include + 3 个 `using`；`stddef.hpp` = 1 个 `struct`（无用户特殊成员）；`grep "= *delete\|private:"` = **0** | A / N/A | 源码审查；`traits_probe.cpp` 全部 cc/ca/mc/ma=1 |
| 23 | 拷贝/赋值/析构被封印？ | 无 | 无（`NoDeletedOrPrivateSpecialMembers`：拷贝构造/拷贝赋值/析构表达式与运行期全部可用；`is_copy_constructible/assignable`、`is_move_*` 全 1） | A | `traits_probe.cpp`；测试 |
| 24 | move-only 类型 | cstddef 无 move-only 类型（标量 + 平凡 POD） | 无；`max_align_t` 平凡可拷贝/可移动（`tcc=tmc=tca=tma=1`） | N/A | `tp_std64.txt` 第 3 行 |
| 25 | `=default` 显式默认化 | cstddef 无显式 `=default` 声明（特殊成员全隐式） | 无 `=default`（全隐式） | A | 源码；`grep "= *default"` = 0 |

## 4. P0 判定依据

- **特殊成员/平凡性**：`size_t`/`ptrdiff_t` 为宿主整型别名（`using ::std::size_t` / `::std::ptrdiff_t`），
  特殊成员全部平凡；`max_align_t` 为无用户声明的 `struct`（4 个公开标量成员）→ 隐式默认/拷贝/移动
  构造与赋值、平凡析构，`is_trivial/is_standard_layout/is_trivially_copyable` 全真，与 `std64`
  18 项 trait 逐值一致（仅 `sizeof` 为既有 B13 差异）。
- **聚合性与访问控制**：`= {}` / `{0}` / `{0,0}` 聚合初始化两侧均可编译（证明无用户构造、无
  private/protected 数据成员）；4 元聚合初始化证明 cxx14 全部 4 个成员 public；可作基类（非 final）；
  成员访问探针两侧各自均可直接读写。
- **`=delete`/private 未定义**：公开面不存在任何 deleted/private 封印；拷贝/赋值/析构表达式与
  运行期均可用；无 move-only 类型可被「变成可拷贝」。
- **C 类边界**：`nullptr_t`（C++11）与 `byte`（C++17）按既有政策不提供，不属于本轮可修 P0；
  `nullptr_t` 有既有负向用例固化。
- **结论：P0 = 0，`include/cxx14/cstddef.hpp` 与 `detail/platform/compiler/stddef.hpp` 零改动。**

## 5. P1/B 登记（本轮不修）

### 5.1 `max_align_t` 的 `sizeof`/布局/成员数（B13，实现定义）

| 项 | 值 |
|---|---|
| `std64`（GCC 6.4 / GCC 15 C stddef.h） | `sizeof` = 32，2 个成员（`__max_align_ll`、`__max_align_ld`），对齐 16（x86_64） |
| cxx14 | `sizeof` = 48，4 个成员（`long double`、`long long`、`void*`、函数指针），对齐 16（x86_64；i386 16、MSVC 8） |
| 判定 | C++14 [cstddef.syn] 只要求 `max_align_t` 为 POD 且对齐不小于任何标量；不约束大小/成员数。既有 **B13** 登记（对齐不更小；过对齐对 POD 载体安全）。**不修**：强行对齐宿主布局需改成员集合，会破坏「四类 ABI 对齐来源」设计且无标准收益。 |
| 证据 | `tp_std64.txt` vs `tp_c14.txt` 第 3 行；`access_results.json` `aggregate_four_init`；1.1.1 报告 §4 对齐矩阵 |

### 5.2 `nullptr_t`（C 类，既有政策）

C++14 `<cstddef>` 提供 `std::nullptr_t`；C++98 无 `nullptr` 关键字，本库不做语言标准版本分支，
按 C 类不提供（契约 #20；负向 `tests/negative/smart_ptr/neg_nullptr_t_not_exported.cpp` 固化
`cxx14::nullptr_t` 不可命名；探针 `nullptr_t_absent`：std64 ACCEPT / cxx14 REJECT）。

### 5.3 `byte`（C++17，C 类，不在 C++14 面）

`byte` 为 C++17 新增，C++14 `<cstddef>` 无此名；探针 `byte_absent` 两侧均 REJECT（A，无需登记差异）。

### 5.4 旧编译器 `const` 平凡类 trait 近似（观察，非 cstddef 缺陷）

g++-4.8 `-std=c++98` 下 `cxx14::is_trivially_copyable<const cxx14::max_align_t>` 为 **0**
（g++-15 / clang++ 为 1，`std64` C++14 为 1）：旧 GCC 的 `__has_trivial_copy(const T)` 对
cv 限定类型保守判假（type_traits 近似档，非 cstddef 类型缺陷）。登记观察，供 type_traits 轮参考；
本轮测试不对 `const max_align_t` 的 `tc` 做硬断言（避免锁定旧编译器近似值）。

## 6. P2（本轮处置）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | 特殊成员 / 聚合·公开成员访问 / 派生·offsetof 专项测试缺口：1.1.1 覆盖 POD+const 可用性、1.1.2 覆盖引用绑定与左右值，但未成组锁定「隐式特殊成员齐全且平凡」「聚合初始化 + 公开成员」「可作基类 / 派生拷贝」「无 deleted/private 封印」 | **本轮修复**：新增 `tests/unit/cxx14/cstddef_special_members_test.cpp`（5 TEST） |
| P2-2 | 契约 `docs/test-contract/cxx14.md` #19 已含 `max_align_t` B13 与 `nullptr_t` C 类；`sizeof`/成员数 B 细节可补充 | 写范围外，记录于 §5.1 |

## 7. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/cxx14/cstddef_special_members_test.cpp` | 新增 | 5 TEST：size_t/ptrdiff_t 值类型特殊成员；max_align_t 隐式特殊成员/平凡性（18 项 trait）；聚合+公开成员+非 final+数组/派生/按值传递；无 deleted/private 封印；offsetof/NULL 转发 |
| `docs/验证/1.1.3/cstddef.md` | 新增 | 本报告 |

> `include/cxx14/cstddef.hpp`、`include/cxx14/detail/platform/compiler/stddef.hpp` **零改动**：P0 = 0。

## 8. 测试与门禁结果

构建目录：`/home/wpx/桌面/tmp/cxx14-113-cstddef-build`（`cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`，`cmake --build . -j3`，测试串行）。

| 项 | 命令 | 结果 |
|---|---|---|
| cstddef 测试（4 TU） | `ctest -R cstddef --output-on-failure` | **4/4 PASS**（新增 TU 5/5） |
| 全量单元+集成+回归+std14 | `ctest` | **288/288 PASS** |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module cxx14 --gate` | 8 项，FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module cxx14` | 5 项，FAIL 0 |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（935 条 cxx14 include，0 细粒度/detail） |
| license | `python3 tools/check_license_headers.py --repo .` | total=803 bad=0 |
| include 层叠 | `python3 tools/layer_guard.py --repo . --gate` | PASS（158 头，违规 0，悬空 0） |
| 布局 | `python3 tools/check_layout.py --repo .` | PASS |
| 严格档（新 TU，g++-15/clang++ `-Wall -Wextra -Werror`；g++-4.8 `-Wall -Werror`） | `g++ -std=c++98 …` | 0 告警 |

## 9. 复现（关键探针）

```sh
P=/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.3-cstddef
REPO=/home/wpx/桌面/tmp/cxx14-113-worktrees/cstddef
G64=$REPO/third_party/gcc-6.4/include/c++/6
G64A=$REPO/third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6

# 1) 特殊成员 trait 矩阵（size_t/ptrdiff_t/max_align_t/const max_align_t × 18 trait）
g++-15 -std=c++14 -w -nostdinc++ -I $G64 -I $G64A $P/traits_probe.cpp -o /tmp/tp_s && /tmp/tp_s > /tmp/tp_s.txt
g++-15 -std=c++14 -w -I $REPO/include -DCXX14_SIDE $P/traits_probe.cpp -o /tmp/tp_c && /tmp/tp_c > /tmp/tp_c.txt
diff /tmp/tp_s.txt /tmp/tp_c.txt        # 仅 sizeof(max_align_t) 32 vs 48（B13）

# 2) C++98 目标档跨编译器（输出三份一致；g++4.8 的 const tc 近似除外）
for cc in g++-15 g++-4.8 clang++; do
  $cc -std=c++98 -w -I $REPO/include -DCXX14_SIDE $P/traits_probe.cpp -o /tmp/tp_98 && /tmp/tp_98
done

# 3) 聚合/访问/特殊成员可用性矩阵（18 case）
python3 $P/access_probe.py
# 预期差异仅：aggregate_four_init（成员数 B13）、nullptr_t_absent（C 类）；其余 16 case 全对齐

# 4) 负向 C 类（既有）
python3 $REPO/tools/run_negative_tests.py --repo $REPO --cxx g++ --filter neg_nullptr_t_not_exported
```
