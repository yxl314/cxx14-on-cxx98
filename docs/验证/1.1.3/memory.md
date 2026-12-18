# 1.1.3 memory：allocator / pointer_traits 特殊成员、delete/default 与访问控制审计

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.3 第一轮（特殊成员-delete-default-访问控制） |
| 模块 | memory（公开头 `include/cxx14/memory/memory.hpp`、`allocator.hpp`；`detail/memory/**` 6 头；`allocator`/`new_allocator` 实体在容器支撑层） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-113-worktrees/memory` / `ver113/memory`（基于 1.1.2 `53e99d18`） |
| 对照参考 | vendored GCC 6.4 libstdc++：`bits/allocator.h`、`bits/alloc_traits.h`、`bits/ptr_traits.h`、`bits/uses_allocator.h`、`ext/new_allocator.h`、`<memory>`（`allocator_arg_t` / `pointer_safety`） |
| 审计维度 | allocator / new_allocator / allocator_traits / pointer_traits 特殊成员（默认/拷贝/移动/赋值/析构）、delete/default 边界、triviality/POD/布局、访问控制（public/protected/private 成员与访问感知探测回退） |
| 结论 | **P0 × 1（已修复）**：`pointer_safety::_M_e` 载体状态公开可写（std scoped enum 无公开数据成员，外部可绕过构造/转换改写取值域）；**P1 部分修复**：`allocator_arg_t`/`pointer_safety` 默认构造补 `throw()`，`is_nothrow_default_constructible` 对齐 std（0→1）；P1 登记 2 类（trivial/POD/literal 8 项 C++98 载体边界、`_enum` 公开嵌套类型与 1.1.1/1.1.2 已登记载体差异）；P2 = 1（测试缺口→本轮补） |
| 测试 | 新增 `tests/unit/memory/special_members_access_test.cpp`（6 TEST，纯 C++98，GLOB 自动注册） |
| 源码改动 | `detail/memory/pointer_safety.hpp`（`_M_e` 私有化 + 默认构造 `throw()`）、`detail/memory/uses_allocator.hpp`（`allocator_arg_t` 默认构造 `throw()`） |
| 结果 | memory 单元 11/11 PASS（新增 TU 6/6）；全量 ctest **288/288 PASS**；memory 负向 13/13 PASS；测试纯净度 8/8；契约对账 5/5；test includes / license / layer guard 全绿 |

## 1. 审计口径

- **P 级定义（本轮）**
  - **P0**：C++14 合法特殊成员用法在 cxx14 不可用/可观察到错误（delete 失效、move-only 反转、访问控制可观察偏离：应 private 却 public / 应 public 却不可用、trait 与声明矛盾）。
  - **P1**：C++98 不可精确表达的特殊成员属性/载体近似（条件 `= default`、条件 noexcept、constexpr、enum-class 载体），已登记且可降级使用。
  - **P2**：文档化边界、测试/契约缺口、老编译器未实测边界。
  - **A / B / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记 C++98 载体边界；N/A = C++14 公开面无此属性。
- **对照方式（三轨）**
  1. **trait 对拍**：10 组类型（allocator<int>/allocator<void>/new_allocator<int>/allocator_traits/pointer_traits<int*>/<const int*>/<Fancy>/allocator_arg_t/pointer_safety/uses_allocator）× 21 个特殊成员/triviality/noexcept/布局 trait，与 `std::`（vendored GCC 6.4）比较；
  2. **访问控制 ACC/REJ 对拍**：20+ 项（私有 `_S_allocate`/`_S_max_size`、公开 ops、`pointer_traits` 成员、`allocator` 成员、`allocator_arg_t` explicit、`pointer_safety._M_e`/`_enum`/枚举常量、`uses_allocator::value`、私有 max_size/soccc/construct/destroy 钩子回退、私有 pointer/allocator_type/difference_type、私有 `element_type`）；GCC 15 全量 + clang 17/22 重点 5 项；
  3. **C++98 目标档运行期压测**：特殊成员构造/拷贝/赋值/析构、显式默认构造、`_M_e` 私有化后的公开 API（比较/static_cast/拷贝/switch）、访问感知回退（私有 max_size/soccc/construct/destroy）。
- **探针位置**（桌面 tmp、不入库）：
  - `/tmp/mem113/traits.cpp`：10 组类型 trait 对拍（修复前 10 项偏离 → 修复后 8 项）；
  - `/tmp/mem113/acc/`：访问控制 ACC/REJ（GCC 15 20+ 项 + clang 17/22 5 项）；
  - `/tmp/mem113/pub98.cpp`、`/tmp/mem113/nothrow.cpp`、`/tmp/mem113/tr98b.cpp`：C++98 运行期与 trait 值。

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **1（已修复）** | `pointer_safety::_M_e` 公开可写：std `enum class pointer_safety` 无公开数据成员；cxx14 载体把内部状态 `_M_e` 公开，外部可 `p._M_e = ...` 绕过构造/转换直接改写取值域。修复：`_M_e` 移入 `private`（`operator _enum()` 为成员仍可读；枚举常量/`_enum` 类型/比较/`static_cast<int>`/拷贝/布局/sizeof 均不变） |
| P1（部分修复） | 1 项修复 + 2 类登记 | **已修**：`allocator_arg_t()` 与 `pointer_safety(_enum)` 默认构造补 `throw()`，`is_nothrow_default_constructible` 0→1 对齐 std（GCC 6.4 分别为 `= default` / scoped enum 默认初始化，均不抛）；**登记**：① `allocator_arg_t` / `pointer_safety` 的 `is_trivial`/`is_trivially_default_constructible`/`is_pod`/`is_literal_type` 共 8 项差异（C++98 不能 `= default`/constexpr；显式默认构造与默认成员是互斥载体）；② `pointer_safety::_enum` 公开嵌套类型 + 隐式 int/bool 转换 + 默认构造=relaxed + volatile 对象操作不可用（1.1.1/1.1.2 已登记 enum-class 载体）；另 1.1.1 登记的 noexcept/constexpr 函数族（`pointer_traits<T*>::pointer_to`/`align`/`get_pointer_safety`/`allocator_traits::max_size`）延续 |
| P2 | 2 | ① 特殊成员/访问控制专项测试缺口 → **本轮补** `special_members_access_test.cpp`（6 TEST）；② 老编译器（GCC 4.x 等访问检查不参与 SFINAE 的前端）上私有钩子探测的残余硬错误边界：本机仅 GCC 11/14/15、clang 17/22 可测，实测均与 std 一致（回退成功），未能复现老前端；登记待老编译器矩阵验证 |
| N/A | 2 | `= delete` 特殊成员：C++14 memory 公开面（allocator/allocator_traits/pointer_traits/uses_allocator/allocator_arg_t/pointer_safety）无 deleted/private 特殊成员；`allocator` 无数据成员可泄漏 |

## 3. 审计矩阵

### 3.1 allocator / new_allocator / allocator<void> 特殊成员（21 trait × 3 组，**0 偏离**）

| # | 类型 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | `allocator<int>` | 空、非平凡、非 trivially copyable、可默认/拷贝/跨类型构造、拷贝赋值、析构；默认/拷贝构造不抛 | 一致（`allocator` 构造/赋值/析构 `throw()`） | A | trait 对拍 0 偏离；`AllocatorSpecialMembers` |
| 2 | `allocator<void>` | 空、平凡、trivially copyable、可默认构造；无 allocate 成员 | 一致 | A | 同上 |
| 3 | `new_allocator<int>` | 空、非平凡、默认构造不抛；address/allocate/deallocate 公开 | 一致 | A | 同上 |

### 3.2 allocator_traits / pointer_traits / uses_allocator 特殊成员（**0 偏离**）

| # | 类型 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 4 | `allocator_traits<allocator<int>>` | 空、平凡、trivially copyable、可默认/拷贝/赋值；静态操作公开；`_S_allocate`/`_S_max_size` 私有 | 一致（`_S_*` 私有 REJ 对拍同 std） | A | `AllocatorTraitsAndPointerTraitsSpecialMembers`；trait 对拍；ACC/REJ |
| 5 | `pointer_traits<int*>` / `<const int*>` | 空、平凡、可默认/拷贝/赋值；typedef/`pointer_to`/`rebind` 公开 | 一致 | A | 同上 |
| 6 | `pointer_traits<Fancy>` 主模板 | 空、平凡；`element_type`/`difference_type`/`rebind`/`pointer_to` 公开 | 一致 | A | 同上；ACC/REJ |
| 7 | `uses_allocator<T,A>` | 空平凡 trait，可默认/拷贝/赋值；`value` 公开 | 一致 | A | `UsesAllocatorAndAllocatorArgSpecialMembers` |
| 8 | 私有 `element_type` 花式指针 | 硬错误（std 同样 REJ） | 硬错误（同 std） | A（否定形态） | ACC/REJ 对拍 |

### 3.3 `allocator_arg_t` / `pointer_safety` 特殊成员（C++98 载体边界）

| # | trait | C++14（GCC 6.4） | cxx14 1.1.2 | cxx14 1.1.3 | 等级 | 证据 |
|---|---|---|---|---|---|---|
| 9 | `allocator_arg_t` 默认构造 | `explicit allocator_arg_t() = default`（显式、平凡、不抛、literal） | 用户 `explicit {}`：非平凡、不抛=0 | **`throw()`**：不抛=1 | A（不抛）/ B（平凡性） | §4/§5；trait 对拍 |
| 10 | `allocator_arg_t` `is_trivial` / `is_trivially_default_constructible` / `is_pod` / `is_literal_type` | 1 / 1 / 1 / 1 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | B（P1） | 显式默认构造（阻断 `= {}` 复制列表初始化）在 C++98 必为用户提供 → 非平凡/非 POD/非 literal；std 显式 `=default` 仍平凡 |
| 11 | `allocator_arg_t` 空 / trivially copyable / 可拷贝 | 1 / 1 / 1 | 一致 | 一致 | A | `UsesAllocatorAndAllocatorArgSpecialMembers` |
| 12 | `allocator_arg_t` 无 int 隐式转换；`allocator_arg_t x = {};` | REJ（显式默认构造） | REJ（同 std） | REJ（同 std） | A（否定形态） | ACC/REJ 对拍 |
| 13 | `pointer_safety` 默认构造 | scoped enum 默认初始化（平凡、不抛） | 用户转换构造（默认实参）：不抛=0 | **`throw()`**：不抛=1 | A（不抛）/ B | §5；trait 对拍 |
| 14 | `pointer_safety` `is_trivial` / `is_trivially_default_constructible` / `is_pod` / `is_literal_type` | 1 / 1 / 1 / 1 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | B（P1） | struct 载体带用户构造/状态，C++98 不可为 enum；同族差异 1.1.1/1.1.2 已登记 |
| 15 | `pointer_safety` trivially copyable / 平凡拷贝构造 / 平凡析构 / 标准布局 / sizeof | 1 / 1 / 1 / — / 与 enum 同宽 | 一致（struct 单 enum 成员） | 一致（`_M_e` 私有化后不变） | A | `PointerSafetySpecialMembersAndNothrow` |
| 16 | `pointer_safety` 隐式转 int/bool、volatile 对象操作、默认构造=relaxed | scoped enum 禁止隐式转 int；volatile 对象合法 | 已知载体差异（1.1.1/1.1.2 登记） | 不变 | B（P1） | 1.1.1/1.1.2 memory 报告 |

### 3.4 delete / default 边界

| # | 项 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 17 | `= delete` / private 未定义特殊成员 | memory 公开类型无 deleted 特殊成员（allocator 可拷贝、allocator_traits/pointer_traits 空平凡、allocator_arg_t 可拷贝、pointer_safety 可拷贝） | 无（一致） | A | trait 对拍；源码对照 |
| 18 | `allocator_arg_t` 显式默认构造 | 阻断 `allocator_arg_t x = {};`、`f({})` 等复制列表初始化 | 阻断（同 std，REJ 对拍） | A | ACC/REJ 对拍 |
| 19 | move-only 反转 | 无 move-only memory 公开类型 | 一致 | A | trait 对拍 |
| 20 | 聚合性 | `allocator_arg_t` 非聚合（显式 ctor）；`pointer_safety` 非聚合 | 一致 | A | 源码对照 |

### 3.5 访问控制矩阵（GCC 15 全量 + clang 17/22 重点项）

| # | 项目 | C++14 访问级 | cxx14 1.1.2 | cxx14 1.1.3 | 等级 | 证据 |
|---|---|---|---|---|---|---|
| 1 | **`pointer_safety::_M_e`** | **无公开数据成员（scoped enum）** | **public 可写（`p._M_e = strict` ACC）** | **private（REJ，同 std 无成员）** | **P0（已修复）** | §4；ACC/REJ 前后对照 |
| 2 | `pointer_safety::_enum` 嵌套类型 | 无（scoped enum） | public（载体） | public（C++98 私有枚举会使枚举常量不可访问） | B（载体） | ACC/REJ 对拍（std REJ / cxx ACC） |
| 3 | `pointer_safety::relaxed/preferred/strict` | public 枚举常量 | public | public | A | `PointerSafetyPublicAccessSurface`；ACC 对拍 |
| 4 | `allocator_traits::_S_allocate` / `_S_max_size` | private | private（REJ 同 std） | private | A | ACC/REJ 对拍 |
| 5 | `allocator_traits` 公开 ops / typedef | public | public | public | A | `AllocatorTraitsAndPointerTraitsSpecialMembers` |
| 6 | `pointer_traits` 成员（`element_type`/`difference_type`/`rebind`/`pointer_to`） | public | public | public | A | 同上；ACC/REJ |
| 7 | `allocator` / `new_allocator` 成员（address/allocate/max_size） | public | public | public | A | ACC/REJ 对拍 |
| 8 | `uses_allocator::value` | public | public | public | A | ACC 对拍 |
| 9 | 私有 `max_size`/`soccc`/`construct`/`destroy` 钩子 | 访问检查参与 SFINAE → `allocator_traits` 回退 | 回退（GCC 15/clang 17/22 与 std 同 ACC） | 不变 | A（现代前端） | `AccessAwareDetectionFallback`；ACC/REJ 对拍 |
| 10 | 私有 `pointer` typedef / `allocator_type` / `difference_type` | 回退（value_type*/false/ptrdiff_t） | 回退（同 std） | 不变 | A | 同上；ACC/REJ |
| 11 | 私有 `element_type` 花式指针 | 硬错误（std 同样） | 硬错误（同 std） | 不变 | A（否定形态） | ACC/REJ 对拍 |
| 12 | 老前端（访问错误不参与 SFINAE，如 GCC 4.x） | std 现代实现亦依赖 SFINAE 访问规则 | 未实测（本机无 GCC 4.x/5–9） | 未实测 | P2 登记 | §6 |

## 4. P0 详情与修复

### 4.1 现象（1.1.2 基线 `53e99d18`）

`pointer_safety` 是 `enum class pointer_safety` 的 C++98 struct 载体；其状态成员 `_M_e` 位于 **public** 区：

```cpp
cxx14::pointer_safety p = cxx14::pointer_safety::relaxed;
p._M_e = cxx14::pointer_safety::strict;   // 1.1.2：编译通过（ACC）
```

C++14 对照：`std::pointer_safety` 为 scoped enum，**没有**公开数据成员，不存在任何外部改写状态的通路（`std::pointer_safety p; p._M_e` → REJ）。`_M_e` 只被同类成员 `operator _enum()` 读取，公开暴露属于内部载体状态泄漏：用户可绕过构造函数/转换语义直接改写取值域（例如写入越界 `_enum` 值或与公开接口不一致的状态），且违反「std 无公开数据成员」的访问控制面。

### 4.2 修复（1.1.3）

`include/cxx14/detail/memory/pointer_safety.hpp`：

- 将 `_M_e` 移入 `private:` 区（`pointer_safety.hpp:49-55`）；
- `operator _enum() const` 为成员函数，仍可读取私有 `_M_e`，公开转换语义不变；
- `_enum` 类型与枚举常量保持 public（C++98 下私有嵌套枚举会使 `pointer_safety::relaxed` 等常量不可访问，实测验证）；
- 默认构造补 `throw()`（见 §5-1）。

### 4.3 语义与证据

- **访问控制**：`p._M_e = ...` 由 1.1.2 的 **ACC** 变为 **REJ**，与 std「无该成员」对齐；`pointer_safety::_enum` 仍公开（载体边界，§3.5 #2）。
- **公开 API 不变**：`pointer_safety::relaxed/preferred/strict`、构造（默认=relaxed/显式枚举）、拷贝/赋值、`operator _enum()`（`_enum e = p;`）、比较（`==`/`!=`）、`static_cast<int>`、`switch`、`get_pointer_safety()` 全部可用（C++98 运行期测试 20 项全 PASS）。
- **类型属性不变**：`is_trivially_copyable`=1、`is_trivially_copy_constructible`=1、`is_trivially_destructible`=1、`is_standard_layout`=1、`is_empty`=0、`sizeof(pointer_safety)==sizeof(_enum)`（单成员布局不变）。

## 5. P1（部分修复 + 登记）

### 5.1 已修复：默认构造 nothrow 对齐（2 项 trait）

| 类型 | C++14（GCC 6.4） | cxx14 1.1.2 | cxx14 1.1.3 | 证据 |
|---|---|---|---|---|
| `allocator_arg_t` | `explicit allocator_arg_t() = default`（不抛） | `explicit allocator_arg_t() {}` → `is_nothrow_default_constructible=0` | 补 `throw()` → **1** | `UsesAllocatorAndAllocatorArgSpecialMembers`；`nothrow.cpp` 前后 0→1 |
| `pointer_safety` | scoped enum 默认初始化（不抛） | `pointer_safety(_enum=relaxed)` → `=0` | 补 `throw()` → **1** | `PointerSafetySpecialMembersAndNothrow`；前后 0→1 |

- `throw()` 是 C++98 可表达且全库既有约定（`allocator` 构造/赋值/析构、move 模块均使用）；空构造/单枚举赋值不可能抛出，语义等价 `noexcept(true)`。
- 修复后 trait 对拍偏离由 **10 项降为 8 项**（剩余全部为 §5.2 的 trivial/POD/literal）。

### 5.2 登记（本轮未改）

| # | 差异 | C++14 | cxx14 | 结论/原因 | 证据 |
|---|---|---|---|---|---|
| P1-1 | `allocator_arg_t` 的 `is_trivial` / `is_trivially_default_constructible` / `is_pod` / `is_literal_type` | 1（`= default` 显式默认构造仍平凡/POD/literal） | 0（用户提供显式构造） | C++98 不能写 `explicit ... = default`；去掉构造会失去显式性（允许 C++14 禁止的 `allocator_arg_t x = {};`）——显式性优先，登记 B | trait 对拍 4 项；ACC/REJ（`= {}` REJ 同 std） |
| P1-2 | `pointer_safety` 的 `is_trivial` / `is_trivially_default_constructible` / `is_pod` / `is_literal_type` | 1（scoped enum 平凡/POD/literal） | 0（struct 载体带用户构造与状态） | C++98 无 scoped enum；struct 模拟必需用户构造/数据成员（1.1.1/1.1.2 已登记载体边界） | trait 对拍 4 项 |
| P1-3 | `pointer_safety::_enum` 公开嵌套类型 | 无（scoped enum） | public | C++98 私有嵌套枚举会使枚举常量不可访问；载体必需公开 | ACC/REJ 对拍；§4.2 |
| P1-4 | `pointer_safety` 隐式转 int/bool、默认构造=relaxed、volatile 对象操作不可用 | scoped enum 禁止隐式转 int；volatile 合法 | 载体差异 | 1.1.1/1.1.2 已登记（本库 enum-class 模拟惯例，同 error/errc、cv_status、launch） | 1.1.1/1.1.2 memory 报告 |
| P1-5 | 函数族 noexcept/constexpr：`pointer_traits<T*>::pointer_to`、`align`、`get_pointer_safety`、`allocator_traits::max_size`；`allocator_arg` 为 `static const` 非 constexpr | 均 noexcept / constexpr | 未声明 | 1.1.1 已登记（非特殊成员维度；本轮不改） | 1.1.1 memory 报告 |

## 6. P2（本轮处置 / 登记）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | 特殊成员/delete-default/访问控制专项测试缺口（1.1.1/1.1.2 覆盖 const/ref，未覆盖 allocator/pointer_traits 特殊成员、`allocator_arg_t`/`pointer_safety` 载体属性、`_M_e` 访问、私有钩子回退） | **本轮修复**：新增 `tests/unit/memory/special_members_access_test.cpp`（6 TEST） |
| P2-2 | 老前端（GCC 4.x 等「访问错误不参与 SFINAE」）上私有钩子探测的残余硬错误边界：本机仅 GCC 11/14/15 + clang 17/22 可测，均与 std 一致（回退成功，GCC 15 与 clang 17/22 ACC/REJ 全同）；未能在当前环境复现老前端行为 | 登记；建议老编译器矩阵（CentOS 6/7 GCC 4.4/4.8）复核；不改探测机制（C++98 无更优可移植 SFINAE 手段） |
| P2-3 | 契约 #45 载体说明未列「`_M_e` 已私有化」；其他 enum-class 模拟类型（error/errc、concurrency）`_M_e` 仍公开 | 写范围外（`docs/test-contract/` 与其他模块），记录供后续统一约定 |

## 7. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/detail/memory/pointer_safety.hpp` | 修改 | `_M_e` 私有化（访问控制 P0）；默认构造补 `throw()`（+8/−1） |
| `include/cxx14/detail/memory/uses_allocator.hpp` | 修改 | `allocator_arg_t` 默认构造补 `throw()`（+5/−1） |
| `tests/unit/memory/special_members_access_test.cpp` | 新增 | 特殊成员/delete-default/访问控制专项测试（6 TEST，纯 C++98，GLOB 自动注册） |
| `docs/验证/1.1.3/memory.md` | 新增 | 本报告 |

## 8. 测试与门禁结果

| 项 | 命令 | 结果 |
|---|---|---|
| memory 单元 | `ctest -R unit_memory`（构建 `-j3`、测试串行） | **11/11 PASS**（新增 TU 6/6） |
| 全量单元+集成+回归+std14 | `ctest` | **288/288 PASS** |
| memory 负向 | `python3 tools/run_negative_tests.py --repo . --module memory` | 13/13 PASS |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module memory --gate` | 8 项 FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module memory` | 5 项 FAIL 0 |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（0 细粒度/detail） |
| license | `python3 tools/check_license_headers.py --repo .` | total=803 bad=0 |
| include 层叠 | `python3 tools/layer_guard.py --repo . --gate` | PASS（违规 0） |

构建目录：`/home/wpx/桌面/tmp/memory-113-build`（`cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`，构建 `-j3`，串行 ctest）。

## 9. 复现（P0 / P1 前后对照）

```sh
# P0：_M_e 访问控制（1.1.2 基线 ACC → 1.1.3 REJ）
cat > /tmp/acc_cxx.cpp <<'EOF'
#include <cxx14/memory/memory.hpp>
int main(){ cxx14::pointer_safety p = cxx14::pointer_safety::relaxed;
  p._M_e = cxx14::pointer_safety::strict; return 0; }
EOF
g++ -std=c++14 <GCC6.4 头> -I /home/wpx/桌面/tmp/cxx14-111-base/include /tmp/acc_cxx.cpp   # 1.1.2：通过
g++ -std=c++14 <GCC6.4 头> -I <1.1.3 worktree>/include /tmp/acc_cxx.cpp                    # 1.1.3：报错（_M_e private）

# P1（已修）：默认构造 nothrow
# 1.1.2：allocator_arg_t nothrow_default=0 pointer_safety nothrow_default=0
# 1.1.3：allocator_arg_t nothrow_default=1 pointer_safety nothrow_default=1

# trait 对拍偏离计数：1.1.2 = 10 项 → 1.1.3 = 8 项（剩余 trivial/POD/literal，C++98 载体边界）
g++ -std=c++14 <GCC6.4 头> -I <1.1.3 worktree>/include /tmp/mem113/traits.cpp -o /tmp/tr && /tmp/tr
```
