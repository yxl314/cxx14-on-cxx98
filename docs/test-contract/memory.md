# memory 模块测试契约（`<cxx14/memory/memory.hpp>`）

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `memory`（聚合头 `#include <cxx14/memory/memory.hpp>`） |
| 公开头文件 | `include/cxx14/memory/memory.hpp`（96 行）、`include/cxx14/memory/allocator.hpp`（87 行）；共 **2** 个公开头（排除 `detail/`；合计 183 行） |
| 标准依据 | `[allocator.requirements]` 17.6.3.5（Table 28 + Note A）；`[allocator.traits]` 20.6.8（types/members）；`[default.allocator]` 20.6.9；`[pointer.traits]` 20.6.3；`[specialized.addressof]` 20.6.5；`[ptr.align]` 20.6.6；`[allocator.uses]` 20.6.7（trait/tag）；`[uninitialized.copy]/.fill` 20.6.12/20.6.13；`[expr.new]`（new_allocator 分配失败 bad_alloc） |
| 参考实现 | GCC 6.4 libstdc++ C++14 分支：`bits/allocator.h`、`bits/alloc_traits.h`、`bits/ptr_traits.h`、`bits/uses_allocator.h`、`ext/new_allocator.h`、`bits/stl_construct.h`、`bits/stl_uninitialized.h`、`bits/align.h`（vendored 于 `third_party/gcc-6.4/`）；GCC 6.4 参考源码为**唯一统一基准**，宿主 libstdc++/libc++ 仅作标准强制可观察语义补充对照/边界观察，不把宿主实现定义值当基准 |
| 测试目录 | `tests/unit/memory/`（12 个主 TU + 1 个辅助 TU / 87 个 TEST）；`tests/cxx14/memory/`（C++14 标准模式 9 个主 TU + 1 个辅助 TU / 44 TEST）；`tests/negative/memory/`（24 条负向用例；1.1.11 删除 1 条 N3）；跨模块断言见 `tests/integration/` |
| 契约维护 | 本轮测试重写同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；1.1.7 virtual/override/final 复核（§12）已同步测试计数与新增测试锚点；1.1.8 标准属性/对齐/TLS 复核（§13）已同步测试计数、新增测试/负向锚点与 B 类登记；1.1.9 声明与链接复核（§14；task-231）已同步 P0 修复、2-TU 测试、负向锚点与 B 类登记；1.1.10 标准属性复核（§15；task-251）已同步 P0-1 修复、新正向/负向测试、B 类载体登记与测试计数 |
| 完成状态 | **本轮测试重写交付 + 1.0.5 B 边界复核 + 1.1.6 constexpr/auto/返回类型复核（§11；task-160 已按当前树实测同步测试计数与 GCC 6.4 基准口径）+ 1.1.7 virtual/override/final 复核（§12；task-177）+ 1.1.8 标准属性/对齐/TLS 复核（§13；task-197）+ 1.1.9 声明与链接复核（§14；task-231）+ 1.1.10 标准属性复核（§15；task-251）**：契约 49 行（A 35 / B 12 / C 1 / D 1）；`tests/unit/memory/` 12 个主 TU + 1 个辅助 TU / 87 TEST；`tests/cxx14/memory/` 9 个主 TU + 1 个辅助 TU / 44 TEST（C++14 标准模式）；负向 25 条；契约对账以 `python3 tools/check_contract_refs.py --repo . --module memory` 输出为准；覆盖率以 `tools/coverage_report.py --module memory --gate` 输出为准 |

**A/B/C/D 计数**：A 类 35 行、B 12 行、C 类 1 行、D 类 1 行（共 49 行）；1.0.5 复核把 #41 的 `default_delete` 由 B 升 A（`make_unique` 保持 B，见 §9）；1.1.9 新增 #46（A，声明/链接/ODR）、#47（B，`allocator<void>` 标准最小面 vs GCC 6.4 扩展）；1.1.10 新增 #48（A，`allocator_arg_t` C++11+ 默认化后的标准属性 / P0-1）、#49（B，`rebind_traits` 嵌套类载体与 alias 类型身份差异）。

构建/验证命令（本模块局部优先，不跑全量）：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build -j2
ctest --test-dir build -L cxx14_module_memory
python3 tools/test_purity.py --repo .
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
| 1 | `cxx14::allocator<T>`（`value_type/pointer/const_pointer/reference/const_reference/size_type/difference_type` + `rebind<U>::other`） | A | `[default.allocator]` 20.6.9 | 标准默认分配器类型/嵌套类型/rebind | C++98 口径按 GCC 6.4 `bits/allocator.h` C++98 分支落实体（保留 `address/construct/destroy/max_size` 成员）；1.1.7：公开类型非多态、无虚析构、不标 final（用户可派生） | — | — | `unit/memory/memory_allocator_test.cpp:TEST(MemoryAllocator, MemberTypesAndRebind)`；`tests/cxx14/memory/memory_cxx14_virtual_final_test.cpp:TEST(MemoryCxx14VirtualFinal, PublicTypesNonPolymorphicAndNotFinal)` | `[x]` |
| 2 | `allocator()` / `allocator(const allocator&)` / `template<class U> allocator(const allocator<U>&)` / `~allocator()` | A | 20.6.9 | 可默认/拷贝/跨 value_type 构造 | `allocator<U>`→`allocator<T>` 模板转换构造；无状态 | `throw()` | O(1) | `unit/memory/memory_allocator_test.cpp:TEST(MemoryAllocator, CrossTypeConstructionAndEquality)` | `[x]` |
| 3 | `allocator::address(reference)` / `address(const_reference)` | A（C++14 保留成员，C++17 起废弃） | 20.6.9 | 返回对象真实地址（绕过重载 `operator&`） | 直接 `cxx14::addressof` 转发 | `throw()` | O(1) | `unit/memory/memory_allocator_test.cpp:TEST(MemoryAllocator, AddressConstructDestroy)` | `[x]` |
| 4 | `allocator::allocate(n)` / `deallocate(p,n)` | A | 20.6.9 / `[allocator.requirements]` | 分配 n 个 T 的未构造存储；释放；`n==0` 合法 | **B 边界（P0 BUG-MEMORY-001 修复）**：over-aligned（`alignof(T) > alignof(long double)`）类型走 `__aligned_alloc` 手工对齐路径，`max_size()` 按 `(SIZE_MAX - align - sizeof(void*))/sizeof(T)` 扣减头部；`allocate(max_size())` 必抛 bad_alloc（修前回绕成小缓冲区并堆越界写）。**诊断面 B 边界（`R2-S1`）**：`allocate(max_size())` 合法且运行期抛 `bad_alloc`，但 `-O1`/`-O2` 下常量折叠进 `::operator new(__n * sizeof(_Tp))` 会触发 `-Werror=alloc-size-larger-than=` 编译诊断（宿主 `std::allocator` 因 libstdc++ 头 `system_header` 抑制诊断而无告警）；仓库测试用 `volatile std::size_t at_max = a.max_size();` 阻断折叠，契约只承诺运行期语义；1.1.8 复核：C++14 档 `CXX14_ALIGNOF`→`alignof` 标准拼写生效，over-aligned 上界扩到 `alignas(512)`（512 对齐实测，§13） | `bad_alloc`（`n > max_size`、over-aligned 上界、malloc 失败） | O(1) | `unit/memory/memory_allocator_test.cpp:TEST(MemoryAllocator, AllocateDeallocateRoundTrip)`；`unit/memory/memory_allocator_test.cpp:TEST(MemoryAllocator, BadAllocPath)`；`unit/memory/memory_allocator_test.cpp:TEST(MemoryAllocator, OverAlignedAllocation)`；`unit/memory/memory_allocator_test.cpp:TEST(MemoryAllocator, OverAlignedMaxSizeDeductsHeader)`；`tests/cxx14/memory/memory_cxx14_align_noreturn_test.cpp:TEST(MemoryCxx14Align, OverAlignedTypesThroughAllocatorPaths)`；`tests/cxx14/memory/memory_cxx14_align_noreturn_test.cpp:TEST(MemoryCxx14Align, AllocateSharedOverAlignedThroughAllocatorPath)` | `[x]` |
| 5 | `allocator::max_size()` | B | 20.6.9 / LWG3190 | 可传给 allocate 的最大 n | **B 边界**：非 over-aligned = `SIZE_MAX/sizeof(T)`（GCC 6.4 口径；GCC15 std 已按 LWG3190 改 `PTRDIFF_MAX/sizeof`，见 §2 已知差异 K1）；over-aligned 扣减对齐头部（cxx14 扩展，K2）；1.1.8 复核：over-aligned `max_size` 扣减与 `allocate(max_size())` bad_alloc 在 `alignas(512)` 上同样成立（§13） | `throw()` | O(1) | `unit/memory/memory_allocator_test.cpp:TEST(MemoryAllocator, OverAlignedMaxSizeDeductsHeader)`；`unit/memory/memory_allocator_test.cpp:TEST(MemoryAllocator, MaxSizeValue)`；`tests/cxx14/memory/memory_cxx14_align_noreturn_test.cpp:TEST(MemoryCxx14Align, OverAlignedTypesThroughAllocatorPaths)` | `[x]` |
| 6 | `allocator::construct(p, args...)` / `destroy(p)` | A（C++14 保留成员，C++17 起废弃；1.1.9 P0 修复） | 20.6.9 / LWG402 | placement-new 构造（实参按值类别转发）/ 显式析构（派生类实参调派生析构） | **1.1.9 P0 修复**：C++14 档（`CXX14_TT_CXX11`）按 GCC 6.4 `ext/new_allocator.h` 的 C++11+ 分支提供变参 `construct(_Up*, _Args&&...)`（0..N 元直调，右值/move-only 不再降级 `const&` 拷贝）与模板 `destroy(_Up*)`（`allocator<T>` 继承同一成员）；C++98 档保留 GCC 6.4 C++98 分支的 1 元 `construct(pointer, const _Tp&)` + 保引用重载 + `destroy(pointer)`（B 边界） | 构造/析构异常透传 | O(1) | `unit/memory/memory_allocator_test.cpp:TEST(MemoryAllocator, AddressConstructDestroy)`；`tests/cxx14/memory/memory_cxx14_allocator_construct_test.cpp:TEST(MemoryCxx14AllocatorConstruct, AllocatorAndNewAllocatorMemberVariadicConstruct)`；`tests/cxx14/memory/memory_cxx14_allocator_construct_test.cpp:TEST(MemoryCxx14AllocatorConstruct, TemplateDestroyCallsDerivedDestructor)` | `[x]` |
| 7 | `allocator` 比较：`operator==/!=`（同/跨 value_type） | A | 20.6.9 | 所有 `allocator<T>` 实例互等 | — | `throw()` | O(1) | `unit/memory/memory_allocator_test.cpp:TEST(MemoryAllocator, CrossTypeConstructionAndEquality)` | `[x]` |
| 8 | `allocator<T>::propagate_on_container_move_assignment`（LWG2103）与 `is_always_equal` | A（BUG-MEMORY-005 回归） | LWG2103；`is_always_equal` 属 C++17 扩展、GCC 6.4 C++14 分支已提供 | 成员存在且 `true_type`；`traits` 透传同值 | — | — | — | `unit/memory/memory_allocator_test.cpp:TEST(MemoryAllocator, PropagateAndAlwaysEqualMembers)` | `[x]` |
| 9 | `allocator<void>`（`value_type=void`；`pointer=void*`；`const_pointer=const void*`；`rebind<U>::other=allocator<U>`；pocma/iae） | A（标准最小面；GCC 6.4 扩展边界见 #47） | 20.6.9（C++14 保留特化；C++17 废弃/C++20 移除） | 类型齐全；**无 allocate/address/construct/destroy 成员** | 负向 `neg_allocator_void_no_allocate_member.cpp` 证明 allocate 不可用；1.1.9 新增 `neg_cxx14_allocator_void_no_construct_member.cpp` 锁定 construct 亦不可用（GCC 6.4 `bits/allocator.h:66-97` C++11+ 分支与宿主 std 的 `construct`/`destroy` 属扩展，本库按标准最小面不提供，B 边界见 #47/§14） | — | — | `unit/memory/memory_allocator_test.cpp:TEST(MemoryAllocator, VoidAllocatorTypes)`；`unit/memory/memory_allocator_test.cpp:TEST(MemoryAllocator, AllocatorVoidTraits)` | `[x]` |
| 10 | `cxx14::new_allocator<T>`（GNU 扩展公开化：全成员 + rebind + pocma + 同类型比较） | B（GNU ext 扩展，非 C++14 std 名字；本库公开面按 C++14 语义提供） | 参考 `ext/new_allocator.h`；分配器要求同 Table 28 | 与 allocator 同族语义；`is_always_equal` **不提供**（GCC 6.4 new_allocator 原文亦无，仅 allocator 包装类有）；1.1.9：C++14 档按 GCC 6.4 C++11+ 分支提供变参 `construct` + 模板 `destroy`（同 #6，§14），C++98 档保留 1 元分支 | 跨 value_type 比较不提供（同 GCC 原文）；over-aligned 分配同 #4（1.1.8：`alignas(512)` 路径一致，§13）；1.1.9 P0-1 成员面修复见 #6/§14 | 同 #4 | O(1) | `unit/memory/memory_allocator_test.cpp:TEST(MemoryAllocator, AddressConstructDestroy)`；`unit/memory/memory_allocator_test.cpp:TEST(MemoryAllocator, MaxSizeValue)`；`unit/memory/memory_allocator_test.cpp:TEST(MemoryAllocator, PropagateAndAlwaysEqualMembers)`；`tests/cxx14/memory/memory_cxx14_align_noreturn_test.cpp:TEST(MemoryCxx14Align, OverAlignedTypesThroughAllocatorPaths)`；`tests/cxx14/memory/memory_cxx14_align_noreturn_test.cpp:TEST(MemoryCxx14Align, AllocateSharedOverAlignedThroughAllocatorPath)`；`tests/cxx14/memory/memory_cxx14_allocator_construct_test.cpp:TEST(MemoryCxx14AllocatorConstruct, AllocatorAndNewAllocatorMemberVariadicConstruct)` | `[x]` |
| 11 | `cxx14::allocator_traits<A>::allocator_type/value_type` | A | `[allocator.traits.types]` 20.6.8.1 | 透传 A 的类型 | 1.1.7：对 final 分配器只做类型组合（allocator_traits 非多态、非 final、不派生用户分配器） | — | — | `unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, StdAllocatorFullTable)`；`unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, MinimalAllocatorFallbacks)`；`tests/cxx14/memory/memory_cxx14_virtual_final_test.cpp:TEST(MemoryCxx14VirtualFinal, FinalAllocatorThroughAllocatorTraits)` | `[x]` |
| 12 | `allocator_traits<A>::pointer/const_pointer/void_pointer/const_void_pointer` | A（BUG-MEMORY-002 回归） | 20.6.8.1/2-5 | 有成员用成员；缺失时经 `pointer_traits<pointer>::rebind<...>` 派生 | 花式指针分配器实测：`const_pointer/void_pointer/const_void_pointer` 全为花式指针（修前为裸指针） | — | — | `unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, StdAllocatorFullTable)`；`unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, MinimalAllocatorFallbacks)`；`unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, FancyPointerFallbackDerivation)` | `[x]` |
| 13 | `allocator_traits<A>::difference_type` | A（BUG-MEMORY-002） | 20.6.8.1/6 | 缺失时 = `pointer_traits<pointer>::difference_type` | 花式指针 `difference_type=short` 实测 | — | — | `unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, StdAllocatorFullTable)`；`unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, MinimalAllocatorFallbacks)`；`unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, FancyPointerFallbackDerivation)` | `[x]` |
| 14 | `allocator_traits<A>::size_type` | A（BUG-MEMORY-002） | 20.6.8.1/7 | 缺失时 = `make_unsigned<difference_type>::type` | `difference_type=short` → `unsigned short` 实测（修前恒 `size_t`） | — | — | `unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, StdAllocatorFullTable)`；`unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, MinimalAllocatorFallbacks)`；`unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, FancyPointerFallbackDerivation)` | `[x]` |
| 15 | `allocator_traits<A>::propagate_on_container_copy_assignment/move_assignment/swap` | A（BUG-MEMORY-005 回归：pocma/LWG2103） | 20.6.8.1/8-10 | 有成员用成员，缺失回退 `false_type` | `allocator<T>` 的 pocma=true（修前 false）；自定义成员覆写透传 | — | — | `unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, MinimalAllocatorFallbacks)`；`unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, PropagateOverrides)` | `[x]` |
| 16 | `allocator_traits<A>::is_always_equal` | B（C++17 新增；GCC 6.4 C++14 分支已提供；本库按 GCC 6.4 提供） | `[allocator.traits.types]`（C++17 N4659）；GCC 6.4 `bits/alloc_traits.h:199-202` | 有成员用成员，缺失回退 `is_empty<A>::type` | 空最小分配器=true、非空=false 实测；C++14 严格口径下该名字属扩展（不影响 C++14 契约） | — | — | `unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, MinimalAllocatorFallbacks)`；`unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, IsAlwaysEqualFallback)` | `[x]` |
| 17 | `allocator_traits<A>::rebind_traits<U>` | A（C++98 载体：嵌套类继承，成员等价可用；类型身份与 std alias 不同，见 §7） | 20.6.8.1/12-13 | 等于 `allocator_traits<rebind_alloc<U>>` 的成员集合 | P0 回归：嵌套 `rebind` 优先（tracker 风格第二参为类型 / 第二参为**非类型**），无嵌套时 Note A 兜底（单参模板、双类型参模板）；非类型参且无嵌套 rebind → 按标准 no default 硬错（负向用例）；1.1.7：final 分配器的 `rebind_traits` 经嵌套 `rebind` 重绑定（不派生 final 类） | — | — | `unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, RebindPrefersNestedMemberTemplate)`；`unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, RebindNoteAFallback)`；`unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, ReboundAllocatorUsable)`；`tests/cxx14/memory/memory_cxx14_virtual_final_test.cpp:TEST(MemoryCxx14VirtualFinal, FinalAllocatorThroughAllocatorTraits)` | `[x]` |
| 18 | `allocator_traits<A>::rebind_alloc<U>` | **C**（C++14 alias template，C++98 不可诚实模拟 → 不提供；替换公开设施 `rebind_traits<U>` / `cxx14::__alloc_rebind<A,U>::type`） | 20.6.8.1/11（N4140） | C++14 为 alias template；C++98 无 alias template | 负向 `neg_allocator_traits_rebind_alloc_not_provided.cpp` 证明 std 形态不可用（诚实失败，不静默给错类型） | — | — | `neg_allocator_traits_rebind_alloc_not_provided.cpp` | `[x]` |
| 19 | `allocator_traits<A>::allocate(a,n)` / `deallocate(a,p,n)` | A | `[allocator.traits.members]` 20.6.8.2/1-3 | 透传 `a.allocate(n)` / `a.deallocate(p,n)` | — | 同分配器 | O(1) | `unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, AllocateDeallocateForwarding)` | `[x]` |
| 20 | `allocator_traits<A>::allocate(a,n,hint)` | A（BUG-MEMORY-003 回归） | 20.6.8.2/2 | 若 `a.allocate(n,hint)` 良构必须转发 hint，否则回退 `a.allocate(n)` | 计数分配器实测：两参重载被调用且 hint 原样转发；无两参重载时回退单参 | 同分配器 | O(1) | `unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, AllocateForwardsHintWhenSupported)`；`unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, AllocateFallsBackWhenNoHintOverload)` | `[x]` |
| 21 | `allocator_traits<A>::construct(a,p,args...)` / `destroy(a,p)` | A（LWG2070；1.1.9 P0 修复值类别转发） | 20.6.8.2/4-5；LWG2070 | 优先调用分配器成员 `construct/destroy` 钩子；缺失回退 placement new/显式析构；C++14 按实参值类别完美转发 | 钩子计数实测 0/1/2/3 元与 destroy 钩子优先；无钩子回退；**1.1.9 P0-2 修复**：C++14 档（`CXX14_TT_CXX11`）`__alloc_construct_ops` 改为单一变参模板 `construct(_Alloc&, _Up*, _Args&&...)`，按值类别转发（右值 move-only 经移动/成员钩子转发、不再绑定 `const&` 拷贝；有变参成员 `construct` 优先、缺失回退 placement new；旧 `sizeof` 形式探测在 Clang 下对非末尾形参包恒 false，已改 `decltype` 尾置返回表达式 SFINAE）；C++98 档保留 0~8 元固定重载、1~8 元保非 const 左值引用（HUNT-MEMORY-REF-001）与 2~8 元工厂 const& 转发（B 类边界，见 smart_ptr 契约 S14/S15）；`tag<T>` 移动载体路径在 C++14 档仍走 0~8 元分派保持载体语义 | 构造/析构异常透传 | O(1) | `unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, ConstructDestroyWithoutHooks)`；`unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, ConstructDestroyHooksPreferred)`；`unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, ConstructWithMoveTagCarrier)`；`tests/cxx14/memory/memory_cxx14_allocator_construct_test.cpp:TEST(MemoryCxx14AllocatorConstruct, RvalueForwardingMatchesStdAllocator)`；`...PreservesLvalueConstAndRvalueCategories`；`...ForwardsToCustomAllocatorMemberHook`；`...VariadicConstructSupportsZeroAndMoreThanEightArguments`；`...TagCarrierMovesThroughAllocatorTraits` | `[x]` |
| 22 | `allocator_traits<A>::max_size(a)` | A（BUG-MEMORY-004 回归） | 20.6.8.2/7；LWG2466 | 有成员用成员；缺失回退 `numeric_limits<size_type>::max()/sizeof(value_type)` | 无 max_size 分配器实测回退公式；有成员实测透传 | — | O(1) | `unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, MaxSizeMemberAndFallback)` | `[x]` |
| 23 | `allocator_traits<A>::select_on_container_copy_construction(a)` | A | 20.6.8.2/8 | 有钩子调用，无钩子返回副本 | 钩子计数实测 | 钩子异常透传 | O(1) | `unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, SelectOnContainerCopyConstruction)` | `[x]` |
| 24 | `cxx14::__alloc_rebind<A,U>::type`（公开便利别名，GCC 私有名公开化） | B（扩展名；语义 = C++14 `__alloc_rebind`） | GCC `bits/alloc_traits.h` `__alloc_rebind`；Note A | 嵌套 rebind 优先，缺失走 Note A（1~8 类型形参模板） | 第二参非类型且无嵌套 rebind → 无默认（硬错，负向固定） | — | — | `unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, RebindPrefersNestedMemberTemplate)`；`unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, RebindNoteAFallback)`；`unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, PublicRebindAliases)` | `[x]` |
| 25 | `cxx14::__alloc_traits<A>` / `cxx14::__alloc_rebind_traits<A,U>`（GNU 兼容名公开化） | B（扩展名；容器子集 traits 的公开别名） | GCC `bits/alloc_traits.h`（私有设施） | 可用作 traits 载体（容器支撑层子集：要求分配器提供 pointer/const_pointer/void_pointer/const_void_pointer/difference_type/size_type 五件套 + max_size） | 与 `cxx14::allocator_traits` **不是同一实体**（历史 P18 决策；泛型用户请用 allocator_traits） | — | — | `unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, PublicRebindAliases)` | `[x]` |
| 26 | `cxx14::pointer_traits<P>::pointer/element_type/difference_type/rebind<U>::other/pointer_to` | A（C++98 载体：`rebind<U>::other`，std 为 alias） | `[pointer.traits]` 20.6.3 | 主模板：成员优先、缺失回退（element_type 缺失→C++98 边界；difference→ptrdiff_t）；`pointer_to` 调 `P::pointer_to` | 花式指针全成员实测；`pointer_to` 对重载 `operator&` 类型返回真实地址；1.1.7：final 指针类经主模板组合（pointer_traits 非多态、非 final、不派生指针类） | `pointer_to` 主模板按 GCC 6.4 不标 `noexcept`、`pointer_traits<T*>` 特化标 `noexcept`（C++98 载体去掉；1.1.8 两编译器锁定，§13） | O(1) | `unit/memory/pointer_traits_test.cpp:TEST(MemoryPointerTraits, FancyPointerMembers)`；`unit/memory/pointer_traits_test.cpp:TEST(MemoryPointerTraits, DifferenceTypeFallbackIsPtrdiff)`；`unit/memory/pointer_traits_test.cpp:TEST(MemoryPointerTraits, PointerToBypassesOverloadedAddressOperator)`；`tests/cxx14/memory/memory_cxx14_virtual_final_test.cpp:TEST(MemoryCxx14VirtualFinal, FinalPointerThroughPointerTraits)`；`tests/cxx14/memory/memory_cxx14_align_noreturn_test.cpp:TEST(MemoryCxx14Align, ExceptionSpecificationsMatchGCC64Reference)` | `[x]` |
| 27 | `pointer_traits<T*>` 偏特化（element_type=T / difference=ptrdiff_t / `rebind<U>::other` = U* / pointer_to=addressof） | A | 20.6.3/2 | 内建指针全成员；`rebind<U>` 为 C++98 载体结构，结果经 `::other` 取用（std C++14 为 alias `rebind<U>=U*`，见 #26） | `pointer_to` 用 `cxx14::addressof`（绕过重载 `operator&`）；1.1.7：内建指针 `rebind` 与 final 指针类并存 | 不抛（C++14 `noexcept` 在 `<T*>` 特化；1.1.8 两编译器锁定，§13） | O(1) | `unit/memory/pointer_traits_test.cpp:TEST(MemoryPointerTraits, PointerToBypassesOverloadedAddressOperator)`；`unit/memory/pointer_traits_test.cpp:TEST(MemoryPointerTraits, BuiltinPointerSpecialization)`；`unit/memory/pointer_traits_test.cpp:TEST(MemoryPointerTraits, CVQualifiedPointers)`；`tests/cxx14/memory/memory_cxx14_virtual_final_test.cpp:TEST(MemoryCxx14VirtualFinal, FinalPointerThroughPointerTraits)`；`tests/cxx14/memory/memory_cxx14_align_noreturn_test.cpp:TEST(MemoryCxx14Align, ExceptionSpecificationsMatchGCC64Reference)` | `[x]` |
| 28 | `pointer_traits<P>::element_type` 对「无 element_type 成员的类模板指针」 | B（文档化 C++98 边界） | 20.6.3/1（std 经 `__get_first_arg` 取首模板实参） | C++98 无法对任意 `Template<T, Args...>` 偏特化 → 探测不到，`element_type` 为内部占位类型 | **已知差异 K3**：std 得到 `T`（=1），cxx14 非 `T`（=0），双向锁定；`rebind` 同样不可用（负向 `neg_pointer_traits_rebind_missing.cpp` 固定缺失 rebind 成员场景）；`difference_type` 仍正确回退 ptrdiff_t | — | — | `unit/memory/pointer_traits_test.cpp:TEST(MemoryPointerTraits, TemplatePointerElementTypeBoundary)` | `[x]` |
| 29 | `cxx14::__ptr_rebind<P,T>::type`（公开便利别名） | B（扩展名；= `pointer_traits<P>::rebind<T>::other`） | GCC `bits/ptr_traits.h` `__ptr_rebind` | 等价于 pointer_traits rebind | — | — | — | `unit/memory/pointer_traits_test.cpp:TEST(MemoryPointerTraits, PtrRebindAlias)` | `[x]` |
| 30 | `cxx14::align(alignment, size, void*& ptr, size_t& space)` | A（B 边界见右） | `[ptr.align]` 20.6.6 | 在 `[ptr, ptr+space)` 内找 alignment 对齐、可容 size 字节的地址；成功返回地址、更新 ptr、`space -= 对齐开销`（不扣 size）；失败返回空且不改参数 | **B 边界**：非 2 的幂/0 alignment 属 UB，本库文档化返回空且不改参数（`NonPowerOfTwoIsDocumentedBoundary`）；地址回绕防御分支返回空；1.1.8：宽对齐 512/1024/2048/4096 与 `alignas(4096)` 缓冲实测通过（§13） | 不抛（C++14 `noexcept`；GCC 6.4 `<memory>:115`，1.1.8 复核） | O(1) | `unit/memory/align_addressof_test.cpp:TEST(MemoryAlign, AlignsWithinBufferAndUpdatesSpace)`；`unit/memory/align_addressof_test.cpp:TEST(MemoryAlign, ExactFitSucceeds)`；`unit/memory/align_addressof_test.cpp:TEST(MemoryAlign, InsufficientSpaceFailsWithoutMutation)`；`unit/memory/align_addressof_test.cpp:TEST(MemoryAlign, NonPowerOfTwoIsDocumentedBoundary)`；`unit/memory/align_addressof_test.cpp:TEST(MemoryAlign, AddressWrapAroundIsRejected)`；`unit/memory/align_addressof_test.cpp:TEST(MemoryAlign, AlignmentOneIsNoOp)`；`unit/memory/align_addressof_test.cpp:TEST(MemoryAlign, ReturnedBlockIsUsable)`；`tests/cxx14/memory/memory_cxx14_align_noreturn_test.cpp:TEST(MemoryCxx14Align, AlignHelperStandardAlignmentsAndBoundaries)` | `[x]` |
| 31 | `cxx14::addressof(T&)` | A | `[specialized.addressof]` 20.6.5 | 返回真实地址，绕过重载 `operator&`；cv 限定可用 | 返回类型 `T*`（cv 保留） | 不抛（`throw()`） | O(1) | `unit/memory/align_addressof_test.cpp:TEST(MemoryAddressof, AddressOfPlainObject)`；`unit/memory/align_addressof_test.cpp:TEST(MemoryAddressof, AddressOfBypassesOverloadedOperator)`；`unit/memory/align_addressof_test.cpp:TEST(MemoryAddressof, ConstObjectsKeepCv)`；`unit/memory/align_addressof_test.cpp:TEST(MemoryAddressof, VolatileObjectsKeepCv)` | `[x]` |
| 32 | `cxx14::uninitialized_copy(first, last, result)` | A | `[uninitialized.copy]` 20.6.12/1-3 | 逐元素拷贝构造到未初始化存储；返回目标末迭代器；异常时析构已构造元素 | **异常安全实测**：第 3 次构造抛异常 → 已构造 2 个全部析构（计数 2/2），源不变；空区间返回 result | 元素构造异常透传；composite 容器依赖 | O(n) | `unit/memory/uninitialized_test.cpp:TEST(MemoryUninitialized, CopyBasic)`；`unit/memory/uninitialized_test.cpp:TEST(MemoryUninitialized, CopyExceptionSafetyDestroysConstructed)`；`unit/memory/uninitialized_test.cpp:TEST(MemoryUninitialized, EmptyRangesReturnResult)` | `[x]` |
| 33 | `cxx14::uninitialized_copy_n(first, n, result)` | A | `[uninitialized.copy]` 20.6.12/4-5 | 前 n 个拷贝构造；返回末迭代器；异常安全同上 | 第 2 次构造抛 → 已构造 1 个析构 1 个 | 同上 | O(n) | `unit/memory/uninitialized_test.cpp:TEST(MemoryUninitialized, EmptyRangesReturnResult)`；`unit/memory/uninitialized_test.cpp:TEST(MemoryUninitialized, CopyNBasic)`；`unit/memory/uninitialized_test.cpp:TEST(MemoryUninitialized, CopyNExceptionSafetyDestroysConstructed)` | `[x]` |
| 34 | `cxx14::uninitialized_fill(first, last, x)` | A | `[uninitialized.fill]` 20.6.12/1-2 | 逐元素 `T(x)`；返回 **void**；异常安全同上 | 第 2 次构造抛 → 1/1 配平 | 同上 | O(n) | `unit/memory/uninitialized_test.cpp:TEST(MemoryUninitialized, EmptyRangesReturnResult)`；`unit/memory/uninitialized_test.cpp:TEST(MemoryUninitialized, FillAndFillNBasic)`；`unit/memory/uninitialized_test.cpp:TEST(MemoryUninitialized, FillExceptionSafetyDestroysConstructed)` | `[x]` |
| 35 | `cxx14::uninitialized_fill_n(first, n, x)` | A | `[uninitialized.fill]` 20.6.12/3-4 | 前 n 个 `T(x)`；返回末迭代器；异常安全同上 | 第 3 次构造抛 → 2/2 配平 | 同上 | O(n) | `unit/memory/uninitialized_test.cpp:TEST(MemoryUninitialized, EmptyRangesReturnResult)`；`unit/memory/uninitialized_test.cpp:TEST(MemoryUninitialized, FillAndFillNBasic)`；`unit/memory/uninitialized_test.cpp:TEST(MemoryUninitialized, FillNExceptionSafetyDestroysConstructed)` | `[x]` |
| 36 | `cxx14::uninitialized_default_n(first, n)` | B（GCC 内部 `__uninitialized_default_n_a` 等价物的公开化扩展；C++14 std 无公开 `uninitialized_default_n`） | GCC `bits/stl_uninitialized.h`（库内部契约） | 默认（值）初始化 n 个对象；返回末迭代器；异常析构已构造 | 第 2 次构造抛 → 1/1 配平 | 同上 | O(n) | `unit/memory/uninitialized_test.cpp:TEST(MemoryUninitialized, EmptyRangesReturnResult)`；`unit/memory/uninitialized_test.cpp:TEST(MemoryUninitialized, DefaultNBasicAndExceptionSafety)` | `[x]` |
| 37 | `cxx14::destroy(first, last)` / `destroy_n(first, n)` | B（C++17 `std::destroy/destroy_n` 等价物提前提供；C++14 std 无公开 free destroy） | `[specialized.destroy]`（C++17 N4659）/ GCC 内部 `_Destroy` | 逐元素显式析构；`destroy_n` 返回推进 n 后的迭代器 | — | 析构异常透传 | O(n) | `unit/memory/uninitialized_test.cpp:TEST(MemoryUninitialized, DestroyRangeAndDestroyN)` | `[x]` |
| 38 | `cxx14::uses_allocator<T, Alloc>` | A | `[allocator.uses.trait]` 20.6.7.1 | T 有嵌套 `allocator_type` 且 `Alloc` 可转换到它 → true；否则 false；cv 限定可用 | 转换方向矩阵实测（allocator<short>→allocator<int> true；new_allocator 不可转换 false）；1.1.7：final 分配器转换矩阵 | — | O(1) | `unit/memory/uses_allocator_test.cpp:TEST(MemoryUsesAllocator, UsesAllocatorConversionMatrix)`；`unit/memory/uses_allocator_test.cpp:TEST(MemoryUsesAllocator, UsesAllocatorCvQualified)`；`tests/cxx14/memory/memory_cxx14_virtual_final_test.cpp:TEST(MemoryCxx14VirtualFinal, UsesAllocatorWithFinalAllocator)` | `[x]` |
| 39 | `cxx14::allocator_arg_t` / `cxx14::allocator_arg` | A | `[allocator.tag]` 20.6.7.2 | 标签类型（explicit 默认构造）与常量对象；可作重载分派标签 | C++14 标准模式：构造与 `allocator_arg` 常量对象经 `CXX14_DETAIL_CONSTEXPR` 为 literal/constexpr，可参与常量表达式与 constexpr 函数返回（`is_literal_type` 0→1；GCC 6.4 基准，`std::allocator_arg_t` 字面性属标准强制可观察语义、宿主 std 补充对照同为 1；1.1.6 修复）；C++98 档无 constexpr → 头内 `static const` 对象（每 TU 内部链接，语义等价）；`is_trivial`/`is_trivially_default_constructible`/`is_pod` 在 C++98 档仍为 0（C++98 用户声明构造，B 边界，1.1.3 已登记），C++11+ 档 1.1.10 P0-1 修复后恢复为 1（GCC 6.4 `bits/uses_allocator.h:46` `= default`；详见 #48/§15）；1.1.9：`allocator_arg` 为命名空间级 `static constexpr` 对象（内部链接、每 TU 一份；GCC 6.4 C++14 的 `std::allocator_arg` 同为内部链接，非 ODR 缺陷），2-TU 锁定跨 TU 地址互异且同 TU 内 `memory::allocator_arg` 同一实体（§14） | — | O(1) | `unit/memory/uses_allocator_test.cpp:TEST(MemoryUsesAllocator, AllocatorArgTagAndObject)`；`tests/cxx14/memory/memory_cxx14_odr_link_test.cpp:TEST(MemoryCxx14OdrLink, AllocatorArgIsInternalPerTuAndAliasedWithinTu)`；`tests/cxx14/memory/memory_cxx14_constexpr_auto_test.cpp:TEST(MemoryConstexprAuto, AllocatorArgIsLiteralAndConstexpr)`；`tests/cxx14/memory/memory_cxx14_virtual_final_test.cpp:TEST(MemoryCxx14VirtualFinal, PublicTypesNonPolymorphicAndNotFinal)`；`tests/cxx14/memory/memory_cxx14_align_noreturn_test.cpp:TEST(MemoryCxx14Attr, PublicSurfaceIsUsableWithoutAttributeConsumption)` | `[x]` |
| 40 | `cxx14::memory::` 命名空间别名（`allocator/new_allocator/__alloc_rebind/__alloc_traits/__alloc_rebind_traits/allocator_traits/allocator_arg_t/allocator_arg/uses_allocator`） | B（模块组织扩展） | —（组织契约） | 聚合头提供 `cxx14::memory::` 规范面别名，与顶层同一实体 | `cxx14::memory::pointer_traits` **不在**别名集（顶层 `cxx14::pointer_traits` 可用；文档化）；1.1.9：2-TU 锁定别名与顶层同一实体（`AllocatorArgIsInternalPerTuAndAliasedWithinTu`/`TraitsAndAliasSurfaceParityAcrossTUs`，§14） | — | — | `unit/memory/uses_allocator_test.cpp:TEST(MemoryUsesAllocator, MemoryNamespaceAliases)`；`tests/cxx14/memory/memory_cxx14_odr_link_test.cpp:TEST(MemoryCxx14OdrLink, TraitsAndAliasSurfaceParityAcrossTUs)` | `[x]` |
| 41 | `cxx14::default_delete<T>` / `cxx14::make_unique<T>(...)`（memory.hpp 转发/提升） | **A（default_delete，1.0.5 B→A）/ B（make_unique）** | `[unique.ptr.dltr.dflt]`、`[make.unique]`（C++14） | `default_delete`：唯一实体 owner=smart_ptr（`detail::memory::default_delete`），memory.hpp 为**同一实体** using 转发，语义与 C++14 等价、无调用点差异（runtime.csv 对同实体判 A）→ A；`make_unique`：工厂语义 owner=smart_ptr 判 B（0~8 元定长、非 wrapper 实参 `const&` 转发、tag 载体透传），memory 侧同名公开面继承该边界 → B | `default_delete` 单对象/数组 delete、转换构造均同 smart_ptr U15；`make_unique` 0~8 元/ref 解包/构造抛出回滚见 smart_ptr U16/U17 | — | — | `unit/memory/memory_smoke_test.cpp:TEST(MemorySmoke, DefaultDeleteAndMakeUniqueReachable)`；`unit/smart_ptr/unique_ptr_array_test.cpp:TEST(UniquePtrArray, default_delete_single_and_array)`；`unit/smart_ptr/unique_ptr_make_test.cpp` | `[x]` |
| 42 | 聚合头 `memory.hpp` 自足性（2 细头 + 依赖模块） | A | —（模块组织） | 只包含聚合头即可使用全部公开面；与 smart_ptr 任一 include 顺序下名字唯一 | 聚合头本身不计覆盖率分母（0 可执行行） | — | — | `unit/memory/memory_smoke_test.cpp:TEST(MemorySmoke, AggregationHeaderWorks)` | `[x]` |
| 43 | C++17 `destroy_at` / `uninitialized_move` / `uninitialized_default_construct` / `launder` / `align_val_t`、C++20 `to_address` / `uses_allocator_construction_args`、C++23 `allocator_traits::allocate_bytes` 等 | **D** | 各后续标准条款（C++17/20/23） | 显式不提供（memory.hpp 头注释：“C++17 新接口不做”） | — | — | — | 负向 `neg_destroy_at_not_provided.cpp`、`neg_uninitialized_move_not_provided.cpp`、`neg_uninitialized_default_construct_not_provided.cpp`、`neg_launder_not_provided.cpp`、`neg_align_val_t_not_provided.cpp`、`neg_to_address_not_provided.cpp`、`neg_uses_allocator_construction_args_not_provided.cpp`、`neg_allocator_traits_allocate_bytes_not_provided.cpp` | `[x]` |
| 44 | 被禁止/无效用法：`allocator<void>::allocate`、无 `value_type` 的 allocator_traits、无 rebind 的 pointer_traits、Note A 非类型参无默认 | A（约束） | 20.6.8 / 20.6.3 / Note A | 必须编译失败且原因正确 | — | — | — | `unit/memory/memory_allocator_test.cpp:TEST(MemoryAllocator, InvalidUsageConstraintsAreCompileTimeOnly)` | `[x]` |
| 45 | `cxx14::pointer_safety`（`pointer_safety::relaxed/preferred/strict`）、`pointer_safety get_pointer_safety()`、`void declare_reachable(void*)`、`template<class T> T* undeclare_reachable(T*)`、`void declare_no_pointers(char*, size_t)`、`void undeclare_no_pointers(char*, size_t)` | A | `[util.dynamic.safety]` 20.6.4（C++11 引入、C++23 弃用；GCC 6.4 `<memory>` L120-147） | 6 个公开名字可用；只支持 relaxed pointer safety：`get_pointer_safety()` 恒返回 `relaxed`；4 个 declare/undeclare 为空操作（无 GC 要求）；`undeclare_reachable` 返回原指针 | **A 类载体说明**：C++14 标准模式：构造与 `operator _enum()` 经 `CXX14_DETAIL_CONSTEXPR` 可常量求值（`constexpr pointer_safety`、`constexpr int`、常量表达式比较/分支与取值链可用——取值锁 GCC 6.4 `memory:120-147` relaxed/preferred/strict=0/1/2；宿主 `std::pointer_safety` 为可选设施、不依赖不比对；`is_literal_type` 0→1（本库 literal）；1.1.6 修复）；`is_trivially_copyable` 保持 1（本库性质，测试锁定），`is_trivial`/`is_pod`/`is_trivially_default_constructible` 仍为 0（C++98 用户声明构造，B 边界）；C++98 无 scoped enum/noexcept → 库内 enum-class 模拟惯例 `struct pointer_safety { enum _enum { relaxed, preferred, strict }; }` + 内层 enum 隐式转换 + 默认构造（枚举值 0/1/2 与 GCC 6.4 一致）；载体差异：非真正 scoped enum（可隐式转 `_enum`，与 int 的比较比 C++14 宽松）、可默认构造（=relaxed）、C++98 档不声明 noexcept（C++98 无语法；空函数不抛）；1.1.7：载体非多态、无虚析构、不标 final（公开类型不引入虚函数）。语义与 GCC 6.4 参考实现等价 | 不抛（空操作）；1.1.8：`get_pointer_safety()` 为 `noexcept`、4 个 GC 钩子按 GCC 6.4 `<memory>:131-147` 保持非 `noexcept`（两编译器正/负向锁定，§13） | O(1) | `unit/memory/pointer_safety_test.cpp:TEST(PointerSafety, EnumConstantsAndComparison)`；`unit/memory/pointer_safety_test.cpp:TEST(PointerSafety, GetPointerSafetyIsRelaxed)`；`unit/memory/pointer_safety_test.cpp:TEST(PointerSafety, UndeclareReachableReturnsOriginalPointer)`；`unit/memory/pointer_safety_test.cpp:TEST(PointerSafety, DeclareReachableIsNoOp)`；`unit/memory/pointer_safety_test.cpp:TEST(PointerSafety, NoPointersHooksAreNoOps)`；`tests/cxx14/memory/memory_cxx14_constexpr_auto_test.cpp:TEST(MemoryConstexprAuto, PointerSafetyLiteralAndConstexpr)`；`tests/cxx14/memory/memory_cxx14_virtual_final_test.cpp:TEST(MemoryCxx14VirtualFinal, PublicTypesNonPolymorphicAndNotFinal)`；`tests/cxx14/memory/memory_cxx14_align_noreturn_test.cpp:TEST(MemoryCxx14Align, ExceptionSpecificationsMatchGCC64Reference)`；`tests/cxx14/memory/memory_cxx14_align_noreturn_test.cpp:TEST(MemoryCxx14Tls, ThreadLocalStorageCarriesIndependentMemoryObjects)`；负向 `neg_memory_gc_hook_not_noexcept.cpp`、`neg_memory_get_pointer_safety_noexcept_revoked.cpp` | `[x]` |

| 46 | 声明与链接 / ODR 面（头内 inline 函数与函数/类模板、`allocator_traits` 静态成员、`pointer_traits::pointer_to`、`align`/`addressof`/`destroy(_n)`/`uninitialized_*`/`pointer_safety` 钩子、`allocator_arg` 常量、默认实参；`extern "C"`/`extern template`/显式实例化/匿名命名空间/隐藏友元） | A（1.1.9） | `[basic.def.odr]`；GCC 6.4 头文件实体内联口径 | 同一 inline 实体/模板实例跨 TU 为单一实体（同地址、无重复强符号/无未定义符号）；`allocator_arg` 为内部链接常量（每 TU 一份，GCC 6.4 同）；`allocate(n, const void* = 0)` 默认实参跨 TU 语义一致；memory 公开/实现层无 `extern "C"`、`extern template`、显式实例化、匿名命名空间、隐藏友元 | 2-TU 链接/ODR 测试（`memory_cxx14_odr_link_test.cpp` + `memory_cxx14_odr_link_test_tu2.cpp`，`tests/CMakeLists.txt` 按 `<stem>_*.cpp` 自动链接，不改 CMake）；跨 TU 只比较可观察结果/实体地址，不依赖具体符号名；C++98 档 `allocator_arg` 为头内 `static const`（同样每 TU 一份，见 #39） | — | O(1) | `tests/cxx14/memory/memory_cxx14_odr_link_test.cpp:TEST(MemoryCxx14OdrLink, InlineTemplateEntitiesShareOneAddressAcrossTUs)`；`tests/cxx14/memory/memory_cxx14_odr_link_test.cpp:TEST(MemoryCxx14OdrLink, AllocatorArgIsInternalPerTuAndAliasedWithinTu)`；`tests/cxx14/memory/memory_cxx14_odr_link_test.cpp:TEST(MemoryCxx14OdrLink, TraitsAndAliasSurfaceParityAcrossTUs)`；`tests/cxx14/memory/memory_cxx14_odr_link_test.cpp:TEST(MemoryCxx14OdrLink, ConstructDestroyAndUninitializedWorkAcrossTUs)`；`tests/cxx14/memory/memory_cxx14_odr_link_test.cpp:TEST(MemoryCxx14OdrLink, AlignAndDefaultHintArgumentsAcrossTUs)` | `[x]` |
| 47 | `allocator<void>` 的 C++14 成员面（不提供 `construct`/`destroy`；`allocate` 同见 #9/#44） | B（1.1.9；GCC 6.4 `bits/allocator.h:66-97` C++11+ 分支与宿主 std 的 `allocator<void>::construct/destroy` 属扩展；本库按 [default.allocator] 标准最小面提供） | 20.6.9；GCC 6.4 扩展对照 | 类型/rebind/pocma/iae 齐全；不提供 `allocate`/`address`/`construct`/`destroy`；扩展缺席属文档化边界、非可观察标准语义差异 | 负向 `neg_allocator_void_no_allocate_member.cpp` + `neg_cxx14_allocator_void_no_construct_member.cpp` 双向锁定（C++14 档越界调用必编译失败）；不伪造 `allocator<void>` 构造钩子扩展 | — | — | `tests/negative/memory/neg_cxx14_allocator_void_no_construct_member.cpp` | `[x]` |
| 48 | `cxx14::allocator_arg_t` C++11+ 默认构造标准属性（P0-1 回归） | A（C++98 档载体 B 见 #39） | `[allocator.tag]` 20.6.7.2；GCC 6.4 `bits/uses_allocator.h:46` | C++11+ 档 `explicit allocator_arg_t() = default;`：显式默认构造，仍阻断 `allocator_arg_t x = {};`；`is_trivial`/`is_trivially_default_constructible`/`is_pod` 与 `std::allocator_arg_t` 一致（均 1），`literal`/nothrow/sizeof/alignof 保持；`allocator_arg` 为 `const allocator_arg_t` 常量对象、可作 constexpr 实参 | 1.1.10 P0-1：修前 C++14 档沿用用户提供构造（trivial/POD/tdc=0，与 std 及 GCC 6.4 背离）；C++98 档无 `= default`，保留用户构造（B 载体，不重开） | `throw()`（默认/拷贝构造） | O(1) | `tests/cxx14/memory/memory_cxx14_type_attrs_test.cpp:TEST(MemoryCxx14TypeAttrs, T1AllocatorArgTagTraitsMatchCxx14Default)`；`tests/cxx14/memory/memory_cxx14_type_attrs_test.cpp:TEST(MemoryCxx14TypeAttrs, T3DataMemberAndConstexprConstantSurface)`；负向 `neg_memory_allocator_arg_t_not_trivial.cpp`、`neg_memory_allocator_arg_t_not_trivially_default_constructible.cpp`、`neg_memory_allocator_arg_t_not_pod.cpp` | `[x]` |
| 49 | `allocator_traits<A>::rebind_traits<U>` 类型身份载体（C++98 嵌套类继承 vs GCC alias template） | B（C++98 载体：成员集合等价，类型身份不等价；#17 成员面仍 A） | `[allocator.traits.types]` 20.6.8.1/12-13；GCC 6.4 `bits/alloc_traits.h:208`（alias template） | `rebind_traits<U>` 具 `allocator_traits<rebind_alloc<U>>` 的成员集合，且 `is_base_of<allocator_traits<rebind_alloc<U>>, rebind_traits<U>>` 为 true（本库为嵌套类继承，非 alias）；`allocator_traits<allocator<int>>::rebind_traits<long>` 继承 `allocator_traits<allocator<long>>`；`FinalAlloc` 嵌套 rebind 忽略 U 时同一 traits；`MinimalAlloc` 单参模板 Note A 兜底 | 1.1.10 复核：`is_same<rebind_traits<U>, allocator_traits<...>>` 在 C++14 档为 false（GCC 6.4 为 true）；沿用 #17 既有 C++98 载体口径，不升级 P0（成员/语义等价已由 1.1.9 锁定）；若未来要求 alias 类型身份需改载体并重审 #17/#18 | — | — | `unit/memory/allocator_traits_test.cpp:TEST(MemoryAllocatorTraits, RebindPrefersNestedMemberTemplate)`；`tests/cxx14/memory/memory_cxx14_type_attrs_test.cpp:TEST(MemoryCxx14TypeAttrs, T4TemplateDefaultsSpecializationsAndFinalBoundary)` | `[x]` |
## 2. oracle 双标准差分清单

> **历史记录**：旧 `tests/unit/memory/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module memory`）。

## 3. 负向测试清单（13 条；1.1.7 增至 16 条；1.1.8 增至 20 条；1.1.9 增至 22 条；1.1.10 增至 25 条；1.1.11 删 N3 后 24 条）

运行：`python3 tools/run_negative_tests.py --repo . --module memory --cxx g++`（`--cxx clang++` 同）→ `总计 24 项：PASS 24，FAIL 0`（1.1.7 基线：16 项，见 §12；1.1.8 新增 4 条见 §13；1.1.9 新增 2 条见 §14；1.1.10 新增 3 条见 §15；1.1.11 删 N3 1 条并补 N1/N2 依据，见 §16）。下表为 1.1.11 修订后编号（旧 #17 删除；旧 #18–#25 顺延为 #17–#24）。

| # | 契约点 | 用例文件（`tests/negative/memory/`） | NEG-EXPECT（措辞无关正则） | 期望 |
|---|---|---|---|---|
| 1 | `allocator_traits::rebind_alloc` 不提供（C） | `neg_allocator_traits_rebind_alloc_not_provided.cpp` | `does not name a (template )?type\|is not a member\|...` | 编译失败 |
| 2 | C++17 `destroy_at` 不提供（D） | `neg_destroy_at_not_provided.cpp` | `is not a member\|has not been declared\|no member named\|no matching` | 编译失败 |
| 3 | C++17 `uninitialized_move` 不提供（D） | `neg_uninitialized_move_not_provided.cpp` | 同上 | 编译失败 |
| 4 | C++17 `uninitialized_default_construct` 不提供（D） | `neg_uninitialized_default_construct_not_provided.cpp` | 同上 | 编译失败 |
| 5 | C++20 `to_address` 不提供（D） | `neg_to_address_not_provided.cpp` | 同上 | 编译失败 |
| 6 | C++17 `launder` 不提供（D） | `neg_launder_not_provided.cpp` | 同上 | 编译失败 |
| 7 | C++17 `align_val_t` 不提供（D） | `neg_align_val_t_not_provided.cpp` | `does not name a type\|is not a member\|...` | 编译失败 |
| 8 | C++20 `uses_allocator_construction_args` 不提供（D） | `neg_uses_allocator_construction_args_not_provided.cpp` | `is not a member\|has not been declared\|no member named\|no matching` | 编译失败 |
| 9 | C++23 `allocator_traits::allocate_bytes` 不提供（D） | `neg_allocator_traits_allocate_bytes_not_provided.cpp` | `is not a member\|has no member\|no type named\|no member named` | 编译失败 |
| 10 | `allocator<void>` 无 `allocate` 成员（A 约束） | `neg_allocator_void_no_allocate_member.cpp` | `no member named\|has no member\|is not a member` | 编译失败 |
| 11 | Note A 对“非类型模板形参 + 无嵌套 rebind”无默认（A 约束） | `neg_rebind_nontype_template_no_default.cpp` | `no type named .type.\|no class template named .rebind.\|invalid use of incomplete type\|no member named` | 编译失败 |
| 12 | `pointer_traits<P>::rebind` 对无 rebind 成员的非模板指针无匹配（A 约束） | `neg_pointer_traits_rebind_missing.cpp` | `no class template named .rebind.\|has no member named .rebind.\|no member named .rebind.` | 编译失败 |
| 13 | `allocator_traits<A>` 要求 `A::value_type`（A 约束） | `neg_allocator_traits_no_value_type.cpp` | `no type named .value_type.\|has no member named .value_type.` | 编译失败 |
| 14 | 1.1.7：memory 公开类型非多态（不可 `dynamic_cast<void*>`，A 约束；C++14 `NEG-STD: c++14`） | `neg_memory_allocator_not_polymorphic.cpp` | `not polymorphic` | 编译失败 |
| 15 | 1.1.7：成员函数 `override` 无基类虚函数可覆盖被拒绝（A 约束；C++14 `NEG-STD: c++14`） | `neg_memory_override_without_virtual.cpp` | `marked .override.\|does not override` | 编译失败 |
| 16 | 1.1.7：直接派生 final 分配器被拒绝（A 约束；C++14 `NEG-STD: c++14`） | `neg_memory_final_allocator_derivation.cpp` | `cannot derive from .final.\|is marked .final.` | 编译失败 |
| 17 | 1.1.8：`get_pointer_safety()` 为 `noexcept`（A 约束；反命题 `static_assert(!noexcept(get_pointer_safety()))` 必失败；`NEG-STD: c++14`） | `neg_memory_get_pointer_safety_noexcept_revoked.cpp` | `static assertion failed\|static_assert failed\|static_assertion<false>` | 编译失败 |
| 18 | 1.1.8：`alignas(N)` 非 2 的幂对齐非法（A 约束；`NEG-STD: c++14`） | `neg_memory_alignas_non_power_of_two.cpp` | `not a positive power of 2\|not a power of 2\|requested alignment.*power of 2` | 编译失败 |
| 19 | 1.1.8：`allocate_shared<alignas(512)>` 超出 `aligned_storage` 1..256 桶在实例化期硬错（B 边界登记，跨模块 type_traits/smart_ptr；`NEG-STD: c++14`） | `neg_memory_allocate_shared_align_over_256_bucket.cpp` | `incomplete type\|implicit instantiation of undefined template\|undefined template` | 编译失败 |
| 20 | 1.1.9：`allocator<void>` 无 `construct` 成员（B 边界 #47：标准最小面 vs GCC 6.4 C++11+ 扩展；`NEG-STD: c++14`） | `neg_cxx14_allocator_void_no_construct_member.cpp` | `no member named .construct.\|has no member named .construct.\|is not a member` | 编译失败 |
| 21 | 1.1.9：move-only 类型以左值传给 `allocator_traits::construct` 按左值语义走删除拷贝必编译失败（A 约束 #21 值类别转发；`NEG-STD: c++14`） | `neg_cxx14_allocator_traits_construct_move_only_lvalue.cpp` | `use of deleted function\|call to deleted constructor\|deleted function` | 编译失败 |
| 22 | 1.1.10：`allocator_arg_t` 必须保持 trivial（P0-1；反命题 `!is_trivial` 必失败；`NEG-STD: c++14`） | `neg_memory_allocator_arg_t_not_trivial.cpp` | `static assertion failed\|static_assert failed\|static_assertion<false>` | 编译失败 |
| 23 | 1.1.10：`allocator_arg_t` 默认构造必须保持默认化（P0-1；反命题 `!is_trivially_default_constructible` 必失败；`NEG-STD: c++14`） | `neg_memory_allocator_arg_t_not_trivially_default_constructible.cpp` | `static assertion failed\|static_assert failed\|static_assertion<false>` | 编译失败 |
| 24 | 1.1.10：`allocator_arg_t` 必须保持 POD（P0-1；反命题 `!is_pod` 必失败；`NEG-STD: c++14`） | `neg_memory_allocator_arg_t_not_pod.cpp` | `static assertion failed\|static_assert failed\|static_assertion<false>` | 编译失败 |
## 4. 覆盖率记录

> **历史记录**：以下为测试重写前的覆盖率数字（旧测试体系），已失效、不再维护。
> 本轮重写后的实测以 `python3 tools/coverage_report.py --module memory --gate` 输出为准；本文件不固化新数字。

## 5. 先红后绿（mutation）证据

> **历史记录**：旧先红后绿（mutation）证据由已移除的变异工具采集，仅存档、不再执行；
> 本轮测试有效性由契约标记对账（§1）与覆盖率门禁（§4）承担。

## 6. 平台 / 字长证据

| 平台 | 命令 | 结果 |
|---|---|---|
| x86-64（g++ 15.2，C++98） | `cmake -S . -B build && cmake --build build -j2 && ctest --test-dir build -L cxx14_module_memory` | **10/10 PASS**（66 gtest 用例） |
| `-m32`（g++ 15.2，C++98，i386） | `cmake -S . -B build-32 -DCMAKE_C_FLAGS=-m32 -DCMAKE_CXX_FLAGS=-m32 -DCMAKE_EXE_LINKER_FLAGS=-m32 && cmake --build build-32 -j2 --target <memory 目标> && ctest --test-dir build-32 -L cxx14_module_memory` | **10/10 PASS**（含 over-aligned 分配、allocator_traits 回退、oracle 双标准差分） |
| oracle 参考侧（C++14 std） | 两组 stdref 由 CMake 自动以 C++14 编译成 STATIC 库 | 两组均逐项一致 |
| 1.1.10（g++ 15.2.0 / clang++ 22.1.2，C++14） | 严格档编译新 `memory_cxx14_type_attrs_test.cpp`（4/4 TEST）；`memory_cxx14_*` 全 9 主 TU 独立编译，负向 25/25 | 两编译器 PASS；详见 §15 |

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
- **`-Werror=alloc-size-larger-than=` 诊断面（`R2-S1`，P3，仅编译期诊断、非语义缺陷）**：
  `allocator<T>::allocate(max_size())` 的契约语义是「合法且抛 `bad_alloc`」（#4/#5，运行期实测正确）；
  但 `-O1/-O2` 下 `max_size()` 被常量折叠，实参 `18446744073709551608 > PTRDIFF_MAX` 触发
  GCC/Clang 的 `-Walloc-size-larger-than=`，在 `-Werror` 下变编译错误。宿主 `std::allocator`
  同调用不告警只是因为它位于 libstdc++ 的 `system_header` 中（诊断被抑制），**不是**行为差异。
  仓库自身测试用 `volatile std::size_t at_max = a.max_size();` 阻断常量折叠
  （`tests/unit/memory/memory_allocator_test.cpp`）；消费者若需「零告警 + 运行抛 bad_alloc」，
  同样应阻断折叠（volatile/运行期值）或局部关闭该诊断。契约只承诺运行期抛 `bad_alloc`，
  不承诺「以编译期常量 `max_size()` 直接调用在严格 `-Werror` 档零告警」。证据：R2 簇 C
  `logs/probe_alloc_max-O0/O1/O2.log`。
- **C++98 无 `noexcept` 的跨库分叉（`R2-S2`，文档化 B 类）**：C++14 std 对大量操作标注
  `noexcept`（如 `unique_ptr` 移动构造、`shared_ptr(raw, deleter)` 的控制块删除器构造），
  本库在 C++98 无该语法、以**文档化异常保证**替代（见 §0 与 smart_ptr 契约 §0）。后果是同一段
  「删除器/可调用体拷贝抛异常」的代码在 std 下 `terminate`、在本库下按契约传播异常——
  **跨库移植时行为分叉**，测试矩阵无法两侧同构（R2 簇 C 的 `fz_except` 家族 3/4 对 std 侧做
  `skipped(noexcept)` 门控）。memory 侧相关面：`pointer_traits::pointer_to`、`get_pointer_safety`
  等空函数在 std 中 `noexcept`、本库只能保证「不抛」而非 noexcept 类型特征；`destroy/destroy_n`
  的析构异常在 C++98 口径可透传、C++11 起 std 析构默认 `noexcept` → terminate（见上方 §7 第 4 条）。
  `allocator`/`allocator_traits` 的成员中本库能以 `throw()` 表达的（#2/#3/#5/#7 等）已标注 `throw()`。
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
- **#37「析构异常透传」的跨编译器测试边界**：C++98 没有隐式 `noexcept`，显式析构
  （`destroy`/`destroy_n`）的析构异常在 C++98 口径下可透传；但 C++11 起析构函数默认
  `noexcept`，MSVC `/std:c++14` 下析构抛出会直接 `std::terminate`，g++ 严格 C++98 扫描
  亦报 `-Wc++11-compat` —— 「让析构函数抛异常」的测试跨编译器/跨标准不可移植。跨平台
  测试 `uninitialized_test.cpp:TEST(MemoryUninitialized, DestroyRangeAndDestroyN)` 只锁
  可移植子集（计数型析构逐槽位验证每个元素恰好析构一次、空区间不重复析构、`destroy_n`
  返回推进后的迭代器）；本行异常保证在 C++98 口径不变，平台/标准边界在此登记。
- **新增缺陷**：无（本轮 13 条负向 + 7 历史缺陷回归 + oracle 差分未发现新的 A/B 类缺陷；
  `test-found-bugs.md`（git 历史归档）无需追加）。
- **覆盖率工具**：v1.2 `module-zero-executable-lines` 的 `check_module_zero_executable` 路径
  bug 由本任务发现并报 lead，已由 infra 修复（`6c9171c`/`266e2fc`）；本报告数字基于修复后工具。
- 未实测平台：MSVC 19.51 / macOS / ARM32 / centos6（g++4.4）留给六机验收；oracle 参考侧在
  不支持 C++14 的编译器上由 CMake 自动 SKIP（骨架机制），不影响 C++98 侧测试。
- **ILP32 下 `allocate_shared`/`make_shared` 的首选对齐（`R3-A-S1`，B 类平台边界，非缺陷）**：
  `aligned_buffer<T>` 按 `alignment_of<T>`（= 平台 `alignof`；i386 下 `long long` 为 4）对齐，
  不额外提升到 preferred 对齐，而 libstdc++ 15 用 `__alignof__` 得 8。C++14 只要求 `alignof(T)`，
  故合法、**不修**；`make_shared<atomic<long long>>` 仍 8 对齐。登记同步见
  `smart_ptr.md` §7-8。**消费方提示**：ILP32 上不要把工厂返回的 8 字节标量对象用于库外
  8 字节原子原语/对齐敏感指令（x86 未对齐 `cmpxchg8b` 不保证原子）。

- **1.1.10 标准属性复核（P0-1 修复 + B 口径）**：`allocator_arg_t` 在 C++11+ 档恢复 `explicit allocator_arg_t() = default;`（GCC 6.4 `bits/uses_allocator.h:46`），`is_trivial`/`is_trivially_default_constructible`/`is_pod` 与 `std::allocator_arg_t` 对齐为 1；C++98 档无 `= default`，保留用户构造（trivial/POD=0，B 载体，不重开，§15）。`allocator<T>`/`new_allocator<T>`/`allocator_traits`/`pointer_traits`/`uses_allocator` 的 C++14 属性面与 GCC 6.4/宿主 std 对照见 §15；`pointer_safety` 载体 B（#45）维持；`rebind_traits` 的嵌套类类型身份与 GCC alias 不同，登记为 #49（B 载体，成员等价，不升级 P0）。

## 8. 完成核对清单

- [x] 公开头文件逐个列尽（2 个公开头、45 行契约覆盖全部公开名字；`cxx14::memory::` 别名集与顶层差异已登记；第四轮新增 [util.dynamic.safety] #45）
- [x] A 类全部等价验证；B 类边界与已知差异已登记并测试（over-aligned max_size、new_allocator、is_always_equal、模板指针 element_type、非 2 幂 align、uninitialized_default_n、destroy 扩展、__alloc_rebind/__alloc_traits 扩展名、default_delete 可达性）；C/D 类有负向用例
- [x] 每契约簇有 gtest 断言（无恒真、无运行时跳过、无 detail include；`test_purity`/`check_test_includes` PASS）
- [x] oracle 双标准差分 2 组（42 + 36 用例），已知差异 K1/K2/K3 双向核对
- [x] `tests/negative/memory/` 22 条（1.0.5 基线 13；1.1.7 16；1.1.8 20；1.1.9 22），NEG-EXPECT 措辞无关，22/22 PASS
- [x] `coverage_report.py --module memory --gate` PASS（聚合头真空 100%，已登记；实现层两套数字见 §4.2）
- [x] mutation 证据：工具 2 条 KILLED-BY-BUILD + 手工 7 条（断言级，含 P0/P1 回归簇）
- [x] `ctest -L cxx14_module_memory` 全绿（10/10 基线；第四轮 `ctest -R "memory"` 12/12，含新增 `pointer_safety_test.cpp`）；`test_purity`/`check_test_includes` 全绿
- [x] 报告 `test-rewrite-memory.md`（git 历史归档）说明已覆盖、未覆盖（含理由）、边界、验证证据、已知差异与未解决项；无新增缺陷（`allocator_traits::rebind_alloc` 按 lead 裁决为 C 类语言边界；`-m32` 一致性见报告）
- [x] **第四轮 A 类修复 A-R4-MEMORY-001**（P2，[util.dynamic.safety] 6 个公开名字）：新增 `detail/memory/pointer_safety.hpp` 实体 + `memory.hpp` using 公开面 + `pointer_safety_test.cpp`（5 用例）+ 红→绿探针（`probe/round4/memory_atomic/A_R4_MEMORY_001_pointer_safety{,_std}.cpp`，两侧 stdout 逐字节一致）+ g++ 4.4.7 C++98 语法验证 PASS；证据见 `r4-fix-memory.md`（git 历史归档）
- [x] **1.1.8 标准属性/对齐/TLS 复核（task-197）**：库头 0 改动（公开面/实现层 0 属性消费点零；`[[noreturn]]` 仅间接经 `detail/error/throw_helpers.hpp:69` 的 `__throw_bad_alloc`；对齐/TLS 无缺口，B 类登记）；新增 C++14 正向证据 TU `tests/cxx14/memory/memory_cxx14_align_noreturn_test.cpp`（556 行 / 6 TEST / 19 `CONTRACT:` 标记）+ C++14 负向 4 条（16→20）；`tests/cxx14/memory/` 6 TU / 28 TEST；两编译器严格档、负向 20/20、`ctest -R memory` 18/18、purity 16/16、contract refs 5/5、includes PASS；证据见 §13 与 `docs/验证/1.1.8/memory.md`
- [x] **1.1.9 声明与链接复核（task-231）**：P0 修复 2 项（`include/cxx14/detail/container/allocator.hpp`：C++14 档 `new_allocator`/`allocator<T>` 变参 `construct` + 模板 `destroy`；`__alloc_construct_ops` C++14 档单一变参转发，含 Clang 探测修复）；新增 C++14 正向 2 TU（`memory_cxx14_allocator_construct_test.cpp` 399 行 / 7 TEST、`memory_cxx14_odr_link_test.cpp` 247 行 / 5 TEST + 辅助 TU 232 行）+ C++14 负向 2 条（20→22）；`tests/cxx14/memory/` 8 主 TU + 1 辅助 / 40 TEST；契约 45→47 行（A 34/B 11/C 1/D 1）；两编译器严格档 40/40 TEST、负向 22/22、`ctest -R memory` 20/20 PASS、purity/contract refs/includes PASS；证据见 §14 与 `docs/验证/1.1.9/memory.md`

## 9. 1.0.5 B 类边界复核（task-26）

> 输入：`docs/API分析/api-surface/classification/core.csv` memory 模块 B 行 **2** 条（`memory-smartptr-forward`）；逐行处置见 `docs/API分析/api-surface/b-actions/core.csv`，摘要见 `b-actions/core.md` §3。

| 组 | B 行 | 处置 | 可复现边界（C++98/平台限制） | 证据（契约行/测试/负向） |
|---|---:|---|---|---|
| `memory-smartptr-forward` | 2 | upgrade-A 1（`default_delete`）+ keep-B 1（`make_unique`） | `default_delete`：唯一实体 owner=smart_ptr，`memory.hpp:31,44` 只做同一实体 using 转发，语义等价、无调用点差异（原 B 只反映模块归属/抽取口径，不是语义近似）→ **升 A**；`make_unique`：工厂语义在 smart_ptr 判 B（0~8 元定长、非 wrapper 实参 `const&` 转发、tag 载体透传），memory 侧同名公开面**继承该边界**，聚合头可达性等价但工厂元数/转发不升级 → 保留 B | #41（1.0.5 改 A/B 拆分）+ smart_ptr U15/U16/U17；`unit/memory/memory_smoke_test.cpp:TEST(MemorySmoke, DefaultDeleteAndMakeUniqueReachable)`；`unit/smart_ptr/unique_ptr_array_test.cpp`；`unit/smart_ptr/unique_ptr_make_test.cpp` |

> 不破坏声明：未改 `include/` 源码；`memory.hpp` 的转发形态不变，1.0.5 只订正分类/契约。#41 的 `default_delete` 升级与 runtime.csv 对同实体（smart_ptr 侧 default_delete 行）的 A 判定一致。

## 10. 1.0.8 B 类收口复核（task-35）

> 输入：1.0.3 冻结 `classification/core.csv`（core B=852）－1.0.5 `upgrade-A` 5 = **847 条 core B**；本组 **1** 条。逐行处置（keep/upgrade/fix + evidence）见 `docs/API分析/api-surface/b-review/core.csv`，汇总见 `b-review/core.md`。
> 复核证据：`b-review/probes/probe_b_boundaries.cpp`（C++98 严格档正向边界探针）+ `b-review/probes/negative/*.cpp`（边界编译失败锁定）+ `b-review/probes/consumer_cxx14_strict.cpp`（C++14 消费方严格档回归）。

| 组 | B 行 | 1.0.8 处置 | 复核结论 |
|---|---:|---|---|
| `memory-smartptr-forward` | 1 | keep-B 1 | 边界可复现（正向探针 + 负向片段 + 契约/测试锚点齐全）；不升级 A（C++98 语言限制/载体形态，不冒充等价） |

- **升级 A：0 行**。make_unique 工厂元数/转发（owner=smart_ptr 判 B） 均为 C++98 语言/载体/元数限制，1.0.5 已把纯抽取 artifact（同族 `min`/`max` 两值、`default_delete`）升级，本组剩余项无诚实升级依据。
- **修复（fix）：0 行**；B 类 bug 复核：本组未发现实现缺陷，边界描述/证据与1.0.5 登记一致（`make_unique 工厂元数/转发（owner=smart_ptr 判 B）`）。
- **边界可复现**：make_unique 工厂元数/转发（owner=smart_ptr 判 B）；对应正向探针 key：`memory:make_unique_forward`。

> 不破坏声明：未改本组 A/C/D 行与 A 实现；A 复审记录（`a-review/core.csv`）零改动；C++98 forwarded/既有实现形态未动。

## 11. 1.1.6 constexpr / auto / 返回类型复核

> 输入：`docs/1.1.6计划书.md`；详细审计、P0/P1/P2 判定与证据见 `docs/验证/1.1.6/memory.md`。

- **P0 修复（2 项，均在 `CXX14_DETAIL_CONSTEXPR` 口径下）**：
  - #39 `allocator_arg_t`：构造 `explicit CXX14_DETAIL_CONSTEXPR allocator_arg_t() CXX14_DETAIL_NOEXCEPT`；`allocator_arg` 改 `static CXX14_DETAIL_CONSTEXPR allocator_arg_t allocator_arg = allocator_arg_t();`。C++14 下 `is_literal_type` 0→1（GCC 6.4 基准；`std::allocator_arg_t` 字面性属标准强制可观察语义，宿主 std 补充对照）；C++98 档宏展开为空、仍为 `static const`。
  - #45 `pointer_safety`：构造与 `operator _enum()` 加 `CXX14_DETAIL_CONSTEXPR`；C++14 下 `constexpr pointer_safety`/`constexpr int`/常量表达式比较可用，`is_literal_type` 0→1（本库 literal；取值锁 GCC 6.4 `memory:120-147` 参考值 0/1/2；不依赖宿主可选 `std::pointer_safety`）；C++98 档形态不变。
- **复核维持 B（不升级）**：`allocator_arg_t` 的 `is_trivial`/`is_trivially_default_constructible`、`pointer_safety` 的 `is_trivial`/`is_pod`/`is_trivially_default_constructible` 仍为 0（C++98 用户声明构造载体，C++14 常量表达式不要求 trivial）；`allocator`/`new_allocator`/`allocator_traits`/`pointer_traits`/`align` 在 C++14 标准无 constexpr 要求（GCC 6.4 同）；`detail/container/memory.hpp` 的 `addressof`/`destroy`/`uninitialized_*` 属 container 写域（addressof 的 C++14 constexpr 面见 container 报告）。
- **测试**：新增 `tests/cxx14/memory/memory_cxx14_constexpr_auto_test.cpp`（348 行 / 3 TEST / 38 条可执行 `static_assert`（源文件 39 处含 `:224` 注释）/ 42 `EXPECT_*`；TEST `:217/:241/:275`；契约标记 #11/#19/#26/#30/#39/#45 位于 `:216/:240/:271-274`）；C++14 严格档 g++ 15.2.0 / clang++ 22.1.2 编译运行通过；C++98 单元测试与负向用例回归全绿（见报告 §5）。
- **未改**：未改 `docs/test-contract/memory.md` 之外的共享文档；`tests/CMakeLists.txt`（GLOB 自动注册）、负向用例、既有测试均未改。
- **task-160 口径同步（2026-12-21，worker-2）**：按当前树实测同步 §11 测试计数与行号（348 行 / 3 TEST / 38 条可执行 `static_assert`（源文件 39 处含 `:224` 注释）/ 42 `EXPECT_*` / 6 契约标记 `:216/:240/:271-274`）；`pointer_safety` 口径改为 GCC 6.4 唯一基准 + 本库性质、不依赖宿主可选 `std::pointer_safety`，不再表述为与 std 对拍；未改任何代码/测试。

## 12. 1.1.7 virtual / override / final 复核（task-177）

> 输入：`接口属性审查范围.md` §4、`docs/1.1.7计划书.md`；详细审计、P0/P1/P2 判定与证据见 `docs/验证/1.1.7/memory.md`。

- **库头 0 改动**：memory 公开面（`include/cxx14/memory/**`）与实现层（`include/cxx14/detail/memory/**`、`include/cxx14/detail/container/allocator.hpp`）无 `virtual` / `override` / `final` / `__is_final` 用法、无用户类型继承、无多态基类；`__alloc_construct_ops` / `__alloc_is_move_tag` 等仅继承库内空标签/`true_type`/`false_type` 基类（非多态、无虚析构）。未改任何库源码。
- **P0 = 0，P1 = 0**：1.1.7 §4 C++14 对拍矩阵对 memory 无 `override` / `final` / `is_final` 差异项；不新增 `cxx14::is_final`（C 类语言边界，沿用既有负向 `neg_is_final_not_provided.cpp`）；不新增 `std::pointer_safety` 等 B-2 契约外名字（#45 保留 1.1.6 载体）。
- **final 分配器/指针/目标类型组合验证**：`FinalAlloc`（final、空、嵌套 `rebind`）、`FinalPtr`（final 指针类）、`FinalTarget`（final 目标类型）经 `allocator_traits` / `rebind_traits` / `pointer_traits` / `uses_allocator` / `allocate_shared` 均正常实例化与运行；`allocator_traits` / `pointer_traits` 不派生用户类型（负向 #16 固定直接派生 final 分配器被拒绝）。
- **新增测试**：`tests/cxx14/memory/memory_cxx14_virtual_final_test.cpp`（5 TEST；契约标记 #1/#11/#17/#26/#27/#38/#39/#45；证据见报告 §5）；覆盖公开类型非多态/非 final、final 分配器/指针组合、uses_allocator final 矩阵、allocate_shared final 组合。
- **新增负向（3）**：`neg_memory_allocator_not_polymorphic.cpp`、`neg_memory_override_without_virtual.cpp`、`neg_memory_final_allocator_derivation.cpp`（均 `NEG-STD: c++14`）；负向 13→16。
- **测试与验证口径**：`tests/unit/memory/` 87 TEST（未改既有）；`tests/cxx14/memory/` 4→5 TU / 17→22 TEST；负向 13→16 条；`ctest -R memory` 17/17 PASS；严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors` C++14 对拍 `run_cxx14.sh` g++/clang++ 均 22/22 PASS；C++98 单元 g++/clang++ 均 87/87 PASS；`test_purity.py --module memory --gate` FAIL 0。
- **残余/B 边界**：memory 不含虚函数/多态层次，无 override/final 兼容性风险；`allocator_traits` / `pointer_traits` 的 C++98 载体与 B 类边界（#17/#24/#26/#28/#30/#36/#37）不变；`detail/container/allocator.hpp` 的 `__alloc_rebind` 对 final 分配器只做类型组合（1~8 参数 Note A 兜底）；0 共享文件改动；无契约文字残留。

## 13. 1.1.8 标准属性 / 对齐 / TLS 复核（task-197）

> 输入：`接口属性审查范围.md` §5、`docs/1.1.8计划书.md`、`docs/铁面测试规范.md`、`tests/cxx14/README.md`；详细审计、探针、P0/P1/P2 判定与证据见 `docs/验证/1.1.8/memory.md`。

- **库头 0 改动**：`include/cxx14/memory/**`、`include/cxx14/detail/memory/**` 的 C++14 属性/对齐/TLS 面复核通过（#4/#5/#10 的 over-aligned 分支、#26/#27/#30 的 `noexcept`、#45 的 `get_pointer_safety()` `noexcept` 与 4 个 GC 钩子非 `noexcept` 均与 GCC 6.4 `<memory>`/`bits/align.h` 一致），未改任何库源码；`git diff --stat -- include/cxx14/memory include/cxx14/detail/memory` 为空。
- **标准属性（P0=0；B 类登记「零消费点」）**：memory 公开面/实现层 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`/`CXX14_NORETURN`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF` 均 0 命中（`detail/container/allocator.hpp` 的 `CXX14_ALIGNOF` 属 container 写域）；C++14 档 `CXX14_NORETURN`→`[[noreturn]]` 的唯一消费点在 `detail/error/throw_helpers.hpp:69` 的 `__throw_bad_alloc`（memory 经 `allocator.hpp` 的 over-aligned 上界/alloc 失败路径间接调用；异常开启抛 `bad_alloc`、`-fno-exceptions` 时 `abort`，探针见报告 §2）。不伪造公开属性消费点；`-Werror` 下 `PublicSurfaceIsUsableWithoutAttributeConsumption` 作属性哨兵。
- **对齐（P0=0；B 边界维持 + 跨模块登记）**：C++14 档 `CXX14_ALIGNOF` 展开为标准 `alignof`，over-aligned 分支（`alignof(T) > alignof(long double)`，`__aligned_alloc` 手工对齐 + `max_size()` 扣减头部）按标准拼写生效；`alignas(32/64/128/256/512)` 经 `allocator`/`new_allocator`/`allocator_traits` 分配均满足 `alignof(T)`，`allocate(max_size())` 抛 `bad_alloc`；`align()` 对 512/1024/2048/4096 宽对齐与 `alignas(4096)` 缓冲实测通过（#30 非 2 幂/0 仍为文档化 B 边界）。`make_unique<alignas(64)>` 不保证对齐、`allocate_shared<alignas(512)>` 在 `aligned_storage` 256 桶外硬错属 **B 边界/跨模块**（owner=smart_ptr/type_traits，已登记报告 §8，不记为 memory P0）。
- **TLS（P0=0；B 类登记「无公开 TLS API、无内部载体」）**：memory 公开面无 `thread_local` 接口（标准 [util.dynamic.safety]/[allocator] 不要求），实现层无内部 TLS 状态；不新增公开 TLS API。C++14 用户可用标准 `thread_local cxx14::pointer_safety` / `thread_local cxx14::allocator<int>` 自建每线程实例，主/子线程隔离与独立分配由 `MemoryCxx14Tls.ThreadLocalStorageCarriesIndependentMemoryObjects` 锁定；C++98 无 `thread_local`（B 类）。全仓 `thread_local` 仅 `concurrency/thread.hpp:72` 注释与并发/平台实现，不涉及 memory。
- **1.1.6 宿主差异与 GCC 6 口径保持**：`pointer_safety` 仍按 GCC 6.4 `memory:120-147` 取值 0/1/2、constexpr 载体、`get_pointer_safety()` `noexcept`；4 个 GC 钩子按 GCC 6.4 非 `noexcept`（1.1.6 的 `is_trivial`/`is_pod`/`is_trivially_default_constructible` B 边界与宿主 `std::pointer_safety` 可选设施口径不变；不依赖不比对）。
- **新增正向测试**：`tests/cxx14/memory/memory_cxx14_align_noreturn_test.cpp`（556 行 / 6 TEST / 3 test cases：`MemoryCxx14Align` 4 + `MemoryCxx14Tls` 1 + `MemoryCxx14Attr` 1 / 19 条 `CONTRACT:` 标记：#4/#5/#10/#26/#27/#30/#31/#32/#34/#38/#39/#41/#45；头注释与行号见报告 §4）；g++ 15.2.0 / clang++ 22.1.2 严格档各 6/6 PASS。
- **新增负向（4）**：`neg_memory_gc_hook_not_noexcept.cpp`、`neg_memory_get_pointer_safety_noexcept_revoked.cpp`、`neg_memory_alignas_non_power_of_two.cpp`、`neg_memory_allocate_shared_align_over_256_bucket.cpp`（均 `NEG-STD: c++14`）；负向 16→20，两编译器 20/20 PASS；诊断与 `NEG-EXPECT`/`NEG-LINE` 对应见报告 §3。
- **验证口径**：`tests/unit/memory/` 87 TEST（未改既有）；`tests/cxx14/memory/` 6 TU / 28 TEST（5→6 TU、22→28 TEST）；负向 20 条；独立 Ninja 构建 + `ctest -R memory` 18/18 PASS；严格档 C++14 对拍 6 TU × 2 编译器全 PASS；`test_purity.py --module memory --gate` 16/16 PASS；`check_contract_refs.py --module memory` 5/5 PASS（标记 180 个 / 16 文件）；`check_test_includes.py` PASS；`git diff --check` rc=0。
- **B/C 登记**：B 类新增/复核 3 项（B-1.1.8-1 标准属性零消费点、B-1.1.8-2 TLS 无公开 API/无内部载体、B-1.1.8-3 `aligned_storage` >256 桶组合边界跨模块）；C 类 1 项（`allocator_traits::rebind_alloc` 沿用）；D 类 1 项沿用；契约行数仍 45（A 33 / B 10 / C 1 / D 1），未新增公开名字。
- **未改**：`include/cxx14/**`、共享平台头 `include/cxx14/detail/platform/**`（只读引用）、`tests/CMakeLists.txt`（GLOB 自动注册）、`tools/**`、其它模块文件、既有测试与负向 16 条。

## 14. 1.1.9 声明与链接复核（task-231）

> 输入：`接口属性审查范围.md` §6、`docs/1.1.9计划书.md`、`docs/铁面测试规范.md`、`tests/cxx14/README.md`；详细审计、P0/P1/P2 判定与证据见 `docs/验证/1.1.9/memory.md`。

- **P0 修复（2 项，`include/cxx14/detail/container/allocator.hpp`）**：
  - **P0-1（C++14 分配器成员面）**：GCC 6.4 `ext/new_allocator.h` 的 C++11+ 分支与宿主 `std::allocator` 在 C++14 下提供变参 `construct(_Up*, _Args&&...)`（完美转发、0..N 元）与模板 `destroy(_Up*)`（派生类实参调派生析构）；修前本库 `new_allocator`/`allocator<T>` 仅 1 元 `construct` 与非模板 `destroy`（`allocator_traits<allocator<Base>>::destroy(a, Derived*)` 实测只调基类析构）、move-only 右值硬错。修后 C++14 档（`CXX14_TT_CXX11`）按 GCC 6.4 同步，C++98 档保留原 1 元分支（B 边界）。
  - **P0-2（`allocator_traits::construct` 值类别转发）**：修前 C++14 档 `__alloc_construct_ops` 只有 C++98 风格 `const _A1&...`/`_A1&...` 0~8 元固定重载，右值实参一律绑定 `const&` → move-only 右值硬错、右值对象退化为拷贝（实测 copies=1/moves=0）、自定义变参转发分配器被按 `const&` 调用（尾随实参错位）。修后 C++14 档为单一变参模板 `construct(_Alloc&, _Up*, _Args&&...)`：探测分配器变参成员 `construct`（`__alloc_has_construct_fwd`，`decltype` 尾置返回表达式 SFINAE——旧 `sizeof` 形式探测在 Clang 下对非末尾函数形参包恒 false，已修），有则按值类别转发成员钩子、缺失回退 placement new；`tag<T>` 实参仍走 0~8 元分派保持移动载体语义；`destroy` 按成员钩子/直接析构转发。
- **声明/链接/ODR 审计（P1=0、P2=4）**：memory 公开面与实现层无 `extern "C"`、`extern template`、显式实例化、匿名命名空间、隐藏友元、函数内 `static`；`allocator_arg` 为命名空间级 `static constexpr` 对象（内部链接、每 TU 一份；GCC 6.4 `std::allocator_arg` 同为内部链接），与标准/宿主语义一致而非 ODR 缺陷；`allocator_traits::rebind_traits` 等静态成员均有类外定义或头内定义；默认实参 2 处（`allocator::allocate(n, const void* = 0)`、`pointer_safety(_enum = relaxed)`）与 GCC 6.4 一致；`pointer_traits` 主模板与 GCC 6.4 的 `static_assert`/`__get_first_arg` 差异维持既有 K3（B/C 边界，不新增）；`detail/memory/allocator_traits.hpp` 与 `__alloc_construct_ops` 头注释随 P0-2 更新（仅注释）。
- **新增正向测试**：`tests/cxx14/memory/memory_cxx14_allocator_construct_test.cpp`（399 行 / 7 TEST，契约 #6/#10/#21/#47）；`tests/cxx14/memory/memory_cxx14_odr_link_test.cpp`（247 行 / 5 TEST，契约 #46/#21/#39/#40）+ 辅助 TU `tests/cxx14/memory/memory_cxx14_odr_link_test_tu2.cpp`（232 行，2-TU 自动链接）；`tests/cxx14/memory/` 6→8 主 TU + 1 辅助 TU / 28→40 TEST。
- **新增负向（2）**：`neg_cxx14_allocator_void_no_construct_member.cpp`、`neg_cxx14_allocator_traits_construct_move_only_lvalue.cpp`（均 `NEG-STD: c++14`）；负向 20→22，两编译器 22/22 PASS。
- **验证口径**：严格档 C++14 对拍 8 主 TU × g++ 15.2.0 / clang++ 22.1.2 全 PASS（40/40 TEST，含 2-TU 链接）；CMake/Ninja 独立构建 20 目标 + `ctest -R memory` 20/20 PASS；`test_purity.py --module memory --gate` 16/16 PASS；`check_contract_refs.py --module memory` 5/5 PASS（A/B 契约行 45 条；标记 197 个 / 18 文件）；`check_test_includes.py` PASS（1517 条）；许可头 bad=0；层守卫/平台守卫 PASS；负向 22/22；`git diff --check` rc=0。
- **B/C 登记**：B 新增 #47（`allocator<void>` 不提供 GCC 扩展 `construct`/`destroy`，标准最小面 + 负向双锁）；C 沿用 #18；D 沿用 #43；契约行数 45→47（A 34 / B 11 / C 1 / D 1）。
- **未改**：`include/cxx14/memory/**`、`include/cxx14/detail/memory/**`（仅 `allocator_traits.hpp` 注释）、共享平台头 `include/cxx14/detail/platform/**`、`tests/CMakeLists.txt`（GLOB 自动注册）、`tools/**`、其它模块文件、既有测试与负向 20 条。

## 15. 1.1.10 标准属性复核（task-251）

> 输入：`接口属性审查范围.md` §7（1.1.10）、`docs/1.1.10计划书.md`、`docs/铁面测试规范.md`、`tests/cxx14/README.md`；详细审计、探针、P0/P1/P2 判定与证据见 `docs/验证/1.1.10/memory.md`。

- **P0-1 修复（1 项，`include/cxx14/detail/memory/uses_allocator.hpp`）**：C++11+ 档（`CXX14_TT_CXX11`）`allocator_arg_t` 默认构造由 `explicit CXX14_DETAIL_CONSTEXPR allocator_arg_t() CXX14_DETAIL_NOEXCEPT { }` 改为 `explicit allocator_arg_t() = default;`（GCC 6.4 `bits/uses_allocator.h:46` 原文行；C++98 档保留原用户构造，B 边界不变）。修前 `is_trivial`/`is_trivially_default_constructible`/`is_pod` 为 0 而 `std::allocator_arg_t` 为 1（GCC 6.4/宿主 std 一致）；修后与 std 逐项一致（`T=tdc=tc=tm=ta=td=pod=sl=lit=emp=ndc=1`, `sizeof=alignof=1`），显式默认构造仍阻断 `allocator_arg_t x = {};`（C++14 标准禁止复制列表初始化），`allocator_arg` 仍为 `const constexpr` 对象（literal，可作 constexpr 实参）。
- **P1/B 登记**：`allocator_arg_t` 的 trivial/POD 在 C++98 档不可等价（无 `= default`；原用户构造保留 → trivial/tdc/POD=0），沿用 1.1.3 B 载体，仅 C++11+ 档修复；`rebind_traits` 类型身份（嵌套类继承 vs GCC 6.4 C++14 alias template）沿用 #17 的 C++98 载体口径，新增 #49（B）登记「成员集合/继承关系等价，`is_same` 不等价」；`pointer_safety`（#45）、`allocator_arg` 每 TU 内部链接（#46）、`allocator<void>` 最小面（#47）维持 1.1.8/1.1.9 结论，不扩面。
- **P2 同步**：新增正向 `tests/cxx14/memory/memory_cxx14_type_attrs_test.cpp`（4 TEST：T1 `allocator_arg_t` P0-1 属性矩阵/显式阻断/constexpr、T2 allocator/new_allocator/traits/pointer_safety 属性、T3 常量对象/静态成员/GC 钩子 noexcept/constexpr 面、T4 pointer_traits 主模板与偏特化/uses_allocator/Note A rebind_traits/final 分配器组合）；新增 3 条 C++14 负向（`neg_memory_allocator_arg_t_not_trivial.cpp`、`..._not_trivially_default_constructible.cpp`、`..._not_pod.cpp`）；契约 §0/§1/#39/#7/§15 同步；报告 `docs/验证/1.1.10/memory.md`。
- **声明/链接/ODR 与纯度**：`uses_allocator.hpp` 仅改默认构造说明与 `= default`（`#if CXX14_TT_CXX11` 内，C++98 分支不动）；无新公开名字、无宏、无平台头改动、无内部名泄漏到测试、无 `extern`/`thread_local`/隐藏友元/默认实参变化；`allocator_arg` 仍为 `static constexpr` 内部链接（与 GCC 6.4 同）。
- **验证口径**：严格档 C++14 新测试 g++ 15.2.0 / clang++ 22.1.2 均 4/4 PASS；`tests/cxx14/memory/` 9 主 TU 全量两编译器 PASS（44 TEST）；unit 87 TEST（C++98）未改；负向 25/25 两编译器 PASS；`test_purity.py --module memory --gate` PASS；`check_contract_refs.py --module memory` PASS；独立构建 `ctest -R memory` 见报告 §7；红绿证据见报告 §3（修前 `memory_cxx14_type_attrs_test.cpp` 6 条 static_assert 失败 → 修后 4/4 PASS）。
- **未改**：`include/cxx14/memory/**`、共享平台头 `include/cxx14/detail/platform/**`、`tests/CMakeLists.txt`、`tools/**`、`detail/container/allocator.hpp`、其它模块文件、既有测试与负向 22 条。

## 16. 1.1.11 负向测试修订（task-273，lead）

> 输入：`docs/1.1.11计划书.md` §2/§3、`接口属性审查范围.md` §8、1.1.10 基线 25 条负向。详细分类/依据/验证见 `docs/验证/1.1.11/memory.md`。

- **结论**：25 条 → **24 条**；分类 **N1 22 / N2 2 / N3 1（删除）**；N3 清零。库源码、正测、CMake `include/**` 0 改动。
- **N3 删除 1 条**：`neg_memory_gc_hook_not_noexcept.cpp`。原反命题 `static_assert(noexcept(cxx14::declare_reachable(...)))` 必失败，锁 GCC 6.4 `memory:147` 对 GC 钩子的“非 noexcept”实现定义异常规范；C++14 标准未强制，按 N3 删除。删除后 `declare_reachable`/`undeclare_reachable` 的公开签名仍由正测 §13 覆盖。
- **N1 22 条**：保留并补 C++14 依据/`std::` 对拍，含 C++17/C++20 新增名（`align_val_t`、`destroy_at`、`launder`、`to_address`、`uninitialized_*`、`allocate_bytes` 等）、`allocator<void>` 最小面、move-only 左值 `construct`、`alignas` 非 2 的幂、`allocator_arg_t` 三项属性、非多态/final 派生/override 无虚函数/get_pointer_safety noexcept、pointer_traits rebind 与 Note A 等。
- **N2 2 条**：`neg_allocator_traits_rebind_alloc_not_provided.cpp`（C++14 alias template；C++98 用 `rebind_traits<U>`/`cxx14::__alloc_rebind` 替代）、`neg_memory_allocate_shared_align_over_256_bucket.cpp`（C++14 合法 over-aligned；本库 1..256 对齐桶 B-11/#47 边界）。
- **验证**：`run_negative_tests.py --module memory --cxx g++` **24/24 PASS**、clang++ **24/24 PASS**；`check_contract_refs.py --module memory` 5/5 PASS；`test_purity.py --module memory --gate` 16/16 PASS；`ctest -R memory` **21/21 PASS**；`git diff --check` rc=0。
- **未执行**：独立三机（按发布口径统一跑）；1.1.0–1.1.10 历史轮次复跑；库源码/正测/CMake 未改，故不适用。
