# atomic 模块 · 1.1.5 属性审计报告（noexcept / throw() / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.5 / **noexcept / throw() / 异常规范** |
| 模块 | `atomic`（`include/cxx14/atomic/**`、`include/cxx14/detail/atomic/**` + `tests/**/atomic/**`） |
| worktree / 分支 | `/home/honor/桌面/tmp/cxx14-115-worktrees/atomic` / `ver115/atomic`（基于 `84acc17ae`；commit 见 `git log -1`） |
| 参考 | C++14 **[atomics.types.generic]/[atomics.types.operations]/[atomics.flag]/[atomics.fences]**（N4140）；**vendored GCC 6.4 `<atomic>` / `bits/atomic_base.h` / `bits/atomic_futex.h`** 与 GCC 13.3 std 对拍 |
| 编译器 | 本机 **GCC 13.3.0 + Clang 18.1.3**（`-std=c++98` / `-std=c++14`，`-pedantic-errors -Wall -Wextra -Werror`）；三机 O2 严格验证留给总验证轮 |
| 结论 | **P0 = 0**：210 处函数 `throw()`（另 2 处为注释说明，`grep` 共 212）逐 API 对照 C++14 与 GCC 6.4，**无一处应为 `noexcept` 却缺、无一处 std 可抛却标 `throw()`（terminate 风险）**；`noexcept(...)` 运算符 1335 项对拍 **DIFFS=0**（GCC/Clang 双编译器），`is_nothrow_*` trait 与 std 全一致。<br>**P1 / B（登记，未改，延续 1.1.4）**：B1 = D 类初始化族不提供（`atomic_flag(bool)`、`ATOMIC_FLAG_INIT`、`ATOMIC_VAR_INIT`、`atomic_init`）；B2 = 单一 `const volatile` 转换运算符导致 `T (atomic<T>::*)() const` 成员指针形态不可取得（本轮补负向用例锁定）。<br>**P2 = 2（1 修复 + 1 测试/文档）**：① `CXX14_ATOMIC_BASE<T*>::compare_exchange_weak` volatile 重载（1.1.1 遗留）误委托不存在的非 volatile weak，一经使用即编译失败——已修为委托 `compare_exchange_strong`（**非异常规范族**，std `atomic<T*>` 不受影响；若按“公开兼容基类可编译性”口径可重定级，证据见 §4）；② 新增 C++98 单元测试 6 TEST + C++14 标准模式测试 4 TEST + 负向用例 1 条；`docs/test-contract/atomic.md`、`tests/cxx14/README.md` 陈旧属 **写范围外 docs 债**，登记 §5 待汇总轮 |
| 验证 | 本模块 13 个 unit TU + 1 个 cxx14 TU 构建通过，`ctest -L cxx14_module_atomic` **14/14 通过**；负向 atomic **16/16 PASS**（含新增 1 条）；GCC/Clang × C++98/C++14 严格档 0 告警；`check_license_headers` / `check_test_includes` / `test_purity` 全过 |

## 1. 审计口径与关键事实

- **事实源**：`include/cxx14/atomic/atomic.hpp`（2751 行；C++98 移植体，`noexcept`→`throw()`、`constexpr`→`inline`）；`detail/atomic/atomic_futex.hpp` + `atomic_futex_platform.hpp`（detail 设施）；后端在 `include/cxx14/detail/platform/compiler/atomic_backend.hpp`、`atomic_raw.hpp`、`msvc_atomic.hpp`。
- **`throw()` 分布（实际函数异常规范 210 处；`grep -c 'throw()'`=212，含 L64/L80 两处词法映射注释）**：

| API 家族 | 行范围 | `throw()` 数 | std C++14 / GCC 6.4 | 判定 |
|---|---|---|---|---|
| `atomic_flag`（默认 ctor L1226、`test_and_set`/`clear` 各非 vol+vol） | 1224–1263 | 5 | 全 `noexcept`（GCC 6.4 同） | 一致 |
| `CXX14_ATOMIC_BASE<T>` 整型基类（非 volatile 22 + volatile 23） | 1264–1522 | 45 | 全 `noexcept`（GCC 6.4 `__atomic_base<_IntTp>` 同） | 一致 |
| `CXX14_ATOMIC_BASE<T*>` 指针基类（非 volatile 15 + volatile 17） | 1523–1721 | 32 | 全 `noexcept`（GCC 6.4 `__atomic_base<_PTp*>` 同；**GCC 6.4 指针基类无 weak**） | 一致（见 §4 修复） |
| `atomic<bool>`（含 const/volatile/const volatile 转换、非 vol+vol 成员） | 1722–1810 | 17 | 全 `noexcept` | 一致 |
| `atomic<T*>`（同上 + `fetch_add/sub`/`++`/`--`/`+=`/`-=`） | 1811–1963 | 33 | 全 `noexcept` | 一致 |
| 12 个整型特化（`char`…`unsigned long long`、`wchar_t`；每特化 4 个 ctor 形参重载 + 成员） | 1964–2399 | 48 | 全 `noexcept`（`atomic_llong` 等按 `detail::cxx14_long_long`） | 一致 |
| 自由函数（flag 4 + 通用 `is_lock_free/store/load/exchange/CAS weak/strong` 12 + 整型 `fetch_*` 10 + 指针 `fetch_add/sub` 4；均含 volatile 指针重载） | 2400–2591 | 30 | 全 `noexcept`（C++14 volatile 指针重载；GCC 6.4 同） | 一致 |
| `detail/atomic/atomic_futex.hpp`、`atomic_futex_platform.hpp` | 2722–2730 引入 | 0 | GCC 6.4 `bits/atomic_futex.h` **亦无 noexcept**（`_M_load`/`_M_wait` 等内部设施，非 std API） | 保持无规范（一致） |
| `detail` 后端：`atomic_ops<atomic_backend_{atomic,sync,msvc,lock}>`、`atomic_pointer_ops`、`CXX14_ATOMIC_LOCK_GUARD`、`spinlock`/`spinlock_pool` | 229–1210 | 0 | 非 std 面；GCC 6.4 `__lock_guard` 亦无 noexcept | 无异常规范差异 |
| `detail::refcount_ops` / `atomic_ref_*`（2592–2745，供 smart_ptr/future/thread） | — | 0 | detail 设施；无 noexcept | 无差异 |

- **`throw()` 体内无隐式可抛调用**：公开路径只经 `atomic_backend_atomic`（`__atomic_*` 内建）、`atomic_backend_sync`（`__sync_*`）、`atomic_backend_lock`（spinlock 池/`__atomic_lock`）、`atomic_backend_msvc`（`_Interlocked*`）；**无 `new`/分配、无用户类型 T 构造/拷贝（仅整型/bool/指针特化）、无 mutex/锁后端抛异常路径**。`atomic_futex` 平台等待为 `__cxx14_futex_wait`/OS 原语，且不在 std 异常规范面。
- **`CXX14_ATOMIC_BASE<T>` 构造/赋值/转换/成员指针**：4 个 ctor 形参重载（默认、值、拷贝、move）在特化层均为 `throw()`/受控；拷贝/赋值私有封印（trait `is_nothrow_copy_constructible`/`assignable` 为 false，与 std `= delete` 一致）；转换运算符为 1.1.4 P0 后的**单一 `operator T() const volatile throw()`**（`T`/`bool`/`T*` 三形态）。
- **`compare_exchange`**：整型/指针/bool 的 `strong`/`weak`（非 vol+vol）全部 `throw()`，与 std `noexcept` 一致；`atomic<T*>::compare_exchange_weak`（非 vol+vol）委托基类 `compare_exchange_strong`（weak-as-strong，标准允许；std 同）。
- **旧编译器/多平台**：`throw()` 位于公开头声明，后端/平台宏文件（`detail/platform/compiler/atomic_*.hpp`，归 umbrella-version 的文件本轮**未改**）无 `throw()`/`noexcept` 记号；三后端（atomic / sync / lock）与 MSVC 后端经同一公开 `throw()` 面，无额外条件编译分支差异。GCC 6.4 参考源逐点核对：整型基类 weak/strong 皆 `noexcept`，指针基类仅 strong，转换运算符 const + const volatile（本库按 1.1.4 单一 const volatile，见 B2）。

## 2. noexcept 对拍结果

1. **C++14 表达式对拍探针**（桌面 `tmp/cxx14-115-probes/atomic/`，不入库）：
   - `noexcept_diff.cpp`（初版，~100 项，GCC）→ `DIFFS=0`。
   - `noexcept_all.cpp`（全类型全 API：14 个整型别名家族 + `bool` + `void*`/`int*`/`const int*`/`long*` 指针 + `atomic_flag`，覆盖 ctor/dtor/各 cv 转换/赋值/成员/自由函数/算符/`is_nothrow_*`）→ **CHECKS=1335 DIFFS=0**（GCC 13.3 与 Clang 18.1 均 0）。
   - `traits_matrix.cpp`（C++98，`cxx14::is_nothrow_*` 可观察面）：基类 `<int>`/`<int*>`：`dc=1 ic=1 dt=1 asg=1 v_asg=1 cc=0`；`atomic_flag`：`dc=1 dt=1 asg=0 cc=0`；`atomic<int*>`：`dc=1 vc=1 cc=0 mc=0 asg=1 v_asg=1`；与 std C++14 trait 矩阵一致。
2. **入库 C++14 标准模式测试** `tests/cxx14/atomic/atomic_cxx14_noexcept_test.cpp`（4 TEST，757 行）：
   - 以 `static_assert(noexcept(std_expr) == noexcept(cxx14_expr))` 编译期对拍；覆盖 12 整型特化 + `bool` + `int*`/`const int*`/`long*`/`void*` + `atomic_flag` 的全部公开成员、自由函数（非 vol+vol）、算符，及 `std::is_nothrow_{default_constructible,copy/move_constructible,destructible,constructible,assignable,...}` 6 族 trait 对拍；每个 TEST 另有运行期值与行为对拍（非恒真断言）。
   - 首次编译/运行全部通过（GCC 13.3 `-std=c++14 -pedantic-errors -Wall -Wextra -Werror`；Clang 18.1 同）。
3. **入库 C++98 单元测试** `tests/unit/atomic/atomic_exception_spec_test.cpp`（6 TEST，437 行）：
   - `IntegralSpecializationsDoNotThrow`（12 整型别名 × 全成员/volatile/算术 try-catch 不抛）、`IntegralFreeFunctionsDoNotThrow`、`BoolPointerAndFlagDoNotThrow`（bool/指针/flag 含 const/volatile 与自由函数；数组元素取址避免越界 UB）、`Cxx98NothrowTraitsMatchThrowSpec`、`SingleConstVolatileConversionMemberPointerForm`、`VolatilePointerBaseCompareExchangeWeakDelegatesStrong`。
   - 修正了首版测试中 4 处算术期望笔误（`c--` 返回旧值 3、`va.fetch_or` 返回旧值 1、`++va`/`--va` 返回 2/1）与 flag 初态期望（B2 默认即 clear ⇒ 首次 `test_and_set` 返回 false）；库行为正确，非缺陷。
4. **既有测试**：`ctest -L cxx14_module_atomic` 全部 14 项（13 unit + 1 cxx14）通过，1.1.4 的 `atomic_implicit_test` 等回归无变化。

## 3. P0：无

- 210 处 `throw()` 全部对应 std C++14 的 `noexcept` 操作；无“std 可抛却标 `throw()`”的 terminate 风险；无遗漏（std 要求的成员/自由函数均带 `throw()`）；`throw()` 体内无隐式可抛调用。C++14 模式 static_assert 与 1335 项探针对拍构成正/负向证据。
- 说明：C++98 下 `throw()` 为动态异常规范，但 GCC 将其视作 `noexcept(true)`；在 C++14 模式（`tests/cxx14` 源文件级 `-std=c++14`）下逐项以 `noexcept()` 运算符与 `std` 对拍，等价性直接成立。

## 4. P2（1 项修复 + 测试）

### 4.1 P2-1（已修，非异常规范族）：`CXX14_ATOMIC_BASE<T*>` volatile `compare_exchange_weak` 委托到不存在的非 volatile weak

- **现象**（1.1.1 遗留，审计中发现）：指针基类 volatile 段的 `compare_exchange_weak(__pointer_type&, __pointer_type) volatile throw()` 函数体调用 `compare_exchange_weak(__p1, __p2)`；指针基类**没有**非 volatile `compare_exchange_weak`（GCC 6.4 `__atomic_base<_PTp*>` 亦只有 `compare_exchange_strong`，weak 由 `atomic<T*>` 提供并委托 strong），故 `CXX14_ATOMIC_BASE<int*>` 的该 volatile 成员一经实例化即编译失败（`no member named 'compare_exchange_weak'` 类错误）。
- **影响**：`std::atomic<T*>`（`cxx14::atomic<T*>`）自身的 `compare_exchange_weak`（非 vol+vol）不受影响（委托 strong，正常）；仅直接使用公开兼容基类 `CXX14_ATOMIC_BASE<T*>` 的 volatile weak 形态时失败。1.1.1 报告“指针基类 volatile 16 个重载（含 weak）”与实际不符，既有 `const_volatile_test` 只测 `atomic<T*>` 成员，未覆盖基类该形态。
- **修复**（`include/cxx14/atomic/atomic.hpp:1686-1697`，+6 行注释/1 行体）：委托 `compare_exchange_strong(__p1, __p2)`（weak-as-strong；与 `atomic<T*>::compare_exchange_weak` 口径一致），保留已公开的 volatile 重载形态；+注释说明 GCC 6.4 依据与 1.1.1 误委托原因。
- **验证**：探针 `p2_base_weak.cpp`（`volatile CXX14_ATOMIC_BASE<int*>* vp; vp->compare_exchange_weak(exp, &b)`，C++98 严格档 `-pedantic-errors -Wall -Wextra -Werror`）默认/`-DCXX14_FORCE_LOCK_BACKEND`/`-DCXX14_FORCE_SYNC_BACKEND` 三后端编译运行通过（`ok1=1 ok2=0 now_is_b=1 exp_is_b=1`）；修复后 `noexcept_all` 仍 1335/0；入库用例 `VolatilePointerBaseCompareExchangeWeakDelegatesStrong`。
- **定级说明**：不属 C++14 std API（`atomic<T*>` 正常），非异常规范问题，故记 **P2** 并修复；若 lead 按“公开兼容基类可编译性”口径重定级为 P1/邻接 P0，证据与最小 diff（1 行实现改动）在上述行号，随时可调。

### 4.2 P2-2（测试）：新增 4 个文件（见 §6、§9）

- `tests/unit/atomic/atomic_exception_spec_test.cpp`（C++98，6 TEST）
- `tests/cxx14/atomic/atomic_cxx14_noexcept_test.cpp`（C++14 标准模式，4 TEST）
- `tests/cxx14/atomic/atomic_cxx14_traits_test.cpp`（C++14 标准模式，5 TEST；铁面测试整改新增，见 §9）
- `tests/negative/atomic/neg_conversion_member_pointer_const_form.cpp`（锁定 1.1.4 B2 边界；`NEG-EXPECT: cannot convert|cannot initialize|incompatible`，`NEG-LINE` 在 `&atomic<int>::operator int` 行；GCC 与 Clang 错误措辞均命中）

## 5. P1 / B 登记与 docs 债（写范围外）

| 编号 | 项 | 本轮处置 |
|---|---|---|
| B1（1.1.4 编号；契约中为 D1–D4） | D 类初始化族不提供：`atomic_flag(bool)`、`ATOMIC_FLAG_INIT`、`ATOMIC_VAR_INIT`、`atomic_init`（C++20 废弃口径；默认构造确定值取代） | 延续，不改；异常规范不适用（不存在的 API）；既有负向用例 4 条继续锁定 |
| B2（1.1.4 编号） | 单一 `operator T() const volatile` ⇒ std C++14 的 `T (atomic<T>::*)() const` 成员指针形态不可取得（1.1.4 P0 修复代价） | 延续，不改；新增负向用例 `neg_conversion_member_pointer_const_form.cpp` 锁定；正向成员指针 `() const volatile` 形态（整型/bool/指针）由单元测试 `SingleConstVolatileConversionMemberPointerForm` 锁定 |
| docs 债（写范围外） | ① `docs/test-contract/atomic.md` §3 陈旧：标题“16 条”、表 14 行（含已删除的 `neg_volatile_atomic_store_not_provided.cpp` D4）、漏 2 条实存用例；§1 写“unit 8 TU/44 TEST”过期（现 13 TU）；B1–B6 编号与 1.1.4 报告不一致（契约 B2=`atomic_flag` 默认 clear，1.1.4 报告 B2=成员指针）；② `tests/cxx14/README.md` 仍写“仅 type_traits”，现注册 14 TU（13 type_traits + 1 atomic）；③ 负向 atomic 现 16 条（新增 1 条），契约/汇总表待同步 | 未改（跨模块/汇总轮）；建议 lead 汇总轮统一同步契约表、README 与 B 编号 |

## 6. 变更文件

| 文件 | 动作 | 说明 |
|---|---|---|
| `include/cxx14/atomic/atomic.hpp` | 修改 | P2-1：`CXX14_ATOMIC_BASE<T*>` volatile `compare_exchange_weak` 改委托 `compare_exchange_strong` + 注释（L1686–1697） |
| `tests/unit/atomic/atomic_exception_spec_test.cpp` | 新增 | C++98 单元测试（6 TEST）：12 整型特化 + bool/指针/flag + 自由函数 + trait + 单一 cv 转换成员指针 + 基类 volatile weak |
| `tests/cxx14/atomic/atomic_cxx14_noexcept_test.cpp` | 新增 | C++14 标准模式 `noexcept`/trait 对拍（4 TEST，static_assert 编译期对拍 + 运行期对拍） |
| `tests/negative/atomic/neg_conversion_member_pointer_const_form.cpp` | 新增 | 负向用例：锁定 B2 成员指针 `() const` 形态不可取得 |
| `tests/cxx14/atomic/atomic_cxx14_traits_test.cpp` | 新增 | 铁面整改：C++14 trait 对拍（5 TEST：nothrow 族/可构造可赋值可析构/拷贝移动 cv 转换/文档化分支边界/兼容基类） |
| `tests/unit/atomic/*`（6 文件）、2 个支持头、`tests/cxx14/atomic/atomic_cxx14_noexcept_test.cpp` | 修改 | 铁面整改：删宏/旧 support/闸门/`#if`，std 对拍迁 cxx14，恢复直接断言；见 §9 |
| `docs/验证/1.1.5/atomic.md` | 新增 | 本报告 |

未改：`docs/test-contract/atomic.md`、`tests/CMakeLists.txt`、`tests/cxx14/README.md`、`include/cxx14/detail/platform/**`、其它模块文件。

## 7. 构建与验证（串行，`-j2`）

```bash
# 1) 配置（build 目录在 worktree 外 /home/honor/桌面/tmp/）
cmake -S /home/honor/桌面/tmp/cxx14-115-worktrees/atomic \
      -B /home/honor/桌面/tmp/cxx14-115-build-atomic -G Ninja -DCMAKE_BUILD_TYPE=
# 输出：单元 257 个 TU，集成 17 个 TU，回归 41 个 TU，C++14 标准模式 14 个 TU
#       cxx14 标准模式精确性探针：A3=1 A4_move=1 A4_nothrow=1

# 2) 仅构建本模块 13 unit + 1 cxx14 目标（含新增 2 个测试），-j2 → 34/34 步成功，0 告警
cmake --build /home/honor/桌面/tmp/cxx14-115-build-atomic --target \
  cxx14_test_cxx14_atomic_atomic_cxx14_noexcept_test \
  cxx14_test_unit_atomic_atomic_exception_spec_test \
  cxx14_test_unit_atomic_atomic_arithmetic_test \
  cxx14_test_unit_atomic_atomic_basic_ops_test \
  cxx14_test_unit_atomic_atomic_compatibility_test \
  cxx14_test_unit_atomic_atomic_concurrency_test \
  cxx14_test_unit_atomic_atomic_flag_test \
  cxx14_test_unit_atomic_atomic_lockfree_test \
  cxx14_test_unit_atomic_atomic_pointer_test \
  cxx14_test_unit_atomic_atomic_types_test \
  cxx14_test_unit_atomic_const_volatile_test \
  cxx14_test_unit_atomic_implicit_test \
  cxx14_test_unit_atomic_ref_boundary_test \
  cxx14_test_unit_atomic_special_members_test -j2

# 3) 模块测试
ctest --test-dir /home/honor/桌面/tmp/cxx14-115-build-atomic \
      -L cxx14_module_atomic -j2 --output-on-failure
# 100% tests passed, 0 tests failed out of 14（含新增 2 个；cxx14_std14 1 项）

# 4) 负向用例（全量 atomic 目录）
python3 tools/run_negative_tests.py --repo . --module atomic --jobs 2 --filter atomic
# 16 项，FAIL 0 项（新增 neg_conversion_member_pointer_const_form.cpp PASS）

# 5) 仓库守卫
python3 tools/check_license_headers.py   # total=855 self=787 bad=0
python3 tools/check_test_includes.py     # PASS（0 细粒度/detail include）
python3 tools/test_purity.py             # 8 项，FAIL 0
```

严格档 / 跨编译器（均为 `-pedantic-errors -Wall -Wextra -Werror`，0 告警）：

| 检查 | 命令要点 | 结果 |
|---|---|---|
| 单元测试 C++98 | `g++ -std=c++98 -I include -isystem third_party/googletest/{include,.} -I tests -c tests/unit/atomic/atomic_exception_spec_test.cpp` | 通过 |
| 单元测试 C++98 | 同上 `clang++` | 通过 |
| C++14 测试 | `g++ -std=c++14 ... -c tests/cxx14/atomic/atomic_cxx14_noexcept_test.cpp`（此前）及 Clang 同 | 通过 |
| `noexcept_all` 探针 | `g++`/`clang++ -std=c++14 -O0 -I include noexcept_all.cpp && ./a.out` | 均 `CHECKS=1335 DIFFS=0` |
| 负向错误措辞 | `clang++ -std=c++98 -c -I include tests/negative/atomic/neg_conversion_member_pointer_const_form.cpp` | `cannot initialize ...`（命中 NEG-EXPECT）；GCC C++14 为 `cannot convert ...` |
| 三后端 | `p2_base_weak.cpp`：默认 / `-DCXX14_FORCE_LOCK_BACKEND` / `-DCXX14_FORCE_SYNC_BACKEND` | 3/3 编译运行通过 |

说明：本机编译器为 GCC 13.3 / Clang 18.1（非 1.1.4 报告的 GCC 15 / Clang 22）；三机 O2 严格验证未在本任务执行，按计划书由总验证轮执行。铁面测试整改后的严格档/构建/ctest 结果见 §9。

## 8. 跨模块发现 / 风险 / 1.1.6 交接

- **跨模块**：`detail/atomic/atomic_futex.hpp`、`CXX14_ATOMIC_FUTEX_UNSIGNED*`、`detail::refcount_ops` / `atomic_ref_*` 供 `future`/`shared_ptr`/`thread`/`smart_ptr` 使用；均无异常规范变更（GCC 6.4 对 futex 内部设施同样不加 `noexcept`）。`X = CXX14_ATOMIC_BASE<T*>` volatile weak 修复只增可编译性，不改变任何已有可用代码语义。
- **风险**：① `atomic<T*>::compare_exchange_weak` 为 weak-as-strong（标准允许；性能语义非异常规范面，1.1.4 已如此）；② 新增 cxx14 测试依赖 `CXX14_ENABLE_CXX14_TESTS`（AUTO 探测）；无 C++14 编译器的平台不注册该 TU，unit + 负向用例仍覆盖 noexcept 面；③ B2 负向用例在未来若决定提供 C++14 专属 `operator T() const` 时需同步调整（注释已写明）；④ 本地工具链为 GCC 13 / Clang 18，旧 GCC 4.4 / MSVC 未实测，但 `throw()` 语法为 C++98 标准、后端文件未改，且 `detail/platform` 无异常规范记号。
- **1.1.6 交接**：atomic 的异常规范面（noexcept/throw、`is_nothrow_*`、成员指针 cv 形态、D 类初始化族）已闭环；后续轮次若涉及 `atomic_futex` 公开化、`explicit`/constexpr 或 `memory_order` 扩展，请先核对 B1（D 类）/B2（单一 cv 转换）与契约编号差异；负向 atomic 计数现为 16（新增 1 条），契约 §3 需同步。

> **五机汇总轮补充 2（2026-12-19，MSVC）**：新增 C++14 测试 `check_pointer_ops<const int*>` 在 MSVC x64/x86 触发 `msvc_atomic.hpp` 既有指针 ops 的 `reinterpret_cast` 失败（`void* volatile*`/`void*` 无法承接 cv 限定指针）。已由 lead 在 `include/cxx14/detail/platform/compiler/msvc_atomic.hpp` 的 `ops<_Tp*>` 中用 `_to_void_ptr`/`_from_void_ptr`/`_as_void_ptr_to_ptr` 安全转换修复（支持 `atomic<const int*>`，不改语义/布局；GCC/Clang 路径不变）；该文件归 umbrella-version 共享平台层，umbrella-version 报告已同步登记。

## 9. 铁面测试整改（1.1.5，task-63）

> 本节是铁面测试规范整改后的**最终测试面口径**。前文 §4.2/§6/§7 的测试数量、旧 support helper/能力闸门/旧机跳过等表述以本节为准；被删宏/闸门不再存在。

- **规则与边界**：G1 范围（atomic/bitset/cstdint/cstddef）测试只经公开聚合头、直接断言、无 `#if`（仅 include guard）/平台/编译器/标准分支、无 `tests/support` 旧 helper、无 `cxx14::detail` 内部名；std 对拍只在 `tests/cxx14/<module>/`；不弱化既有断言；库缺陷只报不改 `include/`（本轮 G1 无库缺陷改动需求）。
- **迁移/删除/新增计数（atomic 范围）**：
  - 删除：`CXX14_EXPECT_TRAIT_*` 86 处、`CXX14_TEST_*` 1 处、旧 `tests/support` include 4 处、非 guard `#if` 2 处（HEAD 计数 → 现 0）。
  - 迁移：`tests/unit/atomic/atomic_exception_spec_test.cpp` 的 19 条类类型 `is_nothrow_*` 精确断言由能力闸门宏改为**直接断言**（现代/旧编译器同值；不再跳过）；`atomic_pointer_test.cpp`、`atomic_types_test.cpp`、`implicit_test.cpp`、`ref_boundary_test.cpp`、`special_members_test.cpp` 的 std 对拍/辅助依赖迁至 cxx14 TU 或改为本库侧直接断言；`atomic_types_test.cpp` 的 `ValueTypeAndDifferenceType` 补 `EXPECT_TRUE((cxx14::is_same<cxx14::atomic_int::value_type, int>::value));`（恢复标准强制项）；`atomic_exception_spec_test.cpp` 整型特化/自由函数 2 个 TEST 补运行期 `EXPECT_EQ` 探针。
  - 新增 C++14 TU：`tests/cxx14/atomic/atomic_cxx14_traits_test.cpp`（331 行；5 TEST/5 EXPECT/141 static_assert）：`AtomicCxx14Traits.NothrowTraitsMatchStd`、`NothrowConstructibleAssignableAndDestructibleMatchStd`、`CopyMoveCvAndConversionTraitsMatchStd`、`DocumentedBranchBoundaries`、`CompatBaseContract`；以 `std::` 对拍 `is_nothrow_default_constructible/constructible/assignable/destructible/copy_*/move_*` 等，经公开聚合头，无 `tests/support` 依赖。
  - `tests/cxx14/atomic/atomic_cxx14_noexcept_test.cpp`：删 `NOEXCEPT_EQ` 宏（原 151 处），全部展开为显式 `static_assert(noexcept(std::expr) == noexcept(cxx14::expr), "...")`；4 TEST/34 EXPECT/156 static_assert（700 行）。
  - 支持头：`support_atomic_thread_handshake.hpp`、`support_atomic_traits.hpp` 去旧 helper 依赖、guard 改 `CXX14_TESTS_*`；`atomic_traits_test` 的 `ATOMIC_NOEXCEPT_EQ` 宏删除、5 个 TEST 各加直接 `EXPECT_*`。
  - 断言计数（改动文件，HEAD→NOW）：EXPECT 581→595、static_assert 7→297、TEST 38→42（10 个 atomic 范围文件，含新增 traits TU；以 `grep`/diff 统计）。
- **验证（本机 Ubuntu aarch64，g++ 13.3.0 / clang++ 18.1.3）**：
  - 严格档语法（全部 45 个 G1 测试文件，两编译器 × C++98/C++14，`-pedantic-errors -Wall -Wextra -Werror -fsyntax-only`）：g++ **0 fail**、clang++ **0 fail**（脚本 `/home/honor/桌面/tmp/cxx14-iron-probes/g1/g1_strict_all.sh`，日志 `strict-all-{g++,clang++}.log`）。
  - 构建/ctest（`/home/honor/桌面/tmp/cxx14-iron-builds/g1-{gcc,clang}`，重建 G1 41 个目标）：两编译器 build_rc=0、0 warning，`ctest -R "^cxx14_test_(unit_(atomic|bitset|cxx14_cstd(def|int)_)|cxx14_(atomic|bitset|cstdint|cstddef)_)"`：gcc **41/41 PASS**、clang **41/41 PASS**（含 atomic 13 unit + 2 cxx14）。
  - 闸门：gate WIP `tools/test_purity.py --repo .` 全仓 1263 违规中 **G1 范围 0 违规**（非 G1：smart_ptr/error/README/container/CMakeLists/cxx14 regression 等，归对应 owner）；日志 `/home/honor/桌面/tmp/cxx14-iron-probes/g1/purity-final.log`。
- **风险/剩余**：① 本机无旧 GCC4.4/Clang3.4 真机；其 C++98 单测可移植性已按测试侧规则改写，C++14 TU 仅在支持 C++14 的编译器注册（CMake/README 规则归 gate owner）；② `tests/support` 旧 helper、README、`tests/CMakeLists.txt`、负向 `tests/negative/cxx14/**` 及契约表不在 G1 写范围（由 gate/G6/lead 处理）；③ 前文 MSVC 指针修复注记仍有效（库侧 `msvc_atomic.hpp`，由 lead 修，未在本轮改动）；④ 旧 P2-2 所列 cap/能力分档表述作废。
