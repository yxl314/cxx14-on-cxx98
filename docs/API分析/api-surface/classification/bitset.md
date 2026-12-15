# bitset 模块 API 差异 A/B/C/D 分类（1.0.3 · task-15）

> 任务：1.0.3「A/B/C/D 深度分类」task-15（补齐 core/runtime/meta 分组未覆盖的 bitset 模块）。
> 分支：`feat/103-class-bitset`（worktree `103-class-bitset`，基线 `main@91a3f38a`）。
> 输入：`docs/API分析/api-surface/diff/differences.csv`（**module=bitset 共 18 行，全部 signature_mismatch**）、
> `diff/summary.md`、`extra-audit.md`、`docs/test-contract/bitset.md`；必要时核对
> `include/cxx14/bitset/bitset.hpp` 与 `third_party/gcc-6.4/include/c++/6/bitset` 参考头，并做 `-std=c++98`/`-std=c++14`/`-m32` 编译探测。
> 产物：本文件 + [`bitset.csv`](bitset.csv)（**18 数据行**，列：module/diff_type/kind/qualname/
> reference_declaration/target_declaration/standard_ref/class/reason/action/evidence）。
> 边界：只改动 classification/ 下这两个文件；不改源码/契约/测试；探针写在仓库外
> `/home/wpx/桌面/tmp/probe-bitset-class/`（不污染 worktree）。
> 生成日期：2026-12-15。

## 0. 结论摘要

- **覆盖闭合**：differences.csv 中 `module=bitset` 共 **18** 行（全部 `signature_mismatch`），
  `bitset.csv` 逐行 1:1 输出 **18** 行；`A+B+C+D = 12+6+0+0 = 18`，严格相等（§3、§9 自检）。
- **分类合计：A 12 / B 6 / C 0 / D 0**。
  - **A（语义等价）12 行**：`_GLIBCXX_NOEXCEPT`/`_GLIBCXX_CONSTEXPR` 宏在 C++98 档展开为空，
    参考声明与 target 逐字同一形态；运行期语义与异常保证同一 → 无需 1.0.4 动作。
  - **B（有可复现边界）6 行**：三组载体/设施边界 —— ① `bitset(uint64_t)` 构造（C++98 无
    `unsigned long long` 词法，契约 §1#3）；② `to_ullong()` 返回 `detail::uint64_t` 载体（契约 §1#29）；
    ③ `hash<bitset<N>>` 设施（标准不规定具体哈希值、FNV-1a 实现与 libstdc++ 数值不同；diff 将其
    拆成偏特化/显式特化/两个 `operator()` 共 4 行；契约 §1#52）。
  - **C/D 均为 0**：C++14 `std::bitset` 公开面（含 C++11 增补 `to_ullong`/`all`/hash）本库全部提供，
    不存在「C++98 不可诚实模拟且不提供」的接口；也无 C++17+ / 废弃项（§7）。
- **1.0.4 A 类实现动作：0 项**（12 行 A 全部是已等价提供的表示差异，非缺面）。
- **1.0.5 B 类动作：6 行**——均为「边界登记 + 复核」，契约 #3/#29/#52 已具边界与测试，无新实现。
- **与契约一致**：A 12 行 ↔ 契约 §1 的 A 行（#8/#9/#10/#11/#12/#18/#19/#27/#43/#44/#48/#49）；
  B 6 行 ↔ 契约 §1 的 B 行（#3/#29/#52）。无「A/B 与契约判定冲突」。
- **与 extra-audit 无冲突**：bitset 名字路径口径 target-only = 0 行（extra-audit §4.6 / §7-Q1），
  本模块无剔除/移 detail 动作。
- **C++17+ 扫描**：18 行涉及特性全部为 C++11/C++14（`noexcept`、`constexpr`、`unsigned long long`、
  `to_ullong`、`hash`），**无任何 C++17+ 设施判为 A/B**（§8）。

## 1. 输入、范围与覆盖核对

### 1.1 输入规模（diff/summary.md）

| 项 | 值 |
|---|---:|
| reference bitset 行 | 58 |
| target bitset 行 | 58 |
| matched | 40 |
| **signature_mismatch** | **18**（本任务全部范围） |
| reference_only / target_only / kind_mismatch / module_mismatch | 0 / 0 / 0 / 0 |

reference 侧闭合：`matched 40 + signature_mismatch 18 = 58` = reference 58 行；target 侧同为 58。
即 **bitset 没有缺面、没有多余面，只有 18 处"同组不同签名"**（§9 逐行核对）。

### 1.2 逐行覆盖核对

- `bitset.csv` 18 数据行，按 `(diff_type, kind, qualname, reference_declaration, target_declaration)`
  与 differences.csv 过滤 `module=bitset` 后的 18 行做**多重集比较 → 完全一致**（18/18，无遗漏、无重复）。
- 行序沿用 differences.csv 原始行序（ref_line 升序语义下的 diff 输出序），便于回查。
- `kind` 分布：`member_function` 14、`constructor` 1、`conversion_function` 1、
  `class_partial_specialization` 1、`struct` 1。

### 1.3 18 行与契约行/实体对照

| # | 实体（qualname / kind） | diff_type | 契约行 | 类 |
|---:|---|---|---|---|
| 1 | `std::hash`（class_partial_specialization，bitset 偏特化） | signature_mismatch | bitset.md §1#52 | B |
| 2 | `std::bitset::bitset<_Nb>`（constructor，`unsigned long long`） | signature_mismatch | bitset.md §1#3 | B |
| 3 | `std::bitset::reference::operator bool`（conversion_function） | signature_mismatch | bitset.md §1#19 | A |
| 4 | `std::bitset::all` | signature_mismatch | bitset.md §1#10 | A |
| 5 | `std::bitset::any` | signature_mismatch | bitset.md §1#11 | A |
| 6 | `std::bitset::count` | signature_mismatch | bitset.md §1#9 | A |
| 7 | `std::bitset::none` | signature_mismatch | bitset.md §1#12 | A |
| 8 | `std::bitset::operator!=` | signature_mismatch | bitset.md §1#44 | A |
| 9 | `std::bitset::operator<<` | signature_mismatch | bitset.md §1#48 | A |
| 10 | `std::bitset::operator==` | signature_mismatch | bitset.md §1#43 | A |
| 11 | `std::bitset::operator>>` | signature_mismatch | bitset.md §1#49 | A |
| 12 | `std::bitset::operator~` | signature_mismatch | bitset.md §1#27 | A |
| 13 | `std::bitset::reference::operator~` | signature_mismatch | bitset.md §1#18 | A |
| 14 | `std::bitset::size`（含 `_GLIBCXX_CONSTEXPR`） | signature_mismatch | bitset.md §1#8 | A |
| 15 | `std::bitset::to_ullong` | signature_mismatch | bitset.md §1#29 | B |
| 16 | `std::hash::operator()`（bitset<0> 特化） | signature_mismatch | bitset.md §1#52 | B |
| 17 | `std::hash::operator()`（bitset<N> 偏特化） | signature_mismatch | bitset.md §1#52 | B |
| 18 | `std::hash`（struct，bitset<0> 显式特化） | signature_mismatch | bitset.md §1#52 | B |

> 注：`#1/#16/#17/#18` 是**同一 hash 设施**在差异视角下的 4 条派生行（偏特化声明、显式特化声明、
> 两个特化的 `operator()`），按 differences.csv 行粒度逐行记录、同族共用理由（§6.2）。

## 2. 判定口径与逐行方法

### 2.1 四类定义（沿用 `docs/1.0.3计划书.md` 与 test-contract/README）

| 类 | 含义 | 本任务动作 |
|---|---|---|
| **A** | 语义等价：target 已提供同一语义；差异仅为 C++98 不可表达限定符/表示/载体拼写，运行期可观察语义同一 | 保留，无 1.0.4 动作 |
| **B** | 有边界近似：target 已提供，但存在可写明的边界（载体类型、实现内部、标准不规定的值域等），边界有契约行与测试 | 保留 + 边界登记，1.0.5 复核 |
| **C** | C++98 不可诚实模拟且不提供（语言层不可表达） | 不提供 + 负向用例 |
| **D** | 废弃/移除/政策不提供（含 C++17+、内部名、扩展政策） | 不提供/剔除 |

### 2.2 本模块逐行规则

1. **`noexcept`/`constexpr` 属 C++98 表示差异 → A（不判 B）**：与 core/runtime/meta 既有判例
   （core 168 行、runtime 87 行、meta 9 行同型 signature_mismatch 全部 A）同口径；依据是参考头
   这两个限定符用语言档宏书写，在 C++98 档展开为空（§4-A），C++98 基线声明与 target 逐字一致。
   本库明确以 `-std=c++98` 为编译基线（`include/cxx14/bitset/bitset.hpp:5` 注释：`constexpr/noexcept`
   去除），契约亦把对应接口登记 A。
2. **`unsigned long long` → `detail::uint64_t` 载体 → B（不判 A）**：类型拼写/返回载体不同型，
   属可复现边界（`-m32` 展示 `uint64_t` 8 字节而 `unsigned long` 4 字节，§4-B）。
   不得以「同为 64 位」当作 A（别名不同型，`std::is_same` 实测为假）。
3. **`hash<bitset<N>>` 具体哈希值不受标准规定 → B**：可移植语义只有 equal→same 与
   `hash<bitset<0>>==0`；实现经 `container::_Hash_impl`（FNV-1a），与 libstdc++ 数值实测不同（§4-B），
   且 `noexcept` 未表达。契约 §1#52 已登记 B。
4. **不得把 C++17+ 设施记为 A/B**（lead 1.0.3 复核硬性要求）：本模块 18 行无 C++17+ 设施（§8）。
5. **行级分类、同族共享理由**：`differences.csv` 每行独立给 `class`；同 kind/qualname/成因的族
   （hash 4 行）共用 `reason/action` 叙述，但 CSV 逐行独立记录（18/18）。

### 2.3 证据口径

每行 `evidence` 含四类锚点：① 参考头 `third_party/gcc-6.4/include/c++/6/bitset:<行>`；
② 目标头 `include/cxx14/bitset/bitset.hpp:<行>`；③ `docs/test-contract/bitset.md §1#<契约行>`；
④ 本文件 §4 的编译/预处理探针（宏展开 + `-std=c++98`/`-std=c++14`/`-m32`）。
`reference_declaration`/`target_declaration` 逐字取自 differences.csv，保证与 diff 产物可机械对账。

## 3. 统计

### 3.1 按差异类型 × 类（行）

| diff_type | A | B | C | D | 合计 |
|---|---:|---:|---:|---:|---:|
| signature_mismatch | 12 | 6 | 0 | 0 | 18 |
| reference_only / target_only / kind_mismatch / module_mismatch | 0 | 0 | 0 | 0 | 0 |
| **合计** | **12** | **6** | **0** | **0** | **18** |

### 3.2 按 kind × 类（行）

| kind | A | B | C | D | 合计 |
|---|---:|---:|---:|---:|---:|
| member_function | 11 | 3 | 0 | 0 | 14 |
| conversion_function | 1 | 0 | 0 | 0 | 1 |
| constructor | 0 | 1 | 0 | 0 | 1 |
| class_partial_specialization | 0 | 1 | 0 | 0 | 1 |
| struct | 0 | 1 | 0 | 0 | 1 |
| **合计** | **12** | **6** | **0** | **0** | **18** |

### 3.3 按成因组 × 类（行）

| 组 | 成因 | 行数 | 类 | 契约行 |
|---|---|---:|---|---|
| G1 | `_GLIBCXX_NOEXCEPT`（+ size 的 `_GLIBCXX_CONSTEXPR`）宏在 C++98 档为空 | 12 | A | #8~#12、#18/#19、#27、#43/#44、#48/#49 |
| G2 | `unsigned long long` → `detail::uint64_t` 载体 | 2 | B | #3、#29 |
| G3 | `hash<bitset<N>>` 设施（无 noexcept、容器支撑层 FNV-1a、值不受标准规定） | 4 | B | #52 |
| **合计** | | **18** | A12/B6/C0/D0 | |

### 3.4 行数闭合自检

```
A + B + C + D = 12 + 6 + 0 + 0 = 18 = differences.csv(module=bitset) 行数  ✓
reference 58 = matched 40 + signature_mismatch 18  ✓
target     58 = matched 18 对中 target 侧行  ✓（diff summary §按模块）
bitset.csv 行数 18 = 数据行 18（无表头外的空行/重复）  ✓
```

## 4. 探针与证据（可复现）

> 探针文件位于仓库外 `/home/wpx/桌面/tmp/probe-bitset-class/`（`p98.cpp`、`p14.cpp`、`p32hi.cpp`），
> 均只读 include 目录、不写仓库；编译命令串行、单指令 ≤2 核（`taskset -c 0,1`）。

### 4-A 参考头限定符宏在 C++98 档展开为空（A 组 12 行的核心依据）

`third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6/bits/c++config.h:96-123`：

```c
#ifndef _GLIBCXX_CONSTEXPR
# if __cplusplus >= 201103L
#  define _GLIBCXX_CONSTEXPR constexpr
# else
#  define _GLIBCXX_CONSTEXPR            /* 空 */
# endif
#endif
...
#ifndef _GLIBCXX_NOEXCEPT
# if __cplusplus >= 201103L
#  define _GLIBCXX_NOEXCEPT noexcept
# else
#  define _GLIBCXX_NOEXCEPT             /* 空 */
# endif
#endif
```

实测（直接预处理 GCC6.4 的 `bits/c++config.h`）：

```console
$ CXXCFG=third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6
$ for std in c++98 c++14; do
    echo '#include "bits/c++config.h"' |
      taskset -c 0,1 g++ -std=$std -E -I "$CXXCFG" -dM -x c++ - |
      grep -E '^#define _GLIBCXX_(NOEXCEPT|CONSTEXPR) ';
  done
== -std=c++98 ==
#define _GLIBCXX_NOEXCEPT
#define _GLIBCXX_CONSTEXPR
== -std=c++14 ==
#define _GLIBCXX_NOEXCEPT noexcept
#define _GLIBCXX_CONSTEXPR constexpr
```

推论：在**本库声明的 C++98 基线**下，参考头中 `bool all() const _GLIBCXX_NOEXCEPT` 等声明退化为
`bool all() const`（与 target 逐字一致），`_GLIBCXX_CONSTEXPR size_t size() const ...` 退化为
`size_t size() const`；A 组 12 行因此是「参考面文本的 C++14 档拼写 vs C++98 档拼写」的表示差异，
运行期语义/异常保证同一。

### 4-A2 C++14 消费档下 noexcept 的可观察性（口径说明，不改变 A 判定）

`/home/wpx/桌面/tmp/probe-bitset-class/p14.cpp`：

```console
$ taskset -c 0,1 g++ -std=c++14 -Wall -Wextra -I .../include -o p14 p14.cpp && ./p14
sizeof(uint64_t)=8 same_as_ull=0 same_as_ulong=1
target noexcept(all/any/none/count/size/==/~/<</hashop)=000000000
std    noexcept(all/any/none/count/size/==/~/<</hashop)=111111111
```

即：若消费方以 C++14 档使用本库，`noexcept(bitset_obj.all())` 在 target 为 `false`、在 std 为 `true`。
本项目把 `noexcept` 视作「C++98 不可表达、以文档化异常保证替代」的表示差异（与 core/runtime/meta
264 行同型判例一致，契约亦登记 A），故仍判 A；此为**口径张力项**，已列入 §9.2 交 lead 知悉。

### 4-B B 组 6 行的可复现边界

(1) **`detail::uint64_t` 载体与 `unsigned long long` 不同型**（p14）：

```console
$ ./p14
sizeof(uint64_t)=8 same_as_ull=0 same_as_ulong=1
```

LP64 上 `uint64_t` = `unsigned long`（不是 `unsigned long long`）；`-m32` 上 `uint64_t` 仍 8 字节而
`unsigned long` 为 4 字节（p32hi）：

```console
$ taskset -c 0,1 g++ -m32 -std=c++98 -Wall -Wextra -pedantic -I .../include -o p32hi p32hi.cpp
$ ./p32hi
P32HI fail=0 sizeof(uint64_t)=8 sizeof(unsigned long)=4 count=32
```

即 64 位值构造高位保留、`to_ullong()` 64 位往返在 ILP32 实跑通过（BUG-BITSET-001 回归面），
但**类型拼写/载体与标准 `unsigned long long` 不同型** → 边界成立，判 B。

(2) **hash 具体数值不受标准规定且与 libstdc++ 不同**（p14）：

```console
$ ./p14
hash target=1110436728556979325 std=2258353126044249582 equal=0
target hash<0>==0: 1
```

同 TU 内 equal→same 通过、`hash<bitset<0>>==0` 与标准一致；但具体数值与 libstdc++ 不同
（标准不规定，故不构成语义不等价，只构成可复现的实现边界）→ 判 B。

(3) **C++98 档 12 条 A 接口 + 2 条 B 接口可调用且语义正确**（p98，LP64；p98_m32，ILP32）：

```console
$ ./p98      && echo rc=$?        # fail=0
P98 fail=0 sizeof(uint64_t)=8 sizeof(unsigned long)=8
$ ./p98_m32  && echo rc=$?        # fail=0
P98 fail=0 sizeof(uint64_t)=8 sizeof(unsigned long)=4
```

覆盖：`size/count/all/any/none/==/!=/~/<</>>`、`reference::operator bool/operator~`、
`bitset(uint64_t)` 往返、`to_ullong()`、`hash` equal→same、`hash<bitset<0>>==0`。

## 5. A 类清单（12 行，语义等价，无需 1.0.4 动作）

| # | CSV 序 | 实体（kind） | 参考声明（差异点） | target 声明 | 契约行 | 证据 |
|---:|---:|---|---|---|---|---|
| A1 | 3 | `reference::operator bool` | `operator bool() const _GLIBCXX_NOEXCEPT` | `operator bool() const` | #19 | bitset.hpp:803 |
| A2 | 4 | `bitset::all` | `bool all() const _GLIBCXX_NOEXCEPT` | `bool all() const` | #10 | bitset.hpp:1244 |
| A3 | 5 | `bitset::any` | `bool any() const _GLIBCXX_NOEXCEPT` | `bool any() const` | #11 | bitset.hpp:1248 |
| A4 | 6 | `bitset::count` | `size_t count() const _GLIBCXX_NOEXCEPT` | `size_t count() const` | #9 | bitset.hpp:1211 |
| A5 | 7 | `bitset::none` | `bool none() const _GLIBCXX_NOEXCEPT` | `bool none() const` | #12 | bitset.hpp:1252 |
| A6 | 8 | `bitset::operator!=` | `bool operator!=(const bitset<_Nb>&) const _GLIBCXX_NOEXCEPT` | 同名去 `_GLIBCXX_NOEXCEPT` | #44 | bitset.hpp:1224 |
| A7 | 9 | `bitset::operator<<` | `bitset<_Nb> operator<<(size_t) const _GLIBCXX_NOEXCEPT` | 同名去 `_GLIBCXX_NOEXCEPT` | #48 | bitset.hpp:1257 |
| A8 | 10 | `bitset::operator==` | `bool operator==(const bitset<_Nb>&) const _GLIBCXX_NOEXCEPT` | 同名去 `_GLIBCXX_NOEXCEPT` | #43 | bitset.hpp:1220 |
| A9 | 11 | `bitset::operator>>` | `bitset<_Nb> operator>>(size_t) const _GLIBCXX_NOEXCEPT` | 同名去 `_GLIBCXX_NOEXCEPT` | #49 | bitset.hpp:1261 |
| A10 | 12 | `bitset::operator~` | `bitset<_Nb> operator~() const _GLIBCXX_NOEXCEPT` | 同名去 `_GLIBCXX_NOEXCEPT` | #27 | bitset.hpp:1063 |
| A11 | 13 | `reference::operator~` | `bool operator~() const _GLIBCXX_NOEXCEPT` | `bool operator~() const` | #18 | bitset.hpp:800 |
| A12 | 14 | `bitset::size` | `_GLIBCXX_CONSTEXPR size_t size() const _GLIBCXX_NOEXCEPT { return _Nb; }` | `size_t size() const` | #8 | bitset.hpp:1215 |

**A 类判定依据（统一）**：参考头 `third_party/gcc-6.4/include/c++/6/bitset:842/846/1136/1287/1292/1298/1302/1326/1334/1342/1348/1352`
中 `_GLIBCXX_NOEXCEPT`（与 `:1292` 的 `_GLIBCXX_CONSTEXPR`）为语言档宏，C++98 档展开为空（§4-A），
故 C++98 基线下参考声明与 target 同形；异常规格/运行期语义同一。`size()` 的 `constexpr`
编译期求值承诺**不在本库 A 类定义内**（C++98 无 `constexpr`，契约 #8 已如此登记）。

## 6. B 类清单（6 行，有可复现边界，1.0.5 复核）

### 6.1 组 G2：64 位值载体（2 行）

| # | CSV 序 | 实体 | 参考声明 | target 声明 | 边界（可复现） | 契约行 |
|---:|---:|---|---|---|---|---|
| B1 | 2 | `bitset(unsigned long long)` 构造 | `constexpr bitset(unsigned long long __val) noexcept`（GCC6.4 `bitset:863-872`，C++11+ 档） | `bitset(detail::uint64_t __val)` | C++98 无 `unsigned long long` 词法；`uint64_t` 与 `unsigned long long` 不同型（LP64：`is_same` = 假；`-m32`：8 vs 4 字节）；高位保留语义已测 | #3 |
| B2 | 15 | `to_ullong()` | `unsigned long long to_ullong() const`（`bitset:1173-1177`，C++11+ 档；C++98 参考面无此接口） | `detail::uint64_t to_ullong() const` | 返回载体不同型；64 位值/`overflow_error` 语义同一；`-m32` 往返已测 | #29 |

**边界登记**：调用点须传入可精确转换为 `detail::uint64_t` 的 64 位值；低位/高位拆写断言；
`-m32`/LLP64 高位保留由契约 §6 与 BUG-BITSET-001 回归测试覆盖。**不得升 A**（载体类型不同型）。

### 6.2 组 G3：`hash<bitset<N>>` 设施（4 行）

| # | CSV 序 | 实体（kind） | 参考声明（差异点） | target 声明 | 边界（可复现） | 契约行 |
|---:|---:|---|---|---|---|---|
| B3 | 1 | `std::hash` 偏特化（class_partial_specialization） | `template<size_t _Nb> struct hash<bitset<_Nb>> : __hash_base<size_t, ...>`，`operator()` `const noexcept` | `template<size_t _Nb> struct hash<bitset<_Nb>> : container::__hash_base<size_t, ...>` | 实现经本库 `container::_Hash_impl`（FNV-1a）；具体哈希值标准不规定、与 libstdc++ 实测不同；`noexcept` 未表达；仅承诺 equal→same | #52 |
| B4 | 16 | `hash<bitset<0>>::operator()` | `size_t operator()(const bitset<0>&) const noexcept` | `::std::size_t operator()(const bitset<0>&) const` | 恒 0 语义一致；差异为 noexcept/命名空间/载体 | #52 |
| B5 | 17 | `hash<bitset<N>>::operator()` | `size_t operator()(const bitset<N>&) const noexcept` | `::std::size_t operator()(const bitset<N>&) const` | 同 B3；哈希值不保证（实测不同） | #52 |
| B6 | 18 | `std::hash` 显式特化（struct） | `template<> struct hash<bitset<0>> : __hash_base<size_t, ...>` | `template<> struct hash<bitset<0>> : container::__hash_base<...>` | 恒 0 语义一致；差异为载体/命名空间/noexcept | #52 |

**边界登记**：`hash<bitset<N>>` 的可移植保证只有「相等对象哈希相同」与
「`hash<bitset<0>>` 恒 0」；**具体哈希数值不作保证**（FNV-1a 与 libstdc++ 数值不同，probe §4-B）。
标准 [unord.hash] 20.5.3 不规定具体值，故这不构成语义不等价；但因实现内部/值域/`noexcept`
可观察差异，按「不得把近似写成 A」的保守口径判 B（契约 §1#52 同判）。
> 说明：若 lead 按「标准可观测语义」严格审视，本组亦可论证为 A（equal→same 已满足标准）；
> 本表采纳契约既有 B 判定（§9.3 记录该口径项供裁决）。

## 7. C / D 清单（均为 0 行）

| 类 | 行数 | 理由 |
|---|---:|---|
| **C（C++98 不可诚实模拟且不提供）** | 0 | C++14 `std::bitset` 公开面（含 C++11 增补 `all()`/`to_ullong()`/`to_string` 重载族/`hash`）本库**全部提供**（契约 §0：「C/D 类为 0 的原因：…本移植版全部提供，不存在不诚实的接口」）。18 行差异中没有"缺失接口"，只有签名表示/载体差异。 |
| **D（废弃/政策不提供）** | 0 | `std::bitset` 无废弃接口；18 行中无 C++17+ 设施、无内部名泄漏、无扩展政策删项（bitset target-only = 0，extra-audit §4.6）。 |

C/D 为 0 与契约「A 50 / B 5 / C 0 / D 0（共 55 行）」在类分布上一致（契约按接口行，
diff 按差异行，两者不是 1:1，见 §9.1）。

## 8. C++17+ 超标准扫描

- **A/B 中的 C++17+ 设施：0 行**。18 行涉及特性清单：`noexcept`（C++11 起）、`constexpr`（C++11 起）、
  `unsigned long long`（C++11 词法，C++98 作扩展）、`to_ullong()`（C++11 新增）、
  `hash<bitset<N>>`（C++11，DR 1182）。均为 **C++11/14 设施**，无一为 C++17+。
- target 侧声明中的 `detail::uint64_t` 是本库 C++98 载体（`include/cxx14/detail/platform/compiler/stdint.hpp:63`
  `typedef ::uint64_t uint64_t`），非 C++17 设施。
- 结论：**PASS**（无「把 C++17+ 当 A/B」的违规项）。

## 9. 与契约/其它分类的对照、冲突与待裁决项

### 9.1 与 test-contract/bitset.md 对照：一致，无冲突

| 契约行 | 契约判定 | 对应 diff 行 | 本表判定 | 一致性 |
|---|---|---|---|---|
| #8 size() | A | CSV#14 | A | ✓ |
| #9 count() | A | CSV#6 | A | ✓ |
| #10 all() | A | CSV#4 | A | ✓ |
| #11 any() | A | CSV#5 | A | ✓ |
| #12 none() | A | CSV#7 | A | ✓ |
| #18 reference::operator~ | A | CSV#13 | A | ✓ |
| #19 reference::operator bool | A | CSV#3 | A | ✓ |
| #27 bitset::operator~ | A | CSV#12 | A | ✓ |
| #43 operator== | A | CSV#10 | A | ✓ |
| #44 operator!= | A | CSV#8 | A | ✓ |
| #48 operator<< | A | CSV#9 | A | ✓ |
| #49 operator>> | A | CSV#11 | A | ✓ |
| #3 bitset(unsigned long long) | **B** | CSV#2 | **B** | ✓ |
| #29 to_ullong | **B** | CSV#15 | **B** | ✓ |
| #52 hash<bitset<N>> | **B** | CSV#1/#16/#17/#18 | **B** | ✓ |

契约 A/B 计数（50/5=55 接口行）与本表（12/6=18 diff 行）**不矛盾**：契约以接口为行，
diff 以差异记录为行；hash 一个契约行对应 4 条 diff 行，noexcept 类差异不改变契约行数。

### 9.2 口径张力项 T1：C++14 消费档的 `noexcept` 可观察性

- 事实（§4-A2 实测）：C++14 档 `noexcept(cxx14::bitset<8>().all())` = `false`，
  `std::bitset` = `true`；`_GLIBCXX_NOEXCEPT` 在 C++98 档为空（§4-A）。
- 本表判定：**A**（C++98 基线；与 core/runtime/meta 264 行同型判例、契约登记一致）。
- 替代口径（若 lead 采用「C++14 消费档严格可观察」）：12 行 A → B，本模块 A=0/B=18。
- 建议：维持 A；bitset 头已在 `include/cxx14/bitset/bitset.hpp:5` 声明该表示口径
  （`constexpr/noexcept` 去除），不属 1.0.4 实现缺口。

### 9.3 口径张力项 T2：hash 4 行的 A/B 边界

- 契约 §1#52 判 **B**（「标准不规定具体值：只测相等→相同不测数值；实现经容器支撑层 FNV-1a」）；
  本表沿用 B。可复现边界有三：① 具体哈希值标准不规定且与 libstdc++ 实测不同；② 实现载体为
  `container::_Hash_impl`；③ `noexcept` 未表达。
- 若 lead 按「标准可观测语义」判 A（equal→same + hash<0>=0 已满足 [unord.hash] 要求），
  则 4 行改判 A，本模块变为 A=16/B=2；需同步修改契约 #52。

### 9.4 与其它分类/审计的交叉核对

- **extra-audit**：bitset 名字路径口径 target-only = 0（extra-audit §4.6、§7-Q1），无「本库多余公开面」
  剔除项；本表无 target_only 行，无冲突。
- **core/runtime/meta 分类**：三组 CSV 共 3983 行（1725+1202+1056），本模块 18 行为其补集；
  18+3983 = 4001 = differences.csv 总行数（§10 复现自检），**全库差异行分类在本表完成后闭合**。
- **diff 工具口径**：18 行全部为 signature_mismatch；其中 12 行为 `_GLIBCXX_NOEXCEPT`/
  `_GLIBCXX_CONSTEXPR` 宏未归一（参考面保留宏名，C++98 档展开为空，属工具归一化 artifact）；
  4 行 hash 为同一设施的派生行。若工具在归一化时按语言档展开宏，12 行会转为 matched，
  hash 4 行会收敛为 1~2 行 → **真实剩余差异为 3 组**（构造载体、`to_ullong` 载体、`hash` 设施），
  而不是 18 个独立缺口。该口径问题已在 §9.2/§9.3 说明，不改变本表按 differences.csv 行粒度的判定。

## 10. 结论与后续动作

- **bitset 模块分类闭合**：18 行 = A 12 + B 6 + C 0 + D 0；无遗漏/重复/未分类。
- **1.0.4（A 类实现）**：**0 项**——12 行 A 均为已等价提供的 C++98 表示差异，无缺面。
- **1.0.5（B 类处理）**：**6 行 = 3 组**（契约 #3/#29/#52），均为边界登记/复核，无新实现；
  建议在 bitset 契约 §1#3/#29/#52 的「边界」列补一句「C++98 无 `noexcept`/`unsigned long long`，
  载体为 `detail::uint64_t`；具体哈希值不作保证」，并把 §4 探针作为边界证据引用。
- **1.0.6（模块 API 对照表）**：bitset 文档按契约 55 接口行输出，并可引用本表 18 diff 行的
  A/B 映射作为「与 GCC6.4 差异」小节。
- **1.0.7/1.0.8（A 接口准确性/运行时审核）**：bitset 的 12 条 A 在 C++98 与 C++14 档均可调用
  （§4-B p98/p14），运行时语义由 `tests/unit/bitset/` 54 TEST 覆盖；本轮无需改代码。
- **风险/未决**：仅 §9.2（noexcept 消费档可观察性）与 §9.3（hash 的 A/B 边界）两处**口径项**，
  不影响 18 行闭合，交 lead 裁决即可。

## 11. 复现与自检命令

```bash
# 0) 范围行数
python3 - <<'PY'
import csv
rows=list(csv.DictReader(open('docs/API分析/api-surface/diff/differences.csv',encoding='utf-8')))
b=[r for r in rows if r['module']=='bitset']
print('differences total',len(rows),'bitset',len(b))   # 4001 / 18
PY

# 1) 分类闭合（A+B+C+D == 18，且与 diff 行多重集一致）
python3 - <<'PY'
import csv
d=[r for r in csv.DictReader(open('docs/API分析/api-surface/diff/differences.csv',encoding='utf-8'))
   if r['module']=='bitset']
c=list(csv.DictReader(open('docs/API分析/api-surface/classification/bitset.csv',encoding='utf-8')))
kd=lambda r:(r['diff_type'],r['kind'],r['qualname'],r['ref_declaration'],r['tgt_declaration'])
kc=lambda r:(r['diff_type'],r['kind'],r['qualname'],r['reference_declaration'],r['target_declaration'])
from collections import Counter
print('rows',len(c),'match',sorted(map(kd,d))==sorted(map(kc,c)),
      'classes',Counter(r['class'] for r in c),
      'sum',sum(r['class'] in 'ABCD' for r in c))
PY

# 2) 全库闭合：core+runtime+meta+bitset == differences 总行数
python3 - <<'PY'
import csv,glob
total=sum(1 for r in csv.DictReader(open('docs/API分析/api-surface/diff/differences.csv',encoding='utf-8')))
got={}
for p in glob.glob('docs/API分析/api-surface/classification/*.csv'):
    got[p]=sum(1 for _ in csv.DictReader(open(p,encoding='utf-8')))
print('total',total,'per-file',got,'sum',sum(got.values()))
PY

# 3) 探针（仓库外；见 §4）
cd /home/wpx/桌面/tmp/probe-bitset-class
g++ -std=c++98 -Wall -Wextra -pedantic -I /home/wpx/桌面/tmp/cxx14-worktrees/103-class-bitset/include -o p98 p98.cpp && ./p98
g++ -m32 -std=c++98 -Wall -Wextra -pedantic -I /home/wpx/桌面/tmp/cxx14-worktrees/103-class-bitset/include -o p32hi p32hi.cpp && ./p32hi
g++ -std=c++14 -Wall -Wextra -I /home/wpx/桌面/tmp/cxx14-worktrees/103-class-bitset/include -o p14 p14.cpp && ./p14
```
