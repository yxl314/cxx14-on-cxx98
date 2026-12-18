# 1.1.2 cstdint：类型/返回值引用与左右值边界审计

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.2 第一轮（ref 限定 `&`/`&&`、左右值边界） |
| 模块 | cstdint（公开头 `include/cxx14/cstdint.hpp`；平台后端 `include/cxx14/detail/platform/compiler/stdint.hpp`、`stdint_limits.hpp`；测试 `tests/unit/cxx14/cstdint*`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-112-worktrees/cstdint` / `ver112/cstdint`（基于 1.1.1 集成分支 `b232d8dd` 新建独立 worktree） |
| 对照参考 | vendored GCC 6.4 `<cstdint>`（`-nostdinc++` 双编译）；C++14 [cstdint.syn]；宿主 C99 `<stdint.h>`（glibc 2.39 / x86_64 LP64） |
| 审计维度 | ref-qualified 成员、左/右值对象调用、const&/const&& 边界、**类型引用性（别名是否为引用）**、**宏展开的纯右值性（返回值引用面）** |
| 结论 | **P0 = 0**；**P1 = 0**。cstdint 公开面**没有类、成员函数、自由函数**（仅 28 个定宽整型别名 + 55 个 MIN/MAX/常量构造宏 + 平台 typedef），ref-qualified 成员与「返回值引用」在本模块为 **N/A**；实际可观察的两面均与 C++14/GCC 6.4 一致：28 别名全部为**非引用**宿主整型值类型（28/28 同型），19 个代表宏展开为**纯右值**（不可取址/赋值/绑定非 const 左值引用，可绑定 const&/按值传参/参与算术），40 case × 5 配置对拍 **0 偏离** |
| 源码改动 | **无**（P0=0；不做伪修复：不能把宏/别名改成「看起来像 ref 限定」的形态，C++14 cstdint 本就没有 ref API） |
| 测试 | 新增 `tests/unit/cxx14/cstdint_ref_test.cpp`（4 TEST，纯 C++98，GLOB 自动注册） |
| 结果 | cstdint 3 TU **3/3 PASS**（新增 4 TEST 全过）；全量 ctest **268/268 PASS**；purity 8/8、契约 5/5、include 粒度/license(781, bad=0)/layer 全绿 |

## 1. 审计口径

- **P 级定义（本轮，与其他模块一致）**
  - **P0**：C++14 合法的 ref/左右值用法在 cxx14 不可用；本库类型/宏引入错误的引用语义（如别名实为引用类型、宏展开成为左值）。
  - **P1**：属性差异影响重载/异常规格等可观察行为，但 C++98 不可精确表达或影响面受限 → 登记。
  - **P2**：文档化边界、诊断差异、测试/契约缺口、仅影响元数据。
  - **A / N/A / B**：A = 与 C++14/GCC 6.4 一致；N/A = C++14 公开面本来就无该属性（本轮判定主依据）；B = 已登记 C++98 近似边界。
- **对照方式（四轨）**
  1. **基线静态扫描**：cstdint 公开头 + 两个平台后端头的类/成员函数/自由函数/引用 token 扫描；
  2. **GCC 6.4 C++14 真参考**：std 侧 `-nostdinc++ -I third_party/gcc-6.4/include/c++/6 …`（列 `std64`），避免宿主 GCC 15 标准库演化干扰；
  3. **目标档压测**：cxx14 侧 `-std=c++98`（g++-4.8 / g++-15）与 `-std=c++14` 各跑一遍，比较 ACCEPT/REJECT；
  4. **运行期/编译期断言**：新测试以 C++98 可移植的「T& 重载 vs 省略号」左值探针 + 同型偏特化断言，锁死宏纯右值与别名值类型语义。
- **探针位置**（桌面 tmp，只读审计资产，不入库）：
  - `/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.2-cstdint/run_cstdint_ref.py`（40 case：34 正向 ACCEPT + 6 负向 REJECT，× 5 配置）
  - 同目录 `cases/`、`results.json`。

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现「C++14 有 ref/左右值 API 而 cxx14 缺失」或「类型/宏引用语义错误」：模块公开面本无函数/成员，别名非引用，宏为纯右值；std64 vs cxx14 40 case 对拍 0 偏离 |
| P1 | **0** | 本族无「C++98 可近似但缺失」的 ref 项：无 ref-qualified 成员、无函数/返回值、无右值引用形参可近似；宏纯右值是 C/C++ 字面量语义，C++98 与 C++14 天然一致 |
| P2 | 1 | ref/左右值专项测试缺口（既有 cstdint 测试覆盖宽度/宏值/coexistence，未锁定「别名非引用」与「宏纯右值」）→ **本轮补** `cstdint_ref_test.cpp` |
| N/A | 3 类 | ref-qualified 成员（无类/成员）；返回值引用/参数引用（无函数）；const&& 边界（无引用形参/返回值） |
| B 边界（保持） | 2 类 | 前轮既有登记：`WCHAR_*`/`SIG_ATOMIC_*` 的 C 类宏面承诺缺口（1.1.1 P1 观察，非 ref 维度）；ILP32 下 `INT64_C` 展开 `-Wlong-long` 告警面与宿主同形（B13-AUDIT-03，非 ref 维度） |

## 3. 审计矩阵

> 等级：**A** = 与 C++14/GCC 6.4 一致；**N/A** = C++14 公开面无此属性；**P2** = 测试缺口已补。

### 3.1 ref-qualified 成员与「返回值引用」（N/A 判定）

| # | 维度 | C++14/GCC 6.4 事实 | cxx14 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | ref-qualified 成员函数（`() &` / `() &&` / `const&` / `const&&`） | `<cstdint>` 无类、无成员函数（GCC 6.4 该头仅 `using ::intN_t;` 等 28 个 using + `#include <stdint.h>`，C++11 起才暴露 `std::` 名） | 同形：`cstdint.hpp` = 2 个 detail include + 28 个 `using`；平台头 = typedef + 宏 | **N/A** | 源码审查（§4.1 扫描命令）；vendored `cstdint` 尾部 28 个 `using ::...` |
| 2 | 返回值引用 / 参数引用（函数边界的 `T&`/`T&&`） | 无自由函数、无成员函数 → 无返回值/参数引用面 | 同形 | **N/A** | 同上；`grep -nE "(^|[^&])&([^&]|$)" cstdint.hpp stdint.hpp` = 0 类型引用 token |
| 3 | 左右值对象调用 | 无对象/成员 → 无此面 | 同形 | **N/A** | 同上 |
| 4 | `const&&` 边界 | 无引用形参/返回值 → 无此面 | 同形 | **N/A** | 同上 |
| 5 | 宏展开的左值/右值类别 | C 移植物：`INT*_C`/`UINT*_C`/`*MAX*` 宏展开为**纯右值**整型常量表达式 | 与宿主宏同源（`#ifndef` 守卫、宿主优先），同样为纯右值 | A | §3.3（19 宏纯右值探针） |
| 6 | 别名类型引用性 | C++14 定宽整型别名是值类型（非引用/指针/数组） | 28/28 非引用、非指针、非数组、非成员指针、非函数、非 cv；`is_integral` 真 | A | §3.2 |

### 3.2 别名类型引用性 / 值类型语义（28 别名，P0 专项）

| # | 属性 | C++14 要求 | cxx14 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 7 | 别名非引用类型 | `is_reference<intN_t>` = false（别名是整型，不能是引用） | 28/28 `is_reference` 假（8 exact + 8 least + 8 fast + intptr/uintptr/intmax/uintmax） | A | 探针 `aliases_not_reference`（28 断言）；`CstdintRef.AliasesAreValueTypesNotReferences` |
| 8 | 别名非指针/数组/成员指针/函数 | 全部 false | 28/28 false（抽查矩阵全组通过） | A | 探针 `aliases_not_pointer` / `aliases_not_array` / `aliases_not_member_pointer`；测试同用例 |
| 9 | 别名非 cv 限定 | 别名本身不得是 const/volatile 类型 | 28/28 `is_const`/`is_volatile` 假 | A | 探针 `aliases_not_cv`；测试同用例 |
| 10 | 别名整型 + 符号 | `is_integral` 真；`int*` 有符号、`uint*` 无符号 | 28/28 整型；14 个 int* `is_signed`、14 个 uint* `is_unsigned` | A | 探针 `aliases_is_integral` / `aliases_sign`；测试同用例 |
| 11 | 与宿主 typedef 同型（1:1 替换） | 定宽整型须为宿主 C 类型（可与 `::intN_t`/宿主宏混用） | 28/28 `is_same<cxx14::T, ::T>` 真 | A | 探针 `aliases_host_identity`（28 断言，std64/cxx14 均 ACCEPT）；测试 `same_type<...>` 28 项 |

> 说明：别名实现为 `typedef ::intN_t`（平台后端）→ 类型引用性/值类型语义由宿主 typedef 结构性保证；
> 1.1.1 已锁定 cv 形态同一性，本轮补「**非引用** + 值语义」面。

### 3.3 宏左右值边界（19 个代表宏，纯右值）

| # | 场景 | C++14/GCC 6.4 + 宿主 stdint | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 12 | 宏展开是左值吗 | 否（纯右值） | 否（宿主宏同源） | A | 探针 `macro_prvalue_00..18`：`!PROBE_IS_LVALUE(INT64_C(1))` 等 19 项，std64/cxx14 均 ACCEPT |
| 13 | 取址 `&INT64_C(1)` | 非法 | 非法（同宿主宏） | A | 负向探针 `macro_address_of`（std64/cxx14 均 REJECT：lvalue required as unary '&'） |
| 14 | 赋值 `INT64_C(1) = 2` | 非法 | 非法 | A | 负向探针 `macro_assign`（两侧 REJECT：lvalue required） |
| 15 | 自增 `++INT64_C(1)` / `INT64_C(1)++` | 非法 | 非法 | A | 负向探针 `macro_preincrement` / `macro_postincrement`（两侧 REJECT） |
| 16 | 绑定非 const 左值引用 `int64_t& r = INT64_C(1)` | 非法 | 非法 | A | 负向探针 `macro_bind_nonconst_lref` / `..._short`（两侧 REJECT：cannot bind non-const lvalue reference） |
| 17 | 绑定 const& / 按值传参 / 算术比较 | 合法 | 合法 | A | 探针 `macro_prvalue_*` 正向部分（const& 绑定 + by-value + 算术/比较，std64/cxx14 均 ACCEPT） |
| 18 | 宏展开类型/宽度（C++14 `decltype`） | `INT64_C`→`int64_t`、`UINT64_C`→`uint64_t`、`INTMAX_C`→`intmax_t`、`UINTMAX_C`→`uintmax_t`（宿主宏定义）；`INT8_C`→宿主实现定义整型（glibc 为 `int`） | 逐项同型（同宿主宏；`#ifndef` 守卫宿主优先） | A | 探针 `macro_type_int64` / `_uint64` / `_intmax` / `_uintmax` / `_int8_host_like`（std64 与 cxx14 均 ACCEPT、且 std64 vs cxx14 0 差异） |
| 19 | 宏值/极值与别名一致 | `INT64_MAX == (int64_t)((uint64_t)-1 >> 1)`、`UINT64_MAX == (uint64_t)-1`、`INTPTR_MAX`/`UINTPTR_MAX`/`INTMAX_MAX`/`UINTMAX_MAX`、`SIZE_MAX == (size_t)-1`、`PTRDIFF_MAX` 关系 | 一致 | A | `CstdintRef.MacroExpansionsMatchAliasWidthsAndValues`；探针 `macro_convert_to_alias` |
| 20 | `intptr_t`/`uintptr_t` 值↔指针往返 | 值类型语义；指针→整数→指针可往返 | 一致 | A | 探针 `intptr_roundtrip`；`CstdintRef.PointerWidthAliasesRoundTripWithoutReferences` |

> 「返回值引用」面：`INT*_C`/`UINT*_C`/`*MAX*` 宏是**文本展开的常量表达式**而非函数返回值，
> 因此 C++98/C++14 的左右值类别天然一致（不存在 C++14 返回 `T&&` 而 C++98 无法表达的问题）。

### 3.4 N/A 与既有边界（不修）

| # | 项 | 说明 |
|---|---|---|
| 21 | ref/const&/const&& 形参与成员 | cstdint 无函数/成员 → N/A；C++98 不可拼写右值引用对本模块无影响 |
| 22 | `WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` | 1.1.1 已登记 P1 观察（公开面 C 类，宏经宿主传递；非 ref 维度，本轮不重复处置） |
| 23 | ILP32 `INT64_C` 的 `-Wlong-long` | 宿主宏拼写告警面与宿主 `<stdint.h>` 同形（B13-AUDIT-03 既有 B，非 ref 维度） |

## 4. P0 判定依据

- **ref 维度对 cstdint 结构性 N/A**：公开头 = include + 28 个 `using`；平台后端 = typedef + 宏；
  **0 个类、0 个成员函数、0 个自由函数** → 无 ref-qualified 成员、无返回值/参数引用、
  无左右值对象调用面（§3.1）。
- **唯一可观察的两面均对齐**：
  1. 28 别名全部为**非引用 / 非指针 / 非数组 / 非成员指针 / 非函数 / 非 cv** 的宿主整型值类型
     （§3.2，28/28；与 `::T` 同型）；
  2. 19 个代表宏展开为**纯右值**：不可取址/赋值/绑定非 const 左值引用，可绑定 const&/按值传参/参与算术，
     宏展开类型/宽度与目标别名一致（§3.3）。
- **对拍**：40 case × 5 配置（std 宿主 C++14、std64 vendored GCC 6.4、cxx14 C++98 g++-4.8/g++-15、
  cxx14 C++14）**0 偏离**；负向 6 case（取址 / 赋值 / 自增×2 / 绑定非 const 左值引用×2）在 std64 与 cxx14 均以同一语言原因 REJECT。
- **结论：P0 = 0，`include/cxx14/cstdint.hpp` 与平台头零改动**（不做"把宏/typedef 包装成假 ref API"的伪修复；
  C++14 `<cstdint>` 本就没有 ref API 可对齐）。

## 5. P1/B 登记

| # | 项 | 结论 |
|---|---|---|
| 1 | ref-qualified / 返回值引用 / const&& | 无 → **N/A**，不登记 B（不伪造 C++14 不存在的 API） |
| 2 | 宏展开左右值类别 | 纯右值，C++98/C++14 一致 → **A**，不登记 B |
| 3 | 前轮 `WCHAR_*`/`SIG_ATOMIC_*` 公开承诺缺口 | 1.1.1 P1 观察，携带至汇总轮决定；本轮 ref 维度不处置 |
| 4 | 别名非引用/非 cv 值语义 | A（宿主 typedef 单一事实源结构性保证） |

## 6. P2（本轮处置）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | 既有 cstdint 测试覆盖精确宽度/最小最大宽度/MIN-MAX 宏/指针-常量宏/双头共存（1.1.0）与类型属性/const 限定/同一性（1.1.1），但未锁定「**别名非引用**」「**宏展开纯右值**（返回值引用面的可观察部分）」这两条 ref 边界 | **本轮修复**：新增 `tests/unit/cxx14/cstdint_ref_test.cpp`（4 TEST） |
| P2-2 | 契约 `docs/test-contract/cxx14.md` 无 ref/左右值维度（cstdint 本无函数面） | 写范围外；本报告 §3 承载登记 |

## 7. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/cxx14/cstdint_ref_test.cpp` | 新增 | ref/左右值边界专项测试（4 TEST）：28 别名非引用值类型/宿主同型/符号；19 宏纯右值（左值探针，C++98 可移植）；宏取值/宽度/极值；intptr/uintptr 值↔指针往返 |
| `docs/验证/1.1.2/cstdint.md` | 新增 | 本报告 |

> `include/cxx14/cstdint.hpp`、`include/cxx14/detail/platform/compiler/stdint.hpp`、
> `stdint_limits.hpp` **零改动**：P0 = 0。

## 8. 测试与门禁结果

构建目录：`/home/wpx/桌面/tmp/cxx14-112-cstdint-build`（`cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`，`cmake --build . -j4`，测试串行）。

| 项 | 命令 | 结果 |
|---|---|---|
| cstdint 测试（3 TU） | `ctest -R cstdint --output-on-failure` | **3/3 PASS**（新增 TU 4 TEST 全过） |
| 全量单元+集成+回归+std14 | `ctest` | **268/268 PASS** |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module cxx14 --gate` | 8 项，FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module cxx14` | 5 项，FAIL 0 |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（890 条 cxx14 include，0 细粒度/detail） |
| license | `python3 tools/check_license_headers.py --repo .` | total=781 bad=0 |
| include 层叠 | `python3 tools/layer_guard.py --repo . --gate` | PASS（158 头，违规 0，悬空 0） |
| 严格档（新 TU，g++-4.8/15、clang++ C++98 `-Wall -Wextra -Werror`） | `g++ -std=c++98 -Wall -Wextra -Werror -fsyntax-only …` | 0 告警（3 编译器） |

## 9. 复现（关键探针）

```sh
P=/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.2-cstdint
REPO=/home/wpx/桌面/tmp/cxx14-112-worktrees/cstdint

# 1) ref/左右值矩阵（40 case × 5 配置：std / std64=vendored GCC6.4 / cxx14 C++98×2 / cxx14 C++14）
python3 $P/run_cstdint_ref.py          # 输出 0 偏离（差异行才打印）；results.json 记录全量

# 2) 宏纯右值负向证据（std64 与 cxx14 均以同一语言原因 REJECT）
g++-15 -std=c++14 -w -fsyntax-only -nostdinc++ \
  -I $REPO/third_party/gcc-6.4/include/c++/6 \
  -I $REPO/third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6 \
  $P/cases/macro_address_of.cpp        # lvalue required as unary '&'
g++-15 -std=c++98 -w -fsyntax-only -I $REPO/include -DCXX14_SIDE \
  $P/cases/macro_address_of.cpp        # 同形拒绝

# 3) 别名非引用 + 宏纯右值（C++98 可移植断言）
g++-15 -std=c++98 -Wall -Wextra -Werror -fsyntax-only -I $REPO/include \
  $REPO/tests/unit/cxx14/cstdint_ref_test.cpp
```
