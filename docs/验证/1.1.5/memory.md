# memory 模块 · 1.1.5 属性审计报告（noexcept / throw / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.5 / **异常规范（noexcept / throw() 申报与真实性）** |
| 模块 | `memory`（公开头 `include/cxx14/memory/{memory,allocator}.hpp`；自有 `detail/memory/**` 6 头；写域含 `detail/container/allocator.hpp`；`addressof`/`destroy`/`uninitialized_*` 与 `default_delete`/`make_unique` 为暴露面只读对拍，审计边界见 §1） |
| worktree / 分支 | `/home/honor/桌面/tmp/cxx14-115-worktrees/memory` / `ver115/memory`（基线 `84acc17ae`，由 lead 建独立 worktree，分支从基线新建） |
| 参考 | C++14 [allocator.traits.members]/[pointer.traits]/[ptr.align]/[util.dynamic.safety]/[allocator.uses]/[default.delete]；**vendored GCC 6.4 libstdc++**（`third_party/gcc-6.4/include/c++/6`，主基准）＋本机 g++ 13.3.0 std 作第二观察列（参考实现差异单列）；编译器本机 g++ 13.3.0 + clang++ 18.1.3（C++98/C++14 双模式） |
| 结论 | **P0 = 4（已修复）**：`pointer_traits<T*>::pointer_to`、`get_pointer_safety`、`allocator_traits::max_size` 在 GCC 6.4 与 C++14 标准中均为**无条件 noexcept**；`align` 在 GCC 6.4 为无条件 noexcept（C++14 标准未强制、按契约选择补 `throw()`）；1.1.4 及以前均缺 throw()（C++14 模式 `noexcept(...)` 为 false）。**P2 = 1（已修复）**：`pointer_safety` 载体 `operator _enum()` 补 throw()（scoped enum 值转换本不抛）。**P1/B 新登记 2 项（跨模块、未改）**：smart_ptr `default_delete` 构造缺 noexcept、container `allocated_ptr` 构造缺 noexcept；既有 B1–B8 不变。**参考实现差异/继承风险 2 项登记**：本机 GCC13 的 `allocator_traits::construct/destroy` 条件 noexcept（GCC 6.4 与 C++14 标准均无，按标准未规定/契约选择保留不标）；`__alloc_swap<_Alloc,false>::_S_do_it` 的 GCC 6.4 同源 `_GLIBCXX_NOEXCEPT`（体内可调可抛 swap，继承参考行为）。 |
| 验证 | memory 相关 13/13 通过（12 既有 unit TU + 新增 `memory_noexcept_test` 8 TEST）；负向 memory 13 项 FAIL 0；先红后绿探针：基线头 9 MISMATCH → 修后 0 MISMATCH（GCC/Clang C++14 双编译器）；严格档 g++/clang++ × C++98/C++14 0 告警；对拍资产见 §7 |

## 1. 审计口径与范围边界

- 1.1.5 判级（`接口属性审查范围.md` §3）：
  - **P0**：标准/GCC 6.4 为**无条件 noexcept** 而 cxx14 缺失（退化）；条件 noexcept 被写成无条件 throw()（体内可抛）；`throw()` 体内含可抛调用而 C++14 应传播；trait 声称 nothrow 但实际可抛。
  - **P1/B**：C++98 载体导致的近似/不可表达；跨模块归属项。
  - **P2**：载体辅助操作如实标注、测试与文档同步。
  - **真实性红线**：不得伪标 throw()/noexcept；`throw()` 只用于「体内恒不抛」或「标准明定无条件 noexcept（可抛即按契约 terminate，与 GCC 同）」。
- **审计边界**（与 1.1.4 一致）：
  - 本模块写域/所有者：`detail/memory/{align,pointer_traits,pointer_safety,allocator_traits,uses_allocator,traits_probe}.hpp`、`memory/{memory,allocator}.hpp`、`detail/container/allocator.hpp`（`allocator`/`new_allocator`/`__alloc_*`/`detail::container::allocator_traits` 子集）、`tests/unit|negative|cxx14/memory/**`。
  - 暴露面只读对拍：`detail/container/memory.hpp`（`addressof`/`destroy`/`uninitialized_*`，owner=container）、`smart_ptr` 的 `default_delete`/`make_unique`（经 `memory.hpp` 转发，owner=smart_ptr）。发现跨模块缺口只登记并回报 lead，不在本任务改。
  - 不提供（D 类，1.1.4 已定）：`get_temporary_buffer`/`return_temporary_buffer`/`raw_storage_iterator`/`auto_ptr`、`allocator<T>::address/construct/destroy`（C++17 移除）、`destroy_at`/`uninitialized_default_construct`（C++17/20）、`to_address`（C++20）。其中 `get_temporary_buffer` 在 GCC 6.4 `bits/stl_tempbuf.h:85` 标 `_GLIBCXX_NOEXCEPT`，因本库 D 类不提供，不构成 P0（见 §4 注）。
- 参考清单（GCC 6.4，`third_party/gcc-6.4/include/c++/6`）：
  - `<memory>`：`:115 align(...) noexcept`、`:147 get_pointer_safety() noexcept`；`:134/138/141/144` `declare_reachable`/`undeclare_reachable`/`declare_no_pointers`/`undeclare_no_pointers` 无 noexcept。
  - `bits/ptr_traits.h`：`:141 pointer_traits<T*>::pointer_to(...) noexcept`；主模板 `pointer_to`（:110-116）无 noexcept。
  - `bits/alloc_traits.h`：`:366` 通用 `max_size(...) noexcept`、`:495` `allocator` 特化 `max_size(...) noexcept`；`allocate`/`deallocate`/`construct`/`destroy`/`select_on_container_copy_construction` 无 noexcept（`:342/355/474/486` 等）。
  - `bits/allocator.h`：`:131/133/137/139` `allocator` ctor/copy/异型 ctor/析构 `throw()`；`:147/153/159/165` `operator==/!=` `_GLIBCXX_USE_NOEXCEPT`；`:183/189` `__alloc_swap<_Alloc>::_S_do_it` `_GLIBCXX_NOEXCEPT`；`:199-212` `__alloc_neq` 无 noexcept；`__shrink_to_fit_aux`（:219/225）`noexcept`（容器内部，非 memory 范围）。
  - `ext/new_allocator.h`：`:79/81/84/86/89/93/113` ctor/copy/异型 ctor/析构/`address`×2/`max_size` 均为 `_GLIBCXX_*NOEXCEPT`；`allocate`/`deallocate`/`construct`/`destroy` 与 `operator==/!=` 无 noexcept。
  - `bits/move.h`：`:47 __addressof` `_GLIBCXX_NOEXCEPT`；`:135 std::addressof noexcept`。
  - `bits/uses_allocator.h`：`allocator_arg_t() = default`（C++14 下隐式 noexcept）、`allocator_arg` constexpr；`_Sink::operator=` 与 `__use_alloc` 无 noexcept。
  - `bits/stl_construct.h`、`bits/stl_uninitialized.h`：无 noexcept；`bits/stl_tempbuf.h:85` `get_temporary_buffer` `_GLIBCXX_NOEXCEPT`。
  - 跨模块参考：`bits/allocated_ptr.h:52/65/78`（ctor/move ctor/`operator=(nullptr_t)` noexcept）；`bits/unique_ptr.h:57/66/88/101`（`default_delete` 默认/转换构造 noexcept）。
- 方法：
  1. 逐头通读 + 对 GCC 6.4 全量 grep（`NOEXCEPT|noexcept|throw()`）建立「参考真值清单」；
  2. C++14 模式三列对拍探针 `noexcept_cxx14_probe.cpp`：`std13`（本机 g++13 std）/ `cxx14` / `base6.4`（GCC 6.4 基准手工真值），判定 `cxx14 == base6.4`；负向对照锁定「GCC 6.4 无 noexcept 处不得伪标」；
  3. 先红后绿：`git archive 84acc17ae include` 快照 + 同一探针 = 红；工作树头 = 绿；g++/clang++ 双编译器；
  4. 新增 C++14 标准模式 gtest 回归（`tests/cxx14/memory/memory_noexcept_test.cpp`），并跑 unit memory 12 TU、负向 memory、严格档编译。

## 2. 对拍结果

### 2.1 参考真值 vs 1.1.4 现状 vs 1.1.5 处置

| 实体/位置 | GCC 6.4 基准 | 1.1.4 现状（C++14 `noexcept`） | 1.1.5 处置 |
|---|---|---|---|
| `align`（`detail/memory/align.hpp`） | `<memory>:115` noexcept | **false**（缺 throw()） | **P0-1** 补 throw() → true |
| `pointer_traits<T*>::pointer_to`（`pointer_traits.hpp`） | `bits/ptr_traits.h:141` noexcept | **false**（缺 throw()） | **P0-2** 补 throw() → true |
| `get_pointer_safety`（`pointer_safety.hpp`） | `<memory>:147` noexcept | **false**（缺 throw()） | **P0-3** 补 throw() → true |
| `allocator_traits::max_size`（`allocator_traits.hpp`） | `bits/alloc_traits.h:366/495` noexcept；C++14 [allocator.traits.members] noexcept | **false**（缺 throw()） | **P0-4** 补 throw() → true |
| `pointer_safety::operator _enum() const`（载体） | 等价 scoped enum 转换（不抛） | **false** | **P2** 补 throw() → true |
| `pointer_traits<P>::pointer_to` 主模板 | 无 noexcept | false | 保持不标（负向对照） |
| `allocator_traits`：`allocate/deallocate/construct/destroy/select_on_container_copy_construction` | 无 noexcept | 均 false | 保持不标（负向对照） |
| `allocator`/`new_allocator`：ctor/copy/异型 ctor/析构/`address`/`max_size`/`operator==`/`!=` | `throw()`/`_GLIBCXX_*NOEXCEPT`（`new_allocator::operator==/!=` 除外） | true（已对齐） | 无需改 |
| `allocator`/`new_allocator`：`allocate/deallocate/construct/destroy` | 无 noexcept | false | 无需改 |
| `detail::container::allocator_traits::max_size`（容器子集） | 同 `allocator_traits` | true（已 throw()） | 无需改 |
| `__alloc_swap<_Alloc,true/false>::_S_do_it` | `bits/allocator.h:183/189` `_GLIBCXX_NOEXCEPT` | true（throw()） | 无需改（继承风险见 §4） |
| `__alloc_neq`、`__alloc_on_copy/move/swap` | 无 noexcept | false | 无需改 |
| `allocator_arg_t` 默认构造 | 隐式 noexcept | true（throw()） | 无需改 |
| `uses_allocator`、`_Sink::operator=`、`__use_alloc` | 无 noexcept | false | 无需改 |
| `addressof`（`detail/platform/support/addressof.hpp:33`） | `bits/move.h:47/135` noexcept | true（throw()） | 无需改 |
| `uninitialized_copy/copy_n/fill/fill_n/default_n`、`destroy`/`destroy_n` | 无 noexcept | 均 false | 无需改 |
| `declare_reachable`/`undeclare_reachable`/`declare_no_pointers`/`undeclare_no_pointers` | 无 noexcept | 均 false | 无需改 |
| `get_temporary_buffer` | `bits/stl_tempbuf.h:85` noexcept | 不提供（D 类） | 不计 P0（§4 注） |
| `default_delete` 默认/转换构造（smart_ptr） | `bits/unique_ptr.h:57/66/88/101` noexcept | **false** | 跨模块 P1 候选（§4 B9，未改） |
| `__allocated_ptr` 构造/接管拷贝构造（container） | `bits/allocated_ptr.h:52/65` noexcept | **false** | 跨模块 P1 候选（§4 B10，未改） |
| `make_unique` | 无 noexcept | false | 一致 |

### 2.2 三列探针矩阵（C++14 模式，`-std=c++14`）

- 驱动：`/home/honor/桌面/tmp/cxx14-115-probes/memory/noexcept_cxx14_probe.cpp`；32 个 cxx14 判定行 + 3 个跨模块观察行。
- **红（基线 `84acc17ae` 头快照，`out/red_before.txt`）**：`fails=9 xmod_drift=3`，退出码 1；9 行 MISMATCH = P0 共 7 行（`align`、`pointer_traits<int*>::pointer_to`、`get_pointer_safety`、`allocator_traits<{MinAlloc,MaxAlloc,ThrowMaxAlloc,NotThrowAlloc}>::max_size`）+ P2 共 2 行（`pointer_safety -> int conversion`、`pointer_safety == comparison`）。
- **绿（工作树头，`out/green_after_gcc.txt` / `out/green_after_clang.txt`）**：g++ 13.3.0 与 clang++ 18.1.3 均 `fails=0 xmod_drift=3`，退出码 0；全部负向对照保持 `false`（未伪标）。
- 说明：以 GCC 6.4 基准三列后，`allocator_traits::construct`/`destroy` 2 行按参考实现差异归位（见 §4 A1），不进入 P0/MISMATCH 计数；红值稳定为 9。
- 跨模块 3 行在修前修后均 `[XMOD-DRIFT]`（cxx14=false / base=true）：`default_delete<int>()`、`default_delete<Base>(default_delete<Derived>)`、`allocated_ptr` 构造。
- 行为回归（`memory_noexcept_test` 内实调用）：`align` 返回原/对齐指针并扣减 space；`pointer_traits<int*>::pointer_to` 返回 `&i`；`get_pointer_safety()` 等于 `pointer_safety::relaxed`；`allocator_traits::max_size` 有/无成员分支值（1000 / `SIZE_MAX/sizeof(int)`）；`uninitialized_copy`/`fill` 结果正确；`pointer_safety` 比较语义不变。

## 3. P0（已修复）

### P0-1 `align` 缺 noexcept（GCC 6.4 无条件 noexcept；标准未强制）

- 位置：`include/cxx14/detail/memory/align.hpp:52-53`（`align`）。
- 参考/标准：GCC 6.4 `<memory>:115 align(size_t, size_t, void*&, size_t&) noexcept`（实际定义于 `bits/align.h:62`；本机 g++13 同）；C++14 [ptr.align] 声明**未**要求 `noexcept`（实现恒不抛；本库按参考实现与主流实现选择 `throw()`，登记为 B 类契约选择，不依赖 `std::align` 标注）。
- 1.1.4 现状：函数无异常规范；C++14 模式 `noexcept(cxx14::align(...))` = false，而 `std::align` = true；1.1.4 头注释写「C++98 改写：去掉 noexcept」。
- 红：`align(noexcept) std13=true cxx14=false base6.4=true [MISMATCH]`。
- 修复：签名改 `throw()`（C++98 语法，C++11+ 等价 `noexcept(true)`；C++98 档无 `noexcept` 关键字）。体内只做整数比较/位运算/指针算术与赋值，不抛。
- 绿：`align(noexcept) std13=true cxx14=true base6.4=true [OK]`；严格档 g++/clang++ C++14 通过。

### P0-2 `pointer_traits<T*>::pointer_to` 缺无条件 noexcept

- 位置：`include/cxx14/detail/memory/pointer_traits.hpp:124-126`（`pointer_traits<_Tp*>` 偏特化）；主模板 `pointer_to`（:103-105）GCC 6.4 本身无 noexcept，保持不标。
- 参考/标准：GCC 6.4 `bits/ptr_traits.h:141` `pointer_to(__make_not_void<element_type>&) noexcept`；C++14 [pointer.traits.functions] 对 `pointer_traits<T*>` 为 `noexcept`（本机 g++13 同）。
- 1.1.4 现状：无 throw() → `noexcept(...)` = false。
- 红：`pointer_traits<int*>::pointer_to std13=true cxx14=false base6.4=true [MISMATCH]`；同探针中 `pointer_traits<FancyPtr>::pointer_to`（主模板）三列均 false，确认没有误伤主模板。
- 修复：偏特化 `pointer_to` 改 `throw()`；体内仅 `cxx14::addressof(__r)`（`addressof` 本身已 throw()），恒不抛。
- 绿：`pointer_traits<int*>::pointer_to ... [OK]`；负向主模板仍 false `[OK]`；单元测试 `MemoryNoexcept.PointerTraitsPointerTo` 通过（含运行返回值 `&value`）。

### P0-3 `get_pointer_safety` 缺无条件 noexcept

- 位置：`include/cxx14/detail/memory/pointer_safety.hpp:90-92`。
- 参考/标准：GCC 6.4 `<memory>:147 get_pointer_safety() noexcept { return pointer_safety::relaxed; }`；C++14 [util.dynamic.safety] 声明 `noexcept`。
- 1.1.4 现状：无 throw() → false。
- 红：`get_pointer_safety() std13=true cxx14=false base6.4=true [MISMATCH]`。
- 修复：签名改 `throw()`；体内只构造 `pointer_safety::relaxed`（走已 `throw()` 的 `pointer_safety(_enum)` 构造），恒不抛。
- 绿：`get_pointer_safety() ... [OK]`；`MemoryNoexcept.GetPointerSafety` 通过。
- 同组其余 5 个钩子（`declare_reachable` 等）GCC 6.4 无 noexcept，保持不标（探针/§2.1 确认）。

### P0-4 `allocator_traits::max_size` 缺无条件 noexcept

- 位置：`include/cxx14/detail/memory/allocator_traits.hpp:298-302`。
- 参考/标准：GCC 6.4 `bits/alloc_traits.h:366`（通用）与 `:495`（`allocator` 特化）均 `noexcept`；C++14 [allocator.traits.members] 声明 `static size_type max_size(const Alloc& a) noexcept`。
- 1.1.4 现状：无 throw() → false（通用版与自定义分配器均 false）；`detail::container::allocator_traits::max_size` 子集早已 throw()，完整版遗漏。
- 红：4 行 `allocator_traits<{MinAlloc,MaxAlloc,ThrowMaxAlloc,NotThrowAlloc}>::max_size` 均 `std13=true cxx14=false base6.4=true [MISMATCH]`（`ThrowMaxAlloc::max_size` 自身可抛亦须 true，因为标准/GCC 是无条件 noexcept）。
- 修复：通用 `max_size` 签名改 `throw()`。**真实性说明**：这是标准明定的无条件 noexcept，不是把条件 noexcept 误写成无条件——若用户分配器的 `max_size()` 可抛，按契约必须 `std::terminate`（GCC 6.4 同，`_S_max_size` 内直接调用 `__a.max_size()`）；`_S_max_size` 与回退分支本身不抛（除法/常量）。回退值行为不变（`MinAlloc` 仍 `SIZE_MAX/sizeof(int)`、`MaxAlloc` 仍 1000）。
- 绿：4 行 `[OK]`；`MemoryNoexcept.AllocatorTraitsMaxSize` 通过（含 `allocate/deallocate/construct/destroy/select` 仍为 false 的负向对照）。

## 4. P1 / B 登记（含跨模块与参考实现差异）

| # | 组 | 偏离/边界 | 说明与判定 | 处置 |
|---|---|---|---|---|
| B1 | `pointer_safety` scoped-enum 载体 | `is_enum`/`is_trivial`/隐式 int 泄漏等（同 1.1.4 B1）；本轮仅补 `operator _enum()` 的 throw()，载体类型不变 | C++98 无 scoped enum；`struct + _enum + operator _enum()` 为既定载体；`is_enum`/`is_trivial` 差异仍在（本报告复核保持） | **B/P1（延续）**；`noexcept(static_cast<int>(ps))` 已对齐（P2 修复） |
| B2 | `allocator_arg_t` triviality | `is_trivial`/`is_trivially_default_constructible` std 1 / cxx 0 | C++98 无 `= default`；`throw()` 默认构造已使 `is_nothrow_default_constructible` 对齐（探针 `allocator_arg_t default ctor` true `[OK]`） | **B（延续）** |
| B3 | C++98 alias-template 载体 | `rebind_alloc` C 类不提供；`rebind_traits`/`__alloc_rebind` 替代；`pointer_traits::rebind<U>::other` | C++98 无 alias template；1.1.4 既定 | **C/B（延续）** |
| B4 | `allocator_traits::construct` 0~8 元转发 | 完美转发/右值由固定重载 + `tag<T>` 移动载体承载 | C++98 无变参/右值；1.1.2 已登记 | **B（延续）** |
| B5 | `uses_allocator` 构造分派 | 恒取 `__uses_alloc2`（末尾 allocator）；无公开可达路径 | 内部辅助；C++98 无 `is_constructible` | **B（延续）** |
| B6 | `allocator` 派生自 `new_allocator` | `is_convertible<allocator<int>, new_allocator<int>>` 等与 GCC 6.4 一致、与 GCC 15 不同 | 按 GCC 6.4 基准；1.1.4 已登记 | **A（oracle 注记，延续）** |
| B7 | Clang C++98 私有成员 SFINAE | `uses_allocator` + private `allocator_type`：clang98 硬错 | 编译器/语言模式边界；本轮未改，1.1.4 已登记 | **B（延续）** |
| B8 | 跨模块暴露边界 | `memory.hpp` 暴露 `make_unique`/`default_delete`/`unique_ptr`（owner=smart_ptr）；`allocator`/`addressof`/`uninitialized_*` 实体在容器支撑层（owner=container） | 1.1.4 已登记；本轮仅读对拍（结果见 §2.1 与 B9/B10） | **跨模块注记（延续）** |
| **B9** | **跨模块 P0 候选（owner=smart_ptr）**：`default_delete` 构造缺 noexcept | `include/cxx14/smart_ptr/detail/default_delete.hpp:54/90` `default_delete()` 与 `:69/:108` 转换构造无 throw()；GCC 6.4 `bits/unique_ptr.h:57/66/88/101` 均 `noexcept`。探针：`default_delete<int>()`、`default_delete<Base>(default_delete<Derived>)` 均 cxx14=false / base=true | 不在 memory 写域（smart_ptr 归属），未改；`default_delete` 经 `<memory>` 暴露，故在 memory 报告登记。`make_unique` GCC 无 noexcept，cxx14 一致；`default_delete::operator()` GCC 无 noexcept，cxx14 一致（待 smart_ptr 1.1.5 任务核对） | **P1 登记（跨模块）**；已报 lead，建议 task-48（smart_ptr）修复并加 C++14 对拍 |
| **B10** | **跨模块 P0 候选（owner=container）**：`__allocated_ptr` 构造缺 noexcept | `include/cxx14/detail/container/allocated_ptr.hpp:80/86`（ctor/模板 ctor）与 `:93`（接管式拷贝 ctor，GCC 移动构造的 C++98 等价物）无 throw()；GCC 6.4 `bits/allocated_ptr.h:52/65` noexcept。探针：构造 cxx14=false / base=true | 不在 memory 写域（`detail/container/**` 除 `allocator.hpp` 归 container），未改；已同步 hunter-container。注：GCC `:78 operator=(nullptr_t) noexcept` 在 cxx14 无对应重载；析构 C++14 隐式 noexcept、`reset` GCC 无 noexcept，勿误标 | **P1 登记（跨模块）**；已报 lead + hunter-container |
| A1 | 参考实现差异：`allocator_traits::construct`/`destroy` | 本机 g++13 给条件 noexcept（`noexcept(noexcept(_S_construct(...)))`）；GCC 6.4 与 C++14 标准均无 noexcept（标准未规定） | 按标准未规定/契约选择保留不标（负向对照锁定）；C++14 模式 `std13=true / cxx14=false / base6.4=false` 属预期差异，不是缺陷；若未来切换基准再评估 | **登记（标准未规定/契约选择）** |
| A2 | 继承参考的 `__alloc_swap` noexcept 风险 | `detail/container/allocator.hpp` 的 `__alloc_swap<_Alloc,false>::_S_do_it` 标 throw()（对齐 GCC 6.4 `bits/allocator.h:189` `_GLIBCXX_NOEXCEPT`），体内 `if (__one != __two) swap(__one, __two);` 可调用可抛的 `swap`/`operator!=` | GCC 6.4 同源行为（终止而非传播）；1.1.5 红线要求对齐参考，未改；容器 `swap` 的真实异常安全属 container 1.1.5 审计范围，建议其核对 | **A 注记（跨模块提示）** |
| A3 | `get_temporary_buffer` D 类 | GCC 6.4 `bits/stl_tempbuf.h:85` 标 `_GLIBCXX_NOEXCEPT`；本库按 1.1.4 裁决 D 类不提供 | 无公开名字可标，不计 P0；负向用例已锁定不提供 | **D（延续，记录）** |
| A4 | `__alloc_neq`、`__alloc_on_copy/move/swap` | GCC 6.4（`bits/allocator.h:199-212`、`bits/alloc_traits.h`）均无 noexcept | cxx14 一致（无 throw()），无需改 | **已对齐** |

## 5. P2（已做 / 建议）

1. **已做**：`pointer_safety::operator _enum() const` 补 `throw()`（`pointer_safety.hpp:50`）——只读 `_M_e` 恒不抛；C++14 scoped enum 值转换/比较不抛，补后 `noexcept(static_cast<int>(ps))` 与 `noexcept(cps == cxx14::pointer_safety::relaxed)` 均与 std 对齐（红→绿由探针 2 行 + `MemoryNoexcept.PointerSafetyCarrier` 锁定）。
2. **建议（汇总轮/契约同步，非本任务写域）**：
   - `docs/test-contract/memory.md`：补 1.1.5 证据（`tests/cxx14/memory/memory_noexcept_test.cpp`，8 TEST；`MemoryNoexcept.*`）；登记 P0-1..P0-4 的 `throw()` 契约与「无条件 noexcept 处可抛即 terminate（与 GCC 同）」口径；补 `pointer_safety` 转换操作 `noexcept` 对齐说明。
   - `docs/API分析/13-memory.md`：若列 `align`/`pointer_traits`/`get_pointer_safety`/`allocator_traits::max_size`，注 1.1.5 已补异常规范；`get_temporary_buffer` 仍 D 类。
   - 跨模块：smart_ptr（B9）、container（B10/A2）1.1.5 报告引用本文 §2/§4。
3. 测试覆盖：新增 `tests/cxx14/memory/memory_noexcept_test.cpp`（8 TEST：Align / PointerTraitsPointerTo / GetPointerSafety / AllocatorTraitsMaxSize / AllocatorAndNewAllocatorMembers / UsesAllocatorAndArg / PointerSafetyCarrier / AddressofAndUninitialized），正负向兼有；C++98 unit 不加无意义断言（C++98 无法观察函数 `throw()`）。

## 6. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/detail/memory/align.hpp` | 修改 | P0-1：`align` 补 `throw()`；头注释更新 |
| `include/cxx14/detail/memory/pointer_traits.hpp` | 修改 | P0-2：`pointer_traits<T*>::pointer_to` 补 `throw()`；主模板保持不标 |
| `include/cxx14/detail/memory/pointer_safety.hpp` | 修改 | P0-3：`get_pointer_safety` 补 `throw()`；P2：`operator _enum()` 补 `throw()` |
| `include/cxx14/detail/memory/allocator_traits.hpp` | 修改 | P0-4：`allocator_traits::max_size` 补 `throw()`；注释说明无条件 noexcept 契约 |
| `tests/cxx14/memory/memory_noexcept_test.cpp` | 新增 | 1.1.5 C++14 模式 noexcept 对拍 + P0/P2 回归（8 TEST，正负向对照） |
| `docs/验证/1.1.5/memory.md` | 新增 | 本报告 |

未改：`detail/container/allocator.hpp`（审计后全部对齐，无需改）、`memory/{memory,allocator}.hpp`（仅转发）、版本/伞头/CMake/其他模块/主仓。

## 7. 构建与验证（本机 g++ 13.3.0 / clang++ 18.1.3，串行 `-j2`）

构建与测试（只编/跑 memory 相关目标，未跑全量 ctest；未 ssh）：

```bash
cd /home/honor/桌面/tmp/cxx14-115-worktrees/memory
cmake -S . -B build-115 -G Ninja -DCMAKE_BUILD_TYPE=
cmake --build build-115 -j2 --target \
  cxx14_test_unit_memory_{align_addressof,allocator_traits,const_volatile_mutable,explicit_conversion,memory_allocator,memory_smoke,pointer_safety,pointer_traits,ref_boundary,special_members_access,uninitialized,uses_allocator}_test \
  cxx14_test_cxx14_memory_memory_noexcept_test
ctest --test-dir build-115 -R "memory" -j2 --output-on-failure
# 100% tests passed, 0 tests failed out of 13
#   cxx14_test_cxx14_memory_memory_noexcept_test ... Passed（8 TEST）
#   12 个既有 memory unit TU 全过（另含 C++14 模式 memory 测试 1 个）
python3 tools/run_negative_tests.py --repo . --module memory --jobs 4
# 13/13 PASS（negative/memory）
```

严格档（`-pedantic-errors -Wall -Wextra -Werror`，g++ 与 clang++）：
- C++98：`memory/{allocator_traits,pointer_traits,pointer_safety,align_addressof,explicit_conversion}_test.cpp` 全部 0 告警通过；
- C++14：新增 `tests/cxx14/memory/memory_noexcept_test.cpp` 0 告警通过（gtest 用 `-isystem` 引入）；探针 `noexcept_cxx14_probe.cpp` 在 g++/clang++ `-std=c++14 -pedantic-errors -Werror` 下 0 告警通过。

对拍资产（探针目录，不入库）：`/home/honor/桌面/tmp/cxx14-115-probes/memory/`
- `noexcept_cxx14_probe.cpp`：C++14 三列 noexcept 对拍（32 行 + 3 跨模块行）；
- `run_evidence.sh`：基线头快照 → 红探针 → 绿探针（GCC/Clang）→ 严格档 → 负向 memory；
- `before/include/`（`git archive 84acc17ae include` 快照）、`out/red_before.txt`（`fails=9 xmod_drift=3`）、`out/green_after_gcc.txt`、`out/green_after_clang.txt`（`fails=0 xmod_drift=3`）。

## 8. 后续交接

- **smart_ptr（task-48）**：B9——`default_delete` 默认/转换构造补 `throw()`（GCC 6.4 `bits/unique_ptr.h:57/66/88/101`），并核对 `unique_ptr`/`shared_ptr` 的析构/移动/`swap`/`reset`/`release`/`make_shared`/`allocate_shared`；可复用本报告探针的 `default_delete` 两行并扩展。
- **container（task-43，hunter-container）**：B10——`__allocated_ptr` 构造/接管拷贝构造补 `throw()`（GCC 6.4 `bits/allocated_ptr.h:52/65`）；A2——`__alloc_swap` 的 `throw()` 体内可抛（参考同源），容器 `swap`/移动赋值路径需按 container 口径核对；另 `detail/container/memory.hpp` 的 `uninitialized_*`/`destroy` 无 noexcept 与 GCC 6.4 一致，无需改。
- **汇总轮**：§5 文档/契约同步；B1–B8 延续；A1 参考实现差异（GCC 6.4 与 g++13 的 `construct/destroy` 条件 noexcept）按标准未规定/契约选择保留不标，若未来切换基准需复核。
- **后续轮（1.1.6+）**：`rebind_alloc`（C 类）、`pointer_traits::rebind` 别名形态（B）、`uses_allocator` 分派（B5）等 C++98 结构限制保持登记，不因 noexcept 轮改变。

> **测试侧最终口径（2026-12-19）**：`tests/cxx14/memory/memory_noexcept_test.cpp` 仅使用标准公开头；标准强制项与 `std::` 严格对拍；`align`（标准未规定 noexcept）、`get_pointer_safety`/`pointer_safety`（标准强制但非全实现公开提供）、`new_allocator`（非标准扩展）、`construct/destroy`（标准未标 noexcept）以 cxx14 侧直接断言锁定并登记「标准未规定/契约选择」（§9.2）；参考真值保留在本报告 §2/§4。见 §9。

## 9. 测试侧铁面口径与最终验证（2026-12-19）

### 9.1 最终口径

- 测试侧**零平台/编译器宏、零能力分档、零 `#if`（include guard 除外）、零跳过/放宽**：`tests/unit/memory`、`tests/negative/memory`、`tests/cxx14/memory` 不引用 trait 精确性/标准等级/编译器分支宏，不含 `GTEST_SKIP` 或条件早退。
- **C++14 标准对拍统一在 `tests/cxx14/memory/memory_noexcept_test.cpp`**（`-std=c++14`，8 TEST / 64 EXPECT / 221 行）：标准强制项与 `std::` 严格对拍（`allocator` 成员、`pointer_traits<T*>::pointer_to`、`allocator_traits::max_size`、`uninitialized_copy/fill`、`addressof`）；标准未规定/契约选择项以 cxx14 直接断言锁定并登记（§9.2）。
- **C++98 单测只做本库契约直接断言**：`tests/unit/memory/explicit_conversion_test.cpp`、`special_members_access_test.cpp` 的 trait 断言均为 `EXPECT_TRUE/FALSE` 直接断言，不引用 `std::` oracle 或 trait 精确性宏；断言未删未弱化。
- 负向用例 13 项全部通过、未删未弱化；负向语义由既有负向用例与 C++14 直接断言覆盖。

### 9.2 标准强制项对拍与契约登记项

| 项 | 标准/参考 | 最终测试处置 | 登记 |
|---|---|---|---|
| `align` | C++14 [ptr.align] 未要求 noexcept；GCC 6.4 恒不抛并标 noexcept | cxx14 侧 `throw()` 直接断言 + 运行期行为断言 | **标准未规定/契约选择**（对齐参考实现与主流实现，恒不抛；不依赖 `std::align` 标注） |
| `pointer_traits<T*>::pointer_to`、`allocator_traits::max_size`、`allocator` 成员、`uninitialized_copy/fill`、`addressof` | C++14 标准强制无条件 noexcept（[pointer.traits.functions]/[allocator.traits.members]/[default.allocator]/[specialized.algorithms]） | `std::` 严格对拍（`EXPECT_EQ(noexcept(cxx14::...), noexcept(std::...))`）+ 直接断言双锁定 | 标准强制项（A） |
| `get_pointer_safety` / `pointer_safety` | C++14 [util.dynamic.safety] 强制 `noexcept`；非所有实现在公开面提供 | cxx14 侧直接断言锁定标准强制 `noexcept` 与真值（不做条件编译/平台分支） | 标准强制项；公开面以 cxx14 直接断言为准 |
| `new_allocator` | 非标准兼容扩展设施 | cxx14 侧直接断言 `address`/`max_size`/`allocate` 真值 | 标准未规定（非标准扩展；不依赖扩展头） |
| `allocator_traits::construct/destroy` | C++14 标准未标 noexcept；GCC 6.4 无、g++13 条件 noexcept（A1） | 仅 cxx14 侧负向断言 | 标准未规定/契约选择（按 GCC 6.4 保留不标；参考实现差异不进入断言） |
| `get_temporary_buffer` | D 类不提供 | 负向用例锁定不提供（无公开名字可对拍） | D（延续） |
| `max_align_t` | `cstddef` 归属（G1 范围） | memory 测试不涉及 | 范围外 |

### 9.3 两编译器最终复核结果（2026-12-19）

| 检查 | GCC 13.3 | Clang 18.1 |
|---|---|---|
| 构建（memory 13 个 ctest 目标） | RC=0（`build_gcc.log`） | RC=0（`build_clang.log`） |
| `ctest -R memory` | 13/13 PASS（含 `MemoryNoexcept` 8 TEST；`ctest_gcc_per_module.log`） | 13/13 PASS（`ctest_clang.log`） |
| `run_negative_tests.py --module memory` | 13/13 PASS（`negative_gcc.log`） | —（负向 runner 按 GCC 口径） |

> 探针与日志在 `/home/honor/桌面/tmp/cxx14-iron-probes/g5/`，不入库。标准库对拍行以 C++14 标准文本为准；`align`/`get_pointer_safety`/`pointer_safety`/`new_allocator` 为已登记的直接断言/契约选择项（§9.2）。`-Wdeprecated-copy` 对 `std::allocator::address` 的告警不属本测试编译单元（仅 `noexcept(...)` 查询，不产生弃用调用告警；两编译器 `-Werror` 下 0 告警）。

### 9.4 整改历史（已废止）

- 1.1.5 五机适配轮曾从 `tests/cxx14/memory/memory_noexcept_test.cpp` 删除对 `std::align` 的标注对拍、对 `std::get_pointer_safety`/`std::pointer_safety` 的对拍，以及与 `__gnu_cxx::new_allocator` 的对照（`870d6eaf3`/`d74c9f92e`）。最终处置：`align` 以 cxx14 直接断言 +「标准未规定/契约选择」登记；`get_pointer_safety`/`pointer_safety` 以 cxx14 侧标准强制 `noexcept` 直接断言锁定（不依赖实现是否提供）；`new_allocator` 以 cxx14 直接断言真值；均非测试弱化。
- 1.1.5 早期 C++98 单测中的 trait 精确性宏（`#include "support/cxx14_trait_exact.hpp"` 与 `CXX14_EXPECT_TRAIT_TRUE/FALSE` 共 13 行）已全部改为 `EXPECT_TRUE/FALSE` 直接断言；标准语义对拍迁至 `tests/cxx14/memory/`。
- 全部 memory 测试（unit/cxx14/negative）注释已统一为条款/契约描述；断言未删未弱化。
- 上述历史处置不改变最终测试语义；最终状态以 §9.1–§9.3 为准。
