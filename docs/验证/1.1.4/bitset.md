# bitset 模块 1.1.4 第一轮属性验证（explicit / safe-bool / 隐式转换 / move-only）

| 项 | 内容 |
|---|---|
| 版本 | **1.1.4 第一轮**（属性族：explicit / safe-bool / 隐式转换 / move-only） |
| 模块 | bitset（`include/cxx14/bitset/bitset.hpp`；`tests/unit/bitset/**`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-114-worktrees/bitset` / `ver114/bitset`（基于 1.1.3 `4a0f6002` 新建独立 worktree） |
| 参考 | C++14 `[bitset.cons]`/`[bitset.members]`/`[bitset.reference]`；host libstdc++ 15 / libc++；vendored GCC 6.4 `third_party/gcc-6.4/include/c++/6/bitset` |
| 审计维度 | `explicit` 构造（字符串/`char*`）与显式转换边界；safe-bool/上下文 bool 转换（`reference` 隐式 `operator bool`）；隐式转换（算术/布尔/字符→`bitset`、`int`→成员运算符形参、`reference`→bool/int/…、指针→bool 赋值、`int& = reference`）；move-only（`bitset`/`reference`/`hash` 拷贝/移动/trivial 属性） |
| 结论 | **P0 = 0**（无需改源码）；P1/B = 1 项（C++98 无移动语义：`bitset` 的 C++14 隐式移动在 C++98 目标档以拷贝近似，C++14 档与 std 一致）；P2 = 4 项（C++14 档拷贝 `reference` 的 `-Wdeprecated-copy` 诊断、`void*` 构造 traits 硬错误与 std 同、测试缺口已补、负向用例入库建议） |
| 测试 | 新增 `tests/unit/bitset/conv_move_test.cpp`（8 TEST，纯 C++98、黑盒、GLOB 自动注册） |
| 源码改动 | **无**（P0 = 0；无伪修复） |
| 结果 | bitset 单元 **11/11 PASS**；全量 ctest **308/308 PASS**；属性探针 **16/16 PASS**；负向 3/3 PASS；测试纯净度 R1–R8 PASS；契约对账 5/5 PASS；include 粒度 PASS；license bad=0 |

## 1. 审计口径

- **P0**：explicit 构造可隐式；safe-bool 允许不应有的 bool/int 转换；C++14 合法转换形态不可用；move-only 变可拷贝（或可拷贝类型被错误限制）；转换运算符失效。
- **P1 / B**：C++98 语言不可表达（无移动语义、无 `= default`/`noexcept`、无 `explicit operator bool` 语法等）。
- **P2**：诊断差异、与 std 相同的实现 quirk 记录、测试/文档缺口。

**bitset 模块在 1.1.4 属性族的检查面**：

| 实体 | C++14 属性 | 1.1.3 现状 | 判定 |
|---|---|---|---|
| `bitset<N>` 字符串构造（4 形态）与 `const CharT*` 构造（2 形态） | 1 参字符串构造与 `char*` 构造 `explicit`；多参字符串构造非 explicit（`pos`/`n` 实参已给出） | 与 GCC 6.4 / host std 一致；traits 对拍 0 不一致 | A |
| `bitset<N>` 整数/布尔/字符/浮点构造 | 非 explicit（`unsigned long long` 构造）；算术/布尔/字符/浮点经标准转换隐式构造 | 一致；隐式构造/赋值/成员复合/成员比较均可 | A |
| `bitset<N>` 自由运算符（`==` 以外？`&`/`|`/`^`/`~` 与 `==`/`!=`） | `&`/`|`/`^` 为函数模板 → `int` 实参不参与 `N` 推导；`==`/`!=` 为成员函数 → 形参 `const bitset&` 接受 `int` 隐式转换 | 与 std 一致（`a & 0x0F` 两档拒绝；`a == 0x5A` 两档接受） | A |
| `bitset<N>` → bool/int 转换 | **不提供**（`if (b)`、`int i = b` 非法） | 一致（两档拒绝） | A |
| `bitset<N>::reference` `operator bool` | **隐式**（C++14 std 非 explicit）；允许 `int i = ref`、`ref == 1`、算术、指针→bool 赋值等 | 与 std 逐项一致 | A（safe-bool 与 std 同口径） |
| `reference` 构造 | 默认构造不可用；`(bitset&, size_t)` 不公开（1.1.3 P0 已收紧）；不可由 bool/int/double 构造 | 保持 1.1.3 修复；traits 0 不一致 | A |
| `bitset`/`reference`/`hash` 特殊成员（move-only 族） | `bitset`/`hash` 可拷贝可移动（`bitset` trivially copyable、standard layout）；`reference` 可拷贝可移动（非 trivially copyable、standard layout）；均非 move-only | C++14 档 traits 与 `std::move` 行为同 std；C++98 目标档移动由拷贝近似 | A（C++14 档）/ B（C++98 语言级移动） |
| 内部名 `_Base_bitset`、`_M_copy_from_*` 等 | 保留名内部实现 | 既有 P2 政策（1.1.3 已登记） | P2（沿用） |

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现 explicit 构造可隐式、safe-bool 越权 bool/int 转换、C++14 合法转换不可用、转换运算符失效或 move-only 误拷贝；`bitset`/`reference` 的显式/隐式转换与特殊成员属性与 C++14 std 逐项一致 |
| P1/B | 1 | C++98 无移动语义：`bitset` 在 C++14 的隐式移动构造/赋值（trivially copyable）在 C++98 目标档由拷贝构造/赋值近似；C++14 语言档下 cxx14 与 std 一致（`is_move_*`=1、`std::move` 行为一致） |
| P2 | 4 | ① C++14 语言模式下拷贝 `reference` 触发 `-Wdeprecated-copy`（cxx14 隐式拷贝构造 + 用户拷贝赋值；std 显式 `= default`；C++98 目标档不告警；不改，见 §5）；② `is_constructible<bitset, void*>` 在 std 与 cxx14 同为编译期硬错误（`charT*` 模板构造推导；非偏差，观察记录）；③ 测试缺口已补 `conv_move_test.cpp`（8 TEST）；④ 负向用例建议入 `tests/negative/bitset/`（写范围外） |
| 回归 | 通过 | 1.1.3 P0 修复（`reference(bitset&, size_t)` private）保持；`is_constructible<reference, bitset&, size_t>` = 0 = std |

## 3. explicit / 隐式转换 traits 对拍（C++14 档，60 项）

> 探针：`/home/wpx/桌面/tmp/cxx14-114-probes/bitset/cases/conv_traits14.cpp`（同一 TU 内
> `cxx14::is_*` 与 `std::is_*` 逐项对拍 60 行）→ **0 项不一致**。

| # | 检查组 | cxx14 与 std 结果（一致） | 判定 |
|---|---|---|---|
| 1 | `bitset<8>` 可构造性：默认、拷贝、`unsigned long long`、`unsigned long`、`int`、`bool`、`char`、`double`、`const char*`、`char*`、`const std::string&`、`std::string` | 全 1；`std::nullptr_t` 0 | A |
| 2 | `bitset<8>` 隐式可转换性：`unsigned long long`/`unsigned long`/`int`/`bool`/`char`/`double` → `bitset` | 全 1（非 explicit 构造） | A |
| 3 | `bitset<8>` 隐式可转换性：`const char*`、`const std::string&` → `bitset` | **全 0**（explicit 构造生效） | A |
| 4 | `bitset<8>` 可赋值性：`bitset&` ← `bitset`/`unsigned long long`/`int` | 全 1 | A |
| 5 | `bitset<8>` 可赋值性：`bitset&` ← `const char*`、`const std::string&` | **全 0**（explicit 构造不参与赋值隐式转换） | A |
| 6 | `bitset<8>` → `bool` / `int` 可转换性 | 全 0（无 bool/int 转换运算符） | A |
| 7 | `reference` 可构造性：默认 0；拷贝 1；`(bitset&, size_t)` 0；`(const bitset&, size_t)` 0；`bool`/`int`/`double`/`const char*` 0 | 全一致（含 1.1.3 P0 回归） | A |
| 8 | `reference` 可转换性：→ `bool`/`int`/`unsigned`/`long`/`double`/`char` 全 1；→ `const char*` 0 | 一致（隐式 bool + 标准转换） | A |
| 9 | `reference` 可转换性：`bool`/`int`/`double`/`const char*` → `reference` | 全 0 | A |
| 10 | `reference` 可赋值性：`reference&` ← `bool`/`int`/`unsigned`/`double`/`const char*`/`reference` | 全 1（含指针→bool 标准转换） | A |
| 11 | 其它：`unsigned long`/`bool` 可由 `reference` 构造（1）；`int&` 可由 `reference` 赋值（1）；`reference` 可转换到自身（1） | 一致 | A |

## 4. safe-bool 与隐式转换表达式矩阵（三档运行输出逐行一致）

> 探针 `cases/safe_bool_matrix.cpp`、`cases/implicit_bitset_matrix.cpp`：std/C++14、cxx14/C++98、
> cxx14/C++14 三档编译+运行输出**逐行一致**（`diff` 0 行）。

### 4.1 `reference` 隐式 bool（safe-bool）语义

| 用法 | 结果（std 与 cxx14 一致） | 判定 |
|---|---|---|
| `bool b = ref;` `int i = ref;` `long l = ref;` `double d = ref;` `char c = ref;` `unsigned u = ref;` | 全通过；值 1/0 正确 | A（C++14 std 亦为隐式 bool） |
| 上下文 bool：`if (ref)`、`!ref`、`ref && ref`、`ref \|\| ref`、`ref ? 1 : 2`、`ref == true`、`ref == 1`、`ref != false`、`ref + ref`、`ref * 3`、`static_cast<bool/int>` | 全部与 std 同结果 | A |
| 赋值：`ref = 1`（int→bool）、`ref = 0.5`（double→bool）、`ref = 'x'`、`ref = (const char*)0`（空指针→false）、`ref = ptr`（非空→true）、`ref = ref`、链式 `(ref = true) = false`、`int& = ref` | 全部与 std 同结果 | A |
| 不应有转换：`reference = true`/`1`/`1.0` 构造、`is_convertible<bool/int/double, reference>` | 两档均拒绝/0 | A（否定） |
| `bitset` 自身：`if (b)`、`int i = b`、`is_convertible<bitset, bool/int>` | 两档均拒绝/0 | A（否定，见 §5 探针） |

> 结论：**不存在「safe-bool 允许不应有的 bool/int 转换」**——C++14 `std::bitset::reference` 本身就是
> 隐式 `operator bool`（非 explicit），`int i = b[0]`、`b[0] == 1`、指针→bool 赋值等在 std 同样合法；
> cxx14 与 std 逐项一致，未额外放宽（如 `reference` 不可由 bool/int 构造、`bitset` 不可转 bool/int）。

### 4.2 `bitset` 隐式构造/赋值/运算

| 用法 | 结果（std 与 cxx14 一致） | 判定 |
|---|---|---|
| 隐式构造：`bitset<8> a = 0xA5;`、`= (unsigned long long)0x5A`、`= (unsigned long)0x0F`、`= true`、`= 'A'`、`= 3.5`、`= (short)7`、`= (unsigned char)9` | 值 165/90/15/1/65/3/7/9 | A |
| 隐式赋值：`a = 0x5A;`、`b = (unsigned long long)0;`、`c = true;` | 90/0/1 | A |
| 成员复合：`m |= 0x30; m &= 0x3F; m ^= 0x01;`（形参 `const bitset&` 接受 int 隐式转换） | 62（0x3E） | A |
| 成员比较：`a == 0x5A`、`a != 0`、`compound == 0x3E` | 1/1/1 | A |
| 自由运算符：`a & 0x0F` | **两档均拒绝**（函数模板 `bitset<N>`，int 不参与 `N` 推导） | A（否定） |
| 自由运算符（显式 bitset 实参）：`a & mask`、`a \| bitset(1)`、`a ^ bitset(0xFF)` | 10/91/165 | A |
| 显式构造：字符串 4 形态 + `char*` 2 形态 + `static_cast<bitset>(string)` | 170/42/10/10/240/240/170 | A |
| 负向：`bitset<8> b = "1010"`、`= std::string(...)`、`= (int*)0`、`= nullptr` | 三档均拒绝（explicit 构造/无指针→整数隐式转换） | A（否定） |

## 5. move-only 与特殊成员（C++14 档对拍）

> 探针 `cases/move_traits14.cpp`：traits 与 `std::move` 行为逐项对拍 → **0 项不一致**。

| 实体 | cxx14（C++14 档） | std（C++14） | 判定 |
|---|---|---|---|
| `bitset<8>` move/copy 构造、move/copy 赋值、trivially copyable | 1/1/1/1/1 | 1/1/1/1/1 | A |
| `bitset<8>` `std::move` 使用（移动构造、移动赋值、源对象值） | 90 90 | 90 90 | A |
| `reference` move/copy 构造、move/copy 赋值、trivially copyable | 1/1/1/1/0 | 1/1/1/1/0 | A |
| `reference` `std::move` 使用（移动即拷贝视图，bit 值 1） | 1 | 1 | A |
| `hash<bitset<8>>` 默认/拷贝 | 1/1 | 1/1 | A |
| `bitset<0>`/`bitset<100>` 拷贝/赋值/哈希 | 与 std 同（1.1.3 测试保持） | 一致 | A |

- **move-only 判定**：C++14 `bitset`/`reference`/`hash` 本身均为**可拷贝**类型（非 move-only），
  cxx14 未将其错误限制为 move-only，也未把任何 move-only 类型变可拷贝（模块不定义 move-only 类型）。
- **C++98 目标档**：无右值引用/移动语义，`bitset` 的 C++14 隐式移动由拷贝近似（1.1.2 已登记 B）；
  拷贝语义、trivially copyable、standard layout 在 C++98 档与 C++14 档一致（1.1.3 traits 对拍）。
- **1.1.3 P0 回归**：`reference` 直接构造 `(bitset&, size_t)` 仍为 private；`is_constructible` = 0 = std；
  默认构造仍不可用。

## 6. P2 登记（不改源码）

| # | 项 | 说明 | 证据 |
|---|---|---|---|
| P2-1 | C++14 语言模式下拷贝 `reference` 触发 `-Wdeprecated-copy` | cxx14 的 `reference` 拷贝构造为**隐式**声明 + 用户提供拷贝赋值（C++11 起该组合被弃用）；C++14 std 显式写 `reference(const reference&) = default;`（libstdc++ 15）故不告警；C++98 目标档（`-std=c++98 -Wdeprecated-copy`）**不告警**（主目标档无影响）。**不改原因**：C++98 无法写 `= default`/`noexcept`；隐式拷贝构造保留 `is_nothrow_copy_constructible<reference>` = 1（与 std 一致），若改为用户提供拷贝构造将失去 noexcept（属 1.1.5 noexcept 族）；GCC 6.4 基线同为隐式拷贝构造。建议 1.1.5 以宏（`CXX14_DEFAULTED` 之类）统一显式 default 处理 | `logs/diag_cxx14.log`（告警）、`logs/diag_std14.log`（空）、`logs/diag_cxx98.log`（空）；`/tmp/a114/nothrow_ref.cpp`（cxx14/std 均 1） |
| P2-2 | `is_constructible<bitset, void*>`（及 `void*` 同类）为编译期硬错误 | std 与 cxx14 行为相同：`bitset(const _CharT*, ...)` 模板构造对 `void*` 推导出 `_CharT=void`，实例化 `basic_string<void>::size_type` 失败（非 SFINAE 友好）；非 cxx14 偏差，记录观察（`int*` 两档 trait 同为 1 的 quirk 亦同） | `logs/voidptr_std.log`、`logs/voidptr_cxx14.log` |
| P2-3 | 测试缺口 | 1.1.3 测试未覆盖 explicit 构造全形态、隐式转换矩阵、`reference` 隐式 bool 语义、move/copy traits → 本轮新增 `conv_move_test.cpp`（8 TEST） | 新测试文件；探针 16 项 |
| P2-4 | 负向用例入库建议 | 本轮探针新增 11 个负向形态（自由运算符 int 推导拒绝、`if (bitset)`/`int = bitset`、指针/nullptr/字符串/char* 隐式构造、`reference` 由 bool/int 构造、默认构造、直接构造）；`tests/negative/bitset/` 已有 3 个（default ctor、char* implicit、char* assign），新增负向建议负向用例轮统一入库（写范围外） | `cases/neg_*.cpp`；既有负向 3/3 PASS |

## 7. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/bitset/conv_move_test.cpp` | 新增 | explicit 构造、隐式转换、`reference` 隐式 bool、特殊成员/move 专项测试（8 TEST，纯 C++98，GLOB 自动注册） |
| `docs/验证/1.1.4/bitset.md` | 新增 | 本报告 |

`include/cxx14/bitset/bitset.hpp` **无源码改动**（explicit/safe-bool/隐式转换/move-only P0 = 0）。

## 8. 验证记录（串行 `-j3`）

构建与测试（`/home/wpx/桌面/tmp/cxx14-114-build-bitset`，g++ 15.2.0，Release，`-j3`）：

```text
cmake -S cxx14-114-worktrees/bitset -B cxx14-114-build-bitset -DCMAKE_BUILD_TYPE=Release  # OK
cmake --build cxx14-114-build-bitset -j3                                                 # OK
ctest -j3 -R bitset --output-on-failure                                                  # 11/11 PASS
ctest -j3                                                                                # 308/308 PASS
```

门禁（worktree 根，只读检查）：

| 门禁 | 结果 |
|---|---|
| `python3 tools/test_purity.py --repo . --gate` | **PASS**（R1–R8 违规 0） |
| `python3 tools/check_test_includes.py --repo .` | **PASS**（987 条 cxx14 include / 21 头） |
| `python3 tools/check_contract_refs.py --repo . --module bitset` | **PASS**（契约行/标记对上） |
| `python3 tools/run_negative_tests.py --repo . --module bitset --jobs 2` | **3/3 PASS** |
| `python3 tools/check_license_headers.py --repo .` | **PASS**（827 文件，bad=0） |

属性探针（`/home/wpx/桌面/tmp/cxx14-114-probes/bitset/`）：

```text
bash run_probes.sh   # SUMMARY fail=0（16/16 PASS；日志在 logs/）
```

探针要点：

- `conv_traits14`：60 项 explicit/隐式转换 traits 对拍 → **0 项不一致**；
- `move_traits14`：bitset/reference/hash move/copy/trivial traits 与 `std::move` 行为 → **0 项不一致**；
- `safe_bool_matrix` / `implicit_bitset_matrix`：std/C++98/C++14 三档运行输出逐行一致；
- 10 个负向用例 × 3 档全拒（自由运算符 int 推导、bitset bool 上下文、指针/nullptr/字符串/char* 隐式构造、reference 由 bool/int 构造、默认构造、直接构造）；
- 诊断观察：C++14 档 `reference` 拷贝告警（cxx14 有 / std 无 / C++98 档无）；`void*` 构造 traits 两档同为硬错误。

## 9. 复现

```bash
# 构建与测试（桌面 tmp，串行 -j3）
cd /home/wpx/桌面/tmp
cmake -S cxx14-114-worktrees/bitset -B cxx14-114-build-bitset -DCMAKE_BUILD_TYPE=Release
cmake --build cxx14-114-build-bitset -j3
ctest --test-dir cxx14-114-build-bitset -j3 -R bitset --output-on-failure
ctest --test-dir cxx14-114-build-bitset -j3

# 属性探针（转换 traits 对拍 + safe-bool/隐式表达式矩阵 + 负向 + 诊断观察）
cd /home/wpx/桌面/tmp/cxx14-114-probes/bitset
bash run_probes.sh
```

## 10. 后续（写范围外）

1. **1.1.5 noexcept/特殊成员**：`reference` 拷贝构造显式 default（宏化）以消除 C++14 档
   `-Wdeprecated-copy`，同时保持 `is_nothrow_copy_constructible` = 1（P2-1）。
2. **负向用例入库**：`tests/negative/bitset/` 补充自由运算符 int 推导、bitset bool 上下文、
   指针/nullptr/字符串隐式构造、`reference` 由 bool/int 构造等（P2-4；本轮写范围不含 `tests/negative`）。
3. `void*` 的 `is_constructible` 硬错误与 std 同（P2-2）；若未来引入 SFINAE 友好约束需与 std 同步评估。
4. 本版无接口变化，无需更新 API surface 文档。
