# cstdint 模块 · 1.1.3 属性审计报告（特殊成员 / delete-default / 访问控制）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.3 / **特殊成员（move-only 拷贝、delete/default、析构）、访问控制** |
| 模块 | `cstdint`（`include/cxx14/cstdint.hpp` + 平台头 `include/cxx14/detail/platform/compiler/stdint.hpp` / `stdint_limits.hpp` + `tests/unit/cxx14/cstdint*`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-113-worktrees/cstdint` / `ver113/cstdint`（基于 1.1.2 tag `53e99d18` 新建独立 worktree） |
| 参考 | C++14 [cstdint.syn]；宿主 C99 `<stdint.h>`（glibc 2.39 / x86_64 LP64）；GCC 15 std oracle（<type_traits> 对拍） |
| 结论 | **P0 = 0**；P1/B = 4 项（均为既有登记/跨模块/信息项，无本模块可修缺陷）；P2 = 1（已补）。**结构结论**：cstdint 三个头只有 **28 个宿主 typedef + 28 个 using 转发 + 55 个宏**，**零 class/struct/union/enum、零访问说明符、零 `=delete/=default`/explicit/virtual/override/final/mutable/volatile 成员** ⇒ 类特殊成员/delete/default/访问控制在本模块结构上为 N/A。可审计面是 28 个别名作为**标量值类型**的隐式特殊成员与对象模型属性：16 个代表类型 × 42 项 trait 的 std C++14 vs cxx14 矩阵 **0 差异**，全部 28 个别名在新增测试中逐个断言 |
| 验证 | 全量构建（`-j3`）+ `ctest -j3` **288/288 通过**（新增 `cstdint_special_members_test` 1 TEST 含 28 别名 × 40 项静态断言）；负向 cxx14 6/6 PASS；g++/clang++ 严格档 0 告警 |

## 1. 审计口径与关键事实

- 1.1.3 判级指向：move-only 拷贝封印、`= delete`/`= default`、析构、访问控制（private/protected/public）。
- **结构性事实（静态扫描）**：对三个 cstdint 头（公开头 100 行 + `stdint.hpp` 98 行 + `stdint_limits.hpp` 246 行）做 token 扫描：
  - `class` / `struct` / `union` / `enum` / `template` 出现 **0** 次；
  - `private` / `protected` / `public` / `friend` / `explicit` / `virtual` / `override` / `final` / `mutable` / `volatile` 出现 **0** 次；
  - `= delete` / `= default` 出现 **0** 次；
  - 内容仅：28 个 `typedef ::intN_t …`（`stdint.hpp`）+ 28 个 `using detail::…`（`cstdint.hpp`）+ `#ifndef` 守卫的 MIN/MAX/常量宏 + `#pragma GCC system_header`（limits 兜底头，GNU/Clang）。
  ⇒ 不存在用户定义类、被删除/默认化的特殊成员、私有/受保护访问级别，故“拷贝封印/delete/default/析构声明/访问控制”无对象可修（N/A，不是“漏审”）。
- **可审计面**：28 个别名都是宿主定宽整型 typedef（1.1.1 轮已证 28/28 与 `::intN_t` 同一、cv 形态同一、宏与宽度一致），因此 1.1.3 审计其**隐式特殊成员与对象模型属性**（trivial / trivially copyable / standard-layout / 各构造赋值析构可用性、平凡性、nothrow 性）是否与 C++14 std 一致。
- 方法：
  1. 结构扫描（上）；
  2. trait 对拍矩阵：`std::` vs `cxx14::`，16 个代表类型（exact/least/fast/ptr/max × 有/无符号）× 42 项 trait = **672 值**，diff = 0；
  3. 新增测试把 28 个别名的对象模型 + 18 项特殊成员 trait（ctror/assign/dtor、trivial/nothrow）全部静态断言，并做公开名访问与标量值语义运行检查；
  4. 全量 ctest + 负向 + 门禁 + 严格档。
- 探针（只读资产）：`/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.3-cstdint/`（`traits_std14.cpp` / `traits_cxx98.cpp`、`out/tr_std.txt` / `out/tr_cxx.txt`、`cstdint_strict.cpp`）。

## 2. 对拍结果

### 2.1 对象模型 + 特殊成员 trait 矩阵（16 类型 × 42 项，std C++14 vs cxx14 **0 差异**）

```text
$ diff -u out/tr_std.txt out/tr_cxx.txt     # 空输出
$ head -1 out/tr_std.txt
int8_t  integral=1 scalar=1 class=0 enum=0 union=0 ref=0 arr=0 fun=0 ptr=0 mptr=0 arith=1
        fund=1 comp=0 void=0 const=0 volatile=0 empty=0 poly=0 abstract=0 trivial=1 tc=1 sl=1
        signed=1 unsigned=0 dc=1 cc=1 mc=1 ca=1 ma=1 dt=1 tdc=1 tcc=1 tca=1 tmc=1 tma=1 tdt=1
        ndc=1 ncc=1 nca=1 nmc=1 nma=1 ndt=1
cxx14 行与 std 行逐值相同（16 行全等）
```

矩阵覆盖 16 个类型：`int8/16/32/64_t`、`uint8/16/32/64_t`、`int_least8_t`、`uint_least16_t`、`int_fast8_t`、`uint_fast32_t`、`intptr_t`、`uintptr_t`、`intmax_t`、`uintmax_t`。42 项 trait 分组：

| 组 | trait | std/cxx14 值（全部 16 类型） |
|---|---|---|
| 类别 | `is_integral/is_scalar/is_arithmetic/is_fundamental/is_compound/is_void/is_class/is_enum/is_union/is_reference/is_array/is_function/is_pointer/is_member_pointer` | 1,1,1,1,0,0,0,0,0,0,0,0,0,0 |
| cv/空/多态 | `is_const/is_volatile/is_empty/is_polymorphic/is_abstract` | 全 0 |
| 对象模型 | `is_trivial/is_trivially_copyable/is_standard_layout` | 全 1 |
| 符号 | `is_signed/is_unsigned` | 与名字一致（int* =1/0，uint* =0/1） |
| 特殊成员可用 | `is_default/copy/move_constructible`、`is_copy/move_assignable`、`is_destructible` | 全 1 |
| 特殊成员平凡 | `is_trivially_default/copy/move_constructible`、`is_trivially_copy/move_assignable`、`is_trivially_destructible` | 全 1 |
| 特殊成员不抛 | `is_nothrow_default/copy/move_constructible`、`is_nothrow_copy/move_assignable`、`is_nothrow_destructible` | 全 1 |

### 2.2 全部 28 个别名的断言（新增测试）

`tests/unit/cxx14/cstdint_special_members_test.cpp` 对 28 个别名（exact 8 + least 8 + fast 8 + ptr 2 + max 2）逐个静态断言 40 项（对象模型 22 + 特殊成员 18），与 §2.1 矩阵一致；另加运行期检查：标量值语义（拷贝/移动/默认初始化/赋值）、`const` 形态同型、`using namespace cxx14` 后公开名可用。

## 3. 特殊成员 / delete / default / 访问控制逐项判定

| # | 1.1.3 审计项 | cstdint 现状 | 判定 | 证据 |
|---|---|---|---|---|
| 3.1 | move-only 拷贝封印 | 无 move-only 类；28 别名是标量值类型（可平凡拷贝/移动，std 同） | A / N/A | §2.1 特殊成员矩阵；`is_class` 全 0 |
| 3.2 | `= delete` | 无被删除成员（无类）；别名非枚举/非类 | A / N/A | 结构扫描 0 token |
| 3.3 | `= default` / 隐式特殊成员 | 标量的隐式默认/拷贝/移动构造、拷贝/移动赋值、析构全部平凡、可用、不抛（标准 defaulted 语义） | A | §2.1；测试 28×18 断言 |
| 3.4 | 析构 | 标量析构平凡、可访问、不抛；无用户析构/访问级别 | A / N/A | `is_destructible`/`is_trivially_destructible`/`is_nothrow_destructible` 全 1 |
| 3.5 | 访问控制 | 无类成员访问级别；28 个别名在 `cxx14` 命名空间公开、可经限定名/using-directive 使用；与宿主同名类型同一（1.1.1 已证 28/28） | A | 运行期 `PublicNamesAndScalarValueSemantics`；`cstdint.hpp` 28 个 `using detail::…` |
| 3.6 | 聚合/标准布局/平凡 | 标量 trivially copyable + standard-layout + trivial；非空类/多态/抽象 | A | §2.1 |
| 3.7 | 平台头访问面 | `stdint.hpp`/`stdint_limits.hpp` 位于 `detail::platform::compiler`（内部命名空间）；公开头 include + using 转发；无可访问控制成员 | B（§4 B2） | 结构扫描 |

## 4. P1 / B 登记（无本模块可修缺陷）

| # | 边界 | 说明 | 处置 |
|---|---|---|---|
| B1 | `WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` | C++14 [cstdint.syn] 宏面包含；本库按“非定宽整型域”登记 C 类不承诺（1.1.1 轮已登记；glibc 下经宿主 `<stdint.h>` 传递可用） | P1 观察（延续 1.1.1；非 1.1.3 属性族；交汇总轮决定升 A/B） |
| B2 | `cxx14::detail::intN_t`（平台 typedef）公开可达 | 公开名是 `using detail::intN_t;` 转发，`detail` 为内部实现命名空间；C++14 无类/访问级别，别名同一性成立（`is_same` 28/28） | B（内部命名空间；`detail::` 不属公开契约） |
| B3 | `is_pod` / `is_literal_type` 在 cxx14 type_traits 中不提供 | 本报告矩阵未含这两项（type_traits 模块 1.1.3 任务范围）：`is_pod ≈ is_trivial && is_standard_layout`；标量 `is_literal_type` 恒真 | 跨模块观察（交 type_traits 1.1.3；非 cstdint 缺陷） |
| B4 | 公开名是 using-declaration 而非字面 typedef | C++14 只要求 `<cstdint>` 名字命名相应类型；`cxx14::T` 与 `::T`/`std::T` 同一（1.1.1 已证）；声明形态不影响特殊成员/访问 | 信息项（A 等价） |

## 5. P2（测试覆盖，已补）

- 1.1.1/1.1.2 的 cstdint 测试覆盖了同一性、cv、宽度、limits 宏、引用性/纯右值，**未覆盖对象模型与隐式特殊成员属性**（trivial/standard-layout/各构造赋值析构与 nothrow）。
- 新增 `tests/unit/cxx14/cstdint_special_members_test.cpp`（GLOB 自动注册，纯 C++98，无 CMake 改动）：28 别名 × 40 静态断言 + 公开名访问/标量值语义运行检查。
- `docs/test-contract/cxx14.md` #18 的测试证据列可选补引本测试（契约文档不在本轮写范围，交汇总轮）。

## 6. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/cxx14/cstdint_special_members_test.cpp` | 新增 | 1.1.3 对象模型 / 隐式特殊成员 / 访问面回归（28 别名全量断言 + 运行期） |
| `docs/验证/1.1.3/cstdint.md` | 新增 | 本报告 |

> **`cstdint.hpp` 与平台头零改动**：P0=0；结构上无类/特殊成员/访问级别可修，不做伪修复（不把宿主 typedef 包装成类来“凑”特殊成员审计面）。

## 7. 构建与验证（串行，`-j3`）

```bash
cmake -S /home/wpx/桌面/tmp/cxx14-113-worktrees/cstdint \
      -B /home/wpx/桌面/tmp/cxx14-113-build-cstdint -G Ninja -DCMAKE_BUILD_TYPE=
cmake --build /home/wpx/桌面/tmp/cxx14-113-build-cstdint -j3
ctest --test-dir /home/wpx/桌面/tmp/cxx14-113-build-cstdint -j3
# 100% tests passed, 0 tests failed out of 288
#   cxx14_test_unit_cxx14_cstdint_special_members_test ... Passed（新增）
#   cxx14_test_unit_cxx14_cstdint_test / cstdint_const_test / cstdint_ref_test ... Passed
$ python3 tools/run_negative_tests.py --repo . --filter cxx14 --jobs 3
6 项，FAIL 0 项
$ python3 tools/test_purity.py / check_test_includes.py / check_license_headers.py / check_contract_refs.py --module cxx14
全部 PASS
```

严格档（GCC 15 / Clang 22 × `-std=c++98` / `-std=c++14`，`-pedantic-errors -Wall -Wextra -Werror`，含 cstdint 头 + 静态断言 + 常量/宏探针）：0 告警。

## 8. 后续轮次交接

- 汇总轮：`WCHAR_*/SIG_ATOMIC_*` 的 C 类承诺（B1，延续 1.1.1）；`docs/验证/1.1.2/cstdint.md` 与新报告无冲突。
- 1.1.3 type_traits 任务：`is_pod`/`is_literal_type` 缺口（B3）；本报告矩阵已给出 42 项 trait 的 std 对拍基线。
- 本模块无 1.1.4（explicit/safe-bool/隐式转换）可修项：别名是宿主整型，无用户定义转换；宏为标量纯右值（1.1.2 已证）。
