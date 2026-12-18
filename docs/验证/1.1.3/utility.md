# 1.1.3 utility：pair/get 特殊成员 / delete-default / 访问控制审计

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.3 第一轮（特殊成员-delete-default-访问控制） |
| 模块 | utility（公开头 `include/cxx14/utility/utility.hpp`、`index_sequence.hpp`；`pair` 实体在容器支撑层 `include/cxx14/detail/container/pair.hpp`，公开入口为 utility） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-113-worktrees/utility` / `ver113/utility`（基于 1.1.2 `53e99d18`） |
| 对照参考 | vendored GCC 6.4 libstdc++：`<utility>`、`bits/stl_pair.h`（`pair` 特殊成员 / `get` / `piecewise_construct_t` / `integer_sequence`） |
| 审计维度 | `pair` 特殊成员（默认/拷贝/移动/赋值/析构）、条件删除与 SFINAE 约束、triviality/POD/布局、`get`/`tuple_size`/`tuple_element`、`piecewise_construct_t`/`integer_sequence` 特殊成员、访问控制（成员/typedef/派生/自由函数） |
| 结论 | **P0 = 0**：delete 语义（不可拷贝/const 元素/引用元素）与访问控制与 GCC 6.4 逐项一致；`pair` 的 27 项 trait 偏离均为**已登记 B/K 载体**（条件拷贝构造、tag 移动、默认构造约束）或 **1.1.1 已登记 noexcept/constexpr 属性**；P1 = 4 类（登记不改）；P2 = 1（测试缺口→本轮补） |
| 测试 | 新增 `tests/unit/utility/special_members_test.cpp`（6 TEST，纯 C++98，GLOB 自动注册） |
| 源码改动 | **无**（`include/cxx14/utility/**` 与 pair 支撑层均无需改；P0=0） |
| 结果 | utility 单元 10/10 PASS（新增 TU 6/6）；全量 ctest **288/288 PASS**；utility 负向 12/12 PASS；测试纯净度 8/8；契约对账 5/5；test includes / license / layer guard 全绿 |

## 1. 审计口径

- **P 级定义（本轮）**
  - **P0**：C++14 合法特殊成员用法在 cxx14 不可用/可观察到错误（delete 失效、move-only 变成可拷贝、const 元素被赋值、访问控制偏离）；trait 与声明矛盾。
  - **P1**：C++98 不可精确表达的特殊成员属性/载体近似（条件 `= default`、条件 noexcept、constexpr、tag 移动载体、默认构造约束），已登记且可降级使用。
  - **P2**：文档化边界、测试/契约缺口。
  - **A / B / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记 C++98 载体边界；N/A = C++14 公开面无此属性。
- **对照方式（三轨）**
  1. **trait 对拍**：6 组 `pair` 实例化 × 21 个特殊成员/triviality/noexcept/布局 trait = **126 项**，另 piecewise / integer_sequence 12 项，与 `std::`（vendored GCC 6.4）比较；
  2. **访问控制对拍**：7 项 ACC/REJ（成员可写、typedef、派生、常量对象、tuple 接口、get、const 元素赋值拒绝）；
  3. **C++98 目标档运行期压测**：拷贝/赋值/链式/自赋值/引用元素写穿/const 元素拷贝/成员与自由 swap/tag 移动/派生访问。
- **探针位置**（桌面 tmp、不入库）：
  - `/tmp/util113/traits.cpp`：pair 6 组 × 21 trait + piecewise/sequence 对拍（27 项偏离，全部归类）；
  - `/tmp/util113/tr98.cpp`：cxx14 目标档 trait 值（C++98）；
  - 访问控制 ACC/REJ 7 项对拍（`/tmp/util113/s.cpp`、`c.cpp` 逐条）。

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 条件删除语义（不可拷贝元素 → pair 不可拷贝/不可赋值；const 元素不可赋值；引用元素可拷贝/可赋值）与 std 一致；访问控制（`first`/`second` 公开、可派生、`get`/`swap`/tuple 接口公开）一致；`pair` 特殊成员结构一致。无 delete 失效、无 move-only 反转、无访问控制偏离 |
| P1 | 4 类 | ① `pair` 平凡性（9 项）：C++14 `pair(const pair&) = default` 平凡，cxx14 因条件拷贝构造（BUG-UTILITY-007 载体）非平凡；② `pair` noexcept（11 项）：C++98 无法表达条件异常规范；③ `pair` constexpr/literal（3 项）：1.1.1 已登记；④ `pair` 默认构造约束（2 项，K1）+ move-only 元素移动（2 项，B #9/#13）；另 `integer_sequence::size` 函数→数据成员（K5） |
| P2 | 1 | 特殊成员/delete-default/访问控制专项测试缺口 → **本轮补** `special_members_test.cpp`（6 TEST）；契约 K1 可补「引用元素」表现（写范围外） |
| N/A | 1 | `pair` 无条件删除的特殊成员；C++14 `pair` 无 `final`/虚函数（布局匹配） |

## 3. 特殊成员 / delete / default 审计矩阵

### 3.1 `pair` 特殊成员 trait 对拍（C++14，std GCC 6.4 vs cxx14；6 组 × 21 项 = 126 项）

| 实例化 | 拷贝构造 | 拷贝赋值 | 默认构造 | 移动构造/赋值 | 关键偏离归类 |
|---|---|---|---|---|---|
| `pair<int,int>` | 可（A 结构） | 可（A） | 可（A） | 可（拷贝回退）；`is_move_constructible=1` 同 std | 平凡性 2 项（trivially_copy/move_constructible）、nothrow 3 项、literal 1 项 → P1/B |
| `pair<const int,int>` | 可（A） | **不可**（A，同 std） | 可（A） | 可（拷贝回退） | 平凡性 3 项（含 trivially_copyable）、nothrow 2 项、literal 1 项 → P1/B |
| `pair<int&,int>` | 可（A） | 可（A，写穿 referent） | **trait cxx=1 / std=0**（K1 变体） | 可（拷贝回退） | 默认构造约束 1 项（K1）、平凡性 2 项、nothrow 3 项、literal 1 项 |
| `pair<NoDef,int>` | 可（A 结构） | 可（A） | **trait cxx=1 / std=0（K1 已登记）** | 可（拷贝回退） | K1 1 项、平凡性 2 项、nothrow 3 项 |
| `pair<NonCopy,int>` | **不可**（A，同 std） | **不可**（A，同 std） | 可（A） | 不可（A） | **无偏离**（delete 语义一致） |
| `pair<MoveOnly,int>` | **不可**（A，同 std） | **不可**（A，同 std） | 可（A） | **trait cxx=0 / std=1**（tag 载体 B） | 移动构造/赋值 2 项（B #9/#13） |

**归类汇总（27 项偏离；126+12 项中其余全同）**：

| 类别 | 项数 | 说明 | 结论 |
|---|---|---|---|
| 条件删除（`= delete` 语义） | 0 偏离 | 非拷贝/const/引用元素组合的 copy ctor/assign 可用性与 std 全同 | A |
| 平凡性（`is_trivially_copy_constructible` / `is_trivially_move_constructible` / `is_trivially_copyable`） | 9 | C++14 `pair(const pair&)=default`/`pair(pair&&)=default` 平凡；cxx14 拷贝构造用「条件形参」SFINAE（`pair.hpp:562`），用户提供 → 非平凡。该形参是让 `pair<NonCopy,int>` 拷贝不可用的唯一 C++98 手段（C++98 不能条件 `=default`） | B（契约 #4 B；不可修） |
| noexcept（copy/move ctor、move assign） | 11 | C++14 对平凡元素的 pair 特殊成员隐式 `noexcept(true)`；cxx14 无异常规范。C++98 无法表达「元素 nothrow 时 nothrow」的条件规范（无条件 `throw()` 会在元素抛出时 terminate，错误） | P1（1.1.1 noexcept 族延续） |
| constexpr / literal | 3 | C++14 `constexpr pair(...)`；cxx14 non-constexpr（C++98 不可表达） | P1（1.1.1 constexpr 族延续） |
| 默认构造约束 | 2 | `pair<int&,int>`（引用元素）与 `pair<NoDef,int>`（K1）`is_default_constructible` cxx=1 / std=0；cxx14 `pair()` 无 C++98 条件约束（`pair.hpp:516`） | B（K1 已登记；引用元素为同族表现，建议契约补注） |
| move-only 元素移动 | 2 | C++14 `pair(pair&&)`/`operator=(pair&&)`；cxx14 以显式 `tag<pair>` 载体承接（`pair.hpp:577`、`:650`），`is_move_constructible` trait 看不到 tag 入口 → 0 | B（契约 #9/#13；运行期 tag 移动已测） |

> `pair` 特殊成员结构（默认/拷贝/赋值/析构/转换构造）与 std 一致；`get`/`tuple_size`/`tuple_element` 为自由函数/特化，无特殊成员可比。

### 3.2 delete / default 边界（`pair` 条件特殊成员）

| # | 用法 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | `pair<NonCopy,int>` 拷贝构造 | 不可（删除） | 不可（tid=0，SFINAE 形参 `pair&`） | A | `PairCopyConstraintBoundary`；trait 对拍 |
| 2 | `pair<NonCopy,int>` 拷贝赋值 | 不可（删除） | 不可（tid=0） | A | 同上 |
| 3 | `pair<const int,int>` 拷贝构造 | 可 | 可 | A | `PairCopyAndAssignment` |
| 4 | `pair<const int,int>` 拷贝赋值 | 不可（const 元素） | 不可（tid=0） | A | `PairCopyConstraintBoundary`；REJ 对拍 |
| 5 | `pair<int&,int>` 拷贝构造/赋值 | 可；赋值写穿 referent | 一致 | A | `PairCopyAndAssignment`（y 被改为 x 值） |
| 6 | `pair<NoDef,int>` 默认构造 | 不可（约束） | trait=1（`pair()` 无约束）；实际实例化报错 | B（K1） | trait 对拍；契约 #2 K1 |
| 7 | `pair<int&,int>` 默认构造 | 不可（引用未初始化约束） | trait=1（同 K1 族） | B（K1 族） | trait 对拍 |
| 8 | `pair<MoveOnly,int>` 移动构造/赋值 | 可用（`pair(pair&&)`） | 仅 tag 载体（`pair(tag<pair>)` / `operator=(tag<pair>)`）；trait `is_move_*=0` | B（#9/#13） | `PairTagCarrierMoveSpecialMembers`；trait 对拍 |
| 9 | `pair` 默认构造值初始化 | `pair<int,int> p;` → first/second = 0 | 一致 | A | `PairCopyAndAssignment` |
| 10 | `pair` 平凡析构 / 标准布局 / 非多态 | true / true / false | 一致 | A | `PairCopyConstraintBoundary` |

### 3.3 `piecewise_construct_t` / 序列类型特殊成员（12 项对拍全同）

| # | 类型/项 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 11 | `piecewise_construct_t` 空/平凡拷贝/可默认构造 | 空、trivially copyable、可构造 | 一致（explicit `{}` 构造，`utility.hpp:60`） | A | `PiecewiseAndSequenceSpecialMembers`；trait 对拍 |
| 12 | `piecewise_construct_t` 无 int 隐式转换 | `is_convertible<int,...>=0` | 一致（explicit） | A | 同上 |
| 13 | `piecewise_construct` 对象 | const 对象，内部链接，可按值拷贝 | 一致 | A | 同上 |
| 14 | `integer_sequence` | 空、平凡、可默认/拷贝/赋值；`value_type` | 一致（`index_sequence.hpp:140`） | A | 同上 |
| 15 | `make_index_sequence` / `make_integer_sequence` | 空、平凡 | 一致 | A | 同上 |
| 16 | `integer_sequence::size` | `size()` 静态函数 | `size` 静态数据成员（K5 已登记） | B（K5） | 同上 |

## 4. 访问控制矩阵（7/7 ACC/REJ 与 GCC 6.4 一致）

| # | 项目 | C++14 访问级 | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | `pair::first` / `pair::second` | public 可读写 | public（`pair.hpp:110-111`） | A | `PairAccessControl`；write 对拍 ACC |
| 2 | `pair::first_type` / `second_type` | public | public | A | 同上 |
| 3 | 从 `pair` 派生并访问继承成员 | 允许 | 允许（`derived_pair`） | A | 同上；派生 ACC 对拍 |
| 4 | `piecewise_construct_t` / `piecewise_construct` | public | public | A | `PiecewiseAndSequenceSpecialMembers`；ACC 对拍 |
| 5 | `tuple_size` / `tuple_element` 特化成员 | public | public | A | `TupleInterfaceAndGetPublicAccess`；ACC 对拍 |
| 6 | `get` / `swap` 自由函数 | public | public | A | 同上；ACC 对拍 |
| 7 | `pair<const int,int>` 赋值 | 编译失败（不可赋值） | 编译失败（REJ） | A | REJ 对拍 |

> utility 公开面**无** private/protected 成员泄漏：`pair` 数据成员、`piecewise_construct`、`tuple_size/tuple_element` 成员、`get`/`swap` 均公开，与 std 一致；内部辅助设施均在 `cxx14::detail`（`__pair_get`、`__pair_rvalue_get_*`、`__pair_*` 探测）。

## 5. P0 判定依据

- **delete 语义**：不可拷贝元素、const 元素、引用元素三类组合的 copy ctor / copy assign 可用性与 std 完全一致（trait + 编译 ACC/REJ 双向）；无 delete 失效。
- **访问控制**：pair 成员/typedef、派生访问、piecewise/序列类型、tuple 接口、`get`/`swap` 全部与 std 同访问级；无内部成员泄漏。
- **特殊成员结构**：pair 默认/拷贝/赋值/析构/转换构造齐全；`piecewise_construct_t`、`integer_sequence` 等空/平凡类型与 std 一致；默认构造、拷贝/赋值运行期行为（值初始化、返回引用、链式、自赋值、引用元素写穿）正确。
- **偏离归类**：全部 27 项 trait 偏离为已登记 B/K（条件拷贝构造 → 平凡性、tag 移动、K1 默认构造约束）或 1.1.1 已登记 P1 属性（noexcept/constexpr）；无 C++14 合法的**特殊成员/访问**用法完全不可用（move-only 移动有 tag 载体、默认构造约束属既有 K1）。
- **结论：P0 = 0，无需修改 `include/cxx14/utility/**`（pair 支撑层亦不改）。**

## 6. P1 登记（本轮未改）

| # | 差异 | C++14 | cxx14 | 结论/原因 | 证据 |
|---|---|---|---|---|---|
| P1-1 | `pair` 平凡性（copy/move ctor、trivially_copyable） | 平凡元素 pair 为 trivially copyable | 非平凡（条件拷贝构造用户提供） | 契约 #4 B：条件形参是 C++98 表达「元素不可拷贝 → pair 不可拷贝」的唯一手段（BUG-UTILITY-007）；C++98 无条件 `=default` | trait 对拍 9 项；`PairCopyConstraintBoundary` |
| P1-2 | `pair` 特殊成员 noexcept | 平凡元素时隐式 nothrow | 无异常规范 | 1.1.1 noexcept 族；C++98 无条件 `throw()` 会在元素抛出时 terminate，不能等价替代条件 noexcept | trait 对拍 11 项 |
| P1-3 | `pair` constexpr / literal | `constexpr pair(...)` | non-constexpr | 1.1.1 constexpr 族；C++98 不可表达 | trait 对拍 3 项 |
| P1-4 | `pair` 默认构造约束（K1） | 元素不可默认构造/引用元素 → `is_default_constructible=0` | trait=1；实际实例化硬错 | 契约 #2 K1 已登记（`pair<NoDef,int>`）；`pair<int&,int>` 为同族表现；C++98 不能 SFINAE 默认构造 | trait 对拍 2 项；契约 #2 |
| P1-5 | move-only 元素 `pair` 移动 | `pair(pair&&)`/`operator=(pair&&)` → `is_move_*=1` | 显式 `tag<pair>` 载体；`is_move_*=0` | 契约 #9/#13 B；运行期 `pair(tag)`/`operator=(tag)` 可用（已测） | `PairTagCarrierMoveSpecialMembers` |
| P1-6 | `integer_sequence::size` | `static constexpr size_t size()` | `static const size_t size` 数据成员 | 契约 K5 B | `PiecewiseAndSequenceSpecialMembers` |

## 7. P2（本轮处置）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | pair/get 特殊成员、delete/default、访问控制专项测试缺口（既有测试覆盖行为，未系统锁定拷贝/赋值矩阵、约束边界、访问级、piecewise/序列特殊成员） | **本轮修复**：新增 `tests/unit/utility/special_members_test.cpp`（6 TEST） |
| P2-2 | 契约 K1 仅列 `pair<NoDef,int>`，未列引用元素 `pair<int&,int>` 同族表现 | 写范围外（`docs/test-contract/`），记录于 §3/§6 供后续契约修订 |

## 8. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/utility/special_members_test.cpp` | 新增 | 特殊成员/delete-default/访问控制专项测试（6 TEST，纯 C++98，GLOB 自动注册） |
| `docs/验证/1.1.3/utility.md` | 新增 | 本报告 |

`include/cxx14/utility/**`、`include/cxx14/detail/container/pair.hpp` **无源码改动**：P0 = 0。

## 9. 测试与门禁结果

| 项 | 命令 | 结果 |
|---|---|---|
| utility 单元 | `ctest -R unit_utility`（构建 `-j3`、测试串行） | **10/10 PASS**（新增 TU 6/6） |
| 全量单元+集成+回归+std14 | `ctest` | **288/288 PASS** |
| utility 负向 | `python3 tools/run_negative_tests.py --repo . --module utility` | 12/12 PASS |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module utility --gate` | 8 项 FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module utility` | 5 项 FAIL 0 |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（0 细粒度/detail） |
| license | `python3 tools/check_license_headers.py --repo .` | total=803 bad=0 |
| include 层叠 | `python3 tools/layer_guard.py --repo . --gate` | PASS（违规 0） |

构建目录：`/home/wpx/桌面/tmp/utility-113-build`（`cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`，构建 `-j3`，串行 ctest）。

## 10. 复现（关键探针）

```sh
# 1) pair 特殊成员 / 平凡性 / noexcept / 布局对拍（C++14，std GCC6.4 vs cxx14）
G64="-nostdinc++ -I third_party/gcc-6.4/include/c++/6 \
     -I third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6"
g++ -std=c++14 $G64 -I include /tmp/util113/traits.cpp -o /tmp/tr && /tmp/tr
# -> 27 项偏离：平凡性 9 / noexcept 11 / literal 3 / 默认构造约束 2 / move-only 移动 2；
#    pair<NonCopy,int> 拷贝构造/赋值、const 元素赋值等 delete 语义 0 偏离

# 2) cxx14 目标档 trait 值（C++98）
g++ -std=c++98 -I include /tmp/util113/tr98.cpp -o /tmp/tr98 && /tmp/tr98

# 3) 访问控制 ACC/REJ 对拍（7 项，全同）：
#    pair.first/second 可写、typedef、派生、piecewise、tuple 接口、get、const 元素赋值 REJ
```
