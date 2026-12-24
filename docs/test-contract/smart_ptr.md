# smart_ptr 模块测试契约（test-contract）

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## §0 模块概述

| 项 | 内容 |
|---|---|
| 模块 | `smart_ptr`（聚合头 `#include <cxx14/smart_ptr/smart_ptr.hpp>`） |
| 公开头文件 | `include/cxx14/smart_ptr/smart_ptr.hpp`（36 行）、`include/cxx14/smart_ptr/shared_ptr.hpp`（1014 行）、`include/cxx14/smart_ptr/shared_ptr_atomic.hpp`（329 行）、`include/cxx14/smart_ptr/shared_ptr_base.hpp`（2413 行）、`include/cxx14/smart_ptr/unique_ptr.hpp`（1419 行）；共 **5** 个公开头（排除 `detail/`；合计 5211 行；1.1.9 含 F3 复核后实测） |
| 测试目录 | `tests/unit/smart_ptr/`（15 个测试 TU / **163 个 TEST** + 1 个辅助 TU `shared_ptr_test_allocation.cpp`；另回归 4 TU / 4 TEST）；`tests/cxx14/smart_ptr/`（**8 TU / 47 TEST**；1.1.9 新增 2-TU 链接/ODR 用例 3 文件 / 5 TEST；1.1.10 新增属性 TU `smart_ptr_cxx14_attr_traits_test.cpp` / 4 TEST）；`tests/negative/smart_ptr/`（**34 条负向用例**；1.1.9 新增 3 条、1.1.10 新增 NEG-36/37/38 三条 C++14；1.1.11 负向测试修订：38→34，N3 删除 NEG-22/NEG-26/NEG-27/NEG-28 四条内部实现细节，N1 26 条 + N2 8 条保留并重分类）；跨模块断言见 `tests/integration/` |
| 契约维护 | 本轮测试重写同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；1.1.6 复核同步（task-137）：§0 行数/测试计数、§1 测试列与 U 组注记、§3 负向 24 例、§6 计数、§11 复核；1.1.7 接口属性同步（task-164）：§0 行数/计数、§1 测试列与 1.1.7 注记、§3 负向 28 例、§6 计数、§12 接口属性复核；1.1.8 标准属性/对齐/TLS 同步（task-199）：§0 行数/计数、§1 测试列与 1.1.8 注记、§3 负向 32 例、§6 计数、§13 接口属性复核；1.1.9 声明/链接/ODR 同步（task-218）：§0 行数/计数、§1 新增 L 组 6 行与测试列、§3 负向 34 例、§6 计数、§7 边界、§14 声明/链接/ODR 复核；1.1.9 F3 复核修复（发布前）：§0 行数/计数（35 例）、§1 L4 注、§3 NEG-35、§6 计数、§14；1.1.10 类型/成员/模板属性同步（task-238）：§0 行数/计数、§1 新增 T 组 4 行与测试列、§3 负向 38 例、§6 计数、§7 边界第 10 项、§15 属性复核；1.1.11 负向测试修订（task-260）：§0 计数、§1 S9/S14/S15/A2/U16 注记、§3 负向 34 例与 N1/N2/N3 分类、§6 计数、§12 B-1/B-3 备注、§16 负向修订复核 |
| 完成状态 | **1.1.11 负向测试修订（task-260，承接 1.1.10 task-238）**：契约 **57 行（A 16 / B 41 / C 0 / D 0）**（行集未变）；`tests/unit/smart_ptr/` 15 个测试 TU（+1 辅助 TU）/**163 TEST**；`tests/cxx14/smart_ptr/` **8 TU / 47 TEST**；回归 4 TU / 4 TEST；负向 **34 条**（1.1.11：N1 26 / N2 8，N3 删除 4）；契约对账 `python3 tools/check_contract_refs.py --repo . --module smart_ptr`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module smart_ptr --gate` 输出为准 |
| A/B/C/D | A 类 16 行、B 类 41 行、C 类 0 行、D 类 0 行（共 57 行；1.1.9 新增 L 组 6 行：L1–L5 为 A、L6 为 B；1.1.10 新增 T 组 4 行：T1–T3 为 A、T4 为 B） |

公开头（`include/cxx14/smart_ptr/`）：

| 头文件 | 行数 | 内容 | 契约覆盖 |
|---|---|---|---|
| `smart_ptr.hpp` | 36 | 聚合头（include type_traits/move/variadic/atomic + 三个实体头） | 仅聚合转发（0 可执行行，见覆盖率说明） |
| `unique_ptr.hpp` | 1419 | `unique_ptr<T>` / `unique_ptr<T[]>` / `default_delete`（实现于 `detail/default_delete.hpp`，1.1.10 P0-1 `= default`）/ `make_unique` / 比较 / `hash<unique_ptr>`（1.1.9 P0-1 补 `__hash_base` 继承） | 本文 §1 U 组、L2、T1–T2 |
| `shared_ptr_base.hpp` | 2413 | `bad_weak_ptr` / `__shared_ptr` / `__weak_ptr` / 控制块 / `__sp_array_delete` / `__make_shared` 族 / `__sp_unique_ptr_convertible_enable`（1.1.9 P0-3）/ `__sp_unique_ptr_tag` 私有默认构造与前置声明（1.1.9 F3） | 本文 §1 S/B 组、L3–L4 |
| `shared_ptr.hpp` | 1014 | `shared_ptr` / `weak_ptr` / `enable_shared_from_this` / `owner_less` / cast / make_shared / allocate_shared / hash / less（1.1.9 P0-2 删 `owner_before` 转发器、P0-3 约束） | 本文 §1 S 组、L3–L4 |
| `shared_ptr_atomic.hpp` | 329 | shared_ptr 原子自由函数（load/store/exchange/compare_exchange_weak/strong + `_Sp_locker`） | 本文 §1 A 组 |

> 行数为 1.1.6 复核实测（`wc -l`，2026-12-21；见 `docs/验证/1.1.6/smart_ptr.md` §1.1）；1.1.7 复核实测 36/1017/329/2330/1420 = 5132（`wc -l`，2026-12-21；见 `docs/验证/1.1.7/smart_ptr.md` §1.1）；1.1.8 复核实测 36/1017/329/**2363**/1420 = **5165**（`wc -l`，2026-12-22；P0 修复使 `shared_ptr_base.hpp` +36/-3 行；见 `docs/验证/1.1.8/smart_ptr.md` §1.1）；1.1.9 复核实测 36/**1014**/329/**2387**/**1419** = **5185**（`wc -l`，2026-12-23；P0-1/P0-2/P0-3 三头合计 +35/-15 行；见 `docs/验证/1.1.9/smart_ptr.md` §0/§1）；1.1.9 F3 复核后实测 36/**1014**/329/**2413**/**1419** = **5211**（`wc -l`，2026-12-23；`shared_ptr_base.hpp` F3 标签私有化/前置声明 +27/-1 行；三头合计 +62/-16 行）。 1.1.10 复核实测公开头 36/1014/329/**2413**/**1419** = **5211**（`wc -l`，2026-12-24；公开头未改；`include/cxx14/smart_ptr/detail/default_delete.hpp` 156 行，1.1.10 P0-1 +19 行，`= default` 仅 `CXX14_TT_CXX11` 档；见 `docs/验证/1.1.10/smart_ptr.md` §1/§3）。
>
> 纯 C++98 单一口径：本模块头文件没有标准版本宏分档分支；`nullptr` 统一为 `_Sp_nullptr_t*` 标记类型。1.1.6 补充：`std::nullptr_t` 识别按类型本身（`_Is_nullptr_t`：`is_fundamental && !is_void && !is_arithmetic`）自然分档——C++98 无该类型、恒不参与重载；C++14 仅 `std::nullptr_t` 为真，开放 `unique_ptr(nullptr_t)` 构造族（见 §1 U 组注记与 §11）。
> **1.0.3 公开面收缩**：该标记类型收进 `detail::smart_ptr::nullptr_t`，`cxx14::nullptr_t` 不提供（cstddef 契约 #20）；shared_ptr/unique_ptr 的空指针构造与比较语义不变。

A/B/C/D 分类（与 `docs/API分析/15-smart_ptr.md` 一致）：

- **A（语义等价）**：`allocator_traits` / `pointer_traits` / `uses_allocator` / `allocator_arg` /
  `static|dynamic|const_pointer_cast` / `get_deleter` / `uninitialized_copy_n` / `owner_less` /
  `hash`/`less` 特化 / `swap`。
- **B（有界近似）**：`unique_ptr` / `shared_ptr` / `weak_ptr` / `bad_weak_ptr` /
  `enable_shared_from_this` 为 C++98 自实现；C++14 右值移动改用 `cxx14::tag<T>` 载体
  （`p = cxx14::move(q)`）；`make_shared`/`allocate_shared`/`make_unique` 变参展开为
  0~8 元固定重载（9 元起为负向用例）；无 `noexcept`（用文档化异常保证替代）。
- **C（本库不提供，负向固化）**：`memory_order` 形式原子函数（`atomic_load_explicit` 等）、
  `memory_order` 形参、`cxx14::nullptr_t`（公开面收缩，cstddef 契约 #20）；C++17 `weak_from_this`。
  （1.1.11：`volatile` 重载不属 C 类政策——C++14 标准与 GCC 6.4 本就没有 volatile 重载，NEG-19 纠正为 N1。）
- **D（已删除/不提供，负向固化）**：`auto_ptr`、`get_temporary_buffer`/`return_temporary_buffer`、
  `raw_storage_iterator`、`shared_ptr::unique()`（C++14 有，C++17 弃用/C++20 移除，项目 D 类政策不提供）。

已知环境边界（**只登记不修**）：

- `shared_ptr<void>` 的 `-m32` / GCC 5.4 行为差异（R4 已登记）；
- fancy pointer（自定义 `pointer` 类型）支持有界：仅 `pointer_traits` 不支持的形态；
- `weak_ptr` + `enable_shared_from_this` 的构造顺序边（未绑定 owner 时 `shared_from_this`
  抛 `bad_weak_ptr`，属标准行为而非缺陷）。

---

## §1 接口契约表

列说明：`#` 编号；`签名` 精简签名；`类` A/B/C/D；`条款` C++14 标准段；
`语义` 期望可观察行为；`边界/差异` 已知差异；`测试` 用例（`TEST(TU名, 用例名)` 简写）。
全部行为均已由黑盒 gtest TU 覆盖（`tests/unit/smart_ptr/` 15 个测试 TU / 163 条 TEST + 1 个辅助 TU，`tests/cxx14/smart_ptr/` 8 TU / 47 TEST，回归 4 TU / 4 TEST；证据列由 `// CONTRACT:` 标记回填）。

### U 组：`unique_ptr` / `default_delete` / `make_unique`（[unique.ptr]）

| # | 签名 | 类 | 条款 | 语义 | 边界/差异 | 测试 |
|---|---|---|---|---|---|---|
| U1 | `unique_ptr<T>::unique_ptr()` | B | [unique.ptr.single.ctor]/1 | 空指针；`get()==nullptr`；解引用/-> 前置条件非空 | `default_delete` 必须可默认构造；1.1.6：`unique_ptr()` 补声明级 `constexpr`（非字面类型，不可常量求值，B-2） | `unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, default_construct)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_constexpr_nullptr_test.cpp:TEST(SmartPtrCxx14Nullptr, UniquePtrSingleNullptrTraitsAndReset)` |
| U2 | `unique_ptr<T>::unique_ptr(pointer)` | B | /2 | 接管指针；`*p` 为所接管值；`operator bool` 真 | 不放宽到 `T*`→`unique_ptr` 隐式转换（负向 NEG-03）；1.1.7：多态基类经 `unique_ptr` 虚派发与经基类指针删除（虚析构） | `unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, pointer_construct_and_observers)`；`unit/smart_ptr/smart_ptr_virtual_dispatch_test.cpp:TEST(SmartPtrVirtualDispatch, UniquePtrPolymorphicDeleteAndConvertingMove)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_virtual_override_final_test.cpp:TEST(SmartPtrCxx14VirtualOverride, PolymorphicDeleteAndDispatchThroughSmartPointers)` |
| U3 | `unique_ptr(pointer, D)` | B | /3 | 接管 + 删除器；析构调用删除器恰好 1 次 | 删除器拷贝不得抛（异常安全例外） | `unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, pointer_with_deleter_calls_exactly_once)` |
| U4 | `unique_ptr(tag<unique_ptr>&&)` | B | /4 | 移动后源为空、目标保留指针/删除器 | C++98 载体 `cxx14::move`；移动构造无条件 `noexcept`（C++98 `throw()`），删除器拷贝抛异常→terminate、不传播（1.1.5 起，B-12）；异常路径死亡测试在 d74c9f92 后由 U7 `move_assign_throwing_deleter_copy_terminates` 与 U8 `reset_throwing_deleter_terminates` 覆盖（MSVC 不在 ctor-initializer 抛异常时强制 terminate）；noexcept 声明由 `tests/cxx14/smart_ptr/smart_ptr_noexcept_test.cpp:TEST(SmartPtrNoexcept, UniquePtrConstructionMoveDestroy)` 锁定；1.1.8：tag 移动构造删除器对齐保持（`Del64` 64 对齐；§13） | `unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, move_construct_and_assign)`；`integration/sequence_pipeline_test.cpp:TEST(SequencePipeline, MoveOnlyOwnersTransferredThroughContainerAndSort)`；tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp:TEST(SmartPtrCxx14Align, UniquePtrOverAlignedDeleterStorage) |
| U5 | `unique_ptr(tag<unique_ptr<Up,Ep>>&&)` | B | /5 | 派生→基转换移动（删器可转换）；源空 | 数组→单对象转换必须被拒绝（负向）；1.1.7：转换移动后经基类指针删除调用派生虚析构 | `unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, converting_move)`；`unit/smart_ptr/smart_ptr_virtual_dispatch_test.cpp:TEST(SmartPtrVirtualDispatch, UniquePtrPolymorphicDeleteAndConvertingMove)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_virtual_override_final_test.cpp:TEST(SmartPtrCxx14VirtualOverride, PolymorphicDeleteAndDispatchThroughSmartPointers)` |
| U6 | `~unique_ptr()` | B | /6 | 非空则删除器调用；不泄漏 | 删除器不得抛；1.1.7：`unique_ptr<Base>` 持派生对象经基类指针删除调用派生虚析构 | `unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, destructor_releases_owned_object)`；`integration/xintegration_move_chain_test.cpp:TEST(IntegrationMoveChain, UniqueToSharedOwnershipAcrossSortedContainer)`；`unit/smart_ptr/smart_ptr_virtual_dispatch_test.cpp:TEST(SmartPtrVirtualDispatch, UniquePtrPolymorphicDeleteAndConvertingMove)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_virtual_override_final_test.cpp:TEST(SmartPtrCxx14VirtualOverride, PolymorphicDeleteAndDispatchThroughSmartPointers)` |
| U7 | `operator=(tag<unique_ptr>)` / 转换赋值 | B | [unique.ptr.single.asgn] | 先删除旧值再接管；源空；转换赋值支持派生→基 | 同 U5 边界；移动赋值无条件 `noexcept`（C++98 `throw()`）：目标旧值先删除，删除器复制赋值抛异常→terminate、不传播（1.1.5 起，B-12）；1.1.8：移动赋值后删除器对齐保持（`Del64`；§13） | `unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, move_assign_deletes_old_then_adopts)`；`unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, move_assign_throwing_deleter_copy_terminates)`；tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp:TEST(SmartPtrCxx14Align, UniquePtrOverAlignedDeleterStorage) |
| U8 | `reset(pointer)` / `reset(nullptr_t)` | B | [unique.ptr.single.modifiers]/1-2 | 释放旧值、接管新值；`reset()` 置空 | 删除器抛异常时旧值已先释放，`reset` 无条件 `noexcept`（C++98 `throw()`）→terminate、不传播（1.1.5 起，B-12）；1.1.6：新测试覆盖 `reset()`/`reset(nullptr)` 空态语义（`unique_ptr<int>` / `unique_ptr<int[]>`） | `unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, release_reset_swap)`；`unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, reset_throwing_deleter_terminates)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_constexpr_nullptr_test.cpp:TEST(SmartPtrCxx14Nullptr, UniquePtrSingleNullptrTraitsAndReset)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_constexpr_nullptr_test.cpp:TEST(SmartPtrCxx14Nullptr, UniquePtrArrayNullptrTraitsAndReset)`；tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp:TEST(SmartPtrCxx14Attr, ExceptionSpecificationsMatchGCC64Reference) |
| U9 | `release()` | B | /3 | 返回裸指针并置空，不删除 | — | `unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, release_returns_pointer_without_deleting)` |
| U10 | `get()` / `get_deleter()` | B | /4-5 | 返回存储指针/删除器引用 | 删除器类型匹配 | `unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, get_deleter)` |
| U11 | `operator*` / `operator->` / `operator bool` | B | [unique.ptr.single.observers] | 解引用；安全布尔（if/!/&& 上下文） | 空解引用为 UB（断言失败臂登记为防御性不可达） | `unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, bool_and_deref_contexts)`；tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp:TEST(SmartPtrCxx14Attr, ExceptionSpecificationsMatchGCC64Reference) |
| U12 | `swap(unique_ptr&)` | B | [unique.ptr.single.modifiers]/4 | 交换指针+删除器 | — | `unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, swap_exchanges_pointer_and_deleter)` |
| U13 | 6 种比较（含 nullptr 两侧） | B | [unique.ptr.single.asgn]/1-13 | 与 `get()` 的内建指针比较一致；空=空 | C++98 侧用统一指针比较实现 | `unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, comparisons)`；`unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, comparisons_across_types)` |
| U14 | `unique_ptr<T[]>` 全部成员 | B | [unique.ptr.runtime] | 数组元素析构 `delete[]`；`operator[]`；`operator bool`；转换移动 | `unique_ptr<T[N]>`（已知边界）不提供（负向 NEG-07）；1.1.6：C++14 补 `unique_ptr<T[]>(nullptr)` / `(nullptr, D)` 构造与声明级 `constexpr`（B-2、B-3） | `unit/smart_ptr/unique_ptr_array_test.cpp:TEST(UniquePtrArray, default_construct)`；`unit/smart_ptr/unique_ptr_array_test.cpp:TEST(UniquePtrArray, pointer_construct_index_and_bool)`；`unit/smart_ptr/unique_ptr_array_test.cpp:TEST(UniquePtrArray, pointer_with_deleter_and_get_deleter)`；`unit/smart_ptr/unique_ptr_array_test.cpp:TEST(UniquePtrArray, move_construct_and_assign)`；`unit/smart_ptr/unique_ptr_array_test.cpp:TEST(UniquePtrArray, converting_move_preserves_array_delete)`；`unit/smart_ptr/unique_ptr_array_test.cpp:TEST(UniquePtrArray, release_and_reset)`；`unit/smart_ptr/unique_ptr_array_test.cpp:TEST(UniquePtrArray, swap)`；`unit/smart_ptr/unique_ptr_array_test.cpp:TEST(UniquePtrArray, destructor_uses_delete_array)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_constexpr_nullptr_test.cpp:TEST(SmartPtrCxx14Nullptr, UniquePtrArrayNullptrTraitsAndReset)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_constexpr_nullptr_test.cpp:TEST(SmartPtrCxx14Nullptr, FancyPointerDeleterNullptrConstruction)` |
| U15 | `default_delete<T>` / `default_delete<T[]>` | B | [unique.ptr.dltr] | 单对象 `delete`；数组 `delete[]`；可转换构造 | 函数指针删除器静态断言（负向）；1.1.6：默认构造补 `constexpr`（可常量求值，P0-1）；转换构造保持非 constexpr（B-5） | `unit/smart_ptr/unique_ptr_array_test.cpp:TEST(UniquePtrArray, default_delete_single_and_array)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_constexpr_nullptr_test.cpp:TEST(SmartPtrCxx14Constexpr, DefaultDeleteConstexprAndDeleteBehavior)` |
| U16 | `make_unique<T>(args...)` 0~8 元 | B | [unique.ptr.create] | 构造 `unique_ptr<T>`；0 元值初始化；抛出时 new 表达式回滚；**v8.1：`cxx14::ref(x)`/`cref(x)` 实参解包**（支持 `ctor(T&)`），0~8 元均生效 | 9 元起不提供（负向 NEG-23；1.1.11 判 N2：C++14 变参工厂无上限，本库 C++98 载体固定 0~8 元，B 类边界，替代=拆分 ≤8 元或直接 `new`）；非 wrapper 实参仍按 `const&` 转发；tag<T> 载体原样透传 | `unit/smart_ptr/unique_ptr_make_test.cpp:TEST(UniquePtrMakeUnique, zero_args_value_initializes)`；`unit/smart_ptr/unique_ptr_make_test.cpp:TEST(UniquePtrMakeUnique, arities_one_to_eight)`；`unit/smart_ptr/unique_ptr_make_test.cpp:TEST(UniquePtrMakeUnique, ref_unwraps_to_mutable_lvalue)`；`unit/smart_ptr/unique_ptr_make_test.cpp:TEST(UniquePtrMakeUnique, cref_unwraps_to_const_lvalue)`；`unit/smart_ptr/unique_ptr_make_test.cpp:TEST(UniquePtrMakeUnique, raw_lvalue_forwarded_by_const_reference)`；`unit/smart_ptr/unique_ptr_make_test.cpp:TEST(UniquePtrMakeUnique, ctor_throw_rolls_back_allocation)` |
| U17 | `make_unique<T[]>(n)` | B | /2 | `new T[n]()` 值初始化数组 | 已知边界数组 `T[N]` 禁用（负向） | `unit/smart_ptr/unique_ptr_array_test.cpp:TEST(UniquePtrArray, make_unique_array_value_initializes)` |
| U18 | 成员 `unique_ptr<T,D>::get_deleter()`（成员函数，非自由函数） | B | [unique.ptr.single.observers]/5 | 删除器类型匹配时返回成员删除器地址（`D` 为引用/函数指针删除器见 §1 边界）；C++14 `std::get_deleter` 亦只对 `shared_ptr` 提供自由函数，`std::unique_ptr` 无同名自由函数 | — | `unit/smart_ptr/unique_ptr_test.cpp:TEST(UniquePtr, get_deleter)` |

> **1.1.6 复核注记（`unique_ptr(nullptr_t)` 对齐；不新增 A/B 行）**：C++14 标准 [unique.ptr.single.ctor]/2 与 [unique.ptr.special.ctor]/2 要求 `constexpr unique_ptr(nullptr_t)`（GCC 6.4 `unique_ptr.h:204,494`；数组 2 参经 `__safe_conversion_raw` 的 `is_same<_Up, nullptr_t>` 一格 `:415-425`）；1.1.6 按 **P0-2** 补齐主模板/数组/数组 2 参三形态（非 explicit、声明级 `constexpr`、`noexcept`），形参只识别 `std::nullptr_t`（`_Is_nullptr_t`）。本表 U1/U8/U14/U15 行覆盖其可观察语义与操作面，新增证据见上述各「测试」列与 `tests/cxx14/smart_ptr/smart_ptr_cxx14_constexpr_nullptr_test.cpp`（568 行 / 6 TEST / 13 处 `// CONTRACT:` 标记）；C++98 模式无 `std::nullptr_t`，形态集合不变（§0 注记、B-4）。copy-init / 按值返回仍不成立（B-1；`unique_ptr<T> p = nullptr;` 仍报私有拷贝构造错误）；`is_literal_type<unique_ptr>` 仍为 false、不产生常量求值（B-2），仅声明级对齐。

### S 组：`shared_ptr` / `weak_ptr` / `enable_shared_from_this` / 创建（[util.smartptr]）

| # | 签名 | 类 | 条款 | 语义 | 边界/差异 | 测试 |
|---|---|---|---|---|---|---|
| S1 | `shared_ptr()` | B | [util.smartptr.shared.const]/1 | 空、`use_count()==0`、`!p` | —；1.1.6：`shared_ptr()` 补声明级 `constexpr`（B-2） | `unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, default_construct)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_constexpr_nullptr_test.cpp:TEST(SmartPtrCxx14Nullptr, SharedPtrAndWeakPtrNullptrState)` |
| S2 | `shared_ptr(Y*)` / `shared_ptr(nullptr_t)` | B | /2, /8 | 新建控制块、`use_count==1`；`T` 可为 `void`；`T[]` 走 `delete[]` | `T[]` 由 `__sp_array_delete`（BUG-SMARTPTR-001 回归）；1.1.6：`shared_ptr(nullptr_t)` 补声明级 `constexpr`（B-2）；1.1.7：`shared_ptr<Base>` 经基类指针虚派发/虚析构（raw new、`allocate_shared`、`make_shared` 三路径）；1.1.8：over-aligned 删除器/控制块对齐保持（§13） | `unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, raw_pointer_construct)`；`unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, void_element_type_from_conversion)`；`unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, array_element_type_uses_delete_array)`；`unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, int_array_pointer_construct)`；`unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, raw_pointer_construct_bad_alloc_releases_pointer)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_constexpr_nullptr_test.cpp:TEST(SmartPtrCxx14Nullptr, SharedPtrAndWeakPtrNullptrState)`；`unit/smart_ptr/smart_ptr_virtual_dispatch_test.cpp:TEST(SmartPtrVirtualDispatch, SharedPtrPolymorphicDeleteAndDispatch)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_virtual_override_final_test.cpp:TEST(SmartPtrCxx14VirtualOverride, PolymorphicDeleteAndDispatchThroughSmartPointers)`；tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp:TEST(SmartPtrCxx14Align, SharedPtrOverAlignedDeleterControlBlock) |
| S3 | `shared_ptr(Y*, D)` / `(Y*, D, A)` / `(nullptr_t, D)` / `(nullptr_t, D, A)` | B | /3-4, /9-10 | 接管指针+删除器（+分配器）；删器调用 1 次；**空指针常量亦可**（BUG-SMARTPTR-003 回归） | 分配器须满足 allocator_traits | `unit/smart_ptr/shared_ptr_deleter_alloc_test.cpp:TEST(SharedPtrDeleter, pointer_with_deleter)`；`unit/smart_ptr/shared_ptr_deleter_alloc_test.cpp:TEST(SharedPtrDeleter, pointer_with_deleter_and_allocator)`；`unit/smart_ptr/shared_ptr_deleter_alloc_test.cpp:TEST(SharedPtrDeleter, null_pointer_with_deleter)`；`unit/smart_ptr/shared_ptr_deleter_alloc_test.cpp:TEST(SharedPtrDeleter, reference_deleter)`；`unit/smart_ptr/shared_ptr_deleter_alloc_test.cpp:TEST(SharedPtrDeleter, deleter_ctor_allocator_failure_calls_deleter)` |
| S4 | 复制/移动/tag 移动/转换构造 | B | /5, /13-20 | 共享计数 +1；移动后源空；`shared_ptr<Base>(shared_ptr<Derived>)` 地址调整 | C++98 用 `tag<shared_ptr>` | `unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, copy_construct_and_assign)`；`unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, move_construct_and_assign)`；`unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, converting_construct_and_assign)`；`unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, copy_assign_overwrites_existing_owner)`；`unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, empty_copy_and_assign)`；`integration/xintegration_move_chain_test.cpp:TEST(IntegrationMoveChain, UniqueToSharedOwnershipAcrossSortedContainer)` |
| S5 | `shared_ptr(const weak_ptr<Y>&)` | B | /14 | 过期 weak 抛 `bad_weak_ptr`；存活则 +1 | 异常安全：不泄漏控制块；1.1.7：`expired_weak` 异常类型经 `bad_weak_ptr` 虚析构/覆盖与 `std::exception` 层级；1.1.8：`shared_ptr(const weak_ptr&)` 保持非 `noexcept`（过期抛 `bad_weak_ptr`；负向 NEG-31 守护） | `unit/smart_ptr/weak_ptr_test.cpp:TEST(WeakPtr, shared_from_weak)`；`unit/smart_ptr/smart_ptr_virtual_dispatch_test.cpp:TEST(SmartPtrVirtualDispatch, ExpiredWeakAndUnownedFromThisThrowBadWeakPtr)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_virtual_override_final_test.cpp:TEST(SmartPtrCxx14VirtualOverride, ExpiredWeakThrowsAsExceptionHierarchy)`；tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp:TEST(SmartPtrCxx14Attr, ExceptionSpecificationsMatchGCC64Reference) |
| S6 | `shared_ptr(unique_ptr&&)` | B | /24-25 | 接管 unique_ptr（含数组形态、引用删除器）；`use_count==1` | 左值 unique_ptr 必须拒绝（负向 NEG-08） | `unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, unique_ptr_interop)`；`unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, unique_ptr_array_interop)`；`unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, unique_ptr_reference_deleter_interop)`；`integration/xintegration_move_chain_test.cpp:TEST(IntegrationMoveChain, UniqueToSharedOwnershipAcrossSortedContainer)` |
| S7 | 别名构造 `shared_ptr(const shared_ptr<Y>&, T*)` | B | /17 | `get()==r.get()` 或别名指针；共享计数 | 空别名（`get()==nullptr`）合法 | `unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, aliasing_construct)`；`unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, aliasing_keeps_owner_alive)` |
| S8 | `~shared_ptr()` / `reset()` / `reset(Y*)` 系列 | B | /26-29 | 计数递减；0 时删除；`reset` 换新控制块 | —；1.1.7：经基类指针删除（虚析构）覆盖 `reset`/析构路径 | `unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, reset_series)`；`unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, destructor_releases_last_owner)`；`integration/xintegration_move_chain_test.cpp:TEST(IntegrationMoveChain, UniqueToSharedOwnershipAcrossSortedContainer)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_constexpr_nullptr_test.cpp:TEST(SmartPtrCxx14Nullptr, SharedPtrAndWeakPtrNullptrState)`；`unit/smart_ptr/smart_ptr_virtual_dispatch_test.cpp:TEST(SmartPtrVirtualDispatch, SharedPtrPolymorphicDeleteAndDispatch)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_virtual_override_final_test.cpp:TEST(SmartPtrCxx14VirtualOverride, PolymorphicDeleteAndDispatchThroughSmartPointers)` |
| S9 | `get()` / `operator bool` / `operator*` / `operator->` / `use_count()` | B | /30-34 | 观察器；`use_count` 为当前共享数（`long`） | `shared_ptr::unique()` 不提供（D 类政策；1.1.11 判 N2：C++14 合法成员、C++17 弃用/C++20 移除，替代 `use_count() == 1`；负向 NEG-17） | `unit/smart_ptr/shared_ptr_test.cpp:TEST(SharedPtr, observers)`；`integration/sequence_pipeline_test.cpp:TEST(SequencePipeline, SharedOwnershipSurvivesSortFindAndClear)` |
| S10 | `swap` / `owner_before` / `owner_less` | B | [util.smartptr.shared.cmp], [util.smartptr.ownerless] | 同一控制块 owner_before 双向 false；严格弱序 | — | `unit/smart_ptr/shared_ptr_cast_compare_owner_test.cpp:TEST(SharedPtrOrder, swap_exchanges_owners)`；`unit/smart_ptr/shared_ptr_cast_compare_owner_test.cpp:TEST(SharedPtrOrder, owner_before_same_and_different_blocks)`；`unit/smart_ptr/shared_ptr_cast_compare_owner_test.cpp:TEST(SharedPtrOrder, owner_less)` |
| S11 | 6 种比较（同型/异型/nullptr 两侧） | B | [util.smartptr.shared.cmp]/1-13 | 按存储指针比较；异型比较用 `common_type<_Tp1*,_Tp2*>::type`（**BUG-SMARTPTR-002 回归**） | MI 下同一对象必须 `==` 且不可 `<` | `unit/smart_ptr/shared_ptr_cast_compare_owner_test.cpp:TEST(SharedPtrOrder, comparisons_same_and_cross_type)`；`unit/smart_ptr/shared_ptr_cast_compare_owner_test.cpp:TEST(SharedPtrOrder, comparisons_against_nullptr)`；`unit/smart_ptr/shared_ptr_cast_compare_owner_test.cpp:TEST(SharedPtrOrder, mi_aliases_compare_consistently)` |
| S12 | `static\|dynamic\|const_pointer_cast` | A | [util.smartptr.shared.cast] | 共享计数、指针转换；`dynamic_pointer_cast` 失败返回空 | — | `unit/smart_ptr/shared_ptr_cast_compare_owner_test.cpp:TEST(SharedPtrOrder, pointer_casts)` |
| S13 | `get_deleter<T>(const shared_ptr<Y>&)` | A | [util.smartptr.shared.obs]/6 | 删除器类型匹配返回地址；不匹配/空返回 0 | — | `unit/smart_ptr/shared_ptr_deleter_alloc_test.cpp:TEST(SharedPtrDeleter, get_deleter_matches_type)`；`unit/smart_ptr/shared_ptr_deleter_alloc_test.cpp:TEST(SharedPtrDeleter, get_deleter_absent_on_inplace_block)`；`unit/smart_ptr/shared_ptr_deleter_alloc_test.cpp:TEST(SharedPtrDeleter, get_deleter_absent_on_plain_control_block)` |
| S14 | `make_shared<T>(args...)` 0~8 元 | B | [util.smartptr.shared.create] | 单次分配（inplace 控制块）；`use_count==1`；元素构造抛异常时分配回滚；**v8.1：`cxx14::ref(x)`/`cref(x)` 实参解包**——`ref` 解包为 `T&`（可绑定 `ctor(T&)`），`cref` 解包为 `const T&`，0~8 元均生效 | 1.1.7：final 元素类经 `make_shared` 路径正常工作；9 元起不提供（负向 NEG-24；1.1.11 判 N2：C++14 变参工厂无上限，本库 C++98 载体固定 0~8 元，B 类边界，替代=拆分 ≤8 元或显式 `shared_ptr<T>(new T(...))`）；1 元裸非 const 左值经 `_Ref_arg` 解包转发（HUNT-MEMORY-REF-001，支持 `ctor(T&)`，与 C++14 完美转发等价）；2~8 元非 wrapper 实参仍按 `const&` 转发（C++98 无转发引用，B 类边界）；tag<T> 载体原样透传；1.1.8 对齐：in-place 缓冲按 `aligned_storage` 1..256 桶保证 `alignof(T)`（`alignas(32/64/128/256)` 实测满足）；`alignas(>256)` 桶外编译期硬失败（负向 NEG-29）；`make_shared` 非 `noexcept` | `unit/smart_ptr/shared_ptr_make_test.cpp:TEST(SharedPtrMake, zero_args_value_initializes)`；`unit/smart_ptr/shared_ptr_make_test.cpp:TEST(SharedPtrMake, arities_one_to_eight)`；`unit/smart_ptr/shared_ptr_make_test.cpp:TEST(SharedPtrMake, ref_unwraps_to_mutable_lvalue)`；`unit/smart_ptr/shared_ptr_make_test.cpp:TEST(SharedPtrMake, cref_unwraps_to_const_lvalue)`；`unit/smart_ptr/shared_ptr_make_test.cpp:TEST(SharedPtrMake, bare_lvalue_constructs_mutable_ref_target)`；`unit/smart_ptr/shared_ptr_make_test.cpp:TEST(SharedPtrMake, ctor_throw_propagates)`；`unit/smart_ptr/shared_ptr_make_test.cpp:TEST(SharedPtrMake, control_block_shares_object_allocation)`；`unit/smart_ptr/shared_ptr_make_test.cpp:TEST(SharedPtrMake, ctor_throw_through_public_factory_arities)`；`integration/sequence_pipeline_test.cpp:TEST(SequencePipeline, SharedOwnershipSurvivesSortFindAndClear)`；`unit/smart_ptr/smart_ptr_virtual_dispatch_test.cpp:TEST(SmartPtrVirtualDispatch, SharedPtrPolymorphicDeleteAndDispatch)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_virtual_override_final_test.cpp:TEST(SmartPtrCxx14VirtualOverride, PolymorphicDeleteAndDispatchThroughSmartPointers)`；tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp:TEST(SmartPtrCxx14Align, FactoryAlignmentWithinAlignedStorageBuckets) |
| S15 | `allocate_shared<T>(A, args...)` 0~8 元 | B | [util.smartptr.shared.create] | **必须调用用户分配器**（allocate/deallocate 各 1 次；construct/destroy 钩子）；v8.1：`ref/cref` 实参解包同 S14 | 分配器 rebind 到控制块类型；1 元裸非 const 左值经 `_Ref_arg` 解包转发（HUNT-MEMORY-REF-001）；2~8 元非 wrapper 实参 `const&` 转发（B 类边界）；**1.1.7 P0**：`_Sp_alloc_rebind` 由继承改为成员组合转接（`CXX14_DETAIL_FINAL` 分配器不再触发派生 final 基类硬错误）；final 空分配器走 `_Sp_ebo_helper` 的 `CXX14_DETAIL_IS_FINAL` 路径；1.1.8 对齐：`alignas(32/64/128/256)` 经对齐分配器均满足 `alignof(T)`；`alignas(>256)`（如 512）因控制块 `_Sp_counted_ptr_inplace::_M_storage` 依赖 `aligned_storage` 1..256 桶而编译期硬失败，与 make_shared 同边界（负向 NEG-30；1.1.11 更正旧文「512 走 new_allocator over-aligned 分支」不实描述：allocate_shared 仍走 inplace 控制块缓冲）；9 元起不提供（同 S14，1.1.11 判 N2，替代=拆分或显式构造） | `unit/smart_ptr/shared_ptr_deleter_alloc_test.cpp:TEST(SharedPtrDeleter, allocate_shared_uses_allocator_hooks)`；`unit/smart_ptr/shared_ptr_deleter_alloc_test.cpp:TEST(SharedPtrDeleter, allocate_shared_allocation_failure_propagates)`；`unit/smart_ptr/shared_ptr_deleter_alloc_test.cpp:TEST(SharedPtrDeleter, allocate_shared_ctor_throw_rolls_back)`；`unit/smart_ptr/shared_ptr_deleter_alloc_test.cpp:TEST(SharedPtrDeleter, allocate_shared_forwards_bare_lvalue_to_mutable_ref)`；`unit/smart_ptr/shared_ptr_make_test.cpp:TEST(SharedPtrMake, allocate_shared_arities_zero_to_eight)`；`unit/smart_ptr/shared_ptr_make_test.cpp:TEST(SharedPtrMake, allocate_shared_unwraps_ref_and_cref)`；`unit/smart_ptr/shared_ptr_make_test.cpp:TEST(SharedPtrMake, ctor_throw_through_public_factory_arities)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_virtual_override_final_test.cpp:TEST(SmartPtrCxx14Final, FinalAllocatorAndDeleterPaths)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_virtual_override_final_test.cpp:TEST(SmartPtrCxx14VirtualOverride, PolymorphicDeleteAndDispatchThroughSmartPointers)`；tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp:TEST(SmartPtrCxx14Align, FactoryAlignmentWithinAlignedStorageBuckets) |
| S16 | `weak_ptr()` / 从 shared/weak 构造 / tag 移动 / operator= / reset / swap | B | [util.smartptr.weak.const], [util.smartptr.weak.assign] | 不增 shared 计数；weak 计数管理控制块生命周期 | 初始化顺序边：未绑定 owner 的 `shared_from_this` 抛 `bad_weak_ptr`；1.1.6：`weak_ptr()` 与 `__weak_ptr()` 补声明级 `constexpr`（B-2）；1.1.7：过期 weak 构造 `shared_ptr` 的 `bad_weak_ptr` 可按 `bad_weak_ptr`/`std::exception` 捕获 | `unit/smart_ptr/weak_ptr_test.cpp:TEST(WeakPtr, default_construct_and_reset)`；`unit/smart_ptr/weak_ptr_test.cpp:TEST(WeakPtr, construct_from_shared_and_weak)`；`unit/smart_ptr/weak_ptr_test.cpp:TEST(WeakPtr, assignment_and_swap)`；`unit/smart_ptr/weak_ptr_test.cpp:TEST(WeakPtr, tag_move_construct)`；`unit/smart_ptr/weak_ptr_test.cpp:TEST(WeakPtr, weak_count_keeps_control_block_alive)`；`unit/smart_ptr/weak_ptr_test.cpp:TEST(WeakPtr, unowned_shared_from_this_throws_bad_weak_ptr)`；`unit/smart_ptr/weak_ptr_test.cpp:TEST(WeakPtr, cross_type_assignment_overwrites_existing)`；`unit/smart_ptr/weak_ptr_test.cpp:TEST(WeakPtr, empty_copy_assign_and_tag_move)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_constexpr_nullptr_test.cpp:TEST(SmartPtrCxx14Nullptr, SharedPtrAndWeakPtrNullptrState)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_constexpr_nullptr_test.cpp:TEST(SmartPtrCxx14Nullptr, EnableSharedFromThisConstexprAndOwnerPaths)`；`unit/smart_ptr/smart_ptr_virtual_dispatch_test.cpp:TEST(SmartPtrVirtualDispatch, ExpiredWeakAndUnownedFromThisThrowBadWeakPtr)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_virtual_override_final_test.cpp:TEST(SmartPtrCxx14VirtualOverride, ExpiredWeakThrowsAsExceptionHierarchy)`；tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp:TEST(SmartPtrCxx14Tls, ThreadLocalSmartPtrObjectsArePerThreadAndDestroyedOnExit) |
| S17 | `weak_ptr::lock()` | B | [util.smartptr.weak.obs]/4 | 过期返回空 `shared_ptr`（不抛）；存活 +1 | — | `unit/smart_ptr/weak_ptr_test.cpp:TEST(WeakPtr, lock_semantics)` |
| S18 | `weak_ptr::expired()` / `use_count()` / `owner_before()` | B | /1-3 | 过期判定/计数/owner 序 | —；1.1.6：`weak_ptr::expired()/use_count()` 为声明级 `constexpr` 观察器（B-2） | `unit/smart_ptr/weak_ptr_test.cpp:TEST(WeakPtr, expired_count_and_owner_before)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_constexpr_nullptr_test.cpp:TEST(SmartPtrCxx14Nullptr, SharedPtrAndWeakPtrNullptrState)` |
| S19 | `enable_shared_from_this<T>` | B | [util.smartptr.enab] | `shared_from_this()`（含 const）返回既有 owner 的 `shared_ptr`；raw `new` 与 `make_shared` 两条路径 | 非 owner 调用为 UB（不测试）；1.1.6：`enable_shared_from_this()` 补声明级 `constexpr`（B-2）；1.1.7：final `enable_shared_from_this` 派生类经 `allocate_shared` 正常绑定 owner（`CXX14_DETAIL_IS_FINAL` EBO 路径） | `unit/smart_ptr/weak_ptr_test.cpp:TEST(WeakPtr, enable_shared_from_this_make_shared)`；`unit/smart_ptr/weak_ptr_test.cpp:TEST(WeakPtr, enable_shared_from_this_raw_and_const)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_constexpr_nullptr_test.cpp:TEST(SmartPtrCxx14Nullptr, EnableSharedFromThisConstexprAndOwnerPaths)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_virtual_override_final_test.cpp:TEST(SmartPtrCxx14VirtualOverride, ExpiredWeakThrowsAsExceptionHierarchy)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_virtual_override_final_test.cpp:TEST(SmartPtrCxx14Final, FinalEmptyDeleterWithUniquePtrAndEsftOwnership)`；`unit/smart_ptr/smart_ptr_virtual_dispatch_test.cpp:TEST(SmartPtrVirtualDispatch, ExpiredWeakAndUnownedFromThisThrowBadWeakPtr)` |
| S20 | `bad_weak_ptr` | B | [util.smartptr.weak.bad] | 继承 `std::exception`；`what()` 非空；catch 可捕 | 文案不绑定；1.1.7：`what()` 与虚析构标 `CXX14_DETAIL_OVERRIDE`（C++14 展开、C++98 空；错签名拒绝由负向 NEG-25 锁定），虚析构经基类指针删除、`what()` 经基类指针/成员指针虚派发；1.1.8：`what()`/虚析构 `noexcept` 两编译器锁定（NEG-32 守护 `what()`）；`__throw_bad_weak_ptr` 补 `CXX14_NORETURN` + `-fno-exceptions` 下 `abort()`（对齐 GCC 6.4 `bits/shared_ptr_base.h:78` `_GLIBCXX_THROW_OR_ABORT`）；弱构造保持非 `noexcept`（NEG-31 守护） | `unit/smart_ptr/weak_ptr_test.cpp:TEST(WeakPtr, bad_weak_ptr_type)`；`unit/smart_ptr/smart_ptr_virtual_dispatch_test.cpp:TEST(SmartPtrVirtualDispatch, BadWeakPtrVirtualDestructorThroughBasePointer)`；`unit/smart_ptr/smart_ptr_virtual_dispatch_test.cpp:TEST(SmartPtrVirtualDispatch, BadWeakPtrWhatDispatchesThroughMemberPointer)`；`unit/smart_ptr/smart_ptr_virtual_dispatch_test.cpp:TEST(SmartPtrVirtualDispatch, ExpiredWeakAndUnownedFromThisThrowBadWeakPtr)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_virtual_override_final_test.cpp:TEST(SmartPtrCxx14VirtualOverride, BadWeakPtrOverridesAndVirtualDestructor)`；`tests/cxx14/smart_ptr/smart_ptr_cxx14_virtual_override_final_test.cpp:TEST(SmartPtrCxx14VirtualOverride, ExpiredWeakThrowsAsExceptionHierarchy)`；tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp:TEST(SmartPtrCxx14Attr, ExceptionSpecificationsMatchGCC64Reference)；tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp:TEST(SmartPtrCxx14Attr, PublicSurfaceIsUsableWithoutAttributeConsumption) |
| S21 | `hash<shared_ptr>` / `less<shared_ptr>` | A | [util.smartptr.hash], [util.smartptr.less] | `hash` 按 `get()`；`less` 严格弱序 | 特化存在性与一致性 | `unit/smart_ptr/shared_ptr_cast_compare_owner_test.cpp:TEST(SharedPtrOrder, hash_uses_stored_pointer)`；`unit/smart_ptr/shared_ptr_cast_compare_owner_test.cpp:TEST(SharedPtrOrder, less_uses_stored_pointer)` |

### A 组：`shared_ptr` 原子自由函数（[util.smartptr.shared.atomic]）

| # | 签名 | 类 | 条款 | 语义 | 边界/差异 | 测试 |
|---|---|---|---|---|---|---|
| A1 | `atomic_is_lock_free(const shared_ptr<T>*)` | A | /1 | 本实现（自旋锁池）恒 false；`__shared_ptr` 形态同理 | 与 GCC 语义一致（非 lock-free）；1.1.8：`atomic_is_lock_free` 保持非 lock-free 语义，链接 pthread 时返回 false（C++14 `noexcept` 声明；测试断言 false） | `unit/smart_ptr/smart_ptr_internal_atomic_test.cpp:TEST(SmartPtrAtomic, atomic_is_lock_free_false)`；tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp:TEST(SmartPtrCxx14Attr, PublicSurfaceIsUsableWithoutAttributeConsumption) |
| A2 | `atomic_load(const shared_ptr<T>*)` | A | /3 | 原子读回拷贝、计数 +1 | 无 `_explicit`/`memory_order` 形态（C 类政策；负向 NEG-18/20；1.1.11 判 N2：C++14 有 `*_explicit`/memory_order，本库单序政策不提供，替代=非 explicit 恒 seq_cst 形态）；无 volatile 重载（负向 NEG-19，1.1.11 纠为 N1：C++14/GCC 6.4 本就无 volatile 重载） | `unit/smart_ptr/smart_ptr_internal_atomic_test.cpp:TEST(SmartPtrAtomic, atomic_load_copies)` |
| A3 | `atomic_store(shared_ptr<T>*, shared_ptr<T>)` | A | /4 | 原子写；旧值释放 | 同上 | `unit/smart_ptr/smart_ptr_internal_atomic_test.cpp:TEST(SmartPtrAtomic, atomic_store_replaces_and_releases)` |
| A4 | `atomic_exchange(shared_ptr<T>*, shared_ptr<T>)` | A | /5 | 返回旧值 | 同上 | `unit/smart_ptr/smart_ptr_internal_atomic_test.cpp:TEST(SmartPtrAtomic, atomic_exchange_returns_old)` |
| A5 | `atomic_compare_exchange_weak/strong(shared_ptr<T>*, shared_ptr<T>*, shared_ptr<T>)` | A | /6-7 | 相等（owner 相同）则替换返回 true，否则把当前值写入 expected 返回 false；`_Sp_locker` 双键按地址定序避免死锁 | 同上 | `unit/smart_ptr/smart_ptr_internal_atomic_test.cpp:TEST(SmartPtrAtomic, atomic_compare_exchange_strong_semantics)`；`unit/smart_ptr/smart_ptr_internal_atomic_test.cpp:TEST(SmartPtrAtomic, atomic_compare_exchange_weak_semantics)`；`unit/smart_ptr/smart_ptr_internal_atomic_test.cpp:TEST(SmartPtrAtomic, internal_shared_ptr_atomic_family)`；`unit/smart_ptr/smart_ptr_internal_atomic_test.cpp:TEST(SmartPtrAtomic, compare_exchange_with_aliased_expected)`；`unit/smart_ptr/smart_ptr_internal_atomic_test.cpp:TEST(SmartPtrAtomic, locker_distinct_keys_both_orders)` |

### B 组：`bad_weak_ptr` / 控制块辅助 / 库内公开入口

| # | 签名 | 类 | 条款 | 语义 | 边界/差异 | 测试 |
|---|---|---|---|---|---|---|
| B1 | `__shared_ptr<T,Lp>` / `__weak_ptr<T,Lp>` | B | 实现细节（公开头内） | 三档锁策略 `_S_single/_S_mutex/_S_atomic` 的控制块构造/拷贝/weak 计数/销毁 | 非标准接口，供平台抽象测试 | `unit/smart_ptr/smart_ptr_internal_atomic_test.cpp:TEST(SmartPtrInternal, lock_policy_control_blocks)`；`unit/smart_ptr/smart_ptr_internal_atomic_test.cpp:TEST(SmartPtrInternal, control_block_default_destroy)`；`unit/smart_ptr/smart_ptr_internal_atomic_test.cpp:TEST(SmartPtrInternal, bool_dummy_member_pointer_invocation)`；`unit/smart_ptr/smart_ptr_internal_atomic_test.cpp:TEST(SmartPtrInternal, single_policy_release_without_weak_refs)`；`unit/smart_ptr/smart_ptr_internal_atomic_test.cpp:TEST(SmartPtrInternal, single_policy_multiple_weak_releases)` |
| B2 | `__make_shared<T,Lp>` / `__allocate_shared<T,Lp>` | B | 实现细节 | `__shared_ptr` 形态的 make/allocate（0~8 元） | 非标准接口 | `unit/smart_ptr/smart_ptr_internal_atomic_test.cpp:TEST(SmartPtrInternal, internal_make_and_allocate_shared)`；`unit/smart_ptr/smart_ptr_internal_atomic_test.cpp:TEST(SmartPtrInternal, internal_factory_ctor_throws)` |
| B3 | `__sp_array_delete` | B | 实现细节 | `shared_ptr<T[]>` 裸指针路径的 `delete[]` 删除器 | BUG-SMARTPTR-001 修复载体 | `unit/smart_ptr/smart_ptr_internal_atomic_test.cpp:TEST(SmartPtrInternal, sp_array_delete)` |

### L 组：1.1.9 声明 / 链接 / ODR（2-TU 用例与公开语义）

> 1.1.9 复核（task-218）：新增 L1–L6 共 6 行（L1–L5 为 A、L6 为 B），与 2-TU 链接/ODR 用例 `tests/cxx14/smart_ptr/smart_ptr_cxx14_linkage_test.cpp` + `smart_ptr_cxx14_linkage_test_tu2.cpp`（`<stem>_test_*.cpp` 自动链接，不改 CMake）+ 2 条 C++14 负向（NEG-33/NEG-34）成对；P0-1/P0-2/P0-3 三项已修，详见 §14 与 `docs/验证/1.1.9/smart_ptr.md`。

| # | 签名 | 类 | 条款 | 语义 | 边界/差异 | 测试 |
|---|---|---|---|---|---|---|
| L1 | 公开 inline/函数模板/类模板成员/成员函数跨 TU 同一实体 | A | [basic.def.odr]/6, /12 | 同一特化在两个 TU 取址相同；`make_shared`/`make_unique`/cast/`atomic_is_lock_free`/`swap`/非成员比较/`owner_before`/`hash`/`less`/`get`/`use_count`/`release` 逐项地址相等；跨 TU 调用语义一致 | 无内部链接/匿名命名空间副本；`owner_before` 基类成员重载取址为 `__shared_ptr<int>` 成员指针（B1 实现细节） | `tests/cxx14/smart_ptr/smart_ptr_cxx14_linkage_test.cpp:TEST(SmartPtrCxx14Linkage, InlineTemplatesAndMembersShareOneAddressAcrossTUs)` |
| L2 | `hash<unique_ptr<T,D>>` 的 C++14 Hash 嵌套类型与哈希值 | A | [unord.hash], [unique.ptr.special]；GCC 6.4 `bits/unique_ptr.h:760-761` | `argument_type`＝`unique_ptr<T,D>`、`result_type`＝`size_t`（含 `T[]` 与显式默认删除器）；哈希值按 `get()` 存储指针计算，与 `hash<int*>`/`hash<shared_ptr>` 对齐 | **P0-1 修复**：此前未继承 `__hash_base`，两 typedef 缺失；`unique_ptr<T[]>` 按 `element_type*` 存储指针哈希（GCC 6.4 用 `_Tp*`，B 边界，值等价） | `tests/cxx14/smart_ptr/smart_ptr_cxx14_linkage_test.cpp:TEST(SmartPtrCxx14Linkage, HashUniquePtrExposesCxx14HashTypedefs)` |
| L3 | `shared_ptr<T>::owner_before`（继承 `__shared_ptr` 基类重载） | A（+B1 注） | [util.smartptr.shared.cmp]/8-13 | `shared_ptr`/`weak_ptr` 实参按控制块序比较；`__shared_ptr`/`__weak_ptr` 实参命中基类重载；同一控制块双向 false；空控制块仅要求反对称 | **P0-2 修复**：删除 `shared_ptr` 自有转发器、恢复继承（GCC 6.4 `shared_ptr` 无自有声明，`bits/shared_ptr_base.h:1447/1452`）；基类实参属 B1 实现细节；空 vs 非空次序实现定义（只断言反对称） | `tests/cxx14/smart_ptr/smart_ptr_cxx14_linkage_test.cpp:TEST(SmartPtrCxx14Linkage, SharedPtrOwnerBeforeInheritsBaseOverloads)` |
| L4 | `shared_ptr(unique_ptr&&)` / `__shared_ptr(unique_ptr&&)` 接管构造约束 | A（+B 数组边界） | [util.smartptr.shared.const]/24-25；LWG 2399；GCC 6.4 `bits/shared_ptr.h:261-264`、`bits/shared_ptr_base.h:957-966` | 仅当 `unique_ptr<Y,D>::pointer` 可转 `element_type*` 时构造；不匹配（`double*`/`const int*`/`long*`/`void*`/基类指针→派生）→ SFINAE 不可构造/不可隐式转换；`is_convertible` 一致 | **P0-3 修复**：`__sp_unique_ptr_convertible_enable` + 默认标签形参（C++98 无默认模板实参，沿用 `__sp_convertible_enable` 手法，B 边界）；`shared_ptr<T[]>` 接受 `unique_ptr<T[]>` 为本库既有扩展，GCC 6.4 以 `_Tp*` 拒绝数组（B 边界）；**F3**：默认标签 `__sp_unique_ptr_tag` 默认构造私有（拷贝公开），调用方显式 `{}` 被拒绝（负向 NEG-35） | `tests/cxx14/smart_ptr/smart_ptr_cxx14_linkage_test.cpp:TEST(SmartPtrCxx14Linkage, UniquePtrConversionConstraintsMatchLwg2399)` |
| L5 | 默认实参 / 模板默认实参跨 TU | A（+B C++98） | [unique.ptr.single.ctor], [unique.ptr.create], [util.smartptr.shared.create]；GCC 6.4 `bits/unique_ptr.h:204/494/1383` | `unique_ptr<T>` 默认 `_Dp=default_delete<T>`（数组同）；`__shared_ptr<T>` 默认 `_Lp=__default_lock_policy`；`make_shared`/`make_unique` 0 元、1 元与数组默认实参；`unique_ptr::reset(pointer = pointer())` 跨 TU 一致 | 默认实参不被吸参；`unique_ptr` 移动/转换仅 `cxx14::move`/`tag` 载体（§7.6）；C++98 默认实参由标签/默认形参手法实现（B） | `tests/cxx14/smart_ptr/smart_ptr_cxx14_linkage_test.cpp:TEST(SmartPtrCxx14Linkage, DefaultArgumentsAndTemplateDefaultsAcrossTUs)` |
| L6 | `using` 声明 / ADL / 无隐藏友元 | B | [namespace.udecl], [over.match.oper] | `using cxx14::swap; swap(a,b)` 与限定 `cxx14::swap` 可用；非成员比较运算符模板经 ADL/限定调用；`cxx14::memory::make_unique` using 声明转发 | `memory::make_unique` 为 1.1.8 既有 using 转发；无隐藏友元依赖（`swap` 经 using 声明可见）；C++98/C++14 均适用 | `tests/cxx14/smart_ptr/smart_ptr_cxx14_linkage_test.cpp:TEST(SmartPtrCxx14Linkage, DefaultArgumentsAndTemplateDefaultsAcrossTUs)` |

### T 组：1.1.10 类型 / 成员 / 模板属性（C++14 属性拼写与 GCC 6.4 对拍）

> 1.1.10 复核（task-238）：新增 T1–T4 共 4 行（T1–T3 为 A、T4 为 B），与 C++14 正向 TU `tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_traits_test.cpp`（4 TEST / 4 个 `// CONTRACT: smart_ptr:T*` 标记）及 3 条 C++14 负向（NEG-36/NEG-37/NEG-38）成对；P0-1 `default_delete` 默认构造 `= default` 已修，详见 §15 与 `docs/验证/1.1.10/smart_ptr.md`。

| # | 签名 / 属性 | 类 | 条款 / GCC 6.4 参照 | 语义 | 边界/差异 | 测试 |
|---|---|---|---|---|---|---|
| T1 | `default_delete<T>` / `default_delete<T[]>` 默认构造 `constexpr ... noexcept = default` | A | [unique.ptr.dltr.dflt]；GCC 6.4 `bits/unique_ptr.h:55-58/85-89` | C++11+ 档默认构造非用户提供：`is_trivial`/`is_trivially_default_constructible`/`is_trivially_copyable`/`is_trivially_copy_constructible`/`is_trivially_move_constructible`/`is_trivially_destructible`/`is_pod`/`is_standard_layout`/`is_literal_type`/`is_empty`/`is_nothrow_default_constructible` 与宿主 `std::default_delete` 逐项一致；`sizeof==1`/`alignof==1`；`constexpr` 对象、运行期单对象/数组删除 | **P0-1 修复**：1.1.9 及以前为 `{ }` 用户提供空体（C++14 下 `is_trivial`/`is_pod`/`is_literal_type` 等失败）；C++98 无 `= default`，保留 `{ }` 近似（B 边界，§7.10） | `tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_traits_test.cpp:TEST(SmartPtrCxx14AttrTraits, DefaultDeleteDefaultCtorIsTrivialLiteralAndNoexcept)` |
| T2 | `default_delete<T>` / `default_delete<T[]>` 转换构造 `is_convertible<_Up*, _Tp*>` / `is_convertible<_Up(*)[], _Tp(*)[]>` 约束 | A | [unique.ptr.dltr.dflt]；GCC 6.4 `bits/unique_ptr.h:62-66/110-114` | 仅当删除器指针可隐式转换时参与重载；派生→基、`T*`→`const T*`、`T[]`→`const T[]`、`int*`→`const int*` 允许；反向（去 const/降派生/跨类型/数组↔单对象/`double*`→`int*`）被剔除（SFINAE/无匹配函数）；运行期删除经虚析构、`const` 删除器、数组 `delete[]` | 实现用类模板 `_Conv_enable` 默认模板实参垫片表达同一约束（C++98 载体手法，B，§7.10）；拒绝面由 NEG-36/NEG-37 锁定（`NEG-STD: c++14`） | `smart_ptr_cxx14_attr_traits_test.cpp:TEST(SmartPtrCxx14AttrTraits, DefaultDeleteConversionConstraintsGcc64)`；负向 NEG-36/NEG-37 |
| T3 | `unique_ptr<T[]>` 转换移动构造（`unique_ptr<U[]>`→`unique_ptr<T[]>`）约束 | A | [unique.ptr.runtime.ctor]；GCC 6.4 `bits/unique_ptr.h:752-764` | 仅当 `U(*)[]` 可转 `T(*)[]` 时参与；元素 `const` 限定允许（`T[]`→`const T[]`）、去 const 拒绝、跨类型/数组↔单对象拒绝；`unique_ptr<Base[]>` 不得接管 `unique_ptr<Derived[]>`；`const T[]` 目标接受 `T[]`、裸指针构造正反；运行期 `delete[]` 计数 | 数组不协变是标准强制面；GCC 6.4 与宿主 std 同拒绝；拒绝面由 NEG-38 锁定（`NEG-STD: c++14`） | `smart_ptr_cxx14_attr_traits_test.cpp:TEST(SmartPtrCxx14AttrTraits, UniquePtrArrayConversionConstraintsGcc64)`；负向 NEG-38 |
| T4 | 公开类非 `final`/非多态/无虚析构 + `bad_weak_ptr` 多态异常；空删除器/比较器/哈希 | B | GCC 6.4 公开类声明（`bits/shared_ptr.h`/`bits/shared_ptr_base.h`/`bits/unique_ptr.h`/`bits/shared_ptr_atomic.h`）；[util.smartptr.badweak] | 13 个公开类 `is_final==false`；仅 `bad_weak_ptr` `is_polymorphic` 且 `has_virtual_destructor`（`is_base_of<std::exception, bad_weak_ptr>`）；`default_delete`/`less`/`owner_less`/`hash` 为 `is_empty`；`throw bad_weak_ptr()` 经 `catch(const std::exception&)` 捕获 | 标准不要求公开类型非 final/非多态，属 GCC 6.4/ABI 对齐属性（B，不构成标准强制承诺）；`is_final` 为 C++14 库特征（宿主 std 与 GCC 6.4 同） | `smart_ptr_cxx14_attr_traits_test.cpp:TEST(SmartPtrCxx14AttrTraits, PublicClassesNonFinalAndGcc64Attributes)` |

---

## §2 双标准 oracle 差分（[test-spec §3]）

> **历史记录**：旧 `tests/unit/smart_ptr/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module smart_ptr`）。

## §3 负向测试清单（`tests/negative/smart_ptr/`，34 例）

| # | 用例 | 拒绝的语义 | NEG-EXPECT（措辞无关） |
|---|---|---|---|
| NEG-01 | `neg_unique_ptr_copy_ctor.cpp` | unique_ptr 拷贝构造 | `private\|deleted` |
| NEG-02 | `neg_unique_ptr_copy_assign.cpp` | unique_ptr 拷贝赋值 | `private\|deleted` |
| NEG-03 | `neg_unique_ptr_implicit_from_raw.cpp` | `unique_ptr<T> = T*` 隐式转换 | `no viable conversion\|conversion from` |
| NEG-04 | `neg_unique_ptr_copy_init_from_make_unique.cpp` | 拷贝初始化接收 make_unique（[N2] B2 移动载体边界：C++14 标准合法，本库 `make_unique` 返回 `cxx14::rvalue<unique_ptr>`、无真实移动构造，copy-init 落在私有拷贝构造；替代=直接初始化 `unique_ptr<X> p(make_unique<X>(...))` 或 `p = cxx14::move(q)`；`NEG-STD: c++14`） | `private\|deleted\|no viable conversion\|cannot convert` |
| NEG-05 | `neg_unique_ptr_array_copyinit_from_raw.cpp` | `unique_ptr<T[]> = T*` | `no viable conversion` |
| NEG-06 | `neg_unique_ptr_incompatible_pointer.cpp` | 不兼容指针转换 | `no matching function\|invalid conversion` |
| NEG-07 | `neg_unique_ptr_known_bound_array.cpp` | `make_unique<T[N]>`（已知边界数组） | `static_assertion<false>\|incomplete type` |
| NEG-08 | `neg_shared_ptr_from_unique_ptr_lvalue.cpp` | 从 unique_ptr 左值构造 shared_ptr | `no matching function` |
| NEG-09 | `neg_shared_ptr_implicit_from_raw.cpp` | `shared_ptr<T> = T*` 隐式转换 | `no viable conversion` |
| NEG-10 | `neg_shared_ptr_copyinit_from_weak.cpp` | 拷贝初始化自 weak_ptr（要求显式构造） | `conversion from .*weak_ptr` |
| NEG-11 | `neg_shared_ptr_incompatible_pointer.cpp` | 不兼容指针构造 | `no matching function\|conversion` |
| NEG-12 | `neg_shared_ptr_compare_wrong_raw.cpp` | `shared_ptr<T> == T*`（无裸指针比较重载；C++14 [util.smartptr.shared.cmp] 仅 shared_ptr/shared_ptr 与 nullptr_t；[N1] `NEG-STD: c++14`） | `no match for 'operator=='` |
| NEG-13 | `neg_shared_ptr_void_arrow.cpp` | `shared_ptr<void>::operator->` | `not a pointer-to-object\|member reference base` |
| NEG-14 | `neg_shared_ptr_void_deref.cpp` | `*shared_ptr<void>` | `void value not ignored` |
| NEG-15 | `neg_shared_ptr_void_from_raw.cpp` | `shared_ptr<void> = T*` 隐式转换 | `no viable conversion` |
| NEG-16 | `neg_weak_ptr_from_raw.cpp` | `weak_ptr<T> = T*` | `no viable conversion` |
| NEG-17 | `neg_smart_ptr_unique.cpp` | `shared_ptr::unique()`（D 类政策不提供；[N2] C++14 合法，替代 `use_count() == 1`；`NEG-STD: c++14`） | `is not a member\|no member named\|has no member` |
| NEG-18 | `neg_smart_ptr_atomic_explicit.cpp` | `atomic_load_explicit`（C 类政策不提供；[N2] C++14 [util.smartptr.shared.atomic] 有，本库单序政策不提供，替代非 explicit 恒 seq_cst 形态；`NEG-STD: c++14`） | `is not a member\|no member named\|no matching function` |
| NEG-19 | `neg_smart_ptr_atomic_volatile.cpp` | volatile `shared_ptr` 原子重载（[N1] C++14 [util.smartptr.shared.atomic] 与 GCC 6.4 本就没有 volatile 重载，非库政策；`NEG-STD: c++14`） | `no matching function\|invalid conversion\|discards qualifiers` |
| NEG-20 | `neg_smart_ptr_memory_order_arg.cpp` | `atomic_load(&p, order)` 两参形态（[N1] C++14 `atomic_load` 仅单形参，带 order 的只有 `*_explicit`，无匹配重载；`NEG-STD: c++14`） | `no member named\|has no member\|no matching function\|too many arguments` |
| NEG-21 | `neg_nullptr_t_not_exported.cpp` | `cxx14::nullptr_t`（C 类公开面收缩；[N2] C++98 无 nullptr_t，C++11+ 替代 `decltype(nullptr)`/`std::nullptr_t`；marker 已收 detail；`NEG-STD: c++14`） | `no member named\|has not been declared\|does not name a type` |
| NEG-23 | `neg_make_unique_nine_args.cpp` | `make_unique` 9 元实参（[N2] C++14 变参工厂无上限；本库 C++98 载体固定 0~8 元 U16 B 类边界，替代=拆分 ≤8 元或直接 `new`；`NEG-STD: c++14`） | `no matching function\|no viable\|candidate` |
| NEG-24 | `neg_make_shared_nine_args.cpp` | `make_shared` 9 元实参（[N2] C++14 变参工厂无上限；本库 C++98 载体固定 0~8 元 S14 B 类边界，替代=拆分 ≤8 元或显式 `shared_ptr<T>(new T(...))`；`NEG-STD: c++14`） | `no matching function\|no viable\|candidate` |
| NEG-25 | `neg_bad_weak_ptr_what_wrong_override.cpp` | C++14 `override` 错签名被拒绝（`bad_weak_ptr::what()` 缺 `const`，未覆盖基类虚函数；1.1.7 override 属性负向） | `does not override\|hides virtual member function` |
| NEG-29 | `neg_smart_ptr_make_shared_over_256_bucket.cpp` | `make_shared<alignas(512)>`：`aligned_storage` 1..256 桶外编译期硬失败（S14 B 类边界；[N2] 替代=显式对齐分配器+删除器或对齐 ≤256；`NEG-STD: c++14`） | `incomplete type\|implicit instantiation of undefined template\|undefined template\|invalid application of` |
| NEG-30 | `neg_smart_ptr_allocate_shared_over_256_bucket.cpp` | `allocate_shared<alignas(512)>`：控制块 `_Sp_counted_ptr_inplace::_M_storage` 依赖 `aligned_storage<512,512>`，与 make_shared 同桶外硬失败（S15 B 类边界；[N2] 替代同上；`NEG-STD: c++14`） | `incomplete type\|implicit instantiation of undefined template\|undefined template\|invalid application of` |
| NEG-31 | `neg_smart_ptr_weak_ctor_marked_noexcept.cpp` | `shared_ptr(const weak_ptr&)` 被误标 `noexcept` 的反命题守护（过期抛 `bad_weak_ptr`；S5；`NEG-STD: c++14`） | `static assertion failed\|static_assert failed\|static_assertion<false>` |
| NEG-32 | `neg_smart_ptr_bad_weak_ptr_what_not_noexcept.cpp` | `bad_weak_ptr::what()` 丢失 `noexcept` 的反命题守护（S20 / GCC 6.4 `shared_ptr_base.h:72`；`NEG-STD: c++14`） | `static assertion failed\|static_assert failed\|static_assertion<false>` |
| NEG-33 | `neg_cxx14_shared_ptr_from_unique_ptr_pointer_mismatch.cpp` | `unique_ptr<double>` → `shared_ptr<int>` 接管构造：`double*` 不可转 `int*`，须无匹配构造函数（P0-3/LWG 2399；`NEG-STD: c++14`） | `no matching function\|no matching constructor\|no viable\|cannot convert` |
| NEG-34 | `neg_cxx14_shared_ptr_from_unique_ptr_const_mismatch.cpp` | `unique_ptr<const int>` → `shared_ptr<int>` 接管构造：`const int*` 不可转 `int*`，须无匹配构造函数（P0-3/LWG 2399 经典可观察面；`NEG-STD: c++14`） | `no matching function\|no matching constructor\|no viable\|cannot convert` |
| NEG-35 | `neg_cxx14_shared_ptr_unique_ptr_brace.cpp` | `shared_ptr<Base> sp(cxx14::move(u), {})`（含直接构造表达式与数组形态）：默认标签 `__sp_unique_ptr_tag` 默认构造私有，显式 `{}` 不得填充内部标签形参（F3；旧 1.1.8、GCC 6.4、宿主 std 均拒绝；`NEG-STD: c++14`） | `private\|no matching function\|no matching constructor\|no viable\|cannot convert\|no match for\|not accessible\|inaccessible` |
| NEG-36 | `neg_cxx14_default_delete_const_mismatch.cpp` | `default_delete<int>` 不得从 `default_delete<const int>` 转换构造：`const int*` 不可转 `int*`，须被 `_Conv_enable` 剔除（T2；GCC 6.4 / 宿主 std 同拒绝；`NEG-STD: c++14`） | `no matching function\|no matching constructor\|no viable\|cannot convert\|no match for\|no type named` |
| NEG-37 | `neg_cxx14_default_delete_array_const_mismatch.cpp` | `default_delete<int[]>` 不得从 `default_delete<const int[]>` 转换构造：数组去 const 反向（`const int(*)[]` 不可转 `int(*)[]`），须被 `is_convertible<_Up(*)[], _Tp(*)[]>` 剔除（T2；GCC 6.4 / 宿主 std 同拒绝；`NEG-STD: c++14`） | `no matching function\|no matching constructor\|no viable\|cannot convert\|no match for\|no type named` |
| NEG-38 | `neg_cxx14_unique_ptr_array_derived_to_base.cpp` | `unique_ptr<Base[]>` 不得接管 `unique_ptr<Derived[]>`：数组不协变（`Derived(*)[]` 不可转 `Base(*)[]`），须无匹配构造函数，否则 `delete[]` 经基类指针释放派生数组（T3；GCC 6.4 / 宿主 std 同拒绝；`NEG-STD: c++14`） | `no matching function\|no matching constructor\|no viable\|cannot convert\|no match for\|no type named` |

> **1.1.11 负向测试修订（task-260，2026-12-24）**：负向 38 → 34 条。
> **N1（C++14 明确拒绝，保留 26 条）**：NEG-01…03、NEG-05…16、NEG-19、NEG-20、NEG-25、NEG-31…38（含本轮纠正原误分类的 NEG-12/19/20，补 `NEG-STD: c++14` 与 C++14 条款/GCC 6.4 依据）；N1 不锁定任何 C++14 合法接口。
> **N2（C++14 合法但库明确不提供或属 B 类实现边界，保留 8 条）**：NEG-04（B2 移动载体边界，见 §16.5）、NEG-17（D 类 `unique()` 政策）、NEG-18（C 类 `*_explicit`/memory_order 单序政策）、NEG-21（C 类 `cxx14::nullptr_t` 公开面收缩）、NEG-23/24（0~8 元工厂 B 边界）、NEG-29/30（`aligned_storage` 1..256 桶 B 边界）；均登记替代写法。
> **N3（旧契约/内部实现细节，删除 4 条）**：NEG-22（`cxx14::unique_ptr_detail` 内部命名空间）、NEG-26/27/28（派生内部计数块 `_Sp_counted_ptr/_deleter/_ptr_inplace`，非公开接口）。`_Sp_counted_*` 的 `final` 属性保留为内部实现细节，不再以负向用例锁定公开派生面（§12 B-3）。

运行证据（2026-12-21，1.1.6 复核）：`python3 tools/run_negative_tests.py --repo . --module smart_ptr --jobs 4 --cxx g++` 与 `--cxx clang++` → 均 **PASS 24/24**（FAIL 0）。1.1.7 复核（NEG-25…NEG-28 新增，均为 `NEG-STD: c++14`）：`python3 tools/run_negative_tests.py --repo . --module smart_ptr --jobs 4 --cxx g++` 与 `--cxx clang++` → 均 **PASS 28/28**（FAIL 0）。1.1.8 复核（NEG-29…NEG-32 新增，均为 `NEG-STD: c++14`）：`python3 tools/run_negative_tests.py --repo . --module smart_ptr --cxx g++` 与 `--cxx clang++` → 均 **PASS 32/32**（FAIL 0；2026-12-22）。1.1.9 复核（NEG-33/NEG-34 新增，均为 `NEG-STD: c++14`）：`python3 tools/run_negative_tests.py --repo . --module smart_ptr --cxx g++` 与 `--cxx clang++` → 均 **PASS 34/34**（FAIL 0；2026-12-23）。F3 复核（NEG-35 新增，`NEG-STD: c++14`）：g++ 与 clang++ 均 **PASS 35/35**（FAIL 0；2026-12-23；g++ 诊断 `__sp_unique_ptr_tag::__sp_unique_ptr_tag() is private`，clang++ 诊断 `calling a private constructor of class __sp_unique_ptr_tag`）。 1.1.10 复核（NEG-36/NEG-37/NEG-38 新增，均为 `NEG-STD: c++14`）：`python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 4 --module smart_ptr` 与 `--cxx clang++` → 均 **PASS 38/38**（FAIL 0；2026-12-24；g++ 诊断 `no matching function for call to ...default_delete<int>::default_delete(...)`/`...unique_ptr<base []>::unique_ptr(...)`，clang++ 诊断 `no matching constructor for initialization of ...`）。1.1.11 修订复核（38→34；N3 删除 NEG-22/26/27/28，N1 26 + N2 8；NEG-04/12/17/18/19/20/21/23/24/29/30 补 `NEG-STD: c++14`）：`python3 tools/run_negative_tests.py --repo . --module smart_ptr --jobs 4 --cxx g++` 与 `--cxx clang++` → 均 **PASS 34/34**（FAIL 0；2026-12-24；C++14 模式手工探针确认 NEG-04/12/17/18/19/20/21/23/24/29/30 仍按 NEG-EXPECT 拒绝）。

---

## §4 覆盖率记录（[test-spec §5]）

> **历史记录**：以下为测试重写前的覆盖率数字（旧测试体系），已失效、不再维护。
> 本轮重写后的实测以 `python3 tools/coverage_report.py --module smart_ptr --gate` 输出为准；本文件不固化新数字。

## §5 变异（先红后绿）证据（[test-spec §5.4]）

> **历史记录**：旧先红后绿（mutation）证据由已移除的变异工具采集，仅存档、不再执行；
> 本轮测试有效性由契约标记对账（§1）与覆盖率门禁（§4）承担。

## §6 完成检查清单

- [x] 契约文件（本文件）：§0–§6 完整；A/B/C/D 分类与标准条款逐条对应
- [x] 黑盒测试：`tests/unit/smart_ptr/` 15 个测试 TU / 163 条 TEST（+1 辅助 TU `shared_ptr_test_allocation.cpp`；另回归 4 TU / 4 TEST；`tests/cxx14/smart_ptr/` 8 TU / 47 TEST；1.1.10 复核实测）；只 include
      `<cxx14/smart_ptr/smart_ptr.hpp>`（或伞头），无 detail 依赖
- [x] 历史缺陷回归：SMARTPTR-001（`shared_ptr<T[]>` delete[] 析构计数 3）、
      SMARTPTR-002（MI 异型比较严格弱序，`common_type<_Tp1*,_Tp2*>`）、
      SMARTPTR-003（`shared_ptr(nullptr_t, Deleter[,Alloc])` 编译通过）
- [x] 双标准 oracle：3 组 43 例（unique_ptr 16 / shared_ptr 17 / weak+owner+atomic 10），
      参考侧 C++14 独立编译，运行期逐项比对
- [x] 负向测试：34 例全 PASS（1.1.11 通修订：N1 26 + N2 8；N3 删除 NEG-22/NEG-26/27/28 四个内部实现细节用例；保留 C/D 类不提供接口 + 语言约束拒绝 + 1.0.3 公开面收缩锁定 + 1.1.7 override/final 属性拒绝 + 1.1.8 对齐桶/异常规范守护 + 1.1.9 unique_ptr→shared_ptr 可转换性约束 + F3 `{}` 拒绝私有标签 + 1.1.10 default_delete 转换约束/unique_ptr 数组协变；2026-12-24 g++/clang++ 各 34/34）
- [x] 覆盖率：`coverage_report.py --module smart_ptr --gate` → **line 100% / branch 100%**
      （原 1013/1029 行、509/644 臂 + 87 条例外登记）
- [x] 变异：3 处注入全部 KILLED（先红后绿）
- [x] ASan/LSan：smart_ptr 全部模块测试可执行文件（`ctest -R smart_ptr` 13 个）0 error / 0 leak（见报告）
- [x] TSan：`（已归档）`（承接 task-36 harness，scale=1/3）0 data race；仓库并发路径 `smart_ptr_concurrent_paths_test` 在 TSan 构建下 0 race（见报告）
- [x] purity（全库扫描）PASS；scope matrix（1.0.x 口径：smart_ptr 13 TU 注册 = 9 单元 + 4 回归）PASS；1.1.8 当前注册目标为 25 个（15 单元 + 4 回归 + 6 cxx14，见 §13）
- [x] `ctest -R smart_ptr`：13/13 全绿（单元 9 + 回归 4；2026-12-11 于 main `519a21bf` 实测）；1.1.8 实测 25/25 全绿（15 单元 + 4 回归 + 6 cxx14，见 §13）；1.1.9 实测 26/26 全绿（15 单元 + 4 回归 + 7 cxx14，g++/clang++ 双编译器，见 §14）；1.1.10 独立 Ninja 构建实测 **27/27 全绿**（15 单元 + 4 回归 + 8 cxx14，2026-12-24，见 §15）
- [x] 库代码仅 P3-4 注释修正（`shared_ptr_atomic.hpp` 的 atomic_is_lock_free 语义注释按实测/契约 A1 改成「链接 pthread 后恒 false」），无实现/接口/语义变更；1.1.7 接口属性修复仅 `shared_ptr_base.hpp`（`CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL`、`_Sp_alloc_rebind` 组合化）；1.1.8 标准属性/对齐/TLS 审计仅 `shared_ptr_base.hpp`（`__throw_bad_weak_ptr` 补 `CXX14_NORETURN` + `-fno-exceptions` 降级 + `_M_init_ptr/_M_init_deleter` 异常块守卫；+36/-3 行，公开面 0 语义变更），见 §13；1.1.9 声明/链接/ODR 修复仅 `unique_ptr.hpp`（P0-1 `hash<unique_ptr>` 继承 `__hash_base`，+1/-2）、`shared_ptr.hpp`（P0-2 删 `owner_before` 转发器、P0-3 ctor 增约束标签形参，+9/-12）、`shared_ptr_base.hpp`（P0-3 helper + ctor 约束，+25/-1；F3 前置声明 + `__sp_unique_ptr_tag` 私有默认构造/公开拷贝/两 friend，+27/-1），三头合计 +62/-16 行，见 §14；1.1.10 类型/成员/模板属性修复仅 `detail/default_delete.hpp`（主模板与数组特化默认构造 C++11+ `= default`、C++98 保留 `{ }` 近似；+19 行；5 个公开头行数不变），见 §15
- [x] **1.1.8 标准属性/对齐/TLS（task-199）**：新增 C++14 正向 TU `tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp`（946 行 / 3 suite / 6 TEST / 69 `CONTRACT:` 标记）+ 负向 4 条（28→32）；`tests/cxx14/smart_ptr/` 6 TU / 38 TEST；两编译器严格档 6/6 PASS、负向 32/32、`ctest -R smart_ptr` 25/25、purity 16/16、contract refs 5/5；证据见 §13 与 `docs/验证/1.1.8/smart_ptr.md`
- [x] **1.1.9 声明/链接/ODR（task-218 + F3 复核）**：新增 2-TU 链接/ODR 用例 `tests/cxx14/smart_ptr/smart_ptr_cxx14_linkage_{shared.hpp,test.cpp,test_tu2.cpp}`（5 TEST / 6 `CONTRACT:` 标记覆盖 L1–L6）+ 负向 3 条（NEG-33/NEG-34/NEG-35，32→35）；P0 修复 3 项（`hash<unique_ptr>` 基类、`shared_ptr::owner_before` 继承基类重载、`unique_ptr`→`shared_ptr` 接管构造约束）+ F3（`__sp_unique_ptr_tag` 默认构造私有，`{}` 拒绝）；两编译器严格档 26/26 PASS、负向 35/35、contract refs 5/5、purity gate PASS；证据见 §14 与 `docs/验证/1.1.9/smart_ptr.md`
- [x] **1.1.10 类型/成员/模板属性（task-238）**：新增 C++14 正向 TU `tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_traits_test.cpp`（4 TEST / 4 个 `CONTRACT:` 标记覆盖 T1–T4）+ 负向 3 条（NEG-36/NEG-37/NEG-38，35→38）；P0 修复 1 项（`default_delete` 默认构造 C++11+ 档 `= default`，trivial/POD/literal/empty/nothrow 与 GCC 6.4/宿主 std 对拍）；两编译器严格档 27/27 PASS、负向 38/38、contract refs 5/5（57 行 A/B、292 标记/22 文件）、purity gate 16/16、独立 Ninja 构建 + `ctest -R smart_ptr` 27/27；证据见 §15 与 `docs/验证/1.1.10/smart_ptr.md`

---

## §7 未解决项 / 已知边界（不在本任务修复范围）

1. **R4 平台差异**：`shared_ptr<void>` 在 `-m32` 与 GCC 5.4 的行为差异（历史登记）；
   本机 64-bit 口径通过，跨 ABI 验证另见 bug hunt 报告。
2. **fancy pointer**：自定义 `pointer` 类型支持有界（`pointer_traits` 不支持形态不提供）；
   `unique_ptr_bug_fancy_pointer_test` 固化支持面，不进入 oracle 差分。
3. **`weak_ptr` + `enable_shared_from_this` 初始化顺序**：未绑定 owner 时
   `shared_from_this()` 抛 `bad_weak_ptr`（标准行为）；"先 shared_from_this 后托管"
   的 UB 场景不测试。
4. **R2 基线告警**：GCC<15 的 `-Wlong-long` 告警为跨模块基线（非 smart_ptr 新增），
   未在本模块重复登记。
5. **覆盖率工具口径**：gcov 后端多 TU 分支按"行内出现位置"编号，模板实例化数不同的
   TU 之间存在臂号错位；11 条 `merge` 例外即此工具口径的透明登记（语义已由单 TU 原始
   gcov 数据验证）。若后续 infra 修复 `coverage_report.py` 的臂并集实现，可回收这 11 条。
6. **C++98 无 `noexcept` 的跨库可移植性分叉（`R2-S2`，文档化 B 类，非缺陷）**：
   `unique_ptr` 的 tag 移动构造/赋值与 `reset`、`shared_ptr(raw, deleter)` 的控制块删除器构造在
   C++14 档均已带 `CXX14_DETAIL_NOEXCEPT`（C++11+ 展开 `noexcept`，C++98 展开 `throw()`；
   `include/cxx14/detail/platform/compiler/noexcept_spec.hpp:27/29`；落点
   `unique_ptr.hpp:549/592/680`、`shared_ptr_base.hpp:687/691`），与 `std::` 同为**无条件
   noexcept → 删除器拷贝抛出时直接 terminate、不传播**（依据 1.1.5 B-12，见
   `docs/验证/1.1.5/smart_ptr.md` §5 与 B-12 登记）：
   - C++14 `std::unique_ptr` 移动构造是 `noexcept`（[unique.ptr.single.ctor] 要求 D 拷贝不抛）
     → 删除器拷贝抛出时 std **直接 terminate**；本库 U4/U7/U8 同为 terminate、不传播，死亡测试
     `move_assign_throwing_deleter_copy_terminates`、`reset_throwing_deleter_terminates` 锁定；
   - `shared_ptr(raw, Del)` 的 `_Sp_counted_deleter` 构造在 libstdc++ 为 `noexcept` → 删除器
     拷贝抛出时 std terminate；本库同为 terminate、不传播。
   这不是缺陷（本库承诺的是文档化异常保证与 `CXX14_DETAIL_NOEXCEPT` 声明，不是 noexcept 类型特征），
   但意味着依赖「删除器拷贝抛异常」的代码**不可跨库逐字节迁移**；R2 簇 C 的 `fz_except` 对 std
   侧该家族做 `skipped(noexcept)` 门控，cxx14 侧保留死亡断言（terminate）。**R2 套件不在本仓库内，
   R2-S2 的实测对拍需外部复核；本契约仅登记当前实测语义。** 消费者移植时应把「删除器/可调用体
   拷贝必然不抛」作为可移植前提。
7. **`-Werror=alloc-size-larger-than=` 诊断面（`R2-S1`）不落在智能指针工厂路径**：
   该诊断来自显式 `allocator<T>::allocate(max_size())` 的常量折叠（详见 memory 契约 §7）；
   `make_shared`/`allocate_shared`/`make_unique` 的工厂分配 n=1（或控制块单次分配），
   不会以 `max_size()` 作实参，故本模块的严格 `-Werror` 档不触发该告警；若消费者自写
   分配器以 `max_size()` 调 allocate，按 memory 契约的同一 B 类诊断面处理。
8. **ILP32 下 `make_shared`/`allocate_shared` 的「超出标准要求的首选对齐」弱于 host std
   （`R3-A-S1`，B 类平台边界，合法、不修）**：`-m32`（i386 ABI）`alignof(long long)==4`，
   本库 `alignment_of<long long>::value==4` → `make_shared<long long>` 的 in-place 缓冲只保证
   **4 字节对齐**；libstdc++ 15 的 `__aligned_buffer` 用 `__alignof__`（preferred=8）故为 8
   对齐。C++14 只要求按 `alignof(T)` 对齐，**不构成缺陷**；`make_shared<atomic<long long>>`
   仍为 8 对齐（`alignment_of<atomic<ll>>==8`，本机 g++15/clang22 实测）。
   **消费方提示**：ILP32 上不要把 `make_shared` 返回的 8 字节标量对象交给库外 8 字节原子
   原语（如 `__atomic_*_8`）或对齐敏感指令——x86 上未对齐的 `cmpxchg8b` 不保证原子；
   需要 preferred 对齐时改用 `make_shared<atomic<ll>>` 载体或显式对齐分配器。证据：
   R3 `-m32` 探针 p06/p22（g++15/clang22 双编译器，`R3-A-S1`）。
9. **1.1.9 声明/链接/ODR 复核边界（B 类登记，不修）**：
   - **数组接管扩展**：`shared_ptr<T[]>` 保持接受 `unique_ptr<T[]>`（`&delete_array` 路径，S6 既有测试与
     `UniquePtrConversionConstraintsMatchLwg2399` 锁定）；GCC 6.4 `shared_ptr.h:96/261-264` 用 `_Tp*` 作
     约束，数组形态 `_Tp = T[]` 时 `T(*)[]` 与 `T*` 不可转换而拒绝。属本库 1.1.x 既有 B 边界，
     1.1.9 约束按 `element_type*` 保留扩展，不放宽非数组形态；负向 NEG-33/NEG-34 锁定不匹配形态。
   - **`hash<unique_ptr<T[]>>` 哈希对象**：本库按 `element_type*`（`T*`）计算，GCC 6.4 按 `_Tp*`
     （`T(*)[]`）计算；两者均为存储指针的整数值哈希，具体哈希值实现定义，不构成可移植性保证。
   - **`_Sp_less` / `_Sp_owner_less` 基类**：本库继承 `cxx14::binary_function`（`shared_ptr_base.hpp`），
     GCC 6.4 继承 `std::binary_function`；`std::binary_function` 在 C++17 移除、本库 C++98/C++14 双档
     保留 B 类兼容设施（见 §1 S10/S21 注记），不新增/不删除 `first_argument_type`/`second_argument_type`。
   - **锁池内部形态**：`_Sp_lock_pool_impl` 位于 `cxx14` 命名空间（GCC 6.4 为 `__gnu_cxx`），`_Sp_lock`
     用函数局部 `static spinlock _S_locks[64]`（GCC 6.4 用 `__gnu_cxx::__mutex` 定义于 `src/shared_ptr.cc`）；
     两者均单程序一份池、无公开 TLS 载体；`atomic_is_lock_free` 保持本库 A1 口径（恒 `false`，
     GCC 6.4 由 `__gthread_active_p()` 决定；1.1.8 A1 已登记）。
   - **C++98 载体手法**：默认实参与默认模板实参按既有 `tag<T>`/默认形参/`enable_if` 标签手法实现
     （不依赖 C++11 默认模板实参），行为在两标准档一致，B 类登记。


10. **1.1.10 类型 / 成员 / 模板属性边界（B 类登记，不修 / 不改公开语义）**：
    - `default_delete` 默认构造：C++11+ 档按 GCC 6.4 `bits/unique_ptr.h:55-58/85-89` 与
      `[unique.ptr.dltr.dflt]` 为 `constexpr default_delete() noexcept = default;`（非用户提供，
      `is_trivial`/`is_pod`/`is_literal_type` 等与宿主 `std::default_delete` 一致）；
      **C++98 档保留 `{ }` 空体近似**（纯 C++98 无 `= default`，无法表达 trivial/POD 属性，
      登记 B，不伪造）。1.1.9 及以前两档均为 `{ }`（P0-1，已修 C++11+ 档）。
    - `default_delete` 转换约束：C++98 载体以类模板 `_Conv_enable<_Up>` 默认模板实参垫片表达
      `is_convertible<_Up*, _Tp*>` / `is_convertible<_Up(*)[], _Tp(*)[]>`；GCC 6.4 用函数模板默认
      模板实参（C++11 语法）。行为（正/负向）两档一致，手法属 C++98 兼容边界（B）。
    - 宿主 std 对照口径：仅以「标准强制可观察属性 + GCC 6.4 对拍」做逐项断言；既有 B-1 差异
      （`is_move_constructible`/`is_convertible<nullptr_t, unique_ptr>` 等宿主 C++17 起语义变化）
      不新增断言，保持 1.1.9 登记。
    - 公开类非 `final`/非多态/无虚析构：标准不要求公开类必须非 final；本库按 GCC 6.4/ABI 公开声明
      对齐（仅 `bad_weak_ptr` 为多态异常派生自 `std::exception`），登记 B（T4）。
    - `default_delete` 空类（`is_empty`/`sizeof==1`）与空基类优化属 GCC/ABI 口径，非标准强制
      （标准只要求对象大小可表示）；按 GCC 6.4 对拍，登记 B。
---

## §8 1.0.3 公开面收缩（task-4）

- `cxx14::nullptr_t`（`_Sp_nullptr_t*`）内部化为 `detail::smart_ptr::nullptr_t`（新头 `include/cxx14/detail/smart_ptr/nullptr_marker.hpp`）；`shared_ptr/unique_ptr` 的空指针构造、`reset`、比较运算符语义不变，公开可写形式仍是 `0`/`NULL`。
- `unique_ptr_detail` 命名空间（含 `_Ref_tuple`/`_Unique_ptr_ops`/`swap` 等）移入 `detail::smart_ptr`；`get_deleter()` 返回类型拼写随之改为 `detail::smart_ptr::_Const_deleter_ref<...>`（同一实体，语义等价）。
- 公开 `cxx14::get` 的 `_Ref_tuple` 内部重载仍保留（classification D，2 行），留待 1.0.4 处理；本版未扩大范围。
- 负向锁定：NEG-21/22；契约对账见 `docs/API分析/api-surface/prune-report.md`。

## §9 1.0.5 B 类处置（task-27，runtime 组）

> 输入：`docs/API分析/api-surface/classification/runtime.csv` 的 smart_ptr **B 71 行**；逐行
> disposition 见 `docs/API分析/api-surface/b-actions/runtime.csv`（`family=smart_ptr-*`），摘要见
> `b-actions/runtime.md` §2/§4.5。处置口径：保留 B（无升级 A 行）。

| 族 | 行数 | 处置 | 可复现边界（C++98 / platform） | 契约/测试锚点 |
|---|---:|---|---|---|
| 工厂 arity（变参→0~8 元） | 36 | 保留 B | `make_shared`/`allocate_shared`/`make_unique` 变参工厂 → **0~8 元定长重载**（9 元起不提供）；单次分配/`ref`/`cref` 解包；**2~8 元非 wrapper 实参 `const&` 转发**（C++98 无完美转发） | S14/S15/U16；`unit/smart_ptr/shared_ptr_make_test.cpp:TEST(SharedPtrMake, arities_one_to_eight)`、`unit/smart_ptr/unique_ptr_make_test.cpp:TEST(UniquePtrMakeUnique, arities_one_to_eight)`；负向新增 `tests/negative/smart_ptr/neg_make_shared_nine_args.cpp`、`neg_make_unique_nine_args.cpp` |
| tag 移动 | 31 | 保留 B | C++98 无右值引用/移动语义：`cxx14::tag<T>` 载体（`unique_ptr`/`shared_ptr` 移动构造/赋值/转换，O(1) 接管、源置空），源级需 `cxx14::move` | U4/S4；`unit/smart_ptr/{unique_ptr,shared_ptr}_test.cpp` 的 tag 移动/交换用例 |
| 安全 bool（`unique_ptr::operator bool`） | 4 | 保留 B | C++98 无 `explicit operator bool` → 成员函数指针 `_UnspecifiedBoolType` 安全 bool（可隐式转 `bool`） | U11；`unit/smart_ptr/unique_ptr_test.cpp` 的安全 bool 用例 |

- 闭合：smart_ptr B `71 = 36 + 31 + 4`。
- 1.0.5 **无新增实现**；未把 9 元上限/`const&` 转发/tag 载体近似冒充 A。

## §7 1.0.7 A 类复审（runtime 组，task-33）

- 复审范围：`classification/runtime.csv` smart_ptr 模块 A 行 44 条；逐条核对命名/用法/参数/返回/运行时效果/异常与 C++14 std 一致。
- 结论：44 条全部 **PASS**；未发现实现 bug。
- 对拍证据（探针 `/home/wpx/桌面/tmp/107a-probes/p_sp_tmpl.cpp`，C++98(`cxx14`)/C++14(`std`) 双编译运行，输出 diff 为空）：
  - `default_delete<T>`/`<T[]>` 删除语义；`unique_ptr` 标量/数组/删除器/`get`/`get_deleter`（非 const 与 const 引用）/`reset`/`release`/派生→基转换；`shared_ptr` 默认/nullptr/裸指针/拷贝/别名构造/`use_count`/`reset`/cast；`weak_ptr` `expired`/`lock`/赋值；`enable_shared_from_this`；`make_shared`/`make_unique`/`allocate_shared`；`hash<shared_ptr>`/`hash<unique_ptr>`；`owner_before` 同/异控制块；
  - 拷贝封印矩阵：`unique_ptr` 拷贝构造/赋值编译期拒绝（std 亦拒绝）；`shared_ptr`/`weak_ptr` 拷贝可用且共享计数一致。
- 既有测试（1.0.7 当时口径）：`tests/unit/smart_ptr/` 11 TU + 回归 4 TU 全绿；负向 22 条全 PASS。1.1.6 复核实测当前为 14 个测试 TU / 158 TEST、回归 4 TU、负向 24 条，见 §11。

## §10 1.0.8 B 类收口（runtime 组，task-36）

> 输入：1.0.5 `b-actions/runtime.csv` smart_ptr B 71 行（无 1.0.7 降 B）；
> 逐行处置见 `docs/API分析/api-surface/b-review/runtime.csv`（runtime 组 516 行）与 `b-review/runtime.md`。

| 族 | 行数 | 1.0.8 处置 | 可复现边界 / 证据 |
|---|---:|---|---|
| `smart_ptr-工厂arity`（`make_shared`/`allocate_shared`/`make_unique` 0~8 元） | 36 | **保留 B** | 变参工厂 → 0~8 元定长重载（C++98 无变参模板），9 元起不提供；负向 `neg_make_shared_nine_args.cpp`/`neg_make_unique_nine_args.cpp`；`unit/smart_ptr/shared_ptr_make_test.cpp:TEST(SharedPtrMake, arities_one_to_eight)` |
| `smart_ptr-tag移动` | 31 | **保留 B** | C++98 无右值引用 → `cxx14::tag<T>` 载体；源级需 `cxx14::move`，异常规范 `noexcept`→`throw()`；契约 U4/S4 |
| `smart_ptr-安全bool` | 4 | **保留 B** | `explicit operator bool` → 成员函数指针 `_UnspecifiedBoolType`（可隐式转 bool） |

- 闭合：smart_ptr B = **71 = 0 升级 + 71 保留 B**；1.0.8 无 smart_ptr 代码/测试改动。
- **不冒充 A**：arity 上限/tag 载体/安全 bool 均有可复现边界，保留 B。

---

## §11 1.1.6 constexpr / auto / 返回类型复核（task-137 契约同步）

> 输入：`docs/验证/1.1.6/smart_ptr.md`（task-115 审计与整改，2026-12-21）、GCC 6.4 对照头
> `third_party/gcc-6.4/include/c++/6/bits/{unique_ptr,shared_ptr,shared_ptr_base,shared_ptr_atomic}.h`、
> 1.1.4/1.1.5 报告与契约 §0/§1/§3/§6。契约同步仅改本文件；库代码与测试沿用 task-115 成果，未再改动。
> 结论：P0 2 项已修（P0-1/P0-2），P0 清 0；auto/返回类型公开面 **0 处**、本模块无实现改动；B 边界保留 B-1…B-5。

### 11.1 P0 与库改动（4 个公开头，`git diff --stat`：81 insertions / 17 deletions）

| 项 | 内容 | 落点（现行行号） | GCC 6.4 对照 |
|---|---|---|---|
| P0-1 | `default_delete<T>` / `default_delete<T[]>` 默认构造补声明级 `constexpr` | `include/cxx14/smart_ptr/detail/default_delete.hpp:57`、`:93` | `unique_ptr.h:57`、`:88` |
| P0-2 | C++14 补 `unique_ptr(nullptr_t)` 三形态（主模板 / 数组 / 数组 2 参）：非 `explicit`、声明级 `constexpr`、`noexcept`；形参识别仅 `std::nullptr_t`（`_Is_nullptr_t`：`is_fundamental && !is_void && !is_arithmetic`，`unique_ptr.hpp:186`；`_Nullptr_ctor_tag`/`_Nullptr_ctor_enable` `:195`/`:198-200`）；数组 2 参经 `_Raw_enable_del`（`:843-845`、`:866`、`:880`）放行 `nullptr_t`，`0`/整数仍禁用 | `include/cxx14/smart_ptr/unique_ptr.hpp:490-497`、`:811-818`、`:866`/`:880`（静态断言标签 `uptr_nullptr_ctor`/`uptr_arr_nullptr_ctor` 位于 `:496`/`:817`） | `unique_ptr.h:204`、`:494`；数组 2 参 `:415-425`（`is_same<_Up, nullptr_t>` 一格） |
| P0-3 | 其余 12 站声明级 `constexpr`：`unique_ptr()` 主/数组（`unique_ptr.hpp:477`、`:801`）、`shared_ptr()`（`shared_ptr.hpp:231`）、`shared_ptr(nullptr_t)`（`shared_ptr.hpp:409`）、`weak_ptr()`/`__weak_ptr()`（`shared_ptr.hpp:668`、`:791`）、`enable_shared_from_this()`（`shared_ptr_base.hpp:884`）、内部 6 站（`shared_ptr_base.hpp:1152`、`:1312`、`:1415`、`:1959`、`:2131`） | 同左 | `unique_ptr.h:158`、`:435`；`shared_ptr.h:104`、`:269`、`:477`、`:560`；`shared_ptr_base.h:563`、`:731`、`:879`、`:979`、`:1352`、`:1524` |

- 合计 **16 站**声明级 `CXX14_DETAIL_CONSTEXPR`，与 GCC 6.4 16 站逐站对齐；`shared_ptr_atomic.h` 两边均 0 站。
- **auto/返回类型**：GCC 6.4 公共面无 `auto`/`decltype(auto)` 返回；内部 13 处 `auto`/`decltype`（`unique_ptr.h:130,237,382,505`；`shared_ptr_base.h:593,613,1128,1129,1168,1169`）为 C++98 兼容以显式类型模拟，本库**无公开改动**（`unique_ptr.hpp:141-142`、`shared_ptr_base.hpp:1778-1779` 注释说明）；返回类型无 `decltype(auto)`/`auto` 影响。
- **不纳入**：tag/rvalue 移动载体与 copy-init/按值返回（B-1）；`is_convertible<nullptr_t, unique_ptr>`（B-1）；C++98 下 `0/NULL` 对整型实参的既有放宽（B-4）；`weak_from_this`（C++17，C 类不提供）；`atomic<shared_ptr>` 等（C 类不提供）。

### 11.2 标准未规定 / 契约选择（B 类边界，保留 B）

| # | 边界 | 说明 / 证据 |
|---|---|---|
| B-1 | copy-init / 按值返回不成立（`unique_ptr<T> p = nullptr;` 仍报私有拷贝构造；`unique_ptr<T> f()` 按值返回被拒） | C++98 单实现下移动构造为 `tag<T>` 载体 + 私有拷贝构造（[util.smartptr] 语义链），copy-init 需可访问移动构造，C++14 无 `unique_ptr(unique_ptr&&)` 形态；实测 g++/clang（C++11/14 拒绝、C++17 接受）。与 1.1.4 C2 / 1.1.5 B-1、B-10 延续一致 |
| B-2 | 16 站仅**声明级** `constexpr`，非字面类型不产生常量求值 | `unique_ptr`/`shared_ptr`/`weak_ptr`/`enable_shared_from_this` 含用户提供析构/非平凡成员 → 非字面类型；`constexpr unique_ptr<int> p;` 在 GCC 6.4 与 libstdc++ 15 C++14 均非良构（GCC 报 not literal）；与 1.1.6 先例（`chrono` 非字面 rep、`memory` 非字面 `allocator`）一致 |
| B-3 | `std::nullptr_t` 跨模式语义 | C++98 无该类型，`_Is_nullptr_t` 恒 false、新构造不参与重载（原 C2 二义论证保持）；C++14 仅 `std::nullptr_t` 为真；无版本宏分档（按类型自然分档） |
| B-4 | C++98 `0`/`NULL` 对整型实参的既有放宽 | 1.1.4 A3/C2 已登记、1.1.5 延续；本轮未改 `unique_ptr<T>(0)` 的既有行为 |
| B-5 | `default_delete` 转换构造非 `constexpr` | GCC 6.4 `unique_ptr.h:66`/`:101` 与宿主 libstdc++ 15 均非 constexpr，保持不标 |

### 11.3 测试与验证（2026-12-21，独立路径 `/tmp/cxx14-116-build-worker6`）

- 新增 `tests/cxx14/smart_ptr/smart_ptr_cxx14_constexpr_nullptr_test.cpp`（568 行，2 suite / 6 TEST / 91 `EXPECT_*` / 50 `static_assert` / **13 处** `// CONTRACT:` 标记：U1、U8×2、U14×2、U15、S1、S2、S8、S16×2、S18、S19）；覆盖 `default_delete` 常量求值、`unique_ptr(nullptr_t)` 三形态/traits/`noexcept`/`reset`、fancy pointer 删除器（`FancyPtr`）、`shared_ptr(nullptr_t)`/`weak_ptr`/`enable_shared_from_this` 声明级 `constexpr` 与 owner 路径；未改任何既有测试。
- 既有计数：`tests/unit/smart_ptr/` 14 个测试 TU / 158 TEST + 1 辅助 TU `shared_ptr_test_allocation.cpp`；`tests/regression/smart_ptr/` 4 TU / 4 TEST；`tests/cxx14/smart_ptr/` 4 TU / 27 TEST；`tests/negative/smart_ptr/` 24 条（NEG-01…NEG-24；其中 `neg_make_*_nine_args.cpp` 为既有文件，见 §3/§9）。
- `ctest --test-dir /tmp/cxx14-116-build-worker6 -R smart_ptr -j4 --output-on-failure` → **22/22 PASS**（14 unit + 4 regression + 4 cxx14；含 NDEBUG 严格档 6/6）；C++98 全量独立回归 19/19 TU PASS；负向 `run_negative_tests.py --module smart_ptr --jobs 4` g++/clang++ 均 24/24（FAIL 0）。
- 门禁：`test_purity.py --gate` FAIL 0（16 项）；`check_test_includes.py` PASS（1219）；`check_license_headers.py` total=935/derived=68/self=867/bad=0；契约对账 `check_contract_refs.py --repo . --module smart_ptr` 5 项 PASS、FAIL 0（47 条 A/B 行、185 标记 / 17 文件）。

### 11.4 遗留与交接（不改契约外文件，记入 task-137 回执交 lead）

1. ~~已关闭（task-145）~~：`docs/验证/1.1.6/smart_ptr.md` 第 9 行原写 "`// CONTRACT:` 12 处"，按新测试文件实测为 **13 处**（行号 :119/:178/:179/:258/:259/:350/:421/:422/:423/:424/:425/:530/:531）；报告 `:163` "本轮未改契约文件" 在本节同步后已过时——已由 lead 派 task-145 修正报告（现为 13 处、`:163` 已更新），本条保留为历史记录。
2. ~~已关闭（task-145）~~：`docs/API分析/api-comparison/smart_ptr.md:128` 原写 "§1（U1–U21 / S1–S21）"（契约现行 U1–U18 / S1–S21）；已由 task-145 同步为 U1–U18（含 `:22`/`:45` 同类锚点），本条保留为历史记录。
3. §7–§10 历史记录保留原文口径（1.0.3–1.0.8 当时数字）；1.1.6 当前口径以 §0/§11 与本文件顶部计数为准，两处重复 "§7" 标题为历史遗留，未重排。
4. 后续契约 owner 若新增 A/B 行（例如为 `unique_ptr(nullptr_t)` 新增 U19），须同步新增 `// CONTRACT: smart_ptr:<行>` 标记，否则 `check_contract_refs.py` 会报未覆盖；本轮按契约维护规则只加 U 组注记、保持 47 行不变。
5. task-151（2026-12-21）：U4/U7/U8 的陈旧 TEST 名按实测修正（U4 移除已不存在的移动构造抛出删除器死亡测试锚点；U8 改锚 `reset_throwing_deleter_terminates`；U7 补 `move_assign_throwing_deleter_copy_terminates`），语义边界按 1.1.5 B-12 改为 terminate。§7 第 6 条 R2-S2 已由 task-158 同步为 terminate/不传播口径（依据 1.1.5 B-12 与 `noexcept_spec.hpp:27/29`）；R2 套件不在仓库内，R2-S2 实测对拍待外部复核。

---

## §12 1.1.7 virtual / override / final 复核（task-164 契约同步）

> 输入：`docs/验证/1.1.7/smart_ptr.md`（task-164 审计与整改，2026-12-21）、GCC 6.4 对照头
> `third_party/gcc-6.4/reference/bits/{shared_ptr,shared_ptr_base}.h`、`docs/接口属性审查范围.md` §4、
> `docs/1.1.7计划书.md` §4、1.1.5/1.1.6 报告与契约 §0/§1/§3/§6。契约同步仅改本文件；库代码与测试沿用 task-164 成果。
> 结论：P0 1 项已修（final 分配器），P0 清 0；属性补齐 override（11 处：`bad_weak_ptr` 的 `what()`/虚析构 2 处 + 3 个计数块 ×3 = 9 处）/final（3 个内部计数块）/`CXX14_DETAIL_IS_FINAL`（EBO）；B 边界保留（见报告 §4）；公开面 0 语义改动。

### 12.1 库改动与属性落点（`include/cxx14/smart_ptr/shared_ptr_base.hpp`，+20 行；5 头合计 36/1017/329/2330/1420 = 5132）

| 项 | 内容 | 落点（现行行号） | GCC 6.4 对照 |
|---|---|---|---|
| P0-1 | final 分配器 P0：`_Sp_alloc_rebind` 由「继承 `__alloc_rebind::type`」改为成员组合转接（保留 `value_type`/`allocate`/`deallocate` 与默认/转换构造，兼容 `__allocated_ptr` 直接 `deallocate` 的 C++98 最小分配器路径）；`allocate_shared` / `shared_ptr(ptr, deleter, alloc)` 不再派生 final 分配器 | 类 `shared_ptr_base.hpp:291-313`；别名 `:704`、`:769`；调用点 `:948` 等、`:1149` | GCC 6.4 无 `_Sp_alloc_rebind`：直接 `using __allocator_type = __alloc_rebind<_Alloc, _Sp_counted_deleter>;`（`shared_ptr_base.h:450`、`:512`），不派生 |
| P1-1 | `bad_weak_ptr::what()` 与虚析构补 `CXX14_DETAIL_OVERRIDE` | `:329`、`:332` | `shared_ptr_base.h` `bad_weak_ptr` 覆盖基类 `what()` |
| P1-2 | 内部 3 个计数块类补 `CXX14_DETAIL_FINAL`：`_Sp_counted_ptr` / `_Sp_counted_deleter` / `_Sp_counted_ptr_inplace`；9 个虚覆盖补 `CXX14_DETAIL_OVERRIDE`（`_M_dispose`/`_M_destroy`/`_M_get_deleter` ×3） | `:613`、`:685`、`:754`；`:621`/`:625`/`:629`、`:717`/`:721`/`:729`、`:829`/`:836`/`:845` | `shared_ptr_base.h:364`、`:431`/`:497`（final）；对应虚函数带 `noexcept` |
| P1-3 | `_Sp_ebo_helper` 的 `!__is_final(_Tp)` 改用平台层 `CXX14_DETAIL_IS_FINAL(_Tp)`（C++14+ 走 `__is_final`、GCC<4.7 退 0、C++98/C++11 空），覆盖 final 空删除器/空分配器/空 `enable_shared_from_this` 的 EBO 路径 | `:656`；头 include `override_spec.hpp` `:91` | GCC 6.4 `shared_ptr_base.h:390` 附近同型 `!__is_final(_Tp) && __is_empty(_Tp)` |
| — | `CXX14_DETAIL_FINAL` / `CXX14_DETAIL_OVERRIDE` / `CXX14_DETAIL_IS_FINAL` 由 T0 `override_spec.hpp` 提供；C++98/C++11 展开为空 → C++98 单一口径 ABI/语义零变化 | `include/cxx14/detail/platform/compiler/override_spec.hpp` | — |

- `-Wsuggest-override`（g++ 15.2，伞头 C++14 严格档）：修前 14 条（`functional/function.hpp:105` + `shared_ptr_base.hpp` 13 条实例化告警）→ 修后 **0 条**（functional 已由 functional 模块另修）。
- P0 红→绿：`/tmp/cxx14-117-worker6/p0_alloc.cpp`（final 分配器驱动 `allocate_shared`）；修前 `shared_ptr_base.hpp:282`（base 副本行号）报 `cannot derive from 'final' base 'FinalAlloc<...>'`，修后 g++/clang++ 均 rc=0 且钩子计数均衡。

### 12.2 标准未规定 / 契约选择（B 类边界，保留 B）

| # | 边界 | 说明 / 证据 |
|---|---|---|
| B-1 | C++98/C++11 无 `override`/`final` 关键字 | T0 宏在 C++14+ 展开、C++98/C++11 空；C++98 行为语义由 `smart_ptr_virtual_dispatch_test.cpp` 覆盖（虚析构/虚派发），属性关键字本身只在 C++14 档被检查（负向 NEG-25 带 `NEG-STD: c++14`；原 NEG-26…28 内部控制块派生已于 1.1.11 按 N3 删除，`final` 属性保留为内部实现细节） |
| B-2 | `is_final` 不求值/不提供 C 类接口 | 契约不为 `is_final` 增公开接口；仅内部 `CXX14_DETAIL_IS_FINAL` 驱动 EBO |
| B-3 | 内部计数块类非公开 A/B 接口 | `_Sp_counted_*` 的 `final`/`override` 仅锁实现属性，不承诺公开派生面；1.1.11 起不再以负向用例锁定（NEG-26…28 已按 N3 删除，属内部实现细节） |
| B-4 | 内部 final/override 与用户可派生类型无冲突 | 用户多态基类/派生类仍可正常继承与虚派发（C++14 对拍 + unit 三层派生用例） |
| B-5 | 异常规范保持 1.1.5 口径 | 虚覆盖的 `noexcept`/`throw()` 与 1.1.5 死亡测试语义（U7/U8 terminate、B-12）不变；本轮未改任何 noexcept 声明 |
| B-6 | 宿主 std 对拍不绑定实现定义差异 | C++14 测试只对拍行为语义（计数、生命周期、派发、异常层级、钩子均衡），不绑定 `what()` 文案、控制块布局/EBO 大小、虚成员指针相等性 |

### 12.3 测试与验证（2026-12-21，独立路径 `/tmp/cxx14-117-worker6`）

- 新增 `tests/unit/smart_ptr/smart_ptr_virtual_dispatch_test.cpp`（370 行 / 1 suite / 5 TEST / 70 `EXPECT_*` / 15 `ASSERT_*` / **12 处** `// CONTRACT:` 标记：U2、U5、U6、S2、S5、S8、S14、S16、S19、S20×3）；C++98 单口径，覆盖虚析构经基类指针删除、`what()` 虚派发（经基类指针/成员函数指针）、过期 weak/未绑定 owner 抛 `bad_weak_ptr`。
- 新增 `tests/cxx14/smart_ptr/smart_ptr_cxx14_virtual_override_final_test.cpp`（721 行 / 2 suite / 5 TEST / 151 `EXPECT_*` / 20 `ASSERT_*` / 19 `static_assert` / **16 处** `// CONTRACT:` 标记：U2、U5、U6、S2、S3、S5、S8、S14×2、S15×2、S16、S19×2、S20×2）；覆盖 final 分配器/删除器/元素/final `enable_shared_from_this` 路径（P0 回归）、多态派发与虚析构、`bad_weak_ptr` 合法 override 与异常层级，与宿主 std 同路径对拍。
- 新增负向 4 条（NEG-25…NEG-28，均 `NEG-STD: c++14`）：override 错签名被拒、3 个内部计数块 final 不可派生。
- 计数：`tests/unit/smart_ptr/` 15 个测试 TU / 163 TEST（+1 辅助 TU）；`tests/cxx14/smart_ptr/` 5 TU / 32 TEST；回归 4 TU / 4 TEST；负向 28 条（NEG-01…NEG-28）。
- 实测：`ctest --test-dir /tmp/cxx14-117-worker6/build -R smart_ptr -j4 --output-on-failure` → **24/24 PASS**（15 unit + 4 regression + 5 cxx14）；新 TU 独立 g++/clang++ 严格档各 5/5 PASS；负向 `run_negative_tests.py --module smart_ptr --jobs 4` g++/clang++ 各 28/28（FAIL 0）；`test_purity.py --module smart_ptr --gate` 16 项 FAIL 0；`check_contract_refs.py --repo . --module smart_ptr` 5 项 PASS/FAIL 0；`check_test_includes.py` PASS（1247）；`platform_guard.py --gate` 10 项 FAIL 0；`git diff --check` rc=0。
- 库头 diff：仅 `shared_ptr_base.hpp`（+20 行；公开面 0 语义改动）；契约同步后 `check_contract_refs.py --repo .` 全量 23 项 PASS/FAIL 0。

### 12.4 遗留与交接

1. `docs/验证/1.1.7/smart_ptr.md` 与契约计数已互查一致：47 行契约、15 unit TU/163 TEST、5 cxx14 TU/32 TEST、负向 28、头行数 5132。
2. `memory` 模块（task-177）接续：`detail/container/allocator.hpp` 的 `__alloc_rebind`、`allocator_traits`/`uses_allocator` 的 final 分配器边界由 memory 报告登记；`detail/memory/**` 属 memory 写域，本模块未动。
3. 跨模块：`functional/function.hpp:105` 的 `bad_function_call::what()` 缺 override 由 functional 模块修复（伞头复测现为 0 条）；`tuple`/`container` 的 `final` 分配器/EBO 修复属各自写域。
4. `CXX14_DETAIL_FINAL` 先前在 platform_guard 中被报「死宏（零引用）」；本模块 3 处 final 计数块落地后 `platform_guard.py --gate` FAIL 0（已消除，无需 lead 处理）。

## §13 1.1.8 标准属性 / 对齐 / TLS 复核（task-199，契约同步）

> 输入：`接口属性审查范围.md` §5、`docs/1.1.8计划书.md`、`docs/铁面测试规范.md`、`tests/cxx14/README.md`；详细审计、探针、P0/P1/P2 判定与证据见 `docs/验证/1.1.8/smart_ptr.md`。

- **库头改动（唯一文件 `include/cxx14/smart_ptr/shared_ptr_base.hpp`，+36/-3 行；2363 行）**：P0-1 `__throw_bad_weak_ptr()` 原为裸 `throw bad_weak_ptr()` 且缺 `CXX14_NORETURN`、无 `-fno-exceptions` 降级（`-fno-exceptions` 下编译硬错）→ 补 `CXX14_NORETURN`（C++14 档展开 `[[noreturn]]`）+ `CXX14_COMPILER_HAS_EXCEPTIONS` 分支（无异常时 `CXX14_BUILTIN_ABORT()`），对齐 GCC 6.4 `bits/shared_ptr_base.h:78-80` 的 `_GLIBCXX_THROW_OR_ABORT`；P0-2 `_M_init_ptr`/`_M_init_deleter` 的 `try { … } catch (const bad_alloc&) { … }` 未以 `CXX14_COMPILER_HAS_EXCEPTIONS` 守卫（`-fno-exceptions` 下编译硬错）→ 加守卫；C++14 正常异常路径语义逐字节不变。`git diff --stat -- include/cxx14/smart_ptr include/cxx14/detail/smart_ptr` 仅此 1 文件；公开面 0 语义变更、0 新公开名字。
- **标准属性（P0=1：`__throw_bad_weak_ptr` 的 `CXX14_NORETURN`；公开消费点 0，B 类登记）**：`smart_ptr/` 与 `detail/smart_ptr/` 对 `CXX14_NORETURN`/`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 0 命中；`throw` 表达式 `[[noreturn]]` 属语言层语义，GCC 6.4 仅在 `bad_weak_ptr` 抛出处用 `_GLIBCXX_THROW_OR_ABORT`（该宏本身无 `noreturn` 属性），本库以 `__throw_bad_weak_ptr` 内部函数承接并补 `CXX14_NORETURN`，`-Werror` 下 `ExceptionSpecificationsMatchGCC64Reference`/`PublicSurfaceIsUsableWithoutAttributeConsumption` 正/负向锁定。不伪造 `[[deprecated]]`/`[[carries_dependency]]` 公开消费点。
- **对齐（P0=0；B 边界维持）**：`unique_ptr` 删除器存储经 `_Tuple_equiv`（`tuple` 或引用删除器的 `_Ref_tuple`）——`alignas(64)` 删除器在 `unique_ptr<int, Del64>`/`Del64&`/`final` 删除器上与 GCC 6.4 同对齐、同 `sizeof`（`Del64` 64/64；`Del64F`/`DN64` 64/128；引用 8/16；两编译器一致）；`shared_ptr` 控制块 4 种形态（空删除器 EBO/`final` 删除器/有状态删除器/有状态+分配器）的 over-aligned 删除器均满足 `alignof`；`make_shared`/`allocate_shared` 对 `alignas(32/64/128/256)` 满足对齐（`aligned_buffer`/`aligned_storage` 1..256 桶），`alignas(512)` 桶外编译期硬失败（NEG-29/NEG-30，owner=type_traits/platform，跨模块 B 边界，§8 报告）；`make_unique<alignas(64)>` 走 `::new` 不保证超对齐（C++14 无 aligned new；GCC 6.4 同；B 边界）。
- **TLS（P0=0；B 类登记「无公开 TLS API、无内部载体」）**：`[util.smartptr]` 无 `thread_local` 公开接口，`smart_ptr/` 与 `detail/smart_ptr/` 无 `thread_local`/`__thread`/TLS 载体（`shared_ptr_atomic.hpp` 用原子/spinlock，非 TLS）；不新增公开 TLS API。C++14 用户 `thread_local cxx14::shared_ptr<T>` / `weak_ptr` / `unique_ptr` 每线程独立持有与线程退出析构由 `SmartPtrCxx14Tls.ThreadLocalSmartPtrObjectsArePerThreadAndDestroyedOnExit` 锁定；C++98 无 `thread_local`（B 类）。
- **异常规范 / 对齐 / 原子（两编译器实测）**：`probe_noexcept_sp` 对拍 GCC 6.4/宿主 std：`bad_weak_ptr()`/`what()`/`~bad_weak_ptr()`/`is_polymorphic`、`shared_ptr` 各构造/赋值/`swap`/`reset()`/`get`/`use_count`/`operator bool`/`owner_before`/`get_deleter`、`weak_ptr` 各成员、`unique_ptr` `reset()`/`release`/`get`/`get_deleter`/`swap`/`operator bool`、`hash<shared_ptr>` 全一致；非 `noexcept`：`shared_ptr(const weak_ptr&)`（过期抛 `bad_weak_ptr`；NEG-31 守护）、`shared_ptr(Y*)`、`reset(Y*)`、`make_shared`/`allocate_shared`/`make_unique`（GCC 6.4 同为非 `noexcept`）；`unique_ptr` 移动构造/移动赋值 `noexcept(unique_ptr(cxx14::move(u)))==1` 与 GCC 6.4 `unique_ptr.h:209/490` 一致（以 `make_unique()` 作实参的 `noexcept` 表达式因 `make_unique` 非 `noexcept` 而为 0，属探针混淆，报告 §2 说明）。`atomic_is_lock_free` 保持非 lock-free（A1）。移动语义沿用 `cxx14::move`/`tag` 载体（`std::move(a)` 不直接可用，既有 move 模块设计边界，非 1.1.8 引入）。
- **新增正向测试**：`tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_align_tls_test.cpp`（946 行 / 3 suite / 6 TEST：`SmartPtrCxx14Attr` 2 + `SmartPtrCxx14Align` 3 + `SmartPtrCxx14Tls` 1 / 197 `EXPECT_*` / 42 `ASSERT_*` / 27 `static_assert` / 69 条 `CONTRACT:` 标记覆盖 A1-A5、S1-S21、U1-U4/U6-U14/U16/U18 共 41 行）；g++ 15.2.0 / clang++ 22.1.2 严格档（`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`）各 6/6 PASS（g++ 仅 1 条 64 字节对齐参数 ABI note，非告警）；`-m32` 探针 `probe_sp118_m32` 两编译器 `fails=0`。
- **新增负向（4）**：`neg_smart_ptr_make_shared_over_256_bucket.cpp`、`neg_smart_ptr_allocate_shared_over_256_bucket.cpp`、`neg_smart_ptr_weak_ctor_marked_noexcept.cpp`、`neg_smart_ptr_bad_weak_ptr_what_not_noexcept.cpp`（均 `NEG-STD: c++14`）；负向 28→32，两编译器 32/32 PASS（FAIL 0）。
- **验证口径**：`tests/unit/smart_ptr/` 15 TU / 163 TEST（未改既有）；`tests/cxx14/smart_ptr/` 5→6 TU、32→38 TEST；回归 4 TU；负向 28→32；独立 Ninja 构建（`/tmp/cxx14-118b4/spbuild`）+ `ctest -R smart_ptr -j4` **25/25 PASS**（15 unit + 4 regression + 6 cxx14）；`test_purity.py --module smart_ptr --gate` 16/16 PASS；`check_contract_refs.py --module smart_ptr` 5/5 PASS（契约 47 行，标记 282 个 / 20 文件）；`git diff --check` rc=0。
- **B/C 登记**：B 类新增/复核 4 项（B-1.1.8-1 公开标准属性零消费点；B-1.1.8-2 TLS 无公开 API/无内部载体；B-1.1.8-3 `aligned_storage` 1..256 桶组合边界（`make_shared`/`allocate_shared` >256 硬失败，跨模块 owner=type_traits/platform）；B-1.1.8-4 `make_unique`/`::new` 不保证超对齐 + `cxx14::move` 载体边界（既有设计/标准 C++14 限制））；C 类 0（契约仍 47 行，A 8 / B 39 / C 0 / D 0，未新增公开名字）；D 类 0。
- **未改**：`include/cxx14/smart_ptr/**`（除 `shared_ptr_base.hpp` 上述 P0）、`include/cxx14/detail/smart_ptr/**`、`include/cxx14/detail/platform/**`（只读引用 `aligned_buffer.hpp`/`attributes.hpp`）、`tests/CMakeLists.txt`（GLOB 自动注册）、`tools/**`、其它模块、既有测试与负向 28 条。

## §14 1.1.9 声明 / 链接 / ODR 复核（task-218，契约同步）

> 输入：`接口属性审查范围.md` §6（1.1.9 专章）、`docs/1.1.9计划书.md`、`docs/铁面测试规范.md`、`tests/cxx14/README.md`；详细审计、探针、P0/P1/P2 判定与逐项证据见 `docs/验证/1.1.9/smart_ptr.md`。

### 14.1 审计结论

- **范围**：`include/cxx14/smart_ptr/{shared_ptr.hpp,shared_ptr_base.hpp,unique_ptr.hpp,shared_ptr_atomic.hpp,smart_ptr.hpp}` + `include/cxx14/detail/smart_ptr/{default_delete.hpp,smart_ptr_helpers.hpp,atomic_smart_ptr_ops.hpp,atomic_smart_ptr_ops_fwd.hpp,nullptr_marker.hpp}`（F3 复核后公开头 36/1014/329/2413/1419 行 + detail 头；合计 5211 行；1.1.8 基线 5165 行）；对照 GCC 6.4 `bits/shared_ptr.h`、`bits/shared_ptr_base.h`、`bits/unique_ptr.h`、`bits/shared_ptr_atomic.h`、`ext/concurrence.h`。
- **声明/链接/ODR 扫描**（`include/cxx14/smart_ptr/**` + `include/cxx14/detail/smart_ptr/**`）：`extern` 0、`extern "C"` 0、`extern template` 0、匿名命名空间 0、`using namespace` 0、`thread_local`/`__thread` 0；无命名空间级非 inline 数据定义；`static` 非 const 命中为类内静态成员函数与 `_Sp_lock_pool_impl::_Sp_lock` 内函数局部 `static spinlock _S_locks[64]`（`shared_ptr_atomic.hpp:83`）；`static const _Lock_policy __default_lock_policy = _S_atomic`（`shared_ptr_base.hpp:250`）与 GCC 6.4 `ext/concurrence.h:49-53` 同形（内部链接、多 TU 各一份、无 ODR 问题）；`friend` 29 处（含 F3 新增 2 处标签友元声明）；`inline` 144 处；`= default` 13 处；`using` 声明 4 组（见 §14.2）。模板/成员全部头内定义，`nm -C` 无公开强符号（仅弱/局部）。
- **P0 = 3（已修）**：
  1. **P0-1 `hash<unique_ptr<T,D>>` 缺 `__hash_base` 继承**：C++14 `[unord.hash]` 要求 `argument_type`/`result_type` 嵌套类型；GCC 6.4 `bits/unique_ptr.h:760-761` 继承 `__hash_base<size_t, unique_ptr<_Tp,_Dp>>`。修前 `/tmp/w118b-2-sp119/hb.cpp` 报 `'argument_type' ... does not name a type`；`unique_ptr.hpp` 改为 `: public detail::container::__hash_base<size_t, unique_ptr<_Tp, _Dp> >`（+1/-2 行），含 `T[]`/显式删除器。
  2. **P0-2 `shared_ptr::owner_before` 显式转发器遮蔽基类重载**：修前 `shared_ptr.hpp` 自带两模板转发（`shared_ptr<_Tp1>`/`weak_ptr<_Tp1>`），而 GCC 6.4 `shared_ptr` 无自有声明、继承 `__shared_ptr`/`__weak_ptr` 两重载（`bits/shared_ptr_base.h:1447/1452`）；标准 `shared_ptr`/`weak_ptr` 实参修前经转发器可用，但公开头重载集与 GCC 6.4 不一致且 `__shared_ptr`/`__weak_ptr` 实参（B1 组）可观察不可用。修复：删除两转发器及注释，恢复继承（`shared_ptr.hpp`，-12/+9 行区）。
  3. **P0-3 `unique_ptr`→`shared_ptr`/`__shared_ptr` 接管构造未约束（LWG 2399）**：GCC 6.4 以 `_Convertible<typename unique_ptr<_Tp1,_Del>::pointer>`（`bits/shared_ptr.h:96/261-264`、`bits/shared_ptr_base.h:957-966`）约束；修前 `is_constructible` 误报 true、不匹配类型为硬错（`cannot convert 'const int*' to 'int*'` 等）而非 SFINAE。修复：`shared_ptr_base.hpp:337-367`（F3 后行号；F3 前为 322-342/tag 331-341）新增 `detail::smart_ptr::__sp_unique_ptr_tag` 与 `__sp_unique_ptr_convertible_enable<_Up,_Del,_Tp>`（`is_convertible<unique_ptr<_Up,_Del>::pointer, remove_extent<_Tp>::type*>`），`shared_ptr.hpp:393-399` 与 `shared_ptr_base.hpp:1503-1510`（F3 后；原 1476-1481）两构造追加默认标签形参（C++98 无默认模板实参，沿用 `__sp_convertible_enable` 手法，B 类）。
  4. **F3（1.1.9 发布前复核修复）`__sp_unique_ptr_tag` 默认构造公开导致 `{}` 被接受**：修前空聚合 `__sp_unique_ptr_tag` 使 `shared_ptr<Base> sp(cxx14::move(u), {})`（以及 `__shared_ptr` 同形态）通过重载决议；旧 1.1.8、GCC 6.4 与宿主 std 均拒绝（复核探针 `review-1109/probe/cur/cur_f1f2f3.cpp`、旧树 `probe/old926/sp_brace.cpp`）。修复（`shared_ptr_base.hpp:337-358`）：在 `__sp_unique_ptr_tag` 前前置声明 `template<typename _Tp> class shared_ptr;`、`template<typename _Tp, _Lock_policy _Lp> class __shared_ptr;`（不带默认实参；后置声明处保留默认实参，C++98/C++14 合法）；标签默认构造私有、拷贝构造公开（AppleClang 严格 C++98 按值传递默认实参需要可访问拷贝）、friend `cxx14::shared_ptr<_Tp>` 与 `cxx14::__shared_ptr<_Tp,_Lp>`。修复后两编译器对 `{}` 的公开/内部调用均报私有构造错误；负向 NEG-35 锁定。
- **P1 = 0（B 类新增/复核 5 项，登记不修）**：① 数组接管扩展（本库 `element_type*` 保留 `shared_ptr<T[]>` 从 `unique_ptr<T[]>`，GCC 6.4 用 `_Tp*` 拒绝，§7 B-9）；② `hash<unique_ptr<T[]>>` 哈希对象 `T*` vs GCC `T(*)[]`；③ `_Sp_less`/`_Sp_owner_less` 继承 `cxx14::binary_function` vs GCC `std::binary_function`；④ 锁池内部形态（`cxx14` 命名空间 + 局部静态 `spinlock _S_locks[64]` vs GCC `__gnu_cxx` + `.cc` `__mutex`；`atomic_is_lock_free` 维持 A1 恒 false）；⑤ C++98 默认实参/默认模板实参载体手法（tag/默认形参/enable_if 标签）。无新增 P1 缺陷。
- **P2 = 4（另含 F3 复核修复）**：2-TU 链接/ODR 用例（3 文件 / 5 TEST / 6 `CONTRACT:` 标记 L1–L6）、负向 3 条（NEG-33/NEG-34/NEG-35，32→35）、契约 §0/§1 L 组/§3/§6/§7/§14 与计数行号同步、本报告。契约 47→53 行（A 13/B 40/C 0/D 0），契约标记 288 个（21 文件）。
- **既有结论保持**：1.1.5/1.1.6/1.1.7/1.1.8 全部正/负向与 A1–A5/S/U/B 结论不回退；`tests/unit/smart_ptr/` 15 TU/163 TEST、回归 4 TU/4 TEST、1.1.8 6 TU/38 TEST 原样通过。

### 14.2 改动清单

- **库头（3 文件，+62/-16 行；公开头 5211 行 + detail 头）**：
  - `include/cxx14/smart_ptr/unique_ptr.hpp`：P0-1 `hash<unique_ptr>` 继承 `detail::container::__hash_base<size_t, unique_ptr<_Tp, _Dp>>`，更新注释（+1/-2 行）。
  - `include/cxx14/smart_ptr/shared_ptr.hpp`：P0-2 删 `owner_before` 两转发器/注释；P0-3 `shared_ptr(const tag<unique_ptr<_Tp1,_Del>>&)` 追加默认标签形参 `__sp_unique_ptr_tag(__r)`（+9/-12 行）。
  - `include/cxx14/smart_ptr/shared_ptr_base.hpp`：P0-3 新增 `__sp_unique_ptr_tag`、`__sp_unique_ptr_convertible_enable`；`__shared_ptr` 接管构造追加默认标签形参（+25/-1 行）；**F3** 新增 `shared_ptr`/`__shared_ptr` 前置声明 + 标签默认构造私有/公开拷贝/两 friend（+27/-1 行，含注释；合计 +52/-2）。
- **新增测试**：`tests/cxx14/smart_ptr/smart_ptr_cxx14_linkage_shared.hpp`、`smart_ptr_cxx14_linkage_test_tu2.cpp`、`smart_ptr_cxx14_linkage_test.cpp`（5 TEST / 6 `CONTRACT:` 标记：L1–L6；跨 TU 地址表 24 项 + `tu2_*` 语义调用）。
- **新增负向**：`tests/negative/smart_ptr/neg_cxx14_shared_ptr_from_unique_ptr_pointer_mismatch.cpp`、`neg_cxx14_shared_ptr_from_unique_ptr_const_mismatch.cpp`（P0-3；`NEG-STD: c++14`）、`neg_cxx14_shared_ptr_unique_ptr_brace.cpp`（F3；`NEG-STD: c++14`）。
- **契约**：本文件 §0（行数/计数/维护注记，F3 后 5211 行/35 负向）、§1 L 组 6 行（L4 注含 F3）、§3（35 例 + 证据）、§6（计数与 1.1.9 条目）、§7（新增 B-9 边界）、§14（本节）；§13 保留历史不动。
- **未改**：`include/cxx14/detail/platform/**`（只读 `attributes.hpp`/`aligned_buffer.hpp` 等）、`tests/CMakeLists.txt`（GLOB 自动注册 `<stem>_test_*.cpp`）、`tools/**`、其它模块、其它既有测试/负向；未新增宏/公开名字/公开 TLS/属性消费点；未 commit/切分支。

### 14.3 测试与契约行映射

| 契约行 | 测试锚点 | 覆盖 |
|---|---|---|
| L1 | `SmartPtrCxx14Linkage.InlineTemplatesAndMembersShareOneAddressAcrossTUs` | 24 个公开 inline/模板/类模板成员地址跨 TU 逐项相等；`tu2_*` 跨 TU 调用语义一致（`make_shared`/`make_unique`/cast/原子/`swap`/比较/`owner_before`/`hash`/`less`/`get_deleter`/计数） |
| L2 | `HashUniquePtrExposesCxx14HashTypedefs` | `hash<unique_ptr<int>>`/`unique_ptr<int[]>` `argument_type`/`result_type` typedef；`hash<shared_ptr>` 对照；哈希值对拍（替换删除器/数组）；默认删除器 `get_deleter` 安全 |
| L3 | `SharedPtrOwnerBeforeInheritsBaseOverloads` | 标准 `shared_ptr`/`weak_ptr` 实参 owner_before；`__shared_ptr`/`__weak_ptr` 基类重载可调用（编译+运行）；`less`/`owner_less` 别名；空控制块仅反对称；跨 TU；基类成员指针类型 static_assert |
| L4 | `UniquePtrConversionConstraintsMatchLwg2399` | `is_constructible`/`is_convertible` 正反（指针/const/删除器 pointer 类型/基类派生/数组保留）；不匹配 SFINAE 不产生硬错；数组保留 `T[]` 扩展；运行时接管/析构 |
| L5 | `DefaultArgumentsAndTemplateDefaultsAcrossTUs` | `unique_ptr<T>` 默认删除器、`__shared_ptr<T>` 默认锁策略、`make_shared`/`make_unique` 0 元/1 元/数组默认实参、`unique_ptr::reset()` 默认实参跨 TU；`is_base_of<__shared_ptr<int>, shared_ptr<int>>` |
| L6 | `DefaultArgumentsAndTemplateDefaultsAcrossTUs` | `using cxx14::swap; swap(a,b)`/限定 `swap`、非成员比较经 ADL/限定、`cxx14::memory::make_unique` using；无隐藏友元依赖 |
| §3 NEG-35（F3） | `tests/negative/smart_ptr/neg_cxx14_shared_ptr_unique_ptr_brace.cpp` | `shared_ptr<Base> sp(cxx14::move(u), {})` 直接构造表达式与数组形态均被拒绝（私有默认构造标签；两编译器 35/35） |

### 14.4 验证（2026-12-23，本机真实执行）

- **新 2-TU 用例**：g++ 15.2.0 / clang++ 22.1.2，严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include -isystem third_party/googletest` 链接 `libgtest.a`/`gtest_main.o`：**5/5 PASS ×2 编译器**（`/tmp/w118b2-sp-new/main_gxx`、`main_clang`；0 告警）。
- **全量直编运行**：`cxx14/smart_ptr` 7 TU/43 TEST + `unit/smart_ptr` 15 TU/163 TEST + `regression/smart_ptr` 4 TU/4 TEST：g++ **26/26 PASS**、clang++ **26/26 PASS**（独立路径 `/tmp/w118b2-sp-new/{gxx,clang}`；`bash .../run_tests.sh` g++ 同样 26/26）。
- **负向**：`python3 tools/run_negative_tests.py --repo . --module smart_ptr --cxx g++` → **35/35 PASS**（FAIL 0）；`--cxx clang++` → **35/35 PASS**（FAIL 0）；NEG-33/NEG-34 失败诊断含 `no matching function`/`no matching constructor`，命中 `NEG-EXPECT` 与 `NEG-LINE`；NEG-35（F3）g++ 诊断 `__sp_unique_ptr_tag::__sp_unique_ptr_tag() is private within this context`、clang++ 诊断 `calling a private constructor of class __sp_unique_ptr_tag`，命中 `private` 且落在 NEG-LINE 窗口。
- **契约/纯度/格式**：`python3 tools/check_contract_refs.py --repo . --module smart_ptr` → **5/5 PASS**（53 行 A/B 契约行、288 个标记 / 21 文件、无幽灵标记）；`python3 tools/test_purity.py --repo . --module smart_ptr --gate` → **16/16 PASS**（FAIL 0；负向 35，gtest TU 26，C++14 目录 8）；`git diff --check` rc=0。
- **F3 复核（本次增量）**：严格档 g++/clang++ C++14 正测全量 26/26 PASS（含 2-TU 5/5）、C++98 unit 15/15（含 `shared_ptr_test` 19 tests + 辅助 TU）与回归 4/4 PASS；`{}` 公开调用两编译器均拒（`private` 诊断）；`__shared_ptr` 同形态内部探针两编译器均拒；旧 1.1.8 基线拒绝行为由旧树 `sp_brace.cpp` 与本次负向锁定。
- **未执行声明**：未做三机（三个编译环境）复测；未做独立 CMake/Ninja 全量 ctest（本机以等价严格档直编 + gtest 链接运行替代；1.1.8 基线 25/25 与 1.1.9 首轮实测已记录）；`-m32`/i386 探针本轮不涉及（smart_ptr 1.1.9 声明/链接项无 32 位特有面）；未做覆盖率/变异（非本轮门禁）。

### 14.5 残留风险与交接

- **标准强制语义**：修复后 `shared_ptr`/`__shared_ptr` 接管构造按 `element_type*` 约束；C++14 普通/派生/const/删除器场景与宿主 std 及 GCC 6.4 对拍一致；数组扩展为本库既有 B 边界并有正/负向锁定。
- **实现定义差异**：`_Sp_less` 基类、锁池载体、`atomic_is_lock_free` 口径、数组哈希对象与 C++98 载体手法均已登记 §7 B-9 / §14.1；不构成可移植性承诺。
- **跨模块**：未改 `detail/platform/**`、`tools/**`、其它模块；本轮未发现需 lead 处理的共享问题。`docs/验证/1.1.9/README.md` 由 lead/T1 维护，本模块不改。
- **遗留**：无未决 P0/P1；P2 全落地；F3 复核修复已落盘（`shared_ptr_base.hpp` + 负向 + 契约/报告）。当前相对 HEAD 的未提交改动仅 `shared_ptr_base.hpp`、`tests/negative/smart_ptr/neg_cxx14_shared_ptr_unique_ptr_brace.cpp`、本契约、本报告；task-218 主体（3 头修复、3 个新 cxx14 文件、2 条负向、契约/报告）已在 `db0279bd` 落库（未 commit 新增/切分支）。

---

## §15 1.1.10 类型 / 成员 / 模板属性复核（task-238，契约同步）

> 输入：`docs/1.1.10计划书.md`、`docs/验证/1.1.10/README.md`、`docs/铁面测试规范.md`、`tests/cxx14/README.md`；唯一基准 GCC 6.4（`third_party/gcc-6.4/include/c++/6/bits/`）；C++14 标准条款为语义准绳，宿主 std 仅作标准强制可观察语义对照；详细探针、差分与证据见 `docs/验证/1.1.10/smart_ptr.md`。

### 15.1 审计结论

- **范围**：公开头 5 个（36/1014/329/2413/1419 = 5211 行，本轮未改）+ `include/cxx14/smart_ptr/detail/default_delete.hpp`（156 行；相对 1.1.9 +19 行）+ 既有 detail 头；对照 GCC 6.4 `bits/unique_ptr.h`、`bits/shared_ptr.h`、`bits/shared_ptr_base.h`、`bits/shared_ptr_atomic.h`；对照面：C++14 类型/成员/模板属性（`is_trivial`/`is_pod`/`is_literal_type`/`is_empty`/`is_final`/`is_polymorphic`/`has_virtual_destructor`/转换约束/默认实参与默认模板实参）。
- **审计发现**：
  - **P0-1（唯一 P0，已修）`default_delete` 默认构造 `{ }` 用户提供**：1.1.9 及以前 `detail/default_delete.hpp` 主模板与数组特化默认构造写成 `CXX14_DETAIL_CONSTEXPR default_delete() CXX14_DETAIL_NOEXCEPT { }`，使 C++11+ 档下 `default_delete<T>` 非 trivial/POD/literal（`is_trivial`/`is_pod`/`is_literal_type` 等 false，宿主 std/GCC 6.4 为 true）；违反 `[unique.ptr.dltr.dflt]` 的 `constexpr default_delete() noexcept = default;` 可观察属性（C++14 标准强制面）。修复：`#if CXX14_TT_CXX11 → default_delete() ... = default; #else → { }` 两处（主模板与数组特化），与 GCC 6.4 `bits/unique_ptr.h:55-58/85-89` 同形；C++98 档无 `= default`，保留 `{ }` 近似并登记 B（§7.10）。
  - **B 类边界（登记不修）**：① C++98 `default_delete` 默认构造无法表达 trivial/POD；② `default_delete` 转换约束及 `unique_ptr<T[]>` 转换移动约束在 C++98 载体上使用类模板 `_Conv_enable<_Up>` 默认模板实参垫片，GCC 6.4 用函数模板默认模板实参（C++11 语法），正/负向行为一致；③ 宿主 std 仅作标准强制可观察语义补充：既有 B-1 差异（`is_move_constructible`/`is_convertible<nullptr_t, unique_ptr>` 等宿主 C++17 起语义变化）不新增断言；④ 公开类非 `final`/非多态/无虚析构、`default_delete` 空类与 EBO 属 GCC 6.4/ABI 对齐属性，标准不强制；⑤ 默认实参与默认模板实参的 C++98 载体手法沿用既有 `tag`/默认形参/`enable_if`（§7.9）。
- **审计口径**：属性探针分两组——`static_assert`/`is_*` 编译期对拍（宿主 `std::` 仅取标准强制属性与 GCC 6.4 声明，不把宿主扩展当契约）；`grep` 源码证据（`= default` 现状、类声明 `final`/虚析构、转换约束 helper）；负向用编译失败固化拒绝面（仅 `-c`）。
- **结论**：smart_ptr 1.1.10 唯一 P0 为 `default_delete` 默认构造属性（1 项，已修）；公开头未改、无新增公开名字/宏/TLS/属性消费点；其余属性项与 GCC 6.4/标准一致或登记 B；P2 新增 T1–T4 契约、负向 NEG-36/37/38、报告与本节。

### 15.2 改动清单

- **库头（1 个 detail 头，+19 行；公开头 5 个不变）**：`include/cxx14/smart_ptr/detail/default_delete.hpp`：增 `#include <cxx14/detail/platform/compiler/type_traits_language.hpp>`；主模板与数组特化的默认构造改为 `#if CXX14_TT_CXX11 → CXX14_DETAIL_CONSTEXPR default_delete() CXX14_DETAIL_NOEXCEPT = default; #else → { }`（+19 行；C++98 分支保留原样）。
- **新增正向测试**：`tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_traits_test.cpp`（4 TEST / 4 `CONTRACT:` 标记 T1–T4）：T1 default_delete trivial/POD/literal/empty/nothrow/sizeof/alignof + 运行期删除；T2 default_delete 转换约束正反 + 运行期；T3 `unique_ptr<T[]>` 转换移动约束正反 + 运行期；T4 公开类非 final/`bad_weak_ptr` 多态异常/空比较器与哈希。
- **新增负向**：`tests/negative/smart_ptr/neg_cxx14_default_delete_const_mismatch.cpp`（NEG-36）、`neg_cxx14_default_delete_array_const_mismatch.cpp`（NEG-37）、`neg_cxx14_unique_ptr_array_derived_to_base.cpp`（NEG-38）；均 `NEG-STD: c++14`、`NEG-EXPECT`/`NEG-LINE` 各恰一；仅公开聚合头。
- **契约**：本文件 §0（计数/行数/维护注记/完成状态/A-D）、§1 T 组 4 行与 `unique_ptr.hpp` 覆盖列、§3 负向 38 例与证据、§6 计数与 1.1.10 条目、§7 第 10 项、§15（本节）；§13/§14 历史不动。
- **未改**：`include/cxx14/detail/platform/**`、`tests/CMakeLists.txt`、`tools/**`、其它模块、其它既有测试/负向、公开头与公开语义；未新增宏/公开名字/公开 TLS/属性消费点；未 commit/切分支。

### 15.3 测试与契约行映射

| 契约行 | 测试锚点 | 覆盖 |
|---|---|---|
| T1 | `SmartPtrCxx14AttrTraits.DefaultDeleteDefaultCtorIsTrivialLiteralAndNoexcept` | 主模板/数组特化（`int`/`const int`/`int[]`/`const int[]`）`is_trivial`/`is_trivially_default_constructible`/`is_trivially_copyable`/`is_trivially_copy_constructible`/`is_trivially_move_constructible`/`is_trivially_destructible`/`is_pod`/`is_standard_layout`/`is_literal_type`/`is_empty`/`is_nothrow_default_constructible`/`sizeof==1`/`alignof==1` 与宿主 `std::default_delete` 逐项对拍；`constexpr` 对象；运行期单对象/数组删除 |
| T2 | `DefaultDeleteConversionConstraintsGcc64`；负向 NEG-36/NEG-37 | `is_convertible`/`is_constructible` 正反（派生→基、`T*`→`const T*`、`int*`→`const int*`、数组 `T[]`→`const T[]` 允许；反向/跨类型/数组↔单对象拒绝）；运行期虚析构/const 删除器/`delete[]` 计数；负向锁定 `const` 反向去限定与数组去 const 拒绝 |
| T3 | `UniquePtrArrayConversionConstraintsGcc64`；负向 NEG-38 | `unique_ptr<Base[]>`/`unique_ptr<const Base[]>` 接管正反、`const T[]` 目标接受 `T[]`、裸指针构造正反、数组↔单对象拒绝；运行期 `delete[]` 计数；负向锁定 `derived[]`→`base[]` 拒绝 |
| T4 | `PublicClassesNonFinalAndGcc64Attributes` | 13 个公开类 `is_final==false`；仅 `bad_weak_ptr` `is_polymorphic`/`has_virtual_destructor`/`is_base_of<std::exception>`；`default_delete`/`less`/`owner_less`/`hash` `is_empty`；`throw bad_weak_ptr()` 经 `catch(const std::exception&)` |
| §3 NEG-36/37/38 | 三文件 | `default_delete` 主模板/数组转换约束、`unique_ptr<T[]>` 数组协变约束负向；均 `NEG-STD: c++14`；两编译器 38/38 |

### 15.4 验证（2026-12-24，本机真实执行）

- **严格档正向（g++ 15.2.0 / clang++ 22.1.2）**：`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include -isystem third_party/googletest` 链接 gtest：`tests/cxx14/smart_ptr/` 8 TU/47 TEST + `tests/unit/smart_ptr/` 15 TU/163 TEST（C++98）+ `tests/regression/smart_ptr/` 4 TU/4 TEST（C++98）→ g++ **27/27 PASS**、clang++ **27/27 PASS**（新 TU 4/4 ×2；`run_tests.sh` g++ 27/27、自写 clang 循环 27/27）。
- **负向**：`python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 4 --module smart_ptr` → **38/38 PASS**（FAIL 0）；`--cxx clang++` → **38/38 PASS**（FAIL 0）；新三例 `NEG-EXPECT` 命中 `no matching function`/`no matching constructor`，error 落在 `NEG-LINE` 窗口。
- **宿主 std 交叉验证**：三条负向场景以 `std::default_delete`/`std::unique_ptr` 编译 `-std=c++14` 同样被 g++/clang++ 拒绝（`no matching function`/`no matching constructor` + `enable_if<false>`），确认约束方向正确。
- **契约/纯度/格式**：`python3 tools/check_contract_refs.py --repo . --module smart_ptr` → 5/5 PASS（**57 条 A/B 行、292 个标记 / 22 文件**）；`python3 tools/test_purity.py --repo . --module smart_ptr --gate` → **16/16 PASS**（R1–R16 均 0）；`git diff --check` rc=0。
- **独立 Ninja 构建 + ctest**：`cmake -S . -B /home/wpx/桌面/tmp/cxx14-1110-build-w118b-2 -G Ninja -DCMAKE_BUILD_TYPE=Release` 成功；`ninja` 构建 27 个 smart_ptr 目标（62 步）RC=0；`ctest -R smart_ptr --output-on-failure -j4` → **100% tests passed, 0 tests failed out of 27**（`cxx14_module_smart_ptr` 27、`cxx14_std14` 8、`cxx14_regression` 4）。
- **未执行声明**：未 commit/切分支/推送；未做三机 8 配置验证（1.1.10 打 tag 前由 lead 安排）；未做覆盖率/变异/ASan/TSan 重跑（非本轮门禁；1.1.9 历史结论保持）；未做 `-m32`/i386 探针（本轮属性项无 32 位特有面）；未改 `docs/验证/1.1.10/README.md` 索引（由 lead/T1 维护）。

### 15.5 残留风险与交接

- **标准强制语义**：`default_delete` 默认构造在 C++11+ 档已与 `[unique.ptr.dltr.dflt]`/GCC 6.4 同形（trivial/POD/literal 等）；转换约束正/负向与标准及宿主 std 一致；`unique_ptr<T[]>` 数组不协变约束由 NEG-38 锁定。
- **实现定义/载体边界**：C++98 `{}` 近似与 `_Conv_enable` 类模板垫片、公开类非 final 等 GCC/ABI 对齐属性均登记 §7.10；不构成标准强制承诺。
- **跨模块**：未改 `detail/platform/**`、`tools/**`、其它模块；1.1.10 其它模块（container/concurrency/type_traits 等）由各自 worker 负责；本轮未发现需 lead 处置的共享问题。
- **遗留**：无未决 P0/P1；P2 全部落盘（T 组契约、NEG-36/37/38、报告、§15、README 状态由 T1/lead 更新）。当前工作树改动仅 `tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_traits_test.cpp`、3 条负向、本契约、`docs/验证/1.1.10/smart_ptr.md`；P0-1 头改动已含于 HEAD `c64f4bf7`（暂停快照 `02d60606`）。

---

## §16 1.1.11 负向测试修订复核（task-260，契约同步）

> 范围：仅 `tests/negative/smart_ptr/`（34 例）与本节及 §0/§1/§3/§6/§12 注记、`docs/验证/1.1.11/smart_ptr.md`。库源码、公开头、正测、CMake 均未改动；不改共享 `docs/test-contract/cxx14.md`。详细逐条依据、GCC 6.4/宿主 std 对拍、命令输出与未执行声明见 `docs/验证/1.1.11/smart_ptr.md`。

### 16.1 口径与结论

- 依据 `docs/1.1.11计划书.md`、`docs/验证/1.1.11/README.md`、`docs/铁面测试规范.md` 的 N1/N2/N3 定义：
  - **N1**：C++14 明确禁止/拒绝（ill-formed/deleted/无匹配重载），保留，注释须给 C++14 条款与 GCC 6.4 现象，属标准强制约束；
  - **N2**：C++14 合法但本项目 D/C 类政策不提供，或属 B 类实现边界（固定 0~8 元、`aligned_storage` 1..256 桶）；保留为 B/C 边界负向，注释登记替代写法；
  - **N3**：旧契约/内部实现假设，删除或改写；本模块删除 4 条内部实现细节用例，N3 清零。
- 结果：**38 → 34 条；N1 26、N2 8、N3 删除 4**。未发现需要修改库源码的缺陷；未发现需 lead 裁决的跨模块问题（`cxx14::nullptr_t` 公开面收缩属 cstddef 共享政策，已在 cstddef 契约 #20/§3 登记，本模块仅引用）。
- `docs/验证/1.1.10/smart_ptr.md` 与 §15 保留 1.1.10 当时 38 例的历史记录，不追溯改写；当前状态以本节与 §0/§3 为准。

### 16.2 分类总表

| 分类 | 数量 | 用例（NEG 编号） | 处置 | 依据 / 替代 |
|---|---|---|---|---|
| N1 | 26 | 01–03、05–16、19、20、25、31–38 | 保留；12/19/20 纠正分类并补 `NEG-STD: c++14`；19 由原「C 类政策」纠正为语言/标准约束 | C++14 明确拒绝或标准/库本无该重载；GCC 6.4 + 宿主 std 对拍 |
| N2 | 8 | 04、17、18、21、23、24、29、30 | 保留；注释与 §3 行登记替代写法与 B/C 归属 | 04=B2 移动载体（`make_unique` 返回 `rvalue<unique_ptr>`，无真实移动构造；标准/宿主 std 接受 copy-init）；17=D 类 `unique()`；18=C 类 `*_explicit`/memory_order；21=C 类 `cxx14::nullptr_t`；23/24=0~8 元 B 边界；29/30=1..256 桶 B 边界 |
| N3 | 4 | 22、26、27、28 | **删除**（文件移除） | 22=`cxx14::unique_ptr_detail` 内部命名空间；26/27/28=派生内部控制块类，均非公开 A/B 接口 |

### 16.3 N3 删除（4 条）

- `neg_unique_ptr_detail_not_exported.cpp`（NEG-22）：`cxx14::unique_ptr_detail` 为内部命名空间（实现已迁 `detail::smart_ptr`），旧契约残留；不属公开接口，不锁定。
- `neg_control_block_ptr_final_derive.cpp`（NEG-26）、`neg_control_block_deleter_final_derive.cpp`（NEG-27）、`neg_control_block_inplace_final_derive.cpp`（NEG-28）：派生 `_Sp_counted_ptr/_deleter/_ptr_inplace` 属内部实现细节；`CXX14_DETAIL_FINAL` 仅锁实现层属性，不作为公开派生面承诺（§12 B-3、§7.10）。相关 `final` 实现保持在源码，不新增公开断言。

### 16.4 N1 纠正（3 条原分类/依据不实；NEG-04 另见 §16.5）

- **NEG-12** `neg_shared_ptr_compare_wrong_raw.cpp`：`shared_ptr<T> == T*` 无匹配——C++14 [util.smartptr.shared.cmp] 只提供 `shared_ptr`/`shared_ptr` 与 `shared_ptr`/`nullptr_t`（及反向）；GCC 6.4 `shared_ptr.h:336-363` 同；宿主 `std::shared_ptr<int> == (double*)0` 在 `-std=c++14` 下 g++/clang++ 同样拒绝；`(double*)0` 非空指针常量（非整型字面量 0/`nullptr`），不被 `nullptr_t` 重载吸收；属 N1。原注释「GCC 6.4 element_type* 重载已删除」不实（该重载为老 libstdc++ 扩展，GCC 6.4 已无），改引条款；补 `NEG-STD: c++14`。
- **NEG-19** `neg_smart_ptr_atomic_volatile.cpp`：`atomic_load(volatile shared_ptr*)` 在 C++14 [util.smartptr.shared.atomic] 无 volatile 重载，GCC 6.4 `shared_ptr_atomic.h` 无 `volatile` 重载，宿主 libstdc++ 15 亦无（探针 `/tmp/w118b-2-cp/host_volatile.cpp` 两编译器均拒）；拒绝源于标准/库本无该重载，**不属本库 C 类单序政策**，故由原「C 类不提供」纠正为 N1；补 `NEG-STD: c++14`。
- **NEG-20** `neg_smart_ptr_memory_order_arg.cpp`：`atomic_load(&p, order)` 两参形态无匹配——C++14 [util.smartptr.shared.atomic] 的 `atomic_load(const shared_ptr<T>*)` 仅单形参，带 memory_order 的只有 `*_explicit`（C 类政策不提供）；宿主 `std::atomic_load(&p, std::memory_order_seq_cst)` 在 `-std=c++14` 下亦无匹配；故属 N1（标准无该重载，而非「C 类不提供」）；替代说明见 NEG-18；补 `NEG-STD: c++14`。
- **NEG-04 由原 N1 纠正为 N2**（原注释称「C++14 明确拒绝」不实）：C++14 的 `std::unique_ptr` 有公共移动构造，`unique_ptr<X> p = make_unique<X>(...)` 是合法写法；宿主 `std::unique_ptr<int> a = std::make_unique<int>(1);` 在 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors` 下 g++/clang++ 均 rc=0。本库以 `cxx14::rvalue<unique_ptr>`/`tag` 载体模拟移动（§0 B2，不伪造 `T&&`），`make_unique` 返回该载体；复制初始化从载体出发落在私有拷贝构造而被拒绝。该负向锁定的是本库 B2 载体边界而非 C++14 标准拒绝，故按 N2 保留并登记替代写法（见 §16.5；直接初始化 `unique_ptr<X> p(make_unique<X>(...))` 与 `p = cxx14::move(q)` 在严格档 g++/clang++ 实测 rc=0）。

### 16.5 N2 保留与替代写法（8 条）

| # | 用例 | 分类/归属 | 替代写法 | 证据 |
|---|---|---|---|---|
| NEG-04 | `neg_unique_ptr_copy_init_from_make_unique.cpp` | B2 移动载体边界（C++14 合法；本库载体 copy-init 不可用） | 直接初始化 `cxx14::unique_ptr<X> p(cxx14::make_unique<X>(...));`；或 `p = cxx14::move(q)` | §0 B2、`move.hpp:526` `rvalue : tag`、`unique_ptr.hpp:549/698`；宿主 std 接受 copy-init |
| NEG-17 | `neg_smart_ptr_unique.cpp` | D 类政策（`shared_ptr::unique()` 不提供） | `p.use_count() == 1` | C++14 有、C++17 弃用、C++20 移除；§0 D 类、§1 S9、§7.9 |
| NEG-18 | `neg_smart_ptr_atomic_explicit.cpp` | C 类政策（单序原子） | 非 explicit 形态（恒 `seq_cst`）：`atomic_load(&p)`/`atomic_store(&p,v)` 等 | C++14 [util.smartptr.shared.atomic] 有 `*_explicit`；§0 C 类、§1 A2、§7.1 |
| NEG-21 | `neg_nullptr_t_not_exported.cpp` | C 类公开面收缩（cstddef #20） | `decltype(nullptr)` / `std::nullptr_t` | cstddef 契约 #20/§3 NEG；`marker` 已收 detail |
| NEG-23 | `neg_make_unique_nine_args.cpp` | B 类 0~8 元边界（U16） | 拆分 ≤8 元构造或直接 `new T(...)` 后 wrap | §1 U16、§2 注 3、§7 第 10 项 |
| NEG-24 | `neg_make_shared_nine_args.cpp` | B 类 0~8 元边界（S14） | 拆分 ≤8 元构造或 `shared_ptr<T>(new T(...))` | §1 S14、§2 注 3、§7 第 10 项 |
| NEG-29 | `neg_smart_ptr_make_shared_over_256_bucket.cpp` | B 类 `aligned_storage` 1..256 桶边界（S14） | 对齐 ≤256 或显式对齐分配器 + 删除器/自定义控制块 | §1 S14、§7.1、`aligned_buffer.hpp` |
| NEG-30 | `neg_smart_ptr_allocate_shared_over_256_bucket.cpp` | B 类同边界（S15） | 同 NEG-29（`allocate_shared` 控制块 `_M_storage` 同为 `aligned_buffer`） | §1 S15、§7.1；1.1.11 更正「allocate_shared 512 可过」旧述 |

说明：NEG-29/30 在 C++14 的拒绝点位于 `aligned_storage<512,512>` 桶外未定义（`aligned_buffer.hpp` + `type_traits.hpp` 1..256 特化），`make_shared` 与 `allocate_shared` 两路同；正测 `smart_ptr_cxx14_attr_align_tls_test.cpp` 仅覆盖 64/128/256，无 >256 正例。1.1.11 统一更正 §1 S15 行与两负向注释的旧表述。

### 16.6 N1 维持清单（23 条）

NEG-01/02/03/05/06/07/08/09/10/11/13/14/15/16/25/31/32/33/34/35/36/37/38：维持原 N1 分类与注释；本轮纠正 NEG-12/19/20（N1）与 NEG-04（N1→N2），并核对全部 26 条 N1 的 NEG-EXPECT/NEG-LINE 仍命中（`run_negative_tests.py` 34/34）。

### 16.7 本轮契约/测试改动落盘

- 负向：改 11 个文件（NEG-04/12/17/18/19/20/21/23/24/29/30 的注释与 `NEG-STD: c++14`/`NEG-EXPECT` 行），删 4 个文件（NEG-22/26/27/28）；总计 34。
- 契约：§0 行 11/12/13、§0 分类（C/D 段）、§1 U16/S9/S14/S15/A2、§3（标题 34、分类说明、表行 NEG-04/12/17/18/19/20/21/23/24/29/30、运行证据）、§6 计数、§12 B-1/B-3、新增 §16；行集/计数不变（57 行 A16/B41/C0/D0；公开头 5/5211；unit 15/163；cxx14 8/47；回归 4/4）。
- 报告：新建 `docs/验证/1.1.11/smart_ptr.md`（9 节）。
- 未改：`include/**`、`tests/unit/**`、`tests/cxx14/**`、其它模块负向、`docs/test-contract/cxx14.md`、CMake、`tools/**`。

### 16.8 验证（2026-12-24，本机真实执行）

- **负向（权威）**：`python3 tools/run_negative_tests.py --repo . --module smart_ptr --jobs 4 --cxx g++` → **34/34 PASS**（FAIL 0）；`--cxx clang++` → **34/34 PASS**（FAIL 0）。
- **C++14 对拍探针**：`g++/clang++ -std=c++14 -Iinclude -c` 对 11 个重写文件全部报错且诊断落在 NEG-LINE 窗口（见 §16.4/16.5 与报告）；宿主 `std::` 探针：NEG-12/19/20 同样拒绝（N1 佐证），NEG-04 接受（证明属 B2 载体边界而非标准拒绝）；GCC 6.4 `shared_ptr.h:336-363`、`shared_ptr_atomic.h`、`unique_ptr.h:359` 核对。
- **严格档正向/CTest**：未重跑（本轮未改库/正测；1.1.10 与 1.1.11 T0 基线保持）；作为历史基线，1.1.10 §15.4 记录 g++/clang++ 严格档 8 TU/47 TEST 通过、独立 ctest 27/27。
- **契约/纯度/格式**：`python3 tools/check_contract_refs.py --repo . --module smart_ptr`、`python3 tools/test_purity.py --repo . --module smart_ptr --gate`、`git diff --check` 输出见报告。
- **未执行声明**：未 commit/切分支/push；未重跑三机/覆盖率/变异/ASan/TSan/全量 ctest（本轮不改库/正测，仅负向与文档）；`-m32` 未跑（无 32 位特有面）；未做 1.1.11 三机验证（按计划书在 1.1.11 打 tag 前由 lead 安排）。
