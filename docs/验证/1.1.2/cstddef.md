# cstddef 模块 1.1.2 第一轮属性验证（ref 限定 / 类型引用 / 左右值边界）

| 项 | 内容 |
|---|---|
| 版本 | **1.1.2 第一轮**（属性族：ref 限定 `&`/`&&`、左值/右值调用边界） |
| 模块 | cstddef（顶层公开头 `include/cxx14/cstddef.hpp`；实现 `include/cxx14/detail/platform/compiler/stddef.hpp`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-112-worktrees/cstddef` / `ver112/cstddef`（基于 1.1.1 `b232d8dd` 新建独立 worktree） |
| 参考 | C++14 [cstddef.syn]；vendored GCC 6.4 `third_party/gcc-6.4/include/c++/6/cstddef`；本机 `-std=c++14` std 对照 |
| 审计维度 | 公开类型（`size_t`/`ptrdiff_t`/`max_align_t`）的引用绑定/左右值边界、`offsetof` 宏结果的 prvalue 绑定、ref-qualified 实体存在性、`nullptr_t` C 类边界 |
| 结论 | **P0 = 0**（cstddef 公开面只有类型别名 + POD 类型 + 宏，**无函数/成员函数/引用返回值** → 无 ref-qualified 实体可校验；全部可表达的左右值/引用绑定与 std/C++14 三档逐行一致）；P1/B = 2 项（C++98 无右值引用 → C++14 档 `&&` 绑定不可表达；`nullptr_t` C 类政策）；P2 = 1 项（ref 专项测试缺口→本轮补 9 TEST） |
| 测试 | 新增 `tests/unit/cxx14/cstddef_ref_test.cpp`（9 TEST，纯 C++98、黑盒、GLOB 自动注册） |
| 源码改动 | **无**（无 P0；`&&` 语言级不可表达与 `nullptr_t` C 类均有既有文档化边界，不做伪修复） |
| 结果 | cstddef 相关测试 **3/3 PASS**（含新增 ref_test）；全量 ctest **268/268 PASS**；属性探针 **14/14 PASS**；负向 cxx14 组 6/6 PASS；测试纯净度 R1–R8 PASS；契约对账 5/5 PASS；include 粒度 PASS；license bad=0 |

## 1. 审计口径

- **P0**：C++14 合法且可用 C++98 表达的 ref/引用行为在 cxx14 不可用/语义错误（引用返回值丢失、左右值绑定错误、ref 限定被忽略）。
- **P1 / B**：C++98 无 ref-qualifier / 右值引用；C++14 的 `&&` 绑定不可精确表达 → 按《接口属性审查范围》§4 登记 B。
- **P2**：测试/契约/文档缺口。
- **C 类**：C++98 不可诚实模拟、按政策不提供（本模块 `nullptr_t`，既有登记）。

**cstddef 的 ref 实体全景**（C++14 公开面）：

| 实体 | C++14 属性 | cxx14 现状 | 判定 |
|---|---|---|---|
| `size_t` / `ptrdiff_t` | 类型别名（无引用语义） | `using ::std::size_t` / `::std::ptrdiff_t`（与宿主同型） | A |
| `max_align_t` | C++11 POD 最大对齐类型 | `detail::max_align_t`（POD 结构，公开头 using 转发） | A（对齐口径 B 已登记） |
| `offsetof` | C 宏，结果为 `size_t` prvalue | 转发宿主 `<cstddef>` 宏 | A |
| `nullptr_t` | C++11 类型（C++14 `<cstddef>` 提供） | **C 类不提供**（C++98 无 `nullptr` 关键字，虚假模拟被禁止） | C（既有政策） |
| 函数/成员函数/引用返回值/ref-qualified 成员 | cstddef 无此类实体 | 无 | N/A |

C++98 对照策略：`&`/`&&` 不可表达 → 登记 B（§4）；其余类型引用/左右值绑定用三档探针对拍
（cxx14/C++98、cxx14/C++14、std/C++14）。

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现「C++14 可表达的引用/左右值行为在 cxx14 不可用/语义错误」：公开面为类型别名 + POD 类型 + 宏，无 ref-qualified 实体；类型同一性、引用绑定、值类别绑定、offsetof prvalue 绑定全部与 std 一致 |
| P1/B | 2 | ① C++98 无右值引用 → C++14 档 `size_t&&`/`ptrdiff_t&&`/`max_align_t&&`/`offsetof 结果 &&` 绑定不可表达（C++14 语言档 A，语言级 B）；② `nullptr_t` C 类不提供（C++11 类型，既有政策；C++14 `<cstddef>` 有 `std::nullptr_t`） |
| P2 | 1 | ref/类型引用/左右值专项测试缺口 → 本轮补 `cstddef_ref_test.cpp`（9 TEST） |
| B 边界（保持） | 2 组 | `max_align_t` 的 sizeof/对齐口径（对齐 >= 任一标量，GNU/Clang/MSVC 差异，既有 B13 登记）；`nullptr_t` C 类 |

## 3. 类型与引用绑定矩阵（P0 专项）

> 探针：`/home/wpx/桌面/tmp/cxx14-112-probes/cstddef/cases/ref_matrix.cpp`，三档编译运行，
> cxx14/C++98 与 std/C++14 **逐行 diff 一致**，cxx14 C++98/C++14 两档逐行一致。
> `RefTest` 列 = 新增 `tests/unit/cxx14/cstddef_ref_test.cpp` 用例。

| # | 场景 | C++14 | cxx14 现状 | 判定 | 证据 |
|---|---|---|---|---|---|
| 1 | `size_t`/`ptrdiff_t` 与宿主类型同一（using 转发，不是平行类型） | 同 `::std::size_t`/`::std::ptrdiff_t` | 一致（`same_type`/`sizeof` 断言） | A | `RefTest.SizeAndDifferenceTypesAreHostTypes`；矩阵 |
| 2 | `size_t` 左值/const 左值引用绑定、与宿主对象互绑（类型同一） | 引用语义 | 一致（地址 == 原对象） | A | `RefTest.SizeTypesReferenceBinding` |
| 3 | `size_t&` / `const size_t&` / 按值形参对左值、const 左值、右值实参的绑定 | 标准引用绑定规则 | 一致（右值可绑 const&/按值；不能绑非 const&） | A | `RefTest.SizeTypesValueCategoryArguments`；探针 `neg_nonconst_ref_to_rvalue`（三档均拒绝） |
| 4 | 函数返回 `size_t&`（引用返回值）指向实参本身、可赋值穿透 | 引用返回语义 | 一致 | A | 同上（`size_ref_identity`） |
| 5 | `ptrdiff_t` 负值/引用绑定/值类别 | 一致 | 一致 | A | `RefTest.PtrdiffReferenceAndValueCategories` |
| 6 | `max_align_t` 左值/const 引用绑定、函数返回引用身份 | 引用语义 | 一致 | A | `RefTest.MaxAlignReferenceBinding` |
| 7 | `max_align_t` 对象/数组/指针/聚合形态（`max_align_t()`、`{}`、数组元素引用、指针算术） | C++11 POD 类型 | 一致（全 public 标量成员的聚合） | A | `RefTest.MaxAlignAggregateAndPointerForms` |
| 8 | `offsetof` 结果（`size_t` prvalue）：绑 const 引用、参与算术、对含 `max_align_t` 的结构可用 | 一致 | 一致 | A | `RefTest.OffsetofResultValueCategories` |
| 9 | cv 引用绑定：`size_t&`/`const&`/`volatile&`/`const volatile&` | 标准 cv 规则 | 一致 | A | `RefTest.CvReferenceBinding` |
| 10 | 引用类型大小 == 被引用类型大小（C++98 无引用折叠，语义同 C++14） | 一致 | 一致 | A | `RefTest.ReferenceSizeProperties` |
| 11 | C++14 档：`size_t&&`/`const size_t&&`/`ptrdiff_t&&`/`max_align_t&&`/`offsetof 结果 &&` 绑定 | 合法 | C++14 档合法；C++98 档语法不可表达 | A（C++14 档）/B（C++98 语言级） | 探针 `pos_c14_rvalue_refs`（c98 FAIL / c14、std PASS） |

## 4. 否定形态与 C 类边界

| # | 场景 | std/C++14 | cxx14/C++98 | cxx14/C++14 档 | 判定 | 证据 |
|---|---|---|---|---|---|---|
| 12 | 右值绑定**非 const 左值引用**（`size_t& r = size_t(5)`、`max_align_t& = max_align_t()`） | 拒绝 | 拒绝 | 拒绝 | A（否定） | `neg_nonconst_ref_to_rvalue`（三档 FAIL） |
| 13 | `cxx14::nullptr_t` | C++14 有 `std::nullptr_t`（C++11） | **C 类不提供** | **C 类不提供** | C（既有政策） | `neg_nullptr_t_absent`（std PASS / cxx14 两档 FAIL） |
| 14 | `max_align_t` 的 sizeof/对齐 | 实现定义（本机 std：sizeof 32、对齐 16） | sizeof 48、对齐 16（`__attribute__((aligned))`） | 同 C++98 | A（对齐 >= std；sizeof 差异为 B 类实现量，非 ref 缺陷） | 矩阵 §1；既有 `cstddef_const_test.cpp` 对齐断言 |

## 5. P1/B 登记（本轮不改源码）

| # | 差异 | C++14 | cxx14 目标档（C++98） | 处置 | 证据 |
|---|---|---|---|---|---|
| P1-1 | 右值引用绑定 | `size_t&&`、`ptrdiff_t&&`、`max_align_t&&`、`offsetof 结果 &&` 合法（C++14 档 std/cxx14 均接受） | C++98 无右值引用语法，不可书写；公开面无 `&&` 成员/引用返回，故不存在「C++14 合法调用被库拒绝」的实体 | 登记 **B**（《接口属性审查范围》§4）；C++14 语言档探针为 A | `pos_c14_rvalue_refs`（c98 FAIL / c14、std PASS）；矩阵 §3 #11 |
| P1-2 | `nullptr_t` | C++14 `<cstddef>` 提供 `std::nullptr_t` | C 类不提供（C++98 无 `nullptr` 关键字；本库政策不做语言标准版本分支，虚假 nullptr_t 被禁止） | **C**（既有政策登记，非 ref 缺陷） | `neg_nullptr_t_absent`（std PASS / cxx14 FAIL）；`include/cxx14/cstddef.hpp` 头注释；契约 cxx14:19 |
| B-1 | `max_align_t` 的 sizeof/对齐口径 | 实现定义（POD，对齐 >= 任何受支持标量） | 对齐用无参 `__attribute__((aligned))`（x86_64 = 16，与 std 相同）；sizeof 48 vs std 32 | 既有 **B13** 登记（对齐不更小；过对齐对 POD 载体安全）；**非 ref 族**，本轮复核不变 | `cstddef_const_test.cpp`；矩阵 §1 |

## 6. P2（本轮处置）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | ref/类型引用/左右值专项测试缺口：1.1.1 的 cstddef 测试覆盖类型属性/const 限定/对齐，未系统覆盖引用绑定（&/const&/volatile&）、左右值实参、引用返回值身份、offsetof prvalue 绑定、聚合/数组/指针形态 | **本轮修复**：新增 `tests/unit/cxx14/cstddef_ref_test.cpp`（9 TEST） |
| P2-2 | 契约 `docs/test-contract/cxx14.md` #19 已含 `nullptr_t` C 类说明与 max_align_t B 边界 | 无需变更（本轮无接口变化） |

## 7. P0 判定依据

- cstddef 公开面**没有函数/成员函数/引用返回值** → C++14 的 ref-qualified 成员检查面为 **N/A**（不存在「ref 限定被忽略」的实体）。
- 可表达的检查面为**类型的引用绑定与值类别**：
  1. 类型同一性（using 转发，非平行类型）——A（§3 #1–#2）；
  2. 左值/const 左值/右值实参绑定、非 const 引用只能绑左值——A（§3 #3、§4 #12）；
  3. 引用返回值身份（helpers 返回 `size_t&`/`max_align_t&`）——A（§3 #4、#6）；
  4. `offsetof` 宏结果 prvalue 的 const 引用绑定/算术——A（§3 #8）；
  5. cv 引用绑定与引用大小属性——A（§3 #9–#10）；
  6. C++14 档 `&&` 绑定——C++98 语言不可表达 → B（§5-P1-1）。
- `nullptr_t` 为既有 C 类政策（C++11 类型、C++98 无 nullptr 关键字），非 ref 缺陷；`max_align_t` 的 sizeof/对齐为既有 B13 实现量口径，非 ref 缺陷。
- **结论：P0 = 0；无需修改 `include/cxx14/cstddef.hpp`（及 detail 平台头）。**

## 8. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/cxx14/cstddef_ref_test.cpp` | 新增 | ref/类型引用/左右值边界专项测试（9 TEST，纯 C++98，GLOB 自动注册，无 CMake 改动） |
| `docs/验证/1.1.2/cstddef.md` | 新增 | 本报告 |

`include/cxx14/cstddef.hpp` / `include/cxx14/detail/platform/compiler/stddef.hpp` **无源码改动**（ref 族 P0 = 0）。

## 9. 验证记录（串行执行）

构建与测试（`/home/wpx/桌面/tmp/cxx14-112-build-cstddef`，g++ 15.2.0，Release，`-j4`）：

```text
cmake -S cxx14-112-worktrees/cstddef -B cxx14-112-build-cstddef -DCMAKE_BUILD_TYPE=Release  # OK
cmake --build cxx14-112-build-cstddef -j4                                                  # OK
ctest -j4 -R cstddef --output-on-failure                                                   # 3/3 PASS（含 cstddef_ref_test）
ctest -j4                                                                                  # 268/268 PASS
```

门禁（worktree 根，只读检查）：

| 门禁 | 结果 |
|---|---|
| `python3 tools/test_purity.py --repo . --gate` | **PASS**（R1–R8 违规 0；新增 TU 仅公开头、无平台/标准分支、无恒真断言） |
| `python3 tools/check_test_includes.py --repo .` | **PASS**（889 条 cxx14 include / 21 头，0 细头/detail） |
| `python3 tools/check_contract_refs.py --repo . --module cxx14` | **PASS**（契约行/标记对上；新增 TEST 带 `// CONTRACT: cxx14:19`） |
| `python3 tools/run_negative_tests.py --repo . --module cxx14 --jobs 2` | **6/6 PASS**（既有 C++17 名/initializer_list/detail 名等负向用例） |
| `python3 tools/check_license_headers.py --repo .` | **PASS**（781 文件，bad=0） |

属性探针（`/home/wpx/桌面/tmp/cxx14-112-probes/cstddef/`）：

```text
bash run_probes.sh   # SUMMARY fail=0（14/14 PASS；日志在 logs/）
```

探针要点：

- `ref_matrix.cpp` 三档编译运行，cxx14/C++98 与 std/C++14 **逐行一致**、cxx14 两档逐行一致
  （`max_align_t` 只比较 ABI 对齐而非 sizeof，sizeof 差异按 B 类实现量记录）；
- 3 个正/负向编译用例 × 3 档 = 9 项：`nullptr_t` C 类（std PASS / cxx14 FAIL）、
  右值绑非 const 引用拒绝（三档 FAIL）、C++14 档右值引用绑定（c98 FAIL / c14、std PASS）。

## 10. 复现

```bash
# 构建与测试（桌面 tmp，串行 -j4）
cd /home/wpx/桌面/tmp
cmake -S cxx14-112-worktrees/cstddef -B cxx14-112-build-cstddef -DCMAKE_BUILD_TYPE=Release
cmake --build cxx14-112-build-cstddef -j4
ctest --test-dir cxx14-112-build-cstddef -j4 -R cstddef --output-on-failure
ctest --test-dir cxx14-112-build-cstddef -j4

# 属性探针（类型/引用/左右值矩阵三档 + 负向/C++14 档编译矩阵）
cd /home/wpx/桌面/tmp/cxx14-112-probes/cstddef
bash run_probes.sh
```

## 11. 后续（写范围外）

1. `nullptr_t` C 类与 `max_align_t` 对齐 B 边界为既有政策（1.1.0 起登记），不在 1.1.2
   ref 族处置；若未来放宽 C++98 单标准政策，需独立版本决策。
2. 本版无接口签名变化，无需重生成 `docs/API分析/api-surface/`。
3. 契约 `docs/test-contract/cxx14.md` #19 已包含本模块 B/C 边界说明，无需变更。
