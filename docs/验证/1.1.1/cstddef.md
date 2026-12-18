# 1.1.1 属性修复验证 · cstddef

> 版本轮次：**1.1.1 / 属性族 const-volatile-mutable（cstddef 模块）**
> worktree：`/home/wpx/桌面/tmp/cxx14-111-worktrees/cstddef`（分支 `ver111/cstddef`，基于 1.1.0 `11c465f3` 新建独立 worktree）
> 模块：`include/cxx14/cstddef.hpp`、平台实现 `include/cxx14/detail/platform/compiler/stddef.hpp`、`tests/unit/cxx14/cstddef*`
> 审计口径：`/home/wpx/桌面/tmp/cxx14-on-cxx98/接口属性审查范围.md`（§2.1/§2.11、P0/P1/P2 判级）+ `ATTRIBUTE-CHECKLIST.md`
> 探针目录（不随库提交）：`/home/wpx/桌面/tmp/cxx14-111-probes/`
> 构建目录：`/home/wpx/桌面/tmp/cxx14-111-build/cstddef-tt`（`-j4` 串行构建）

## 1. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现类型属性/const 限定缺陷：`cxx14::size_t/ptrdiff_t` 与宿主类型同一（含 cv 形态）；`cxx14::max_align_t` 满足 C++14 [cstddef.syn] 的 POD + 「对齐不小于任何标量类型」要求（x86_64 / i386 / 11 组目标开关实测）；const 对象/const 引用/volatile 对象定义均可用；`offsetof`/`NULL` 转发正确 |
| P1 / B 观察 | 2 类 | ① `max_align_t` 的 **sizeof/布局** 与宿主 `std::max_align_t` 不同（x86_64：48 vs 32；i386：32 vs 48）——标准只约束 POD + 对齐，不约束大小，属实现定义 B；② 过对齐口径平台相关（GNU/Clang 用无参 `__attribute__((aligned))`，MSVC 自然 ABI 8），文件头已登记 B 边界 |
| P2 | 1（已补） | const 限定 / max_align_t POD 属性 / 运行期地址对齐的测试覆盖缺口：新增 `tests/unit/cxx14/cstddef_const_test.cpp`（6 个 gtest 用例） |

`include/cxx14/cstddef.hpp` 与平台头 **无源码改动**（P0=0；B 边界为文档化实现定义差异，非可修缺陷）。

## 2. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/cxx14/cstddef_const_test.cpp` | 新增 | 类型属性 / const 限定 / max_align_t 专项测试（6 个 TEST，纯 C++98，GLOB 自动注册，无 CMake 改动） |
| `docs/验证/1.1.1/cstddef.md` | 新增 | 本报告 |

> 说明：task 描述中的 `tests/unit/cstddef/**` 在本仓库实际落位为 `tests/unit/cxx14/cstddef*`（cstddef 属 cxx14 基础头，测试注册在 `unit/cxx14/` 目录）；本次按实际落位新增/复用，未搬迁测试目录。

## 3. 类型属性与 const 限定矩阵（P0 专项）

探针 `cstddef_strict.cpp`（严格档 `-pedantic-errors -Wall -Wextra -Werror`）、`cstddef_align.cpp`：

| # | 属性 | C++14 要求 | cxx14 现状 | 级别 | 证据 |
|---|---|---|---|---|---|
| 3.1 | `size_t` / `ptrdiff_t` 类型同一 | 与 `<cstddef>` 宿主同名类型同一（`typedef` 转发，非平行类型） | `using ::std::size_t` / `::std::ptrdiff_t`（`cstddef.hpp:44-45`）；`is_same` 全真（C++98 与 C++14 两档） | — | 探针 `is_same size_t=1 ptrdiff=1`；新测试 `SizeAndPtrdiffAreHostTypesWithCvIdentity` |
| 3.2 | cv 形态同一性 | `const/volatile/const volatile` 不引入新类型 | `same_type<const cxx14::size_t, const ::std::size_t>` 等全真；`remove_cv`/`add_const` 恒等 | — | 新测试（12 项 same_type 断言）；探针 `is_const<const max_align_t>=1` |
| 3.3 | const 对象可用性 | const 类型对象可定义/拷贝/传参/比较 | 可用（`const cxx14::size_t/ptrdiff_t/max_align_t`；`max_align_t` 全 const 生命周期） | — | 新测试 `ConstSizeAndPtrdiffUsable`、`MaxAlignTypeIsPodAndConstUsable` |
| 3.4 | `max_align_t` POD 属性 | POD：trivial + standard-layout（C++14 用 `is_trivial/is_standard_layout/is_trivially_copyable` 表达） | 全真；非空；`is_trivially_default_constructible` 真 | — | 新测试 `MaxAlignTypeIsPodAndConstUsable`；探针 `is_trivial=1 is_trivially_copyable=1 is_standard_layout=1` |
| 3.5 | 「对齐不小于任何标量」 | ≥ 每个受支持标量类型（含函数指针/成员指针） | x86_64：16 ≥ long double 16 / 其余 8；i386：16 ≥ long double 4 / 其余 4；`sizeof % align == 0` | — | 探针 ABI 偏移矩阵（见 §4）；新测试 `MaxAlignAlignmentAtLeastEveryScalar` |
| 3.6 | 运行期地址对齐 | 对象地址满足 `max_align_t` 对齐，可作对齐存储载体 | 数组元素地址 % 对齐 == 0；`&buffer[1]-&buffer[0]` % 对齐 == 0；placement new `long double` 可安全落位 | — | 新测试 `MaxAlignObjectAddressSatisfiesAbiAlignment` |
| 3.7 | `offsetof` / `NULL` 转发 | 宿主 `<cstddef>` 的 C 标准宏，全局可用 | 均可用；含 `max_align_t` 成员的结构可 offsetof | — | 新测试 `OffsetofForwardedWorksOnConstQualifiedStruct` + 既有 `OffsetofIsForwardedFromHost` |
| 3.8 | `mutable`/`volatile` 成员 | cstddef 只有类型别名/宏，无成员函数 | N/A：头内无 mutable 数据成员、无可 cv 限定的成员函数；volatile 对象定义合法（`volatile cxx14::size_t` / `volatile cxx14::max_align_t`） | — | 源码审查（头 52 行仅 include + using）；新测试 volatile 定义编译 |
| 3.9 | C 类不提供项 | `nullptr_t`（C++11 语言特性）、`byte`（C++17） | 按库政策不提供（`cxx14.hpp` 契约 #20 登记；`neg_nullptr_t_not_exported.cpp` 负向固化）；属于 C 类，不计 P0 | C | `tests/negative/smart_ptr/neg_nullptr_t_not_exported.cpp` |

## 4. max_align_t 对齐矩阵（目标开关，x86_64 主机实测）

`cstddef_align_matrix.cpp`：列为 `alignof(cxx14::max_align_t) / alignof(std::max_align_t) / alignof(long double) / … / align≥std / sizeof`：

| 开关 | cxx14 | std | long double | long long | double | void* | 函数指针 | ≥std | sizeof |
|---|---|---|---|---|---|---|---|---|---|
| `-m64` | 16 | 16 | 16 | 8 | 8 | 8 | 8 | 是 | 48 |
| `-m32` | 16 | 16 | 4 | 4 | 4 | 4 | 4 | 是 | 32 |
| `-m64 -mavx512f` | 16 | 16 | 16 | 8 | 8 | 8 | 8 | 是 | 48 |
| `-m32 -mavx512f` | 16 | 16 | 4 | 4 | 4 | 4 | 4 | 是 | 32 |
| `-m64 -mno-sse` | 16 | 16 | 16 | 8 | 8 | 8 | 8 | 是 | 48 |
| `-m32 -msse2 -mfpmath=sse` | 16 | 16 | 4 | 4 | 4 | 4 | 4 | 是 | 32 |
| `-m64 -mlong-double-128` | 16 | 16 | 16 | 8 | 8 | 8 | 8 | 是 | 48 |
| `-m32 -malign-double` | 16 | 16 | 4 | 8 | 8 | 4 | 4 | 是 | 32 |
| `-m64 -mpreferred-stack-boundary=4` | 16 | 16 | 16 | 8 | 8 | 8 | 8 | 是 | 48 |
| `-O2 -march=native` | 16 | 16 | 16 | 8 | 8 | 8 | 8 | 是 | 48 |

结论：全部目标开关下 `alignof(cxx14::max_align_t) == 16 ≥ alignof(std::max_align_t)` 且 ≥ 所有标量；`sizeof % align == 0`。

**B 观察（sizeof/布局差异）**：x86_64 `sizeof(cxx14::max_align_t)=48`（long double 16 + long long 8 + void* 8 + 函数指针 8 = 40 → 按 16 补齐 48），宿主 `std::max_align_t` 为 32；i386 分别为 32 与 48。标准不约束 max_align_t 的大小/布局，只约束 POD 与对齐，故不判 P0，登记为 B（对 aligned 存储载体无影响）。

**B 观察（pragma pack）**：在 `#pragma pack(push,1)` 窗口内包含头时，cxx14 的 `max_align_t` 因类型级 `__attribute__((aligned))` 仍保持 16，而宿主 `std::max_align_t` 退化为 1 —— cxx14 不弱于 std，非缺陷（记录以说明使用者无需为该场景担心）。

## 5. 构建与测试（串行，`-j4`）

```bash
cmake -S /home/wpx/桌面/tmp/cxx14-111-worktrees/cstddef \
      -B /home/wpx/桌面/tmp/cxx14-111-build/cstddef-tt \
      -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-111-build/cstddef-tt -j4 \
      --target cxx14_test_unit_cxx14_cstddef_test \
               cxx14_test_unit_cxx14_cstddef_const_test
ctest -R "cstddef" --output-on-failure
```

结果：**2 项 cstddef 测试全通过**（`cstddef_test` 既有契约测试 + 新增 `cstddef_const_test` 6 TEST）。新测试跨档自检（`-fsyntax-only`）：g++ `-std=c++98/14`、clang++ `-std=c++98` 通过（`-Wall -Wextra` 0 告警）。

门禁：`check_layout` / `check_license_headers` / `test_purity` / `layer_guard` / `platform_guard` / `check_contract_refs --module cxx14` / `fake_green_guard`（248/248 源对账）全部 PASS。

间隔性严格档：`cstddef_strict.cpp` 在 g++/clang 的 `-std=c++98/11/14 -pedantic-errors -Wall -Wextra -Werror` 下均 0 告警编译通过（覆盖 const/volatile 局部对象、`offsetof`、`NULL`）。

## 6. 未纳入本轮

- `max_align_t` 的 sizeof/ABI 布局与 `std::max_align_t` 的差异（B，实现定义；不影响对齐契约）。
- MSVC 的自然 ABI 对齐路径（x86/x64 = 8）只在源码注释/契约登记，本机无 MSVC 环境复验（面板外）。
- `cxx14::nullptr_t`（C 类）与 `byte`（C++17）保持不提供，不在 1.1.1 const-volatile-mutable 范围。
