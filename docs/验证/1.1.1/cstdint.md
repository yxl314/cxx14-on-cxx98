# cstdint 模块 · 1.1.1 属性审计报告（const / volatile / mutable）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.1 / **const / volatile / mutable** |
| 模块 | `cstdint`（`include/cxx14/cstdint.hpp` + 平台头 `include/cxx14/detail/platform/compiler/stdint.hpp` / `stdint_limits.hpp` + 测试） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-111-worktrees/cstdint` / `ver111/cstdint`（基于 1.1.0 tag 新建独立 worktree） |
| 基线 | `11c465f3 cxx14_on_cxx98 1.1.0` |
| 参考 | C++14 [cstdint.syn]；宿主 C99 `<stdint.h>`（glibc 2.39，x86_64 LP64）；vendored GCC 6.4 `<cstdint>`/`<stdint.h>` 基准 |
| 结论 | **P0 = 0**：未发现 const/volatile 类型属性缺陷。28 个定宽整型别名与宿主 `::intN_t` **同一**（非平行类型，含 cv 形态），别名本身非 cv 限定；const/volatile/const volatile 标量对象可定义/拷贝/传参/取址；55 个 limits/常量构造宏在只包含公开头时全部可用且与类型宽度一致。P1/B 观察 2 类；P2 测试覆盖缺口 1 项（已补） |
| 验证 | 全量构建 537 目标 + `ctest -j4` **248/248 通过**（新增 `cstdint_const_test` 5 TEST + 既有 cstdint 3 TU 全过）；g++/clang++ 严格档 0 告警 |

## 1. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/cxx14/cstdint_const_test.cpp` | 新增 | 类型属性 / const 限定 / 定宽整型同一性专项测试（5 个 TEST，纯 C++98，GLOB 自动注册，无 CMake 改动） |
| `docs/验证/1.1.1/cstdint.md` | 新增 | 本报告 |

> 写范围说明：task 描述写 `tests/unit/cstdint`，本仓库实际落位为 `tests/unit/cxx14/cstdint*`（cstdint/cstddef 属「cxx14 基础头」，测试注册在 `unit/cxx14/`；既有 `cstdint_test.cpp`、`cstdint_test_{host,lib}_first.cpp` 均在此目录，1.1.1 cstddef 轮同例）。本次按实际落位新增，未搬迁测试目录。
>
> **`include/cxx14/cstdint.hpp` 与平台头零改动**：P0=0，无 cv/类型属性缺陷可修（B 边界为宿主实现定义差异，非本库可修缺陷）。

## 2. 类型属性 / const 限定矩阵（P0 专项）

探针：`/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.1-cstdint/`（`identity_dual.cpp`、`attrs_cxx98.cpp`、`macros_only.cpp`、`public_macro_leak.cpp`）。

| # | 属性 | C++14 要求 | cxx14 现状 | 级别 | 证据 |
|---|---|---|---|---|---|
| 2.1 | 28 个别名与宿主 typedef 同一 | 定宽整型须为宿主整数类型（非平行类型，与 `<stdint.h>`/`std::` 类型可互换） | 全部 `typedef ::intN_t` 转发（`stdint.hpp:85-134`）；C++98 `is_same<cxx14::T, ::T>` 28/28 真；C++14 双头 `is_same<cxx14::T, std::T>` 28/28 真 | — | `attrs_cxx98.cpp`（28 断言）、`identity_dual.cpp`（28 断言）编译 PASS |
| 2.2 | cv 形态同一性 | `const/volatile/const volatile` 不引入新类型 | `same_type<const cxx14::int64_t, const ::int64_t>` 等全真；`remove_cv` 还原别名本身 | — | 新测试 `AllAliasesAreHostTypesWithCvIdentity`（含 5 组 cv 形态 + remove_cv） |
| 2.3 | 别名非 cv 限定 | `<cstdint>` 的 typedef 不得是 const/volatile 类型（否则 `const int8_t` 语义错误） | 28 个别名 `is_const`/`is_volatile` 全假（源码为普通 typedef，无 cv 修饰） | — | 新测试（6 组 `EXPECT_FALSE`）；`attrs_cxx98.cpp`（`!is_const/!is_volatile` 28 断言） |
| 2.4 | 类别/符号属性 | 定宽别名是整型；`int*` 有符号、`uint*` 无符号 | `is_integral` 全真；`is_signed/is_unsigned` 与名字一致（含 `intptr_t`/`intmax_t`） | — | 新测试 `IntegralCategorySignAndWidthAttributes` |
| 2.5 | 宽度属性 | exact 宽度精确；least/fast ≥N 位；`intptr_t` 指针宽度；`intmax_t` 最大宽度 | `sizeof` exact = 1/2/4/8；least/fast ≥ N/8；`sizeof(intptr_t)==sizeof(void*)`；`sizeof(intmax_t) ≥` 其他族 | — | 新测试（20 项尺寸断言）；探针 `macros_only.cpp` 输出 `sizeof(int64_t)=8 sizeof(uintmax_t)=8` |
| 2.6 | const/volatile 对象可用性 | const/volatile 标量对象可定义、拷贝、传参、比较、取址 | 全部可用；取址类型携带对象的 cv 限定；`const int64_t*`/`volatile uint32_t*`/`const volatile intptr_t*` 编译通过 | — | 新测试 `ConstAndVolatileObjectsAreUsable`（12 项） |
| 2.7 | limits 宏与类型一致 | MIN/MAX 宏值与该类型宽度一致；`SIZE_MAX == (size_t)-1` 等 | `INT64_MAX == (int64_t)(((uint64_t)-1)>>1)`、`UINT*_MAX == (uint*)-1`、`INTPTR/UINTPTR/INTMAX/UINTMAX` 同型关系全真；least/fast 宏覆盖 N 位范围 | — | 新测试 `LimitsMacrosMatchWidthsAndConstantTypes`（28 项） |
| 2.8 | 公开头自足（28 类型 + 55 宏） | 只 include `<cxx14/cstdint.hpp>` 即可用全部类型与宏 | 28 类型 + 55 宏全部可用（`INT*/UINT*` exact/least/fast、INTPTR/INTMAX/PTRDIFF/SIZE、10 个常量构造宏） | — | `macros_only.cpp`：只含公开头，严格档 `-pedantic-errors -Wall -Wextra -Werror` 编译+运行 PASS |
| 2.9 | 跨模块同一性（cstddef） | `size_t/ptrdiff_t` 与宿主同一，`SIZE_MAX/PTRDIFF_*` 与之一致 | `same_type<cxx14::size_t, ::size_t>`、`SIZE_MAX==(size_t)-1`、`(size_t)PTRDIFF_MAX==((size_t)-1)>>1` 全真 | — | 新测试 `CrossModuleSizeTypesMatchCstddef` |
| 2.10 | `mutable` / 成员函数 cv | cstdint 只有类型别名与宏，无类/成员函数 | N/A：头内无 mutable 数据成员、无可 cv 限定的成员函数（`cstdint.hpp` 100 行 = include + 28 using；平台头 = typedef + 宏） | — | 源码审查 |
| 2.11 | C 类不提供项 | `WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` 属 C++14 [cstdint.syn] 宏面 | 本库按「非定宽整型域」登记为 C 类；Linux/glibc 下经宿主 `<stdint.h>` 传递可用（`public_macro_leak` 实测 defined），但**不承诺**跨平台 | P1（观察） | 见 §3.1 |

## 3. P1 / B 观察（登记，非本轮可修）

### 3.1 `WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` 的公开承诺缺口（P1 观察）

- C++14 [cstdint.syn] 的宏面包含这 4 个宏；本库 `docs/API分析/08-cstdint.md` 与头注释将其登记为 C 类（“非定宽整型域”），不承诺提供。
- 实测（`public_macro_leak.cpp`，只 include `<cxx14/cstdint.hpp>`）：glibc 2.39 下 `WCHAR_MIN`/`SIG_ATOMIC_MIN` 经宿主 `<stdint.h>`（`bits/wchar.h` 等）**传递可用**，但这是宿主行为而非本库契约；MSVC/libc++ 不一定同形。
- 判定：属**公开面承诺/完整性**问题（与 `error` 模块 `hash<error_code>` C 类同性质），非 const/volatile 属性缺陷，不判 P0；登记给汇总轮决定是否升为 A/B（补齐文档承诺或明确 C 类并负向固化）。

### 3.2 ILP32 下常量构造宏的 `-Wlong-long` 告警面（B，与宿主同形）

- `-m32` 下 `INT64_C(1)` 展开为 `1LL`，`-std=c++98 -pedantic-errors` 会在**用户代码**产生 `-Wlong-long`（本库测试目标按既有约定抑制 `-Wc++11-long-long`）。
- 这是宿主 `<stdint.h>` 宏拼写本身的行为，`cstdint` 承诺“宏展开告警面与宿主逐条同形”（B13-AUDIT-03），cxx14 不额外引入告警；判 B，不改。

## 4. 探针与证据命令

```text
# 1) C++14 双头同一性（cxx14 vs std）：28 别名同一 + cv 非限定 + 类别/宽度 + limits
$ g++ -std=c++14 -I <worktree>/include -c -o /dev/null identity_dual.cpp      -> PASS（0 error）

# 2) C++98 属性/同一性/cv/limits（严格档，g++ 与 clang++）
$ g++     -std=c++98 -pedantic-errors -Wall -Wextra -Werror -I <worktree>/include -c -o /dev/null attrs_cxx98.cpp  -> PASS
$ clang++ -std=c++98 -pedantic-errors -Wall -Wextra -Werror -I <worktree>/include -c -o /dev/null attrs_cxx98.cpp  -> PASS

# 3) 只包含公开头时 28 类型 + 55 宏全部可用（严格档）
$ g++ -std=c++98 -pedantic-errors -Wall -Wextra -Werror -I <worktree>/include macros_only.cpp -o macros_only
$ ./macros_only
8 8                                                                          -> PASS

# 4) WCHAR/SIG_ATOMIC 传递可用性观察
$ ./public_macro_leak
WCHAR_MIN defined
SIG_ATOMIC_MIN defined
```

`identity_dual.cpp` 关键断言示例：

```cpp
static_assert(std::is_same<cxx14::int64_t,  std::int64_t>::value,  "");
static_assert(std::is_same<cxx14::int_fast16_t, std::int_fast16_t>::value, "");
static_assert(!std::is_const<cxx14::int64_t>::value, "");
static_assert(!std::is_volatile<cxx14::uint64_t>::value, "");
static_assert(std::is_same<cxx14::int64_t, long>::value
              == std::is_same<std::int64_t, long>::value, "");
static_assert(std::numeric_limits<cxx14::int64_t>::max() == INT64_MAX, "");
```

## 5. 构建与测试（串行，`-j4`）

```bash
cmake -S /home/wpx/桌面/tmp/cxx14-111-worktrees/cstdint \
      -B /home/wpx/桌面/tmp/cxx14-111-build-cstdint -G Ninja -DCMAKE_BUILD_TYPE=
cmake --build /home/wpx/桌面/tmp/cxx14-111-build-cstdint -j4
# [537/537] Linking CXX executable ...
ctest --test-dir /home/wpx/桌面/tmp/cxx14-111-build-cstdint -j4
# 100% tests passed, 0 tests failed out of 248
#   cxx14_test_unit_cxx14_cstdint_const_test ... Passed   （新增 5 TEST）
#   cxx14_test_unit_cxx14_cstdint_test ......... Passed   （既有契约测试）
```

严格档自检（新测试 TU，g++/clang++ `-std=c++98 -pedantic-errors -Wall -Wextra -Werror`）：0 告警。

门禁抽查：`test_purity` / `check_test_includes` / `check_license_headers` / `check_contract_refs --module cxx14` 全 PASS。

## 6. 后续轮次交接

- 汇总轮：决定 `WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` 的 C 类承诺是否升级为 A/B 并补契约/负向用例（P1 观察，§3.1）。
- 本模块无 const/volatile/mutable 缺陷，**不进入 1.1.2–1.1.10 的修复清单**；类型同一性由“宿主 typedef 单一事实源”结构性保证（B13-AUDIT-01），新增测试作为回归防线。
