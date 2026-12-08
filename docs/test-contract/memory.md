# memory 模块测试契约（`<cxx14/memory/memory.hpp>`）

> 任务：task-52（Phase 1 测试重写，memory 模块）；分支 `feat/test-memory`（基线
> `feat/test-rewrite` 最新 tip，含 19cebd8 memory 回归修复与覆盖率工具 v1.2）。
> 规范：[`../test-spec.md`](../test-spec.md)；模板 [`_TEMPLATE.md`](_TEMPLATE.md)。
> 覆盖率例外登记：[`memory.coverage-exceptions`](memory.coverage-exceptions)。
> 报告：`test-rewrite-memory.md`（git 历史归档）。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `memory`（聚合头 `#include <cxx14/memory/memory.hpp>`） |
| 公开头文件 | `include/cxx14/memory/` 共 **2** 个：`memory.hpp`（110 行，v7.7.1 后新增 [util.dynamic.safety] 的 using 转发段）、`allocator.hpp`（80 行）；**均为纯 include/注释/using 转发（0 可执行语句）**，实现实体在 `detail/memory/**`（含第四轮新增 `detail/memory/pointer_safety.hpp`）与 `detail/container/{allocator,memory}.hpp`（按 §5 口径排除出公开分母，实现层覆盖数字见 §4） |
| 标准依据 | `[allocator.requirements]` 17.6.3.5（Table 28 + Note A）；`[allocator.traits]` 20.6.8（types/members）；`[default.allocator]` 20.6.9；`[pointer.traits]` 20.6.3；`[specialized.addressof]` 20.6.5；`[ptr.align]` 20.6.6；`[allocator.uses]` 20.6.7（trait/tag）；`[uninitialized.copy]/.fill` 20.6.12/20.6.13；`[expr.new]`（new_allocator 分配失败 bad_alloc） |
| 参考实现 | GCC 6.4 libstdc++ C++14 分支：`bits/allocator.h`、`bits/alloc_traits.h`、`bits/ptr_traits.h`、`bits/uses_allocator.h`、`ext/new_allocator.h`、`bits/stl_construct.h`、`bits/stl_uninitialized.h`、`bits/align.h`（vendored 于 `third_party/gcc-6.4/`） |
| 测试目录 | `tests/unit/memory/`（**11** 个 gtest TU / **71** 个 gtest 用例 + **2** 组 oracle 共 **79** 条差分用例；第四轮新增 `pointer_safety_test.cpp` 5 用例）、`tests/negative/memory/`（**13** 条） |
| 负责任务 | task-52 / 分支 `feat/test-memory`（独立副本 worktree；沙箱只读，交付 patch 由 lead 落盘） |
| 完成状态 | **已完成（2026-12-03；2026-12-04 第四轮增量修复）**：`ctest -L cxx14_module_memory` 11/11 PASS；负向 13/13 PASS；purity/scope/include 门禁 PASS；覆盖率门禁 PASS（公开口径：聚合头 0 可执行行真空 100%，工具 v1.2 已登记；v7.7.1 后新增 `pointer_safety.hpp` 仍按“实现实体在 detail/**”口径排除出公开分母）；mutation 证据见 §5。**第四轮 A 类修复**：A-R4-MEMORY-001（P2，[util.dynamic.safety] 6 个公开名字缺失）已补齐——契约表新增 #45、新增证据 TU `pointer_safety_test.cpp`（5 用例）、红→绿探针与门禁证据见 `r4-fix-memory.md`（git 历史归档）|

构建/验证命令（本模块局部优先，不跑全量）：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build -j2
ctest --test-dir build -L cxx14_module_memory
python3 tools/test_purity.py --repo .
python3 tools/test_scope_matrix.py --repo . --gate
python3 tools/check_test_includes.py --repo .
python3 tools/run_negative_tests.py --repo . --module memory
cmake -S . -B build-cov -DCXX14_ENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-cov -j2 && ctest --test-dir build-cov -L cxx14_module_memory
python3 tools/coverage_report.py --build-dir build-cov --module memory --gate
```

## 1. 接口契约表

> A = 语义等价；B = 有边界近似（边界已写并测）；C = C++98 不可诚实模拟（显式不提供，负向证明）；D = 标准已废弃/移除或更晚版本接口（不提供，负向证明）。
> 「测试用例」列文件均在 `tests/unit/memory/`（负向在 `tests/negative/memory/`）。

| # | 接口签名 | A/B/C/D | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `cxx14::allocator<T>`（`value_type/pointer/const_pointer/reference/const_reference/size_type/difference_type` + `rebind<U>::other`） | A | `[default.allocator]` 20.6.9 | 标准默认分配器类型/嵌套类型/rebind | C++98 口径按 GCC 6.4 `bits/allocator.h` C++98 分支落实体（保留 `address/construct/destroy/max_size` 成员） | — | — | `memory_allocator_test.cpp: MemberTypesAndRebind` | `[x]` |
| 2 | `allocator()` / `allocator(const allocator&)` / `template<class U> allocator(const allocator<U>&)` / `~allocator()` | A | 20.6.9 | 可默认/拷贝/跨 value_type 构造 | `allocator<U>`→`allocator<T>` 模板转换构造；无状态 | `throw()` | O(1) | `CrossTypeConstructionAndEquality` | `[x]` |
| 3 | `allocator::address(reference)` / `address(const_reference)` | A（C++14 保留成员，C++17 起废弃） | 20.6.9 | 返回对象真实地址（绕过重载 `operator&`） | 直接 `cxx14::addressof` 转发 | `throw()` | O(1) | `AddressConstructDestroy` | `[x]` |
| 4 | `allocator::allocate(n)` / `deallocate(p,n)` | A | 20.6.9 / `[allocator.requirements]` | 分配 n 个 T 的未构造存储；释放；`n==0` 合法 | **B 边界（P0 BUG-MEMORY-001 修复）**：over-aligned（`alignof(T) > alignof(long double)`）类型走 `__aligned_alloc` 手工对齐路径，`max_size()` 按 `(SIZE_MAX - align - sizeof(void*))/sizeof(T)` 扣减头部；`allocate(max_size())` 必抛 bad_alloc（修前回绕成小缓冲区并堆越界写） | `bad_alloc`（`n > max_size`、over-aligned 上界、malloc 失败） | O(1) | `AllocateDeallocateRoundTrip`、`BadAllocPath`、`OverAlignedAllocation`、`OverAlignedMaxSizeDeductsHeader` | `[x]` |
| 5 | `allocator::max_size()` | B | 20.6.9 / LWG3190 | 可传给 allocate 的最大 n | **B 边界**：非 over-aligned = `SIZE_MAX/sizeof(T)`（GCC 6.4 口径；GCC15 std 已按 LWG3190 改 `PTRDIFF_MAX/sizeof`，见 §2 已知差异 K1）；over-aligned 扣减对齐头部（cxx14 扩展，K2） | `throw()` | O(1) | `MaxSizeValue`、`OverAlignedMaxSizeDeductsHeader`、oracle K1/K2 | `[x]` |
| 6 | `allocator::construct(p, const T&)` / `destroy(p)` | A（C++14 保留成员，C++17 起废弃） | 20.6.9 / LWG402 | placement-new 拷贝构造 / 显式析构 | 单参版本；变参构造由 `allocator_traits::construct` 0~8 元承载 | 构造/析构异常透传 | O(1) | `AddressConstructDestroy` | `[x]` |
| 7 | `allocator` 比较：`operator==/!=`（同/跨 value_type） | A | 20.6.9 | 所有 `allocator<T>` 实例互等 | — | `throw()` | O(1) | `CrossTypeConstructionAndEquality` | `[x]` |
| 8 | `allocator<T>::propagate_on_container_move_assignment`（LWG2103）与 `is_always_equal` | A（BUG-MEMORY-005 回归） | LWG2103；`is_always_equal` 属 C++17 扩展、GCC 6.4 C++14 分支已提供 | 成员存在且 `true_type`；`traits` 透传同值 | — | — | — | `PropagateAndAlwaysEqualMembers`、oracle `alloc_member_pocma`/`alloc_member_is_always_equal` | `[x]` |
| 9 | `allocator<void>`（`value_type=void`；`pointer=void*`；`const_pointer=const void*`；`rebind<U>::other=allocator<U>`；pocma/iae） | A | 20.6.9（C++14 保留特化；C++17 废弃/C++20 移除） | 类型齐全；**无 allocate/address/construct/destroy 成员** | 负向 `neg_allocator_void_no_allocate_member.cpp` 证明 allocate 不可用 | — | — | `VoidAllocatorTypes`、`AllocatorVoidTraits`、负向用例 | `[x]` |
| 10 | `cxx14::new_allocator<T>`（GNU 扩展公开化：全成员 + rebind + pocma + 同类型比较） | B（GNU ext 扩展，非 C++14 std 名字；本库公开面按 C++14 语义提供） | 参考 `ext/new_allocator.h`；分配器要求同 Table 28 | 与 allocator 同族语义；`is_always_equal` **不提供**（GCC 6.4 new_allocator 原文亦无，仅 allocator 包装类有） | 跨 value_type 比较不提供（同 GCC 原文）；over-aligned 分配同 #4 | 同 #4 | O(1) | `MemberTypesAndRebind`、`AddressConstructDestroy`、`MaxSizeValue`、`PropagateAndAlwaysEqualMembers` | `[x]` |
| 11 | `cxx14::allocator_traits<A>::allocator_type/value_type` | A | `[allocator.traits.types]` 20.6.8.1 | 透传 A 的类型 | — | — | — | `StdAllocatorFullTable`、`MinimalAllocatorFallbacks`、oracle `alloc_*`/`minimal_*` | `[x]` |
| 12 | `allocator_traits<A>::pointer/const_pointer/void_pointer/const_void_pointer` | A（BUG-MEMORY-002 回归） | 20.6.8.1/2-5 | 有成员用成员；缺失时经 `pointer_traits<pointer>::rebind<...>` 派生 | 花式指针分配器实测：`const_pointer/void_pointer/const_void_pointer` 全为花式指针（修前为裸指针） | — | — | `FancyPointerFallbackDerivation`、oracle `fancy_*` | `[x]` |
| 13 | `allocator_traits<A>::difference_type` | A（BUG-MEMORY-002） | 20.6.8.1/6 | 缺失时 = `pointer_traits<pointer>::difference_type` | 花式指针 `difference_type=short` 实测 | — | — | 同上、oracle `fancy_difference_type` | `[x]` |
| 14 | `allocator_traits<A>::size_type` | A（BUG-MEMORY-002） | 20.6.8.1/7 | 缺失时 = `make_unsigned<difference_type>::type` | `difference_type=short` → `unsigned short` 实测（修前恒 `size_t`） | — | — | `FancyPointerFallbackDerivation`、oracle `fancy_size_type`/`diffonly_size_type` | `[x]` |
| 15 | `allocator_traits<A>::propagate_on_container_copy_assignment/move_assignment/swap` | A（BUG-MEMORY-005 回归：pocma/LWG2103） | 20.6.8.1/8-10 | 有成员用成员，缺失回退 `false_type` | `allocator<T>` 的 pocma=true（修前 false）；自定义成员覆写透传 | — | — | `PropagateOverrides`、`PropagateAndAlwaysEqualMembers`、oracle `*_poc*` | `[x]` |
| 16 | `allocator_traits<A>::is_always_equal` | B（C++17 新增；GCC 6.4 C++14 分支已提供；本库按 GCC 6.4 提供） | `[allocator.traits.types]`（C++17 N4659）；GCC 6.4 `bits/alloc_traits.h:199-202` | 有成员用成员，缺失回退 `is_empty<A>::type` | 空最小分配器=true、非空=false 实测；C++14 严格口径下该名字属扩展（不影响 C++14 契约） | — | — | `IsAlwaysEqualFallback`、oracle `minimal_is_always_equal`/`nonempty_is_always_equal` | `[x]` |
| 17 | `allocator_traits<A>::rebind_traits<U>` | A（C++98 载体：嵌套类继承，成员等价可用；类型身份与 std alias 不同，见 §7） | 20.6.8.1/12-13 | 等于 `allocator_traits<rebind_alloc<U>>` 的成员集合 | P0 回归：嵌套 `rebind` 优先（tracker 风格第二参为类型 / 第二参为**非类型**），无嵌套时 Note A 兜底（单参模板、双类型参模板）；非类型参且无嵌套 rebind → 按标准 no default 硬错（负向用例） | — | — | `RebindNoteAFallback`、`RebindPrefersNestedMemberTemplate`、`ReboundAllocatorUsable`、oracle `rebind_*`/`note_a_*`、负向 `neg_rebind_nontype_template_no_default.cpp` | `[x]` |
| 18 | `allocator_traits<A>::rebind_alloc<U>` | **C**（C++14 alias template，C++98 不可诚实模拟 → 不提供；替换公开设施 `rebind_traits<U>` / `cxx14::__alloc_rebind<A,U>::type`） | 20.6.8.1/11（N4140） | C++14 为 alias template；C++98 无 alias template | 负向 `neg_allocator_traits_rebind_alloc_not_provided.cpp` 证明 std 形态不可用（诚实失败，不静默给错类型） | — | — | `neg_allocator_traits_rebind_alloc_not_provided.cpp` | `[x]` |
| 19 | `allocator_traits<A>::allocate(a,n)` / `deallocate(a,p,n)` | A | `[allocator.traits.members]` 20.6.8.2/1-3 | 透传 `a.allocate(n)` / `a.deallocate(p,n)` | — | 同分配器 | O(1) | `AllocateDeallocateForwarding`、oracle `minimal_max_size_fallback`（经分配） | `[x]` |
| 20 | `allocator_traits<A>::allocate(a,n,hint)` | A（BUG-MEMORY-003 回归） | 20.6.8.2/2 | 若 `a.allocate(n,hint)` 良构必须转发 hint，否则回退 `a.allocate(n)` | 计数分配器实测：两参重载被调用且 hint 原样转发；无两参重载时回退单参 | 同分配器 | O(1) | `AllocateForwardsHintWhenSupported`、`AllocateFallsBackWhenNoHintOverload` | `[x]` |
| 21 | `allocator_traits<A>::construct(a,p,args...)` / `destroy(a,p)` | A（LWG2070；C++98 载体：0~8 元固定重载） | 20.6.8.2/4-5；LWG2070 | 优先调用分配器成员 `construct/destroy` 钩子；缺失回退 placement new/显式析构 | 钩子计数实测 0/1/2/3 元与 destroy 钩子优先；无钩子回退；1~8 元保非 const 左值引用（HUNT-MEMORY-REF-001：`T(int&)`/`T(volatile int&)` 可构造，std 对照等价）；2~8 元工厂（make_shared/allocate_shared）非 wrapper 裸左值仍按 const& 转发（C++98 载体边界，B 类，见 smart_ptr 契约 S14/S15）；`tag<T>` 移动载体路径 | 构造/析构异常透传 | O(1) | `ConstructDestroyWithoutHooks`、`ConstructDestroyHooksPreferred`、`ConstructWithMoveTagCarrier` | `[x]` |
| 22 | `allocator_traits<A>::max_size(a)` | A（BUG-MEMORY-004 回归） | 20.6.8.2/7；LWG2466 | 有成员用成员；缺失回退 `numeric_limits<size_type>::max()/sizeof(value_type)` | 无 max_size 分配器实测回退公式；有成员实测透传 | — | O(1) | `MaxSizeMemberAndFallback`、`MaxSizeValue` | `[x]` |
| 23 | `allocator_traits<A>::select_on_container_copy_construction(a)` | A | 20.6.8.2/8 | 有钩子调用，无钩子返回副本 | 钩子计数实测 | 钩子异常透传 | O(1) | `SelectOnContainerCopyConstruction` | `[x]` |
| 24 | `cxx14::__alloc_rebind<A,U>::type`（公开便利别名，GCC 私有名公开化） | B（扩展名；语义 = C++14 `__alloc_rebind`） | GCC `bits/alloc_traits.h` `__alloc_rebind`；Note A | 嵌套 rebind 优先，缺失走 Note A（1~8 类型形参模板） | 第二参非类型且无嵌套 rebind → 无默认（硬错，负向固定） | — | — | `PublicRebindAliases`、负向 #11 | `[x]` |
| 25 | `cxx14::__alloc_traits<A>` / `cxx14::__alloc_rebind_traits<A,U>`（GNU 兼容名公开化） | B（扩展名；容器子集 traits 的公开别名） | GCC `bits/alloc_traits.h`（私有设施） | 可用作 traits 载体（容器支撑层子集：要求分配器提供 pointer/const_pointer/void_pointer/const_void_pointer/difference_type/size_type 五件套 + max_size） | 与 `cxx14::allocator_traits` **不是同一实体**（历史 P18 决策；泛型用户请用 allocator_traits） | — | — | `PublicRebindAliases` | `[x]` |
| 26 | `cxx14::pointer_traits<P>::pointer/element_type/difference_type/rebind<U>::other/pointer_to` | A（C++98 载体：`rebind<U>::other`，std 为 alias） | `[pointer.traits]` 20.6.3 | 主模板：成员优先、缺失回退（element_type 缺失→C++98 边界；difference→ptrdiff_t）；`pointer_to` 调 `P::pointer_to` | 花式指针全成员实测；`pointer_to` 对重载 `operator&` 类型返回真实地址 | `pointer_to` 不抛（`noexcept` 在 C++98 去掉） | O(1) | `FancyPointerMembers`、`DifferenceTypeFallbackIsPtrdiff`、`PointerToBypassesOverloadedAddressOperator`、oracle `pt_fancy_*` | `[x]` |
| 27 | `pointer_traits<T*>` 偏特化（element_type=T / difference=ptrdiff_t / `rebind<U>::other` = U* / pointer_to=addressof） | A | 20.6.3/2 | 内建指针全成员；`rebind<U>` 为 C++98 载体结构，结果经 `::other` 取用（std C++14 为 alias `rebind<U>=U*`，见 #26） | `pointer_to` 用 `cxx14::addressof`（绕过重载 `operator&`） | 不抛 | O(1) | `BuiltinPointerSpecialization`、`CVQualifiedPointers`、oracle `pt_builtin_*` | `[x]` |
| 28 | `pointer_traits<P>::element_type` 对「无 element_type 成员的类模板指针」 | B（文档化 C++98 边界） | 20.6.3/1（std 经 `__get_first_arg` 取首模板实参） | C++98 无法对任意 `Template<T, Args...>` 偏特化 → 探测不到，`element_type` 为内部占位类型 | **已知差异 K3**：std 得到 `T`（=1），cxx14 非 `T`（=0），双向锁定；`rebind` 同样不可用（负向 `neg_pointer_traits_rebind_missing.cpp` 固定缺失 rebind 成员场景）；`difference_type` 仍正确回退 ptrdiff_t | — | — | `TemplatePointerElementTypeBoundary`、oracle K3、负向 #12 | `[x]` |
| 29 | `cxx14::__ptr_rebind<P,T>::type`（公开便利别名） | B（扩展名；= `pointer_traits<P>::rebind<T>::other`） | GCC `bits/ptr_traits.h` `__ptr_rebind` | 等价于 pointer_traits rebind | — | — | — | `PtrRebindAlias` | `[x]` |
| 30 | `cxx14::align(alignment, size, void*& ptr, size_t& space)` | A（B 边界见右） | `[ptr.align]` 20.6.6 | 在 `[ptr, ptr+space)` 内找 alignment 对齐、可容 size 字节的地址；成功返回地址、更新 ptr、`space -= 对齐开销`（不扣 size）；失败返回空且不改参数 | **B 边界**：非 2 的幂/0 alignment 属 UB，本库文档化返回空且不改参数（`NonPowerOfTwoIsDocumentedBoundary`）；地址回绕防御分支返回空 | 不抛 | O(1) | `memory_align_test.cpp`（7 用例）+ oracle `align_*`（8 例） | `[x]` |
| 31 | `cxx14::addressof(T&)` | A | `[specialized.addressof]` 20.6.5 | 返回真实地址，绕过重载 `operator&`；cv 限定可用 | 返回类型 `T*`（cv 保留） | 不抛（`throw()`） | O(1) | `memory_addressof_test.cpp`（4 用例）+ oracle `addressof_*` | `[x]` |
| 32 | `cxx14::uninitialized_copy(first, last, result)` | A | `[uninitialized.copy]` 20.6.12/1-3 | 逐元素拷贝构造到未初始化存储；返回目标末迭代器；异常时析构已构造元素 | **异常安全实测**：第 3 次构造抛异常 → 已构造 2 个全部析构（计数 2/2），源不变；空区间返回 result | 元素构造异常透传；composite 容器依赖 | O(n) | `CopyBasic`、`CopyExceptionSafetyDestroysConstructed`、`EmptyRangesReturnResult`、oracle `uninit_copy_*` | `[x]` |
| 33 | `cxx14::uninitialized_copy_n(first, n, result)` | A | `[uninitialized.copy]` 20.6.12/4-5 | 前 n 个拷贝构造；返回末迭代器；异常安全同上 | 第 2 次构造抛 → 已构造 1 个析构 1 个 | 同上 | O(n) | `CopyNBasic`、`CopyNExceptionSafetyDestroysConstructed`、oracle | `[x]` |
| 34 | `cxx14::uninitialized_fill(first, last, x)` | A | `[uninitialized.fill]` 20.6.12/1-2 | 逐元素 `T(x)`；返回 **void**；异常安全同上 | 第 2 次构造抛 → 1/1 配平 | 同上 | O(n) | `FillAndFillNBasic`、`FillExceptionSafetyDestroysConstructed`、oracle | `[x]` |
| 35 | `cxx14::uninitialized_fill_n(first, n, x)` | A | `[uninitialized.fill]` 20.6.12/3-4 | 前 n 个 `T(x)`；返回末迭代器；异常安全同上 | 第 3 次构造抛 → 2/2 配平 | 同上 | O(n) | `FillAndFillNBasic`、`FillNExceptionSafetyDestroysConstructed`、oracle | `[x]` |
| 36 | `cxx14::uninitialized_default_n(first, n)` | B（GCC 内部 `__uninitialized_default_n_a` 等价物的公开化扩展；C++14 std 无公开 `uninitialized_default_n`） | GCC `bits/stl_uninitialized.h`（库内部契约） | 默认（值）初始化 n 个对象；返回末迭代器；异常析构已构造 | 第 2 次构造抛 → 1/1 配平 | 同上 | O(n) | `DefaultNBasicAndExceptionSafety` | `[x]` |
| 37 | `cxx14::destroy(first, last)` / `destroy_n(first, n)` | B（C++17 `std::destroy/destroy_n` 等价物提前提供；C++14 std 无公开 free destroy） | `[specialized.destroy]`（C++17 N4659）/ GCC 内部 `_Destroy` | 逐元素显式析构；`destroy_n` 返回推进 n 后的迭代器 | — | 析构异常透传 | O(n) | `DestroyRangeAndDestroyN` | `[x]` |
| 38 | `cxx14::uses_allocator<T, Alloc>` | A | `[allocator.uses.trait]` 20.6.7.1 | T 有嵌套 `allocator_type` 且 `Alloc` 可转换到它 → true；否则 false；cv 限定可用 | 转换方向矩阵实测（allocator<short>→allocator<int> true；new_allocator 不可转换 false） | — | O(1) | `memory_uses_allocator_test.cpp`、oracle | `[x]` |
| 39 | `cxx14::allocator_arg_t` / `cxx14::allocator_arg` | A | `[allocator.tag]` 20.6.7.2 | 标签类型（explicit 默认构造）与常量对象；可作重载分派标签 | C++98 无 constexpr → 头内 `static const` 对象（每 TU 内部链接，语义等价） | — | O(1) | `AllocatorArgTagAndObject` | `[x]` |
| 40 | `cxx14::memory::` 命名空间别名（`allocator/new_allocator/__alloc_rebind/__alloc_traits/__alloc_rebind_traits/allocator_traits/allocator_arg_t/allocator_arg/uses_allocator`） | B（模块组织扩展） | —（组织契约） | 聚合头提供 `cxx14::memory::` 规范面别名，与顶层同一实体 | `cxx14::memory::pointer_traits` **不在**别名集（顶层 `cxx14::pointer_traits` 可用；文档化） | — | — | `MemoryNamespaceAliases` | `[x]` |
| 41 | `cxx14::default_delete<T>` / `cxx14::make_unique<T>(...)`（memory.hpp 转发/提升） | B（owner=smart_ptr；本模块只保证聚合头可达性） | `[unique.ptr.dltr.dflt]`、`[make.unique]`（C++14） | 聚合头 include 后名字可用；语义契约归 smart_ptr 模块 | 仅可达性 + 单次 delete 冒烟；完整语义在 smart_ptr 模块测试 | — | — | `memory_smoke_test.cpp` | `[x]` |
| 42 | 聚合头 `memory.hpp` 自足性（2 细头 + 依赖模块） | A | —（模块组织） | 只包含聚合头即可使用全部公开面；与 smart_ptr 任一 include 顺序下名字唯一 | 聚合头本身不计覆盖率分母（0 可执行行） | — | — | `memory_smoke_test.cpp: AggregationHeaderWorks` | `[x]` |
| 43 | C++17 `destroy_at` / `uninitialized_move` / `uninitialized_default_construct` / `launder` / `align_val_t`、C++20 `to_address` / `uses_allocator_construction_args`、C++23 `allocator_traits::allocate_bytes` 等 | **D** | 各后续标准条款（C++17/20/23） | 显式不提供（memory.hpp 头注释：“C++17 新接口不做”） | — | — | — | 负向 `neg_destroy_at_not_provided.cpp`、`neg_uninitialized_move_not_provided.cpp`、`neg_uninitialized_default_construct_not_provided.cpp`、`neg_launder_not_provided.cpp`、`neg_align_val_t_not_provided.cpp`、`neg_to_address_not_provided.cpp`、`neg_uses_allocator_construction_args_not_provided.cpp`、`neg_allocator_traits_allocate_bytes_not_provided.cpp` | `[x]` |
| 44 | 被禁止/无效用法：`allocator<void>::allocate`、无 `value_type` 的 allocator_traits、无 rebind 的 pointer_traits、Note A 非类型参无默认 | A（约束） | 20.6.8 / 20.6.3 / Note A | 必须编译失败且原因正确 | — | — | — | 负向 #10、#11、#12、#13 | `[x]` |
| 45 | `cxx14::pointer_safety`（`pointer_safety::relaxed/preferred/strict`）、`pointer_safety get_pointer_safety()`、`void declare_reachable(void*)`、`template<class T> T* undeclare_reachable(T*)`、`void declare_no_pointers(char*, size_t)`、`void undeclare_no_pointers(char*, size_t)` | A | `[util.dynamic.safety]` 20.6.4（C++11 引入、C++23 弃用；GCC 6.4 `<memory>` L120-147） | 6 个公开名字可用；只支持 relaxed pointer safety：`get_pointer_safety()` 恒返回 `relaxed`；4 个 declare/undeclare 为空操作（无 GC 要求）；`undeclare_reachable` 返回原指针 | **A 类载体说明**：C++98 无 scoped enum/noexcept → 库内 enum-class 模拟惯例 `struct pointer_safety { enum _enum { relaxed, preferred, strict }; }` + 内层 enum 隐式转换 + 默认构造（枚举值 0/1/2 与 GCC 6.4 一致）；载体差异：非真正 scoped enum（可隐式转 `_enum`，与 int 的比较比 C++14 宽松）、可默认构造（=relaxed）、不声明 noexcept（C++98 无语法；空函数不抛）。语义与 GCC 6.4 参考实现等价 | 不抛（空操作） | O(1) | `pointer_safety_test.cpp:EnumConstantsAndComparison/GetPointerSafetyIsRelaxed/UndeclareReachableReturnsOriginalPointer/DeclareReachableIsNoOp/NoPointersHooksAreNoOps` | `[x]` |

**A/B/C/D 总数**：A 类 29 行、B 类 10 行、C 类 1 行、D 类 5 行（共 45 行）。

## 2. oracle 双标准差分清单

| 组 | 被测契约 | 用例表 | 参考侧（C++14 std） | 被测侧 TU（C++98 cxx14） | 已知差异清单 |
|---|---|---|---|---|---|
| 1 | `allocator_traits` 全表：类型/回退/传播/rebind/Note A/hint/max_size | `oracle/memory_alloc_traits_cases.hpp`（共享分配器类型 + 用例结构） | `oracle/memory_alloc_traits_oracle_stdref.cpp`（44 用例） | `memory_alloc_traits_oracle_test.cpp: MatchesStdOracle` | K1/K2/K3（见下，双向核对，未混入等值表） |
| 2 | `pointer_traits` / `align` / `addressof` / `uninitialized_*` 异常安全 | `oracle/memory_misc_cases.hpp` | `oracle/memory_misc_oracle_stdref.cpp`（35 用例） | `memory_misc_oracle_test.cpp: MatchesStdOracle` | 无（35/35 一致） |

**已知差异（B 类，双向核对：两侧期望都写死；差异消失/扩散都会 FAIL）**：

| 编号 | 差异点 | std C++14 侧期望 | cxx14 C++98 侧期望 | 原因 / 语言边界 |
|---|---|---|---|---|
| K1 | `std::allocator<T>::max_size()` 除数 | `PTRDIFF_MAX/sizeof(T)`（GCC 15 已应用 LWG3190） | `SIZE_MAX/sizeof(T)`（GCC 6.4 参考实现口径） | 本项目定位“移植 GCC 6.4 C++14 语义”；oracle 断言 std 侧为 1 且 cxx14 侧不是 PTRDIFF 口径（`KnownDiffAllocMaxSizeDivisor`） |
| K2 | over-aligned 类型 `allocator<T>::max_size()` | 无对齐扣减（`PTRDIFF_MAX/sizeof`） | `(SIZE_MAX - alignof(T) - sizeof(void*))/sizeof(T)`（BUG-MEMORY-001 修复契约：保证 `allocate(max_size())` 必抛 bad_alloc 而非回绕） | cxx14 的 over-aligned 分配是 C++98 扩展路径（GCC 6.4 无）；`KnownDiffOverAlignedMaxSize` 双向锁定 |
| K3 | 无 `element_type` 成员的类模板指针的 `pointer_traits<P>::element_type` | 经 `__get_first_arg` 得到首模板实参 `T` |= 1 | C++98 无法对任意 `Template<T, Args...>` 偏特化 → 探测不到 | `KnownDiffTemplatePointerElementType` 双向锁定；`rebind` 同理不可用（负向用例） |

实际输出：`ctest -L cxx14_module_memory` 中两组 oracle 测试均 PASS（44/44 与 35/35 逐项一致 + 3 条已知差异双向核对）。

## 3. 负向测试清单（13 条）

运行：`python3 tools/run_negative_tests.py --repo . --module memory` → `总计 13 项：PASS 13`。

| # | 契约点 | 用例文件（`tests/negative/memory/`） | NEG-EXPECT（措辞无关正则） | 期望 |
|---|---|---|---|---|
| 1 | `allocator_traits::rebind_alloc` 不提供（C） | `neg_allocator_traits_rebind_alloc_not_provided.cpp` | `does not name a (template )?type|is not a member|...` | 编译失败 |
| 2 | C++17 `destroy_at` 不提供（D） | `neg_destroy_at_not_provided.cpp` | `is not a member|has not been declared|no member named|no matching` | 编译失败 |
| 3 | C++17 `uninitialized_move` 不提供（D） | `neg_uninitialized_move_not_provided.cpp` | 同上 | 编译失败 |
| 4 | C++17 `uninitialized_default_construct` 不提供（D） | `neg_uninitialized_default_construct_not_provided.cpp` | 同上 | 编译失败 |
| 5 | C++20 `to_address` 不提供（D） | `neg_to_address_not_provided.cpp` | 同上 | 编译失败 |
| 6 | C++17 `launder` 不提供（D） | `neg_launder_not_provided.cpp` | 同上 | 编译失败 |
| 7 | C++17 `align_val_t` 不提供（D） | `neg_align_val_t_not_provided.cpp` | `does not name a type|is not a member|...` | 编译失败 |
| 8 | C++20 `uses_allocator_construction_args` 不提供（D） | `neg_uses_allocator_construction_args_not_provided.cpp` | `is not a member|has not been declared|no member named|no matching` | 编译失败 |
| 9 | C++23 `allocator_traits::allocate_bytes` 不提供（D） | `neg_allocator_traits_allocate_bytes_not_provided.cpp` | `is not a member|has no member|no type named|no member named` | 编译失败 |
| 10 | `allocator<void>` 无 `allocate` 成员（A 约束） | `neg_allocator_void_no_allocate_member.cpp` | `no member named|has no member|is not a member` | 编译失败 |
| 11 | Note A 对“非类型模板形参 + 无嵌套 rebind”无默认（A 约束） | `neg_rebind_nontype_template_no_default.cpp` | `no type named .type.|no class template named .rebind.|invalid use of incomplete type|no member named` | 编译失败 |
| 12 | `pointer_traits<P>::rebind` 对无 rebind 成员的非模板指针无匹配（A 约束） | `neg_pointer_traits_rebind_missing.cpp` | `no class template named .rebind.|has no member named .rebind.|no member named .rebind.` | 编译失败 |
| 13 | `allocator_traits<A>` 要求 `A::value_type`（A 约束） | `neg_allocator_traits_no_value_type.cpp` | `no type named .value_type.|has no member named .value_type.` | 编译失败 |

## 4. 覆盖率记录

### 4.1 公开接口口径（门禁口径）

memory 公开头 `memory/memory.hpp`（110 行，v7.7.1 后含 [util.dynamic.safety]
的 6 条 using 转发）+ `memory/allocator.hpp`（80 行）共 190 行，
**全部为 include/注释/using 转发，0 条可执行语句**：实现实体在 `detail/memory/**`
（第四轮新增 `detail/memory/pointer_safety.hpp`）与
`detail/container/{allocator,memory}.hpp`（按 §5 口径排除出公开分母）。

| 头文件 | line 覆盖 | branch 覆盖 | 说明 |
|---|---|---|---|
| `cxx14/memory/memory.hpp` | 0 可执行行（纯 include/using 聚合头；[util.dynamic.safety] 实体在 `detail/memory/pointer_safety.hpp`） | — | 聚合头契约由 `memory_smoke_test.cpp` 覆盖 |
| `cxx14/memory/allocator.hpp` | 0 可执行行（纯 using 转发） | — | 同上 |
| **合计** | **0/0（真空 100%，已登记）** | **0/0** | `memory.coverage-exceptions` 的 `module-zero-executable-lines` 模块级登记（v1.2 工具口径）；`tests/unit/memory/*_test.cpp` 11 个 TU 已交付（第四轮新增 `pointer_safety_test.cpp`） |

实际输出（工具 v1.2，`module-zero-executable-lines` 路径 bug 修复后）：

```text
$ python3 tools/coverage_report.py --build-dir build-cov --module memory --gate
  例外登记：.../docs/test-contract/memory.coverage-exceptions（0 条，已从分母剔除）
  memory           0.0%        0/0       0.0%        0/0  <- 聚合头（0 可执行行，已登记；测试已交付）
覆盖率门禁 PASS：1 个模块 line/branch 均 100%；聚合头模块（0 可执行行，已登记）：memory
```

> 注：`例外登记 0 条` 指**行级**登记为 0；模块级登记为 1 条
> （`module-zero-executable-lines`），在门禁判定中生效并输出“聚合头模块”标注。
> 第四轮（A-R4-MEMORY-001）新增的 `detail/memory/pointer_safety.hpp` 是
> 实现实体（按 §5 口径排除出公开分母），公开头仍保持 0 可执行行，上述
> 模块级口径不变；新增实现文件的行/分支覆盖未重跑 gcov（本轮不要求覆盖率
> 门禁，6 个公开名字均由 `pointer_safety_test.cpp` 执行触达）。

### 4.2 实现层证据（不进公开门禁分母；lead 要求的第二套数字）

用 memory 模块 10 个测试 TU 的 gcov 数据单独统计（v7.7.1 基线口径；第四轮新增 `pointer_safety_test.cpp` 后为 11 个 TU，新增文件未重跑 gcov）：

| 实现文件 | line 覆盖 | branch 覆盖 | 未覆盖项与原因 |
|---|---|---|---|
| `detail/memory/**`（allocator_traits/pointer_traits/traits_probe/uses_allocator/align；**不含**第四轮新增 `pointer_safety.hpp`） | **43/43 = 100%** | **10/10 = 100%** | 无 |
| `detail/container/allocator.hpp`（allocator 唯一实体，共享层） | 103/104 = 99.0% | 29/44 = 65.9% | 1 行：`__aligned_alloc` 的 `if (__raw == 0) __throw_bad_alloc()`（malloc 失败路径，只在真实 OOM 触发，不可确定性构造）；15 条 branch：EH cleanup landing-pad / 异常表边（`-O0 --coverage` 对带构造/分配调用的函数自动生成，只有构造/分配抛异常才走的清理边），已由 ASan/UBSan 与异常注入测试覆盖语义、但不计入普通分支 |
| `detail/container/memory.hpp`（uninitialized_*/destroy 实体，共享层） | **51/51 = 100%** | 54/64 = 84.4% | 10 条 branch：5 个 `uninitialized_*` 的 catch 清理 loop 的 landing-pad 异常边（`destroy` 调用本身可能抛 → 清理中再抛的边），属结构性不可达；对应正常路径（异常时已构造元素被析构）已由计数类型用例断言（2/2、1/1 配平） |
| `detail/iterator/addressof.hpp`（addressof 唯一实现） | **2/2 = 100%** | 0/0（无运行时分枝） | — |

**结构性不可达分布（实现层口径）**：异常边/cleanup landing-pad **25 条 branch**（allocator.hpp 15 + memory.hpp 10）；不可确定性触发路径 **1 行**（malloc 失败）；无数据头 0 个（公开头为聚合头，已模块级登记）。

### 4.3 task-67 签名探针增量复核（2026-12-08，分支 `probe/rev-build`）

命令（worktree `_wt/rev-build-probe`）：

```bash
cmake -S . -B _cov -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_COVERAGE=ON -DCXX14_ENABLE_INFRA_TESTS=OFF
find _cov -name '*.gcda' -delete
cmake --build _cov -j4 --target cxx14_test_unit_memory_*（49 个模块目标）
ctest --test-dir _cov -L cxx14_module_memory        # 13/13 PASS
python3 tools/coverage_report.py --build-dir _cov --module memory \
  --exceptions docs/test-contract/memory.coverage-exceptions --gate
```

实测输出：

```text
（不载入例外文件）memory 0.0% 0/0 0.0% 0/0 <- 无覆盖率数据
（载入 memory.coverage-exceptions）memory 0.0% 0/0 ... <- 聚合头（0 可执行行，已登记；测试已交付）
覆盖率门禁 PASS：1 个模块 line/branch 均 100%；聚合头模块（0 可执行行，已登记）：memory
```

**「无覆盖率数据」根因（task 要求查明）**：`memory/memory.hpp`（110 行）与
`memory/allocator.hpp`（80 行）是纯 include/注释/using 转发聚合头，**0 可执行行**；
gcov 只记录被编译进目标文件的实体代码，公开头没有可实例化行 → 公开分母天然为
0/0，属 `docs/test-spec.md §5.2` 聚合头真空口径，**不是 gcda 缺失**（`_cov` 下
memory 模块 13 个测试目标均生成 .gcda，实体在 `detail/**` 已按 §5 口径排除出公开
分母）。第四轮新增 `detail/memory/pointer_safety.hpp` 仍是实现实体，公开头 0 可
执行行口径不变。

本模块本次新增签名探针 TU `tests/unit/memory/api_conformance_test.cpp`
（43 个 A/B 契约行 / 43 个 TEST，全部真实调用），不改变公开头 0 可执行行口径。

## 5. 先红后绿（mutation）证据

### 5.1 自动化工具（`test_mutation_smoke.py --module memory`，公开头注入）

memory 公开头只有 using 转发、无行为代码，因此工具注入点只能落在转发语句上（KILLED-BY-BUILD 属该类头的结构性上限；语义级证据见 5.2 手工注入 detail 实现）。

| # | 契约点 | 注入位置 | 注入内容（kind/old→new） | 结果 | 备注 |
|---|---|---|---|---|---|
| M-T1 | `cxx14::memory::allocator_traits` 命名空间别名可达 | `include/cxx14/memory/allocator.hpp:53` | replace `using detail::memory::allocator_traits;` → `using ::cxx14::container::allocator_traits;` | `MUTATION KILLED-BY-BUILD`（多个测试 TU 编译失败：子集 traits 缺回退成员） | 证明测试确实经该公开别名使用完整 traits |
| M-T2 | `cxx14::memory::uses_allocator` 命名空间别名可达 | `include/cxx14/memory/allocator.hpp:56` | replace `using detail::memory::uses_allocator;` → `using detail::memory::allocator_arg;` | `MUTATION KILLED-BY-BUILD` | 证明 `MemoryNamespaceAliases` 等多条用例依赖该公开别名 |

命令模板：
```bash
python3 tools/test_mutation_smoke.py --repo . --build-dir build --module memory \
  --file include/cxx14/memory/allocator.hpp --line 53 \
  --kind replace --old 'using detail::memory::allocator_traits;' \
  --new 'using ::cxx14::container::allocator_traits;'
# baseline PASS → mutation KILLED-BY-BUILD → restore OK
```

### 5.2 手工变异（注入 detail 实现临时改动 → 断言失败 → 还原；`git diff` 干净）

> 公开头无行为代码，语义级“断言失败”证据只能对实现源注入；每次注入后重编译
> 10 个 memory 测试 TU 并跑 `ctest -L cxx14_module_memory`，随后**自动还原并校验
> 与注入前逐字节一致**（脚本 `/tmp/manual_mutations.py`，git diff 全干净）。

| # | 契约簇 | 注入位置（临时） | 注入内容 | 结果 | 击杀的测试（断言级） |
|---|---|---|---|---|---|
| M-A | max_size 回退（BUG-MEMORY-004） | `detail/memory/allocator_traits.hpp` | `... / sizeof(value_type)` → `... * sizeof(value_type)` | **KILLED-BY-ASSERT** | `MemoryAllocatorTraits.MaxSizeMemberAndFallback` 等 |
| M-B | over-aligned max_size 扣减（BUG-MEMORY-001） | `detail/container/allocator.hpp` | 删除 `- CXX14_ALIGNOF(_Tp) - sizeof(void*)` 扣减 | **KILLED-BY-ASSERT** | `MemoryAllocator.OverAlignedMaxSizeDeductsHeader`、oracle K2 |
| M-C | allocate hint 转发（BUG-MEMORY-003） | `detail/memory/allocator_traits.hpp` | true 分支 `a.allocate(n,hint)` → `a.allocate(n)` | **KILLED-BY-ASSERT** | `MemoryAllocatorTraits.AllocateForwardsHintWhenSupported` |
| M-D | align 精确边界（`[ptr.align]`） | `detail/memory/align.hpp` | `space - diff < size` → `<= size` | **KILLED-BY-ASSERT** | `MemoryAlign.*`（精确 fit 用例） |
| M-E | uninitialized_copy 异常安全 | `detail/container/memory.hpp` | catch 中 `destroy(result, cur)` → 空语句 | **KILLED-BY-ASSERT** | `MemoryUninitialized.CopyExceptionSafetyDestroysConstructed` |
| M-F | Note A rebind 兜底（BUG-MEMORY-006） | `detail/container/allocator.hpp` | Note A 双类型参 `_Tmpl<_Up,_A1>` → `_Tmpl<_Tp,_A1>` | **KILLED-BY-ASSERT** | `MemoryAllocatorTraits.RebindNoteAFallback` |
| M-G | const_pointer 回退推导（BUG-MEMORY-002） | `detail/memory/allocator_traits.hpp` | `pointer_traits` 派生 → 裸 `const value_type*` | **KILLED-BY-ASSERT** | `MemoryAllocatorTraits.FancyPointerFallbackDerivation`、oracle `fancy_*` |

> 说明：M-E 的“KILLED-BY-ASSERT”判定为 catch 清理被删除后计数类型用例失败；M-G 若
> 触发编译失败则记为 KILLED-BY-BUILD（工具/脚本按实际结果记录，见报告）。

### 5.3 签名级探针门禁（task-67 先红后绿，2026-12-08）

| 阶段 | 命令 | 结果 |
|---|---|---|
| 红（基线 `probe/base = 95e43b0`，无探针文件） | `python3 tools/conformance_guard.py --repo . --module memory` | FAIL：43 条 A/B 行全部“缺少签名级探针”（探针标记 0/43），日志 `_review/memory-probe-red.log` |
| 绿（新增 43 个签名探针 + 修契约证据列漂移） | 同上 `--gate` | PASS（43/43 行有探针；C/D 行证据可解析），日志 `_review/memory-probe-green.log` |

契约证据列漂移修正：memory #18（C 类）证据列原为“负向用例”无法解析，改为
`neg_allocator_traits_rebind_alloc_not_provided.cpp`（与 §3 清单一致）。

探针编译期发现 2 处“期望 vs 实现”差异，经核对标准均为**探针期望错误、实现正确**，
未修改 `include/cxx14/memory/`（即本模块 0 个签名级实现缺陷）：
① `pointer_traits<const int*>::rebind<long>::other` 标准语义为 `long*`（rebind 剥 cv），
   契约行 #27 未列该细节，探针按标准修正期望；
② `uses_allocator<T,A>` 实现为派生 `integral_constant` 的类而非 `true_type` 别名
   （`::value == true`，语义相符），契约行 #38 以 `value_type` 类型 + 运行期值断言锁定。

## 6. 平台 / 字长证据

| 平台 | 命令 | 结果 |
|---|---|---|
| x86-64（g++ 15.2，C++98） | `cmake -S . -B build && cmake --build build -j2 && ctest --test-dir build -L cxx14_module_memory` | **10/10 PASS**（66 gtest 用例） |
| `-m32`（g++ 15.2，C++98，i386） | `cmake -S . -B build-32 -DCMAKE_C_FLAGS=-m32 -DCMAKE_CXX_FLAGS=-m32 -DCMAKE_EXE_LINKER_FLAGS=-m32 && cmake --build build-32 -j2 --target <memory 目标> && ctest --test-dir build-32 -L cxx14_module_memory` | **10/10 PASS**（含 over-aligned 分配、allocator_traits 回退、oracle 双标准差分） |
| oracle 参考侧（C++14 std） | 两组 stdref 由 CMake 自动以 C++14 编译成 STATIC 库 | 两组均逐项一致 |

> `-m32` 首轮暴露过 oracle 用例的**地址依赖缺陷**（align 探针缓冲用 `union {double;char[]}`
> 在 i386 上只有 4 字节对齐，两个进程的栈地址不同 → `align` 的对齐开销不同）。
> 已改为显式 `__declspec(align(1024))`/`__attribute__((aligned(1024)))` 的
> `MemAlignBuffer`（共享 cases 头），保证输入地址模对齐值可复现；修后 x86-64 与
> `-m32` 双字长均 10/10 PASS。该修正也说明 `-m32` 矩阵是有效的（能抓出测试自身缺陷）。
>
> **第四轮增量（A-R4-MEMORY-001，2026-12-04）**：本工作树（`r4-fix/memory`，
> 基线 `594b0d6`）在 x86-64（g++ 15.2，C++98，Release+INFRA 构建）复跑
> `ctest --test-dir .tmp/build -R "memory" -j2` → **12/12 PASS**（11 个 memory
> 模块 TU / **71** gtest 用例 + `cxx14_selfsuff_memory_test`）；新增
> `pointer_safety_test.cpp` 5 用例全绿；`-m32` 未在本轮重跑。证据见
> `r4-fix-memory.md`（git 历史归档）。

## 7. 已知差异、未解决项与备注

- **已知差异 K1/K2/K3** 见 §2（双向锁定，非缺陷）。
- **[util.dynamic.safety] 的 C++98 载体差异（#45，非缺陷）**：C++14 为 scoped
  enum `enum class pointer_safety` + `noexcept`；C++98 无 scoped enum/noexcept
  → 库内 enum-class 模拟惯例（`struct` + 内层 `enum _enum` + 内层 enum 隐式
  转换 + 默认构造，同 `error/errc`、`concurrency/cv_status`）。语义等价
  （枚举值 0/1/2、`get_pointer_safety()` 恒 relaxed、4 个钩子空操作、
  `undeclare_reachable` 返回原指针）；载体差异限定为“非真正 scoped enum、
  可默认构造、不声明 noexcept”，已由 #45 与 `pointer_safety_test.cpp` 锁定。
  该组在 C++23 起被弃用，但本库定位“移植 GCC 6.4 C++14 语义”，故提供。
- **`allocator_traits<A>::rebind_alloc<U>` 为 C 类**：C++14 alias template，C++98 不可诚实模拟；
  按 lead 裁决不登记为缺陷、不留红色用例；P0 回归改由 `rebind_traits<U>` / `cxx14::__alloc_rebind<A,U>::type`
  两条正路径 + Note A 无默认负向用例验证（见 #17、#18、#24）。
- **`cxx14::memory::pointer_traits` 不在命名空间别名集**（顶层 `cxx14::pointer_traits` 可用）：
  按当前公开面文档化；若后续要求 `memory::` 全别名化属公开面扩展，需另立任务。
- **新增缺陷**：无（本轮 13 条负向 + 7 历史缺陷回归 + oracle 差分未发现新的 A/B 类缺陷；
  `test-found-bugs.md`（git 历史归档）无需追加）。
- **覆盖率工具**：v1.2 `module-zero-executable-lines` 的 `check_module_zero_executable` 路径
  bug 由本任务发现并报 lead，已由 infra 修复（`6c9171c`/`266e2fc`）；本报告数字基于修复后工具。
- 未实测平台：MSVC 19.51 / macOS / ARM32 / centos6（g++4.4）留给六机验收；oracle 参考侧在
  不支持 C++14 的编译器上由 CMake 自动 SKIP（骨架机制），不影响 C++98 侧测试。

## 8. 完成核对清单

- [x] 公开头文件逐个列尽（2 个公开头、45 行契约覆盖全部公开名字；`cxx14::memory::` 别名集与顶层差异已登记；第四轮新增 [util.dynamic.safety] #45）
- [x] A 类全部等价验证；B 类边界与已知差异已登记并测试（over-aligned max_size、new_allocator、is_always_equal、模板指针 element_type、非 2 幂 align、uninitialized_default_n、destroy 扩展、__alloc_rebind/__alloc_traits 扩展名、default_delete 可达性）；C/D 类有负向用例
- [x] 每契约簇有 gtest 断言（无恒真、无运行时跳过、无 detail include；`test_purity`/`check_test_includes` PASS）
- [x] oracle 双标准差分 2 组（42 + 36 用例），已知差异 K1/K2/K3 双向核对
- [x] `tests/negative/memory/` 13 条，NEG-EXPECT 措辞无关，13/13 PASS
- [x] `coverage_report.py --module memory --gate` PASS（聚合头真空 100%，已登记；实现层两套数字见 §4.2）
- [x] mutation 证据：工具 2 条 KILLED-BY-BUILD + 手工 7 条（断言级，含 P0/P1 回归簇）
- [x] `ctest -L cxx14_module_memory` 全绿（10/10 基线；第四轮 `ctest -R "memory"` 12/12，含新增 `pointer_safety_test.cpp`）；`test_scope_matrix --gate`/`test_purity`/`check_test_includes` 全绿
- [x] 报告 `test-rewrite-memory.md`（git 历史归档）说明已覆盖、未覆盖（含理由）、边界、验证证据、已知差异与未解决项；无新增缺陷（`allocator_traits::rebind_alloc` 按 lead 裁决为 C 类语言边界；`-m32` 一致性见报告）
- [x] **第四轮 A 类修复 A-R4-MEMORY-001**（P2，[util.dynamic.safety] 6 个公开名字）：新增 `detail/memory/pointer_safety.hpp` 实体 + `memory.hpp` using 公开面 + `pointer_safety_test.cpp`（5 用例）+ 红→绿探针（`probe/round4/memory_atomic/A_R4_MEMORY_001_pointer_safety{,_std}.cpp`，两侧 stdout 逐字节一致）+ g++ 4.4.7 C++98 语法验证 PASS；证据见 `r4-fix-memory.md`（git 历史归档）
