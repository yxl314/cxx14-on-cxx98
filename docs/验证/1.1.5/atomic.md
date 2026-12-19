# atomic 模块 · 1.1.5 属性审计报告（noexcept / throw() / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.5 / **noexcept / throw() / 异常规范** |
| 模块 | `atomic`（`include/cxx14/atomic/**`、`include/cxx14/detail/atomic/**`、`tests/**/atomic/**`） |
| 基线 / 集成 | 基线 `84acc17ae`；最终态为主仓 `ver115/integration`（含库侧异常规范统一 `c35c77914`，测试面铁面整改 `dd94bbb2b` / `ver115/iron-g1`） |
| 参考 | C++14 **[atomics.types.generic]/[atomics.types.operations]/[atomics.flag]/[atomics.fences]**（N4140）；vendored GCC 6.4 `<atomic>` / `bits/atomic_base.h` / `bits/atomic_futex.h`；宿主 GCC 13.3 `std` 对拍 |
| 异常规范载体 | 统一写 `CXX14_DETAIL_NOEXCEPT`（`include/cxx14/detail/platform/compiler/noexcept_spec.hpp`）：C++11+ 标准模式或 MSVC ≥ 1900 展开为 `noexcept`；纯 C++98 模式展开为 `throw()` |
| 编译器 / 矩阵 | 本机 GCC 13.3.0 + Clang 18.1.3（`-std=c++98` / `-std=c++14`，`-pedantic-errors -Wall -Wextra -Werror`）；C++14 标准模式测试由同一源码在所有支持 C++14 的工具链注册，C++98 单测为纯 C++98；其余平台矩阵由总验证轮执行 |
| 结论 | **P0 = 0**：210 处无条件不抛声明（`CXX14_DETAIL_NOEXCEPT`）逐 API 对照 C++14 与 GCC 6.4，**无一处应 `noexcept` 而缺失、无一处 std 可抛却标不抛（terminate 风险）**；`noexcept(...)` 运算符 1335 项对拍 **DIFFS=0**（GCC/Clang），`is_nothrow_*` trait 与 std 全一致；C++98 模式 `throw()` 与 C++14 模式 `noexcept` 均由该宏在同一源码统一，无平台分支。<br>**P1 / B（登记，未改，延续 1.1.4）**：B1 = D 类初始化族不提供（`atomic_flag(bool)`、`ATOMIC_FLAG_INIT`、`ATOMIC_VAR_INIT`、`atomic_init`）；B2 = 单一 `const volatile` 转换运算符导致 `T (atomic<T>::*)() const` 成员指针形态不可取得。<br>**P2 = 2（1 修复 + 测试/文档）**：① `CXX14_ATOMIC_BASE<T*>::compare_exchange_weak` volatile 重载（1.1.1 遗留）误委托不存在的非 volatile weak，一经使用即编译失败——已改委托 `compare_exchange_strong`（**非异常规范族**，std `atomic<T*>` 不受影响）；② 测试补齐与 `docs/test-contract/atomic.md` 旧计数同步（登记 §5，写范围外）。<br>**标准未规定 / 契约选择登记**：weak-as-strong、`atomic_futex`/`refcount_ops`/锁与后端（非 std API，无异常规范，GCC 6.4 同）、volatile 重载委托映射、B1/B2（见 §4.3）。 |
| 验证 | atomic **15 项**（13 unit + 2 cxx14）随 G1 **41/41 PASS**（g++ 13.3 / clang++ 18.1 严格档，0 告警）；负向 atomic **16/16 PASS**；严格档 G1 45 文件两编译器 0 fail；`test_purity` G1 范围 0 违规；桌面探针对拍 1335 项 0 差异 |

## 1. 审计口径与关键事实

- **事实源**：`include/cxx14/atomic/atomic.hpp`（2754 行；C++98 移植体）；`detail/atomic/atomic_futex.hpp` + `atomic_futex_platform.hpp`（detail 设施）；后端在 `include/cxx14/detail/platform/compiler/atomic_backend.hpp`、`atomic_raw.hpp`、`msvc_atomic.hpp`。
- **异常规范词法**：`CXX14_DETAIL_NOEXCEPT` 定义于 `noexcept_spec.hpp`：现代模式（`__cplusplus >= 201103L` 或 MSVC ≥ 1900）→ `noexcept`；纯 C++98（GCC/Clang `-std=c++98`）→ `throw()`。MSVC 对 C++98 `throw()` 不做跨函数强制 terminate、对 `noexcept` 一律强制（19.52 `/O2` 实测），故 MSVC 走 `noexcept` 与 GCC/Clang 及标准语义等价；宏不改变 C++98 函数类型与对外 API。头内 **210 处函数异常规范 + 2 处映射注释**（`grep -c CXX14_DETAIL_NOEXCEPT` = 212）。
- **`CXX14_DETAIL_NOEXCEPT` 分布（210 处函数声明）**：

| API 家族 | 声明数 | std C++14 / GCC 6.4 | 判定 |
|---|---|---|---|
| `atomic_flag`（默认 ctor、`test_and_set`/`clear` 各非 vol+vol） | 5 | 全 `noexcept`（GCC 6.4 同） | 一致 |
| `CXX14_ATOMIC_BASE<T>` 整型基类（非 volatile 22 + volatile 23） | 45 | 全 `noexcept`（GCC 6.4 `__atomic_base<_IntTp>` 同） | 一致 |
| `CXX14_ATOMIC_BASE<T*>` 指针基类（非 volatile 15 + volatile 17） | 32 | 全 `noexcept`（GCC 6.4 `__atomic_base<_PTp*>` 同；GCC 6.4 指针基类无 weak） | 一致（见 §5 P2-1） |
| `atomic<bool>`（含 cv 转换、非 vol+vol 成员） | 17 | 全 `noexcept` | 一致 |
| `atomic<T*>`（同上 + `fetch_add/sub`/`++`/`--`/`+=`/`-=`） | 33 | 全 `noexcept` | 一致 |
| 12 个整型特化（`char`…`unsigned long long`、`wchar_t`；每特化 4 ctor 形参重载 + 成员） | 48 | 全 `noexcept`（`atomic_llong` 等按 `detail::cxx14_long_long`） | 一致 |
| 自由函数（flag 4 + 通用 `is_lock_free/store/load/exchange/CAS weak/strong` 12 + 整型 `fetch_*` 10 + 指针 `fetch_add/sub` 4；含 volatile 指针重载） | 30 | 全 `noexcept`（C++14 volatile 指针重载；GCC 6.4 同） | 一致 |
| `detail/atomic/atomic_futex.hpp`、`atomic_futex_platform.hpp` | 0 | GCC 6.4 `bits/atomic_futex.h` **亦无 noexcept**（内部设施，非 std API） | 保持无规范（一致） |
| `detail` 后端：`atomic_ops<atomic_backend_{atomic,sync,msvc,lock}>`、`atomic_pointer_ops`、`CXX14_ATOMIC_LOCK_GUARD`、`spinlock`/`spinlock_pool` | 0 | 非 std 面；GCC 6.4 `__lock_guard` 亦无 noexcept | 无异常规范差异 |
| `detail::refcount_ops` / `atomic_ref_*`（供 smart_ptr/future/thread） | 0 | detail 设施；无 noexcept | 无差异 |

- **不抛体内无隐式可抛调用**：公开路径只经 `atomic_backend_atomic`（`__atomic_*` 内建）、`atomic_backend_sync`（`__sync_*`）、`atomic_backend_lock`（spinlock 池/`__atomic_lock`）、`atomic_backend_msvc`（`_Interlocked*`）；**无 `new`/分配、无用户类型 T 构造/拷贝（仅整型/bool/指针特化）、无 mutex/锁后端抛异常路径**。`atomic_futex` 平台等待为 `__cxx14_futex_wait`/OS 原语，且不在 std 异常规范面。
- **`CXX14_ATOMIC_BASE<T>` 构造/赋值/转换/成员指针**：4 个 ctor 形参重载（默认、值、拷贝、move）在特化层均为 `CXX14_DETAIL_NOEXCEPT`/受控；拷贝/赋值私有封印（trait `is_nothrow_copy_constructible`/`assignable` 为 false，与 std `= delete` 一致）；转换运算符为 1.1.4 P0 后的**单一 `operator T() const volatile`**（`T`/`bool`/`T*` 三形态）。
- **`compare_exchange`**：整型/指针/bool 的 `strong`/`weak`（非 vol+vol）全部不抛，与 std `noexcept` 一致；`atomic<T*>::compare_exchange_weak`（非 vol+vol）委托基类 `compare_exchange_strong`（weak-as-strong，标准允许；std 同）。
- **旧编译器/多平台**：`CXX14_DETAIL_NOEXCEPT` 位于公开头声明，后端/平台宏文件（`detail/platform/compiler/atomic_*.hpp`，归 umbrella-version）无 `throw()`/`noexcept` 记号；三个 GCC/Clang 后端（atomic / sync / lock）与 MSVC 后端经同一声明面，无额外条件编译分支差异。GCC 6.4 参考源逐点核对：整型基类 weak/strong 皆 `noexcept`，指针基类仅 strong，转换运算符 const + const volatile（本库按 1.1.4 单一 const volatile，见 B2）。

## 2. noexcept 对拍结果

1. **C++14 表达式对拍探针**（桌面 `/home/honor/桌面/tmp/cxx14-115-probes/atomic/`，不入库）：
   - `noexcept_diff.cpp`（初版，~100 项，GCC）→ `DIFFS=0`。
   - `noexcept_all.cpp`（全类型全 API：14 个整型别名家族 + `bool` + `void*`/`int*`/`const int*`/`long*` 指针 + `atomic_flag`，覆盖 ctor/dtor/各 cv 转换/赋值/成员/自由函数/算符/`is_nothrow_*`）→ **CHECKS=1335 DIFFS=0**（GCC 13.3 与 Clang 18.1 均 0）。
   - `traits_matrix.cpp`（C++98，`cxx14::is_nothrow_*` 可观察面）：基类 `<int>`/`<int*>`：`dc=1 ic=1 dt=1 asg=1 v_asg=1 cc=0`；`atomic_flag`：`dc=1 dt=1 asg=0 cc=0`；`atomic<int*>`：`dc=1 vc=1 cc=0 mc=0 asg=1 v_asg=1`；与 std C++14 trait 矩阵一致。
2. **入库 C++14 标准模式测试**（经公开聚合头，全部直接 `static_assert`/`EXPECT_*`，无 `tests/support` 依赖）：
   - `tests/cxx14/atomic/atomic_cxx14_noexcept_test.cpp`（700 行；4 TEST/34 EXPECT/156 static_assert）：`noexcept(std_expr) == noexcept(cxx14_expr)` 编译期对拍 156 项，覆盖 12 整型特化 + `bool` + `int*`/`const int*`/`long*`/`void*` + `atomic_flag` 的公开成员、自由函数（非 vol+vol）、算符；每 TEST 另有运行期值与行为对拍。TEST：`IntegralSpecializationsMatchStd`、`BoolMatchesStd`、`PointerSpecializationsMatchStd`、`FlagMatchesStd`。
   - `tests/cxx14/atomic/atomic_cxx14_traits_test.cpp`（331 行；5 TEST/5 EXPECT/141 static_assert）：`std::is_nothrow_*` 与 `cxx14::is_nothrow_*` 逐值对拍（默认/拷贝/移动构造、构造、赋值、析构、copy/move/cv/转换）；TEST：`NothrowTraitsMatchStd`、`NothrowConstructibleAssignableAndDestructibleMatchStd`、`CopyMoveCvAndConversionTraitsMatchStd`、`DocumentedBranchBoundaries`、`CompatBaseContract`。
3. **入库 C++98 单元测试** `tests/unit/atomic/atomic_exception_spec_test.cpp`（420 行；6 TEST/158 EXPECT；C++98 严格档）：
   - `IntegralSpecializationsDoNotThrow`（12 整型别名 × 全成员/volatile/算术 try-catch 不抛）、`IntegralFreeFunctionsDoNotThrow`、`BoolPointerAndFlagDoNotThrow`（bool/指针/flag 含 const/volatile 与自由函数；数组元素取址避免越界 UB）、`Cxx98NothrowTraitsMatchThrowSpec`、`SingleConstVolatileConversionMemberPointerForm`、`VolatilePointerBaseCompareExchangeWeakDelegatesStrong`。
4. **既有回归**：atomic 共 13 个 unit TU + 2 个 cxx14 TU（15 项）；G1 ctest **41/41 PASS**（g++/clang++ 各一轮），1.1.4 的 `atomic_implicit_test`/`atomic_ref_boundary_test`/`atomic_special_members_test`/`atomic_pointer_test`/`atomic_types_test` 等回归无变化；负向 atomic **16/16 PASS**（含 1.1.5 新增 `neg_conversion_member_pointer_const_form.cpp`）。

## 3. P0：无

- 210 处函数异常规范全部对应 std C++14 的 `noexcept` 操作；无“std 可抛却标不抛”的 terminate 风险；无遗漏（std 要求的成员/自由函数均带 `CXX14_DETAIL_NOEXCEPT`）；声明体内无隐式可抛调用。C++14 模式（`tests/cxx14/` 源文件级 `-std=c++14`）下宏展开为 `noexcept`，`noexcept(...)` 1031 项测试级 static_assert + 1335 项探针构成正/负向证据；C++98 模式下宏展开为 `throw()`，GCC/Clang 对其执行标准终止语义。

## 4. P1 / B、参考边界与「标准未规定 / 契约选择」登记

### 4.1 P1 / B（延续 1.1.4，登记不改）

| 编号 | 项 | 本轮处置 |
|---|---|---|
| B1（1.1.4 编号；契约中为 D1–D4） | D 类初始化族不提供：`atomic_flag(bool)`、`ATOMIC_FLAG_INIT`、`ATOMIC_VAR_INIT`、`atomic_init`（C++20 废弃口径；默认构造确定值取代） | 延续，不改；异常规范不适用（不存在的 API）；负向用例 `neg_atomic_flag_init_not_provided.cpp`、`neg_atomic_init_not_provided.cpp` 等锁定 |
| B2（1.1.4 编号） | 单一 `operator T() const volatile` ⇒ std C++14 的 `T (atomic<T>::*)() const` 成员指针形态不可取得（1.1.4 P0 修复代价） | 延续，不改；负向用例 `neg_conversion_member_pointer_const_form.cpp` 锁定；正向成员指针 `() const volatile` 形态（整型/bool/指针）由单元测试 `SingleConstVolatileConversionMemberPointerForm` 锁定 |

### 4.2 参考漂移（登记，不修）

- `atomic<T*>::compare_exchange_weak` 与 `CXX14_ATOMIC_BASE<T*>` volatile weak 委托 `compare_exchange_strong`：weak-as-strong，标准 [atomics.types.operations.req] 允许 weak 假失败，故强实现合法；非异常规范差异。
- GCC 6.4 与 GCC 13 bitset/atomic 异常规范无冲突；`atomic_futex` 内部设施在 GCC 6.4 同样无 `noexcept`，保持无规范。

### 4.3 标准未规定 / 契约选择登记

| 项 | 标准状态 | 本库选择 / 依据 |
|---|---|---|
| `atomic<T*>::compare_exchange_weak`、基类 volatile weak | 标准允许 weak 假失败（可为 strong） | 委托 `compare_exchange_strong`；与 std/GCC 实现同向，属实现选择 |
| `atomic_futex`、`refcount_ops`、`atomic_ref_*`、spinlock/锁与后端设施 | 非 std 公开 API，标准不规定异常规范 | 保持无 `noexcept`/`throw()`；与 GCC 6.4 内部设施一致（N/A） |
| volatile 成员重载实现 | C++14 要求 volatile 重载（C++20 移除）；具体后端复用策略未规定 | 去 cv 后委托同一 seq_cst 后端；行为与 GCC 6.4 一致（1.1.1） |
| B1 D 类初始化族 / B2 单一 cv 转换 | std C++14 有对应设施/双 cv 转换；本库按 1.1.4 契约选择 | B 类登记（§4.1），不随 std 增补；负向锁定 |
| MSVC C++98 `throw()` 语义差异 | C++98 `throw()` 应终止，但 MSVC 仅内联可见时强制 | 统一 `CXX14_DETAIL_NOEXCEPT`：MSVC 一律 `noexcept`；平台映射选择（`noexcept_spec.hpp`），无测试分支 |

## 5. P2（1 修复 + 测试/文档）

### 5.1 P2-1（已修，非异常规范族）：`CXX14_ATOMIC_BASE<T*>` volatile `compare_exchange_weak` 误委托不存在的非 volatile weak

- **现象**（1.1.1 遗留）：指针基类 volatile 段 `compare_exchange_weak(__pointer_type&, __pointer_type) volatile` 原委托非 volatile `compare_exchange_weak`；指针基类**没有**非 volatile weak（GCC 6.4 `__atomic_base<_PTp*>` 亦只有 `compare_exchange_strong`，weak 由 `atomic<T*>` 提供并委托 strong），故基类 volatile weak 一经实例化即编译失败。
- **影响**：`cxx14::atomic<T*>` 自身的 `compare_exchange_weak`（非 vol+vol）不受影响（委托 strong，正常）；仅直接使用公开兼容基类 `CXX14_ATOMIC_BASE<T*>` 的 volatile weak 形态时失败。
- **修复**（`include/cxx14/atomic/atomic.hpp:1688-1698`，+6 行注释/1 行体）：委托 `compare_exchange_strong(__p1, __p2)`（weak-as-strong；与 `atomic<T*>::compare_exchange_weak` 口径一致），保留公开 volatile 重载形态；注释说明 GCC 6.4 依据与 1.1.1 误委托原因。
- **验证**：探针 `p2_base_weak.cpp`（`volatile CXX14_ATOMIC_BASE<int*>* vp; vp->compare_exchange_weak(exp, &b)`，C++98 严格档）默认/`-DCXX14_FORCE_LOCK_BACKEND`/`-DCXX14_FORCE_SYNC_BACKEND` 三后端编译运行通过（`ok1=1 ok2=0 now_is_b=1 exp_is_b=1`）；修复后 `noexcept_all` 仍 1335/0；入库用例 `VolatilePointerBaseCompareExchangeWeakDelegatesStrong`。
- **定级说明**：不属 C++14 std API（`atomic<T*>` 正常），非异常规范问题，故记 **P2** 并修复；若按“公开兼容基类可编译性”口径可重定级，最小 diff 即上述 1 行实现改动。

### 5.2 P2-2（测试）：定稿用例

- `tests/unit/atomic/atomic_exception_spec_test.cpp`（C++98；420 行；6 TEST/158 EXPECT）
- `tests/cxx14/atomic/atomic_cxx14_noexcept_test.cpp`（C++14 标准模式；700 行；4 TEST/34 EXPECT/156 static_assert）
- `tests/cxx14/atomic/atomic_cxx14_traits_test.cpp`（C++14 标准模式；331 行；5 TEST/5 EXPECT/141 static_assert）
- `tests/negative/atomic/neg_conversion_member_pointer_const_form.cpp`（锁定 B2；`NEG-EXPECT: cannot convert|cannot initialize|incompatible`，GCC/Clang 错误措辞均命中）

### 5.3 P2-3（docs/契约同步，写范围外）

- `docs/test-contract/atomic.md` 仍为旧计数：公开头 2174 行（现 2754）、unit 8 TU/44 TEST（现 13 unit TU/72 TEST + 2 cxx14 TU）、负向计数/旧名待同步；`tests/cxx14/README.md` 已由 gate owner 更新为铁面规则（不再有“仅 type_traits”旧表述）。本报告为最终测试面口径；契约表待汇总轮统一同步。

## 6. 变更文件

| 文件 | 动作 | 说明 |
|---|---|---|
| `include/cxx14/atomic/atomic.hpp` | 修改 | ① P2-1：指针基类 volatile `compare_exchange_weak` 委托 `compare_exchange_strong`（L1688–1698）；② 异常规范统一 `c35c77914`：210 处 `throw()` → `CXX14_DETAIL_NOEXCEPT`（C++11+/MSVC→`noexcept`，C++98→`throw()`），声明/行为不变 |
| `include/cxx14/detail/platform/compiler/noexcept_spec.hpp` | 新增（共享平台层） | `CXX14_DETAIL_NOEXCEPT` 定义；1.1.5 汇总轮统一平台映射，atomic/bitset 等 55 个头消费；本模块不改平台层其它文件 |
| `tests/unit/atomic/atomic_exception_spec_test.cpp` | 新增 | C++98 单元测试（6 TEST/158 EXPECT） |
| `tests/cxx14/atomic/atomic_cxx14_noexcept_test.cpp` | 新增 | C++14 标准模式 noexcept 对拍（4 TEST/34 EXPECT/156 static_assert） |
| `tests/cxx14/atomic/atomic_cxx14_traits_test.cpp` | 新增 | C++14 标准模式 trait 对拍（5 TEST/5 EXPECT/141 static_assert；铁面整改新增） |
| `tests/negative/atomic/neg_conversion_member_pointer_const_form.cpp` | 新增 | 负向用例：锁定 B2 成员指针 `() const` 形态不可取得 |
| `tests/unit/atomic/*`（6 文件：`atomic_exception_spec_test.cpp`、`atomic_pointer_test.cpp`、`atomic_types_test.cpp`、`implicit_test.cpp`、`ref_boundary_test.cpp`、`special_members_test.cpp`）、2 个支持头 | 修改 | 铁面整改：删旧宏/`tests/support` 依赖/闸门/`#if`，std 对拍迁 cxx14 TU 或改本库侧直接断言，恢复直接 `EXPECT_*`；`atomic_types_test.cpp` 补 `value_type` 同型断言 |
| `tests/cxx14/atomic/atomic_cxx14_noexcept_test.cpp` | 修改 | 铁面整改：删 `NOEXCEPT_EQ` 宏，151 处展开为显式 `static_assert`，删旧 `tests/support` 依赖；`support_atomic_traits.hpp` 去 `ATOMIC_NOEXCEPT_EQ` 并补直接 `EXPECT_*` |
| `docs/验证/1.1.5/atomic.md` | 修改 | 本报告（最终态口径） |

未改：`tests/CMakeLists.txt`、`tests/cxx14/README.md`、`docs/test-contract/atomic.md`、`include/cxx14/detail/platform/**`（`noexcept_spec.hpp` 为汇总轮共享新增，非本模块单独改动）、其它模块文件。

## 7. 构建与验证（本机，串行 `-j2`）

```bash
# 1) G1 严格档语法（45 个测试文件，g++ 13.3 / clang++ 18.1 × C++98/C++14）
bash /home/honor/桌面/tmp/cxx14-iron-probes/g1/g1_strict_all.sh
# → g++ 0 fail、clang++ 0 fail（-pedantic-errors -Wall -Wextra -Werror -fsyntax-only；日志 strict-all-{g++,clang++}.log）

# 2) G1 41 个目标构建 + ctest（两编译器各一轮）
#    构建目录 /home/honor/桌面/tmp/cxx14-iron-builds/g1-{gcc,clang}
ctest --test-dir /home/honor/桌面/tmp/cxx14-iron-builds/g1-gcc \
      -R "^cxx14_test_(unit_(atomic|bitset|cxx14_cstd(def|int)_)|cxx14_(atomic|bitset|cstdint|cstddef)_)" -j2
# → 41/41 PASS（atomic 15 项：13 unit + 2 cxx14）；clang++ 同 41/41 PASS；build rc=0、0 warning

# 3) 负向 atomic（1.1.5 原子任务轮实测；铁面整改未改负向）
python3 tools/run_negative_tests.py --repo . --module atomic --jobs 2 --filter atomic
# → 16 项 PASS，FAIL 0（含 neg_conversion_member_pointer_const_form.cpp）

# 4) 闸门 / 仓库守卫（G1 范围）
python3 tools/test_purity.py --repo .     # G1 范围 0 违规（其余非 G1 项归对应 owner；日志 purity-final.log）
python3 tools/check_test_includes.py      # PASS
python3 tools/check_license_headers.py    # bad=0
```

严格档 / 探针：

| 检查 | 命令要点 | 结果 |
|---|---|---|
| noexcept 探针 | `g++`/`clang++ -std=c++14 -O0 -I include noexcept_all.cpp && ./a.out` | 均 `CHECKS=1335 DIFFS=0` |
| 三后端 | `p2_base_weak.cpp`：默认 / `-DCXX14_FORCE_LOCK_BACKEND` / `-DCXX14_FORCE_SYNC_BACKEND` | 3/3 编译运行通过 |
| 负向错误措辞 | `clang++ -std=c++98 -c -I include tests/negative/atomic/neg_conversion_member_pointer_const_form.cpp` | `cannot initialize ...`（命中 NEG-EXPECT）；GCC C++14 为 `cannot convert ...` |
| C++14 测试 | `tests/cxx14/atomic/*.cpp`（C++14 模式，两编译器严格档） | 通过，0 告警 |
| C++98 单测 | `tests/unit/atomic/atomic_exception_spec_test.cpp` 及 12 个 unit TU（两编译器） | 通过，0 告警 |

说明：本机工具链为 GCC 13.3 / Clang 18.1；旧机与多平台矩阵由总验证轮执行。`CXX14_DETAIL_NOEXCEPT` 在 C++14 模式展开为真实 `noexcept`，C++98 模式为 `throw()`。

## 8. 跨模块发现 / 风险 / 1.1.6 交接

- **跨模块**：`detail/atomic/atomic_futex.hpp`、`CXX14_ATOMIC_FUTEX_UNSIGNED*`、`detail::refcount_ops` / `atomic_ref_*` 供 `future`/`shared_ptr`/`thread`/`smart_ptr` 使用；均无异常规范变更（GCC 6.4 对 futex 内部设施同样不加 `noexcept`）。`noexcept_spec.hpp` 为共享平台头（umbrella-version/汇总轮），所有模块统一消费；atomic 侧仅做词法替换，语义不变。
- **风险**：① `atomic<T*>::compare_exchange_weak` 为 weak-as-strong（标准允许；性能语义非异常规范面）；② B2 负向用例在未来若决定提供 C++14 专属 `operator T() const` 时需同步调整；③ `docs/test-contract/atomic.md` 旧计数待契约同步；④ C++98 模式与 C++14 模式的 `noexcept` 差异由宏与模式测试覆盖，`tests/cxx14` 在无 C++14 的旧机不注册（CMake/README 规则由 gate owner 维护），unit + 负向用例仍覆盖 C++98 面。
- **1.1.6 交接**：atomic 的异常规范面（无条件不抛声明、`is_nothrow_*`、成员指针 cv 形态、D 类初始化族）已闭环；后续若涉及 `atomic_futex` 公开化、`explicit`/constexpr 或 `memory_order` 扩展，请先核对 B1（D 类）/B2（单一 cv 转换）与契约编号差异；负向 atomic 计数为 16，`docs/test-contract/atomic.md` §3 旧表待同步。
