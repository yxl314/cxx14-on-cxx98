# 1.1.11 负向测试修订 · cstdint 模块报告

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.11 负向测试修订（N1/N2/N3 重分类） |
| 模块 | `cstdint`（`cxx14/cstdint.hpp`，整型别名与宏公开面） |
| 任务 | task-272 |
| 分支 / 基线 | `ver1111/integration`，1.1.10 发布后基线 `40de7fe5` |
| 参考 | C++14 N4140 `[cstdint.syn]`（= C99 7.18）、`[basic.fundamental]`、`[expr.dynamic.cast]`、`[support.types]`；C99 7.18.1.1/7.18.1.4/7.18.1.5/7.18.2.1/7.18.3/7.18.4；GCC 6.4 `third_party/gcc-6.4/`（`include/c++/6/cstdint`、`include/aarch64-linux-gnu/c++/6/bits/c++config.h`）；宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` |
| 结论 | 负向 **12 条 → 12 条**；N1 **12 条**、N2 **0 条**、**N3 清零**（无需删除/改写）；库源码/正测/共享契约零改动 |
| 改动 | `tests/negative/cstdint/` 7 条 + `tests/negative/cxx14/neg_cstdint_*.cpp` 5 条：仅在 `// NEG-STD: c++14` 前补 `// 1.1.11 N1 依据：...` 注释（断言/NEG-STD/NEG-EXPECT/NEG-LINE 均未改）；本报告 |
| 状态 | **完成**（已实测回填；共享契约 `cxx14.md` 增量见 §6，由 task-278 串行合并） |

## 0. 结论摘要

- 对 cstdint 全部 12 条负向逐条作 N1/N2/N3 判定（规则见 `docs/1.1.11计划书.md` §3）：**N1 = 12 条，N2 = 0 条，N3 = 0 条**。12 条 = 目录 7 条（`tests/negative/cstdint/`，1.1.7/1.1.8/1.1.9 累计）+ 池 5 条（`tests/negative/cxx14/neg_cstdint_*.cpp`，1.1.10 新增，占池 #21–#25）。与任务书数字 **12** 一致；1.1.10 发布基线亦为 12。
- **N1 依据**：12 条全部是 C++14（经 `[cstdint.syn]` 引入 C99 7.18）/C++14 基础类型条款明确要求、或由 GCC 6.4/目标 ABI 实现定义项锁定的**可观察否定性质**；每条均以宿主 `std::`/`::` 在 `-std=c++14` 下对拍（`std` 同样拒绝，见 §7.3），非“C++14 允许却被负向误锁”的 N3 类型，故全部保留、不删不改写。
- **N2 = 0**：本轮无“C++14 合法但 C++98 不可表达 / 仅 C++11+ 且库不提供”的用例；cstdint 的 12 条均可在 C++14 及宿主 `std` 下直接表达并否定。
- **N3 = 0**：无需 N3 清单；没有用例依赖旧契约推断/实现细节；与 cstddef 删 `no_parenthesized_ctor`（N3=1）不同，cstdint 的 12 条无“非法实现假设”项（`max_align_t` 对齐边界属 cstddef；cstdint 的 `intmax_t` 对齐仅断言“不弱于/不超过 max_align_t”，由 [support.types]/8 与 C99 最大宽整型约束直接支持）。
- 12 条均未放宽或伪造：`NEG-EXPECT`/`NEG-LINE`/`NEG-STD: c++14` 原样；新增 3–4 行依据注释后行号自然顺延，`NEG-LINE` 为行内注释（按声明处行号自关联，无硬编码行号需改）。`tests/negative/` 总数不变（cstdint 目录 7、池 5、全仓 350 条不变）。
- 未发现“本应支持的 C++14 接口被负向误锁”：28 个整型别名与 55 个宏的正向语义仍由 1.1.10 正测（`cstdint_cxx14_type_attrs_test.cpp` 等 7 个 TU / 33 TEST）完整锁定；负向只锁否定边界。
- 库源码、正测、CMake、共享契约 `cxx14.md` 均零改动；`git diff --check -- tests/negative/cstdint tests/negative/cxx14` rc=0。

## 1. 判定规则（口径）

| 类 | 含义 | 处理 |
|---|---|---|
| N1 | C++14 明确禁止/不提供，或 GCC 6.4/目标 ABI 实现定义项且宿主 `std` 同样拒绝；被否定性质是标准/基准可观察事实 | 保留；补 C++14/C99 条款或 GCC 6.4/ABI 锚点 + 宿主 `std` 对拍 |
| N2 | C++14 合法但 C++98 不可表达，或仅 C++11+ 设施且库明确不提供 | 保留；登记为 B/C 并写清替代写法 |
| N3 | 旧契约/旧分类/实现细节推导，不是标准或基准要求；或锁定“本应支持的合法接口” | 删除或改写；本轮 N3 清零 |

- `NEG-STD` 规则：C++14 用例带 `// NEG-STD: c++14`；C++98 用例不带（默认 `-std=c++98`）。cstdint 12 条全部为 C++14 用例，均已带 `NEG-STD: c++14`。
- 依据顺序：C++14/C99 条款 → GCC 6.4 源码/ABI 锚点 → 宿主 `std::`/`::` 对拍（`-std=c++14`）→ 真实编译诊断（g++ 15.2.0 / clang++ 22.1.2）。
- 与 `std::` 对拍用独立探针（`/home/wpx/桌面/tmp/cxx14-110b-8/probe/cstdint_std/p01..p12.cpp`）：12 条否定性质在宿主 `std`/`::` 下全部 rc=1（见表 §4/§7.3），证明不是“仅 cxx14 更严”。

## 2. 12 条分类总表

| # | 用例文件 | 原契约点 | 判定 | 依据 / 处理 |
|---|---|---|---|---|
| 1 | `tests/negative/cstdint/neg_cstdint_alias_cannot_redeclare_as_other_type.cpp` | cxx14 `#18` / B-14/B-17 | **N1** | C99 7.18.1.1 精确宽度有符号 32 位类型在 x86_64 LP64（GCC 6.4/glibc）唯一为 `int`；`cxx14` 以转发宿主 typedef 实现（B-14），故 `namespace cxx14 { typedef long int32_t; }` 冲突（[dcl.typedef] 重定义须同型）；g++ `conflicts with a previous declaration` / clang `typedef redefinition with different types`；std 探针 p01 rc=1。保留，补依据注释 |
| 2 | `tests/negative/cstdint/neg_cstdint_alias_not_parallel_type.cpp` | cxx14 `#18` / B-17 | **N1** | C++14 `[cstdint.syn]` + 宿主语义：`cxx14::int32_t` 与 `::int32_t`（及 `std::int32_t`）必须同型；负向断言 `!same_type` 为真，故 `static_assert` 失败；g++/clang 诊断“must be same type as host ::int32_t”；std p02 rc=1。保留 |
| 3 | `tests/negative/cstdint/neg_cstdint_constant_macro_not_namespaced.cpp` | cxx14 `#18` / B-14 | **N1** | C99 7.18.4.1 `INT32_C` 为预处理宏；`[cstdint.syn]` 只提供类型/宏，宏不是命名空间成员（`[basic.scope.namespace]`），`cxx14::INT32_C(1)` 非法（`expected unqualified-id before numeric constant`）；std p03 rc=1。保留 |
| 4 | `tests/negative/cstdint/neg_cstdint_int32_t_not_polymorphic.cpp` | cxx14 `#18` / B-17 | **N1** | `int32_t` 是整型（GCC 6.4 `int`），非类类型，不能 `dynamic_cast<void*>`（`[expr.dynamic.cast]/6` 源须为多态类指针/引用）；g++ `source is not a pointer to class` / clang `'int' is not a class type`；std p04 rc=1。保留 |
| 5 | `tests/negative/cstdint/neg_cstdint_int64_t_not_weaker_than_int32_t.cpp` | cxx14 `#18` / B-11/B-17 | **N1** | C99 7.18.1.1 精确宽度 64/32 位；GCC 6.4 x86_64 ABI 对齐 `long`(8)/`int`(4)（i386 4/4，仍不弱）；负向 `alignof(int64_t) < alignof(int32_t)` 为假→static_assert 失败；std p05 rc=1。保留 |
| 6 | `tests/negative/cstdint/neg_cstdint_intmax_t_not_overaligned.cpp` | cxx14 `#18` / B-11/B-17 | **N1** | C99 7.18.1.5 `intmax_t` 为最大宽有符号整型（x86_64 GCC 6.4 = `long`，对齐 8）；C++14 `[support.types]/8` `max_align_t` 对齐不弱于所有标量（x86_64 16），`alignof(intmax_t) > alignof(max_align_t)` 假；std p06 rc=1。保留 |
| 7 | `tests/negative/cstdint/neg_cstdint_intptr_t_not_weaker_than_pointer.cpp` | cxx14 `#18` / B-11/B-17 | **N1** | C99 7.18.1.4 `intptr_t` 为可容纳对象指针的整型；x86_64 GCC 6.4 对齐 8 = `void*` 8（i386 4/4），不弱于指针；`alignof(intptr_t) < alignof(void*)` 假；std p07 rc=1。保留 |
| 8 | `tests/negative/cxx14/neg_cstdint_int8_is_plain_char.cpp` | cxx14 `#18` / B-17 | **N1** | C99 7.18.1.1 `int8_t` 是精确宽度 8 位**有符号**类型（GCC 6.4 = `signed char`），`[basic.fundamental]` 规定普通 `char` 与其为不同类型；负向锁 `is_same<int8_t,char>` 为假；std p08 rc=1。保留 |
| 9 | `tests/negative/cxx14/neg_cstdint_int64_max_exceeds_exact.cpp` | cxx14 `#18` / B-17 | **N1** | C99 7.18.2.1 `INT64_MAX` 恰为 `2^63-1`（9223372036854775807）；负向断言 `INT64_MAX > 9223372036854775807LL` 假；std p09 rc=1。保留 |
| 10 | `tests/negative/cxx14/neg_cstdint_intmax_narrower_than_int64.cpp` | cxx14 `#18` / B-17 | **N1** | C99 7.18.1.5 `intmax_t` 为最大宽整型，`sizeof(intmax_t) >= sizeof(int64_t)`；负向断言 `<` 假；std p10 rc=1。保留 |
| 11 | `tests/negative/cxx14/neg_cstdint_intptr_narrower_than_pointer.cpp` | cxx14 `#18` / B-17 | **N1** | C99 7.18.1.4 `intptr_t` 可保存任意 `void*` 值，`sizeof(intptr_t) >= sizeof(void*)`；负向断言 `<` 假；std p11 rc=1。保留 |
| 12 | `tests/negative/cxx14/neg_cstdint_size_max_narrower_than_size_t.cpp` | cxx14 `#18` / B-17 | **N1** | C99 7.18.3 `SIZE_MAX` 是 `size_t` 最大值（同宽）；负向 `sizeof(SIZE_MAX) < sizeof(size_t)` 假；std p12 rc=1。保留 |

## 3. N3 删除/改写清单

- **无（N3 = 0）**。12 条全部保留，断言、`NEG-STD`、`NEG-EXPECT`、`NEG-LINE` 均未改；仅补依据注释。未删除任何 cstdint 负向文件；`tests/negative/cstdint/` 7 条、`tests/negative/cxx14/` 30 条（含 cstdint 5 条）数量不变。

## 4. 保留的 N1 清单与 C++14/C99 依据

- 精确宽度/最小宽度/最快/指针/最大宽类型集合与对应宽度、符号性：C99 7.18.1.1（`int8_t`…`int64_t`、`uint8_t`…、`int_least*`、`int_fast*`）、7.18.1.2（最小宽度）、7.18.1.3（最快）、7.18.1.4（`intptr_t`/`uintptr_t`）、7.18.1.5（`intmax_t`/`uintmax_t`）；C++14 经 `[cstdint.syn]/1`“same as 7.18 in the C standard”引入。
- 宏语义：C99 7.18.2.1（`INT*_MIN/MAX`、`UINT*_MAX`；`INT64_MAX` 精确值）、7.18.3（`SIZE_MAX`、`PTRDIFF_MAX/MIN`、`WCHAR_MAX/MIN`、`SIG_ATOMIC_MAX/MIN`）、7.18.4（`INT*_C`/`UINT*_C` 宏、`INTMAX_C`/`UINTMAX_C`）；宏是预处理记号而非命名空间成员（[cpp.replace]/[basic.scope.namespace]）。
- 类型属性：`int32_t`/`int64_t`/`intptr_t`/`intmax_t` 为整型（[basic.fundamental]/2 标准有符号整型之一，GCC 6.4 为 `int`/`long`/`long long` 的 typedef）；非类→非多态；`int8_t` = `signed char` ≠ 普通 `char`（[basic.fundamental]/1、/3）。
- 实现定义锚点（锁 GCC 6.4 x86_64/i386）：LP64 `int32_t=int`、`int64_t=intptr_t?` 见 1.1.10 报告：x86_64 `int64_t=long`、`intmax_t=long`、`intptr_t=long`、`int8_t=signed char`，对齐 `long`/`void*`=8、`int`=4、`max_align_t`=16；i386 `int64_t=intmax_t=long long`（对齐 4）、`intptr_t=int`（4）、`max_align_t`=16。`std::` 对拍确认这些否定性质在宿主 g++/clang++ `-std=c++14` 下同样成立。
- 对拍探针：`probe/cstdint_std/p01.cpp`–`p12.cpp`，g++ 15.2.0 / clang++ 22.1.2 `-std=c++14 -Iinclude -c`：**24/24 rc=1**（每条的目标诊断见 §7.3）。

## 5. N2 登记与替代写法

- **无（N2 = 0）**。无 C++98 不可表达或 C++11+ 独占的 cstdint 否定性质需要保留为 N2；`nullptr_t`/`byte` 的 N2/C 登记在 cstddef（不属本模块）。

## 6. 契约更新（增量建议；`docs/test-contract/cxx14.md` 由 task-278 串行合并）

> 本任务未修改 `cxx14.md`（共享契约写域归 task-278；当前 cxx14.md 无 1.1.11 段落）。建议增量如下（精确文本）：

1. **§0 计数**：负向目录 cstdint 7 条、池 cstdint 5 条**不变**；1.1.11 cstdint 修订为“注释补依据”，负向总数不增删（全仓 350 条不变）。
2. **§1 `#18 cstdint` 行备注**：追加“1.1.11：12 条负向复核 = N1 12 / N2 0 / N3 0；补 C++14/C99 依据与宿主 std 对拍，断言未改”。
3. **§4 负向清单**：`#21`–`#25`（池 5 条）与 `tests/negative/cstdint/` 7 条证据列追加注释“1.1.11 N1 依据”；在 §4 的 1.1.11 说明段落记录：cstdint 12 条全 N1、无删改、`NEG-STD: c++14` 保持。
4. **§7 B 清单**：B-17（cstdint 类型属性锁 GCC 6.4 ABI/宿主差异）保持；B-10/B-11（对齐边界）涉及 cstdint 的对齐否定仍沿用；B-14（using 转发/宏边界）保持；不改 B 编号。
5. **§17 之后新增 1.1.11 增量段（按任务书口径记作 §18；`cxx14.md` 现无 1.1.11 段，§14 为 1.1.9、§15–§17 为 1.1.10 增量）**：记录 task-271 cstddef（10→9，N1 8/N2 1/N3 1）与 task-272 cstdint（12→12，N1 12/N2 0/N3 0），并链接 `docs/验证/1.1.11/cstddef.md`、`docs/验证/1.1.11/cstdint.md`；其余模块由各自 worker 增量、task-278 汇总合并。
6. **§3 oracle 差分**：cstdint 12 条均为 N1、无 N2/N3，本轮未新增 oracle 双标准差分，§3 不变（若汇总新增则按 1.1.11 增量段登记）。
7. 复核 1.1.10 §1 `#18`/§4 的既有表述与新注释一致，无需改写正值语义；`namespace std` 边界沿用 1.1.10 B-17/B-14；任务书“§14”若指 1.1.11 增量段，则按本条第 5 点落在 §17 之后（或由 task-278 并入其约定的 §14 位置），内容不变。

## 7. 负向计数与验证（真实执行）

工作目录 `/home/wpx/桌面/tmp/cxx14-111-base`（`ver1111/integration` @ `40de7fe5`，仅工作树改动）；临时与 build 根 `/home/wpx/桌面/tmp/cxx14-110b-8`；所有编译/构建/ctest/负向均经 `flock /home/wpx/桌面/tmp/cxx14-build.lock -c '...'` 串行（`TMPDIR=$B/tmp`）。

### 7.1 基线 → 修订后计数

| 口径 | 基线（1.1.10 发布） | 修订后 | 说明 |
|---|---|---|---|
| `tests/negative/cstdint/` | 7 | 7 | 全保留，仅注释 |
| `tests/negative/cxx14/neg_cstdint_*.cpp` | 5 | 5 | 全保留，仅注释 |
| cstdint 合计 | 12 | 12 | N1 12 / N2 0 / N3 0 |
| `tests/negative/cxx14/` 全池 | 30 | 30 | 未增删 |
| 全仓负向 | 350 | 350 | 未增删 |

### 7.2 负向运行（`tools/run_negative_tests.py`，真实执行）

- `python3 tools/run_negative_tests.py --repo . --filter cstdint --cxx g++` → **12 项，PASS 12，FAIL 0**（rc=0；日志 `logs/neg_cstdint_all_gcc.log`）。
- 同上 `--cxx clang++` → **12/12 PASS**（rc=0；`logs/neg_cstdint_all_clang.log`）。
- `python3 tools/run_negative_tests.py --repo . --module cstdint --cxx g++` → **7 项 7/7 PASS**（rc=0；`logs/neg_cstdint_dir_gcc.log`）。
- 同上 `--cxx clang++` → **7/7 PASS**（rc=0；`logs/neg_cstdint_dir_clang.log`）。
- 12 条 × 2 编译器均真实编译失败（rc=1）且 g++/clang++ 诊断命中各自 `NEG-EXPECT` 与 `NEG-LINE`；`--filter cstdint` 覆盖目录 7 + 池 5（按相对路径子串）；`--module cstdint` 仅目录 7。
- 计数器核对：`grep -c "PASS$" neg_cstdint_all_gcc.log` = 12；clang 12；全仓未跑（见 §9）。

### 7.3 宿主 `std` 对拍（`probe/cstdint_std/p01..p12.cpp`，`-std=c++14`）

| 探针 | 否定性质 | g++ / clang++ | 关键诊断（g++） |
|---|---|---|---|
| p01 | `namespace std { typedef long int32_t; }` | 1 / 1 | `‘typedef long int std::int32_t’ conflicts with a previous declaration` |
| p02 | `!is_same<std::int32_t, ::int32_t>` | 1 / 1 | `static assertion failed: parallel` |
| p03 | `std::INT32_C(1)` | 1 / 1 | `expected unqualified-id before numeric constant` |
| p04 | `dynamic_cast<void*>(&int32_t)` | 1 / 1 | `cannot ‘dynamic_cast’ ... (source is not a pointer to class)` |
| p05 | `alignof(int64_t) < alignof(int32_t)` | 1 / 1 | `static assertion failed: weaker` |
| p06 | `alignof(intmax_t) > alignof(max_align_t)` | 1 / 1 | `static assertion failed: overaligned` |
| p07 | `alignof(intptr_t) < alignof(void*)` | 1 / 1 | `static assertion failed: weaker ptr` |
| p08 | `is_same<int8_t, char>` | 1 / 1 | `static assertion failed: plain char` |
| p09 | `INT64_MAX > 9223372036854775807LL` | 1 / 1 | `static assertion failed: exceeds` |
| p10 | `sizeof(intmax_t) < sizeof(int64_t)` | 1 / 1 | `static assertion failed: narrow` |
| p11 | `sizeof(intptr_t) < sizeof(void*)` | 1 / 1 | `static assertion failed: narrow ptr` |
| p12 | `sizeof(SIZE_MAX) < sizeof(size_t)` | 1 / 1 | `static assertion failed: narrow size` |

日志：`logs/cstdint_std_parity.log` + `probe/cstdint_std/p*.{g++,clang++}.err`。

### 7.4 严格档正测（`-std=c++98`/`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests`）

- 独立脚本 `run_cstdint_strict.sh`；g++ 15.2.0：unit C++98 **6 目标 / 24 TEST PASS**，cxx14 **7 目标 / 33 TEST PASS**；clang++ 22.1.2 同（24 + 33）；**各 13 目标 / 57 TEST、共 26 目标 / 114 TEST、0 失败**（`logs/cstdint_strict_all.log`；`STRICT_RC=0`）。
- 覆盖：`cstdint_const_test`、`cstdint_conv_test`、`cstdint_odr_link_test`（2 TU）、`cstdint_ref_test`、`cstdint_special_members_test`、`cstdint_test`（3 TU 链接）；`cstdint_constexpr_auto_cxx14_test`、`cstdint_cxx14_align_attr_tls_test`、`cstdint_cxx14_exception_spec_test`、`cstdint_cxx14_odr_link_test`（2 TU）、`cstdint_cxx14_type_attrs_test`、`cstdint_cxx14_virtual_final_test`、`cstdint_macro_cxx14_test`。

### 7.5 独立 CMake/Ninja + ctest

- `cmake -S . -B /home/wpx/桌面/tmp/cxx14-110b-cmake-cstdint -G Ninja -DCMAKE_BUILD_TYPE=Release` → rc=0（`logs/cmake_cstdint_configure.log`）。
- `ninja -C <build> -j2` → rc=0（注：目标选择命令为空，实际全量构建 1096 目标完成，`logs/cmake_cstdint_build.log`；该 build 目录独立于 `/tmp` 与本仓库工作树）。
- `ctest --test-dir <build> -R cstdint --output-on-failure` → **100% tests passed, 0 tests failed out of 13**（`logs/ctest_cstdint.log`：`cxx14_module_cstdint` 7、`cxx14_public` 13 中 cstdint 6 项等；13 个 cstdint 测试全部 Passed）。

### 7.6 门禁（全仓口径，真实执行）

| 工具 | 命令 | 结果 |
|---|---|---|
| 契约引用 | `python3 tools/check_contract_refs.py --repo . --module cxx14` | **5/5 PASS**（A/B 18 条、B 边界 0 条、标记 173 个/41 文件；`logs/contract_cxx14_cstdint.log`） |
| 纯净度 | `python3 tools/test_purity.py --repo . --gate` | **16/16 PASS**（R1–R16 全 0；`logs/purity_full_cstdint.log`） |
| 测试包含粒度 | `python3 tools/check_test_includes.py --repo .` | **PASS**（1619 条 cxx14 include，允许 21 头，0 违规；`logs/includes_cstdint.log`） |
| 许可头 | `python3 tools/check_license_headers.py --repo .` | total=1295 derived=68 self=1227 bad=0（`logs/license_cstdint.log`） |
| 层叠方向 | `python3 tools/layer_guard.py --repo .` | **PASS**（162 头、654 边、违规 0、悬空 0；owner 内部委派 7；`logs/layer_cstdint.log`） |
| 平台分层 | `python3 tools/platform_guard.py --repo .` | **10/10 PASS**；R9 建议级警告：3 个 win32 文件重复复合条件（既有，非本任务；`logs/platform_cstdint.log`） |
| 空白错误 | `git diff --check`（全局） | rc=2：`docs/test-contract/algorithm.md:580: new blank line at EOF`（其它 worker 改动，非本模块）；**限定写域** `git diff --check -- tests/negative/cstdint tests/negative/cxx14` rc=0 |

### 7.7 改动文件

- 修改：`tests/negative/cstdint/` 7 条（各 +3–4 行 `// 1.1.11 N1 依据：` 注释）；`tests/negative/cxx14/neg_cstdint_*.cpp` 5 条（同）；新增：本报告 `docs/验证/1.1.11/cstdint.md`。
- 断言/NEG-STD/NEG-EXPECT/NEG-LINE 零改动；`git diff --stat` 共 12 文件、仅注释增行；库源码/头/CMake/正测/共享契约零改动。

## 8. 跨模块登记 / 遗留

- **共享契约增量**：`docs/test-contract/cxx14.md` 未由本任务改（写域归 task-278）；增量文本见 §6，含 cstdint 12→12（N1 12/N2 0/N3 0）、§4 注记、§1 `#18` 备注、§18 新增 1.1.11 增量段。
- **全仓计数/README/CHANGELOG**：未改；`docs/验证/1.1.11/README.md` 与 `CHANGELOG.md` 由 lead/汇总 worker 统一处理；其中 cstdint 负向基线 12（7+5）与本文一致。
- **全局 `git diff --check`**：rc=2 来自 `docs/test-contract/algorithm.md:580`（EOF 多余空行，其它 worker 写域），本任务写域内 rc=0；建议汇总时清理。
- **platform_guard R9 建议**：3 个 win32 平台文件重复条件，建议级、既有，非本任务引入，不阻塞。
- **1.1.10 基线数字**：cstdint 正测 7 主+1 辅 / 33 TEST、目录 7 / 池 5 条负向；本次未改，仅注释复核。

## 9. 未执行声明

- 未运行**全仓负向套件**（`--module cxx14` 等全部 350 条），仅实跑 cstdint 相关：`--filter cstdint` 12 条与 `--module cstdint` 7 条，双编译器；全仓负向由 1.1.11 各模块 worker 与汇总阶段执行。
- 未运行**全仓 ctest**；仅独立 CMake build 中 `ctest -R cstdint`（13/13），严格档 cstdint 26 目标/114 TEST；全仓 ctest/三机由 lead 与发布流程执行。
- 未做 i386 `-m32`/AArch64 本机重跑（1.1.10 cstdint 报告已含 i386 ABI 探针证据，本轮只引用基线且 x86_64 复测）；Windows/MSVC、`CXX14_HAS_ATOMIC_BUILTINS=0` 不涉 cstdint，未跑。
- 未执行任何 `git commit` / 切分支 / push / 远程操作；未修改 `include/**`、`tests/cxx14/**`、`tests/unit/**`、`tests/CMakeLists.txt`、`tools/**`、`docs/test-contract/**` 与其它 worker 文件。
- 未使用网络标准草稿（本机 N4140/条款依据取自既有 1.1.10 报告与本地 GCC 6.4/std 头/探针）；命令输出均来自本报告所列日志文件，未虚构。
