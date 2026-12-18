# cstdint 模块 1.1.4 第一轮属性验证（explicit / safe-bool / 隐式转换 / move-only）

| 项 | 内容 |
|---|---|
| 版本 | **1.1.4 第一轮**（属性族：explicit / safe-bool / 隐式转换 / move-only） |
| 模块 | `cstdint`（`include/cxx14/cstdint.hpp` + `include/cxx14/detail/platform/compiler/stdint.hpp` / `stdint_limits.hpp`；`tests/unit/cxx14/cstdint*`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-114-worktrees/cstdint` / `ver114/cstdint`（基于 1.1.3 `4a0f6002` 新建独立 worktree） |
| 参考 | C++14 `[cstdint.syn]`；宿主 C99 `<stdint.h>`（glibc 2.39 / x86_64 LP64）；GCC 15 std oracle（`std::` 对拍） |
| 审计维度 | explicit（构造/转换运算符/显式转换边界）、safe-bool（bool 转换对象/整型→bool）、隐式转换（28 别名同一性、重载决议、整型提升、`is_convertible` 矩阵、表达式类型、浮点/枚举/布尔/指针/`nullptr`、宏常量类型）、move-only（可拷贝/可移动/trivial 属性） |
| 结论 | **P0 = 0**（无需改源码）；P1/B = 2 项（既有 C 类宏面 + C++98 无移动语义）；P2 = 4 项（宿主宏类型标准措辞观察、跨模块 type_traits 佐证、测试缺口已补、负向用例入库建议）。**结构结论**：cstdint 三个头代码区 **0 个 class/struct/union/enum/template/explicit/operator/virtual/访问说明符**，只有 28 个宿主 typedef + 28 个 using 转发 + 55 个宏 ⇒ explicit 构造/safe-bool 对象/move-only 类型在本模块结构上为 **N/A**；可审计面是 28 个标量别名与 55 个宏的**隐式转换与类型属性** |
| 测试 | 新增 `tests/unit/cxx14/cstdint_conv_test.cpp`（7 TEST，纯 C++98、黑盒、平台无关断言、GLOB 自动注册） |
| 源码改动 | **无**（P0 = 0；无伪修复） |
| 结果 | cstdint 单元 **5/5 PASS**（新增 conv 测试在内）；全量 ctest **308/308 PASS**；属性探针 **10/10 PASS**；负向 cxx14 6/6 PASS；测试纯净度 R1–R8 PASS；契约对账 5/5 PASS；include 粒度 PASS；license bad=0 |

## 1. 审计口径

- **P0**：explicit 构造/转换可隐式；safe-bool 允许不应有的 bool/int 转换；C++14 合法隐式转换形态不可用；转换运算符失效；move-only 变可拷贝（或可拷贝标量被错误限制）。
- **P1 / B**：C++98 语言不可表达、既有 C 类不承诺宏面。
- **P2**：宿主实现与标准措辞差异（std 同）、跨模块 trait 佐证、测试/文档缺口。

**结构事实（static scan，见探针 A）**：

| 扫描项 | 结果 |
|---|---|
| `class` / `struct` / `union` / `enum` / `template` | 0 |
| `explicit` / `operator` / `virtual` / `mutable` / `friend` | 0 |
| `private` / `protected` / `public` | 0 |
| 内容 | 28 个 `typedef ::intN_t …`（`stdint.hpp`）+ 28 个 `using detail::…`（`cstdint.hpp`）+ 55 个 `#ifndef` 守卫的 MIN/MAX/常量构造宏（`stdint_limits.hpp`）+ 平台宏门控 |

⇒ 不存在用户类/构造/转换运算符/析构，故「explicit 构造可隐式、safe-bool 对象、move-only 类型」无对象可修（N/A）；可审计面为**标量别名与宏常量的隐式转换/类型行为**。28 个别名与 55 个宏**统一取宿主 `<stdint.h>`**（`cxx14::T` 与 `std::T` 同型；宏在宿主已定义时 `#ifndef` 跳过）。

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现 explicit 可隐式、safe-bool 越权转换、隐式转换边界与 std 不一致、转换运算符失效或 move-only 误拷贝；28 别名与 55 宏的值/宽度/类型/转换行为与 C++14 std **逐项一致**（约 1450 项比较 0 不一致） |
| P1/B | 2 | ① 既有 C 类宏面：`WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX`（及 `WINT_*`）非定宽整型域，cstdint 不承诺（1.1.1 已登记；glibc 下经宿主 `<stdint.h>` 传递仍可用）；② C++98 无移动语义：标量别名的 C++14 移动即拷贝，无影响 |
| P2 | 4 | ① 宿主宏类型与标准措辞差异（`INT8_C/INT16_C/UINT8_C/UINT16_C` 展开为 `int` 而非 least 类型；`UINT8_MAX` 等类型为 `int`；`INT_FAST16/32` 为 `long`）——**std 与 cxx14 完全一致**（同源宿主宏），非 cxx14 偏差；② 跨模块佐证：`cxx14::is_convertible`/`is_same` 在 28 别名上与 `std::` 0 不一致（type_traits 实现等价）；③ 测试缺口已补 `cstdint_conv_test.cpp`（7 TEST）；④ 负向用例入库建议（6 个新负向形态，写范围外） |
| 回归 | 通过 | 1.1.1/1.1.2/1.1.3 cstdint 测试全绿；`WCHAR/SIG_ATOMIC` 既有 C 类不变 |

## 3. 28 个别名：同一性、重载决议与隐式转换矩阵

> 探针：`/home/wpx/桌面/tmp/cxx14-114-probes/cstdint/cases/implicit14.cpp`（C++14 档，同一 TU 内
> `cxx14::` 与 `std::` 对拍）→ `TOTAL_MISMATCH=0`（约 1450 项比较，其中 `is_convertible` 1288 项）。

| 组 | 内容 | 结果（cxx14 vs std） | 判定 |
|---|---|---|---|
| 别名同一性 | 28 别名 `is_same<cxx14::T, std::T>` | 28/28 真 | A |
| 重载决议 | 15 个内建重载（`bool`/`char`/`signed char`/`unsigned char`/`short`/`unsigned short`/`int`/`unsigned`/`long`/`unsigned long`/`long long`/`unsigned long long`/`float`/`double`/`long double`）：28 别名各走与 std 同名类型相同重载；10 个整型提升（`+T`）与 std 同 | 0 不一致 | A |
| `is_convertible` 矩阵（源→别名） | 20 个源（15 内建 + `void*`、`const void*`、`std::nullptr_t`、无作用域枚举、有作用域枚举）× 28 别名 | 560 项 0 不一致 | A |
| `is_convertible` 矩阵（别名→目标） | 28 别名 × 20 目标（bool/15 内建/2 指针/`nullptr_t`/2 枚举） | 560 项 0 不一致 | A |
| 宿主逐项对拍 | 28 别名 × 6 组（`int`/`double`/`void*` → T；T → `double`/`bool`/`void*`） | 168 项 0 不一致 | A |
| 表达式类型与值 | 20 组代表运算（`int8+uint8`、`int64+uint32`、`uint64+int32`、`int64/int32`、移位、比较、`?:`、`+`/`-`/`~`、位运算、fast 族混合等）的 `decltype` 与运行值 | 0 不一致 | A |
| 边界（应拒绝） | `void*`→`intptr_t`/`uintptr_t`、`intptr_t`→`void*`、`intptr_t`→`int*`、`int`→`int*`、类→整数、整数→类、整数→枚举、`nullptr_t`→整数、有作用域枚举→整数 | 两档均拒绝/0 | A（否定） |
| 边界（应允许） | 整型↔整型/浮点、`bool`→整数、`char`→整数、`int`→`bool`、`double`→`bool`、`void*`→`bool`、`intptr_t`→`uintptr_t`、无作用域枚举→整数、`nullptr_t`→`bool` | 两档均允许/1 | A |
| 隐式值语义 | `double→int32_t` 截断（1.9→1）、`int→int64_t`、`char→int32_t`（65）、`bool→int32_t`（1）、`int→uint8_t`（7）、`int64_t→double`、有符号/无符号混合算术（`int8_t(-5)+uint8_t(250)=245`）、无作用域枚举→整数（1） | 与宿主同值 | A |
| 显式（指针↔整数） | `reinterpret_cast<intptr_t/uintptr_t>(&obj)` 往返恢复 `int*` 且 `*p==42`；`intptr_t`→`uintptr_t` 隐式；`sizeof(intptr_t)==sizeof(void*)` | 一致 | A |

## 4. safe-bool / 布尔转换（无用户 bool 对象）

| 项 | 结果 | 判定 |
|---|---|---|
| cstdint 是否有 bool 转换对象（safe-bool 类/`operator bool`） | **无**（结构扫描 0 class/enum/operator；仅标量别名） | N/A |
| 28 别名→`bool` 隐式转换（零假/非零真；`!`/`&&`/`||`/`?:`） | 28/28 与 std 一致；`bool b = T(0)` 假、`T(1)` 真；符号性探针与宿主一致 | A（语言标准隐式转换，非库放宽） |
| 指针→`bool` | 空指针假、非空真（标准转换）；`is_convertible<void*, bool>` 真 | A |
| `bool`/`double`→整数别名 | 允许（标准转换）；`int32_t b = true` = 1；`is_convertible<double, bool>` 真 | A |
| 不应有的转换 | `nullptr`→整数（`is_convertible<std::nullptr_t, int32_t>` 0 = std）；有作用域枚举→整数（0 = std）；类→整数（0 = std） | A（否定，探针与测试） |

> 结论：cstdint 不定义任何 safe-bool/布尔对象；整型→bool、指针→bool 等均为 C++ 标准隐式转换，cxx14 与 std 逐项一致，不存在「safe-bool 允许不应有的 bool/int 转换」问题。

## 5. move-only 面（标量别名）

> 探针 `implicit14` 第 9 节（28 别名逐个对拍）；`std::move` 标量行为同探针：

| 属性 | cxx14 | std | 判定 |
|---|---|---|---|
| 28 别名 `is_copy_constructible` / `is_copy_assignable` / `is_move_constructible` / `is_move_assignable` / `is_trivially_copyable` | 全 1 | 全 1 | A |
| `is_class` / `is_enum` | 全 0 | 全 0 | A |
| `std::move` 标量（值保持 123） | 123 | 123 | A |
| move-only 类型 | 模块不定义任何类/类型 → 无 move-only 类型；标量均可拷贝可移动 | — | A（N/A） |

- **C++98 目标档**：无右值引用/移动语义，标量别名的 C++14 移动即拷贝（trivially copyable，无行为差异）→ B（语言级，无影响）。
- 未发现「move-only 变可拷贝」或「可拷贝标量被错误限制」：28 别名与宿主同名 typedef 同型，特殊成员属性由语言决定，与 std 一致（1.1.3 42 项 trait × 16 类型矩阵亦 0 差异）。

## 6. 55 个宏：值 / 宽度 / 类型（std 对拍）

> 探针 `cases/macros14.cpp`（C++14 档：`<cstdint>` vs `<cxx14/cstdint.hpp>`，输出 55 宏的
> 值/宽度/符号 + 常量宏 `decltype` 与 `int_leastN_t`/`uint_leastN_t`/`intmax_t`/`uintmax_t` 同型）；
> `cases/macros98.cpp`（cxx14/C++98 档：值/宽度/符号前缀）。结果：

- **std/C++14 vs cxx14/C++14：55 行逐行 `diff` = 0**（值、宽度、`is_signed<decltype(宏)>`、`_C` 宏的 `same_least`/`same_max` 全一致）；
- **std/C++14 vs cxx14/C++98：55 行前缀（值/宽度/符号）0 不一致**。

| 检查组 | 结果（两档一致） | 判定 |
|---|---|---|
| 45 个 MIN/MAX 宏值（`INT8_MIN=-128`、`INT8_MAX=127`、`UINT8_MAX=255`、`INT16_MAX=32767`、`INT32_MAX=2147483647`、`UINT32_MAX=4294967295`、`INT64_MAX=0x7fffffffffffffff`、`UINT64_MAX=0xffffffffffffffff`、`INT64_MIN=-INT64_MAX-1`、`INTMAX_MIN=-INTMAX_MAX-1`、`UINTMAX_MAX=UINT64_MAX` 等） | 一致 | A |
| 宏宽度与类型 | `sizeof(INT32_C(1))==sizeof(int_least32_t)`、`UINT32_C`↔`uint_least32_t`、`INT64_C`↔`int_least64_t`、`UINT64_C`↔`uint_least64_t`、`INTMAX_C`↔`intmax_t`、`UINTMAX_C`↔`uintmax_t` | A |
| 32/64/max 常量符号性 | `INT32_C/INT64_C/INTMAX_C` 有符号；`UINT32_C/UINT64_C/UINTMAX_C` 无符号 | A |
| 8/16 常量宏类型 | 宿主展开为 `int`（`sizeof=4`，`same_least=0`）；**std 与 cxx14 同为 `same_least=0`**（标准措辞要求 `int_least8_t`/`uint_least8_t`，glibc/MSVC 等宿主以 `int` 实现；非 cxx14 偏差） | P2（宿主实现；见 §7） |
| MIN/MAX 宏类型 | 宿主实现定义：`UINT8_MAX`/`UINT16_MAX`/`UINT_LEAST8/16_MAX`/`UINT_FAST8_MAX` 等为 `int`（`is_signed=1`）；`INT_FAST16/32_MAX` 为 `long`（LP64，8 字节）；`INT64_MAX`/`INTPTR_MAX`/`INTMAX_MAX`/`PTRDIFF_MAX` 为 `long`；`UINT64_MAX`/`UINTPTR_MAX`/`UINTMAX_MAX`/`SIZE_MAX` 为 `unsigned long`——**std 与 cxx14 逐项同型** | A（宿主实现一致） |
| 指针/尺寸/差值宏 | `sizeof(INTPTR_MAX)==sizeof(intptr_t)`、`UINTPTR_MAX` 同宽、`SIZE_MAX` 与 `cxx14::size_t` 同宽、`PTRDIFF_MIN/MAX` 与 `cxx14::ptrdiff_t` 同宽且 `PTRDIFF_MIN<0` | A |

## 7. P1/B 与 P2 登记

### P1/B

| # | 项 | 说明 | 证据 |
|---|---|---|---|
| B1 | `WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX`（及 `WINT_*`） | C++14 `[cstdint.syn]` 宏面含；本库按“非定宽整型域”登记 C 类不承诺（1.1.1 已登记，1.1.3 延续；glibc 下经宿主 `<stdint.h>` 传递仍可用）；非 1.1.4 属性族 | 1.1.3 报告 B1；本轮未改 |
| B2 | C++98 无移动语义 | 标量别名的 C++14 隐式移动在 C++98 目标档即拷贝（trivially copyable，行为无差异）；C++14 档与 std 一致 | `implicit14` move 组；1.1.3 traits 矩阵 |

### P2

| # | 项 | 说明 | 证据 |
|---|---|---|---|
| P2-1 | 宿主宏类型与 C 标准措辞差异 | `INT8_C/INT16_C/UINT8_C/UINT16_C` 宿主展开为 `int`（非 `int_least8_t`/`uint_least8_t`）；`UINT8_MAX` 等为 `int`；`INT_FAST16/32` 为 `long`。**std 与 cxx14 完全一致**（两者宏同源宿主 `<stdint.h>`；本库承诺“与宿主宏同形”），非 cxx14 缺陷；记录以免误判 | `logs/macros_std_run.log` vs `logs/macros_cxx14_run.log`（0 diff）；`same_least=0` 行 |
| P2-2 | 跨模块 type_traits 佐证 | 本轮 `is_convertible`/`is_same`/`is_move_*` 等 cxx14 trait 在 28 别名上与 std 0 不一致；属 type_traits 模块实现，cstdint 侧无偏差 | `logs/implicit14_run.log`（`TOTAL_MISMATCH=0`） |
| P2-3 | 测试缺口已补 | 1.1.1–1.1.3 未覆盖：explicit/隐式转换边界矩阵、整型提升/重载决议、bool 转换、指针↔整数显式性、宏常量类型与符号性、move 属性 → 新增 `cstdint_conv_test.cpp`（7 TEST） | 新测试文件；探针 10 项 |
| P2-4 | 负向用例入库建议 | 本轮探针新增 6 个负向形态：指针→`intptr_t`/`uintptr_t` 隐式、`intptr_t`→`void*` 隐式、整型变量→指针、类→整数、`nullptr`→整数、有作用域枚举→整数；`tests/negative/cxx14/` 现有 6 项未含这些，建议负向用例轮统一补（写范围外） | `cases/neg_*.cpp`；负向 cxx14 6/6 PASS |

## 8. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/cxx14/cstdint_conv_test.cpp` | 新增 | explicit/隐式转换/重载/布尔/指针整数/宏类型/move 专项测试（7 TEST，纯 C++98、平台无关断言、GLOB 自动注册） |
| `docs/验证/1.1.4/cstdint.md` | 新增 | 本报告 |

`include/cxx14/cstdint.hpp` 及两个 detail 平台头 **无源码改动**（explicit/safe-bool/隐式转换/move-only P0 = 0）。

## 9. 验证记录（串行 `-j3`）

构建与测试（`/home/wpx/桌面/tmp/cxx14-114-build-cstdint`，g++ 15.2.0，Release，`-j3`）：

```text
cmake -S cxx14-114-worktrees/cstdint -B cxx14-114-build-cstdint -DCMAKE_BUILD_TYPE=Release  # OK
cmake --build cxx14-114-build-cstdint -j3                                                  # OK
ctest -j3 -R 'cstdint|Cstdint' --output-on-failure                                         # 5/5 PASS
ctest -j3                                                                                  # 308/308 PASS
```

门禁（worktree 根，只读检查）：

| 门禁 | 结果 |
|---|---|
| `python3 tools/test_purity.py --repo . --gate` | **PASS**（R1–R8 违规 0） |
| `python3 tools/check_test_includes.py --repo .` | **PASS**（987 条 cxx14 include / 21 头） |
| `python3 tools/check_contract_refs.py --repo . --module cxx14` | **PASS**（契约行/标记对上） |
| `python3 tools/run_negative_tests.py --repo . --module cxx14 --jobs 2` | **6/6 PASS** |
| `python3 tools/check_license_headers.py --repo .` | **PASS**（827 文件，bad=0） |

属性探针（`/home/wpx/桌面/tmp/cxx14-114-probes/cstdint/`）：

```text
bash run_probes.sh   # SUMMARY fail=0（10/10 PASS；日志在 logs/）
```

探针要点：

- 结构扫描：三头代码区 0 个类/枚举/模板/explicit/operator/访问说明符；
- `implicit14`：约 1450 项比较（28 同一性、重载/提升、1288 项 `is_convertible`、20 组表达式、bool、指针↔整数、nullptr/枚举、28 别名 move）`TOTAL_MISMATCH=0`；
- `macros14`：55 宏 std vs cxx14 逐行 0 diff；`macros98`：C++98 目标档 55 行前缀 0 不一致；
- 6 个负向用例 × 3 档全拒。

## 10. 复现

```bash
# 构建与测试（桌面 tmp，串行 -j3）
cd /home/wpx/桌面/tmp
cmake -S cxx14-114-worktrees/cstdint -B cxx14-114-build-cstdint -DCMAKE_BUILD_TYPE=Release
cmake --build cxx14-114-build-cstdint -j3
ctest --test-dir cxx14-114-build-cstdint -j3 -R 'cstdint|Cstdint' --output-on-failure
ctest --test-dir cxx14-114-build-cstdint -j3

# 属性探针（结构扫描 + 隐式转换矩阵 + 55 宏对拍 + 负向）
cd /home/wpx/桌面/tmp/cxx14-114-probes/cstdint
bash run_probes.sh
```

## 11. 后续（写范围外）

1. **负向用例入库**：`tests/negative/cxx14/` 补指针↔整数隐式、整型变量→指针、类→整数、`nullptr`→整数、有作用域枚举→整数（P2-4；本轮写范围不含 `tests/negative`）。
2. **宿主宏差异记录**（P2-1）：`INT8_C/16_C/UINT8_C/16_C` 等宿主实现与 C 标准措辞的差异属宿主 `<stdint.h>` 行为，cxx14 按“与宿主宏同形”承诺保持一致；如未来要求严格 C 标准宏类型需独立决策（会与宿主宏混用产生常量转换差异）。
3. `WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX`（B1）维持既有 C 类，交汇总轮决定是否升 A/B。
4. 本版无接口变化，无需更新 API surface 文档。
