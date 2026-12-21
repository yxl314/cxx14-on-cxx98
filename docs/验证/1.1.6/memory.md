# memory 模块 1.1.6 审查报告（constexpr / auto / 返回类型）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | **1.1.6** / `constexpr`、`auto` / 返回类型 |
| 模块 | `memory`：公开头 `include/cxx14/memory/{memory,allocator}.hpp`（96+87 行）；`include/cxx14/detail/memory/{align,allocator_traits,pointer_safety,pointer_traits,traits_probe,uses_allocator}.hpp`（84+372+116+146+131+169 行）；`include/cxx14/detail/container/allocator.hpp`（1,628 行，写域内共享支撑头）。写域内改动：`include/cxx14/detail/memory/uses_allocator.hpp`（+7/−4）、`include/cxx14/detail/memory/pointer_safety.hpp`（+15/−2）、`tests/cxx14/memory/memory_cxx14_constexpr_auto_test.cpp`（新增 348 行）、`docs/test-contract/memory.md`（P2，+13/−2 及 §11）、本报告 |
| 任务 | `task-116`（owner `worker-8`，1.1.6 审查线程池） |
| 分支 / 基线 | `ver116/integration` @ `2874aec40b58312245180798fcce5c66e794d1f5`（只读；未 commit / 未切分支 / 未改版本与根文档） |
| 参考 | C++14 N4140 `[allocator.tag]` 20.6.7.2、`[allocator.uses.trait]` 20.6.7.1、`[util.dynamic.safety]` 20.6.4、`[allocator.requirements]` 17.6.3.5、`[allocator.traits]` 20.6.8、`[pointer.traits]` 20.6.3、`[ptr.align]` 20.6.6、`[specialized.addressof]` 20.6.5、`[expr.const]`；GCC 6.4 `third_party/gcc-6.4/include/c++/6/`：`bits/uses_allocator.h:45-48`（`allocator_arg_t` 显式默认构造 + `constexpr allocator_arg_t allocator_arg`）、`bits/alloc_traits.h`、`bits/ptr_traits.h`、`bits/allocator.h`、`ext/new_allocator.h`、`bits/stl_construct.h`、`bits/stl_uninitialized.h`、`bits/allocated_ptr.h`、`memory:120-147`（`pointer_safety` 族；实体 `:131` 枚举、`:146-147` `get_pointer_safety`）、`bits/move.h:135-136`（`addressof` 非 constexpr）；GCC 6.4 参考源码为**唯一统一基准**；宿主 libstdc++ 15（`/usr/include/c++/15`）与 libc++ 仅作标准强制可观察语义补充对照/边界观察（不把宿主实现定义值当基准）；编译器 `g++ 15.2.0`、`clang++ 22.1.2`（Ubuntu 26.04.1 LTS x86_64） |
| 结论 | **P0 = 2 项（已修，均属 C++14 标准可 constexpr 却被静默去掉）**：① `cxx14::allocator_arg_t` 显式默认构造与 `cxx14::allocator_arg` 常量对象；② `cxx14::pointer_safety` 构造与 `operator _enum()`（含默认构造/值初始化/枚举构造/`static_cast<int>`/`==`/`!=` 常量求值链）。修法均为补 `CXX14_DETAIL_CONSTEXPR`（C++98/11 宏空，行为不变），修复后两类型 `is_literal_type` 由 0→1（`allocator_arg_t` 的字面性属标准强制可观察语义，与 `std::allocator_arg_t` 补充对照；`pointer_safety` 锁 GCC 6.4 `memory:120-147` 参考值 relaxed/preferred/strict=0/1/2 与本库 literal/trivially_copyable/standard_layout/取值——`std::pointer_safety` 是 C++14 `[util.dynamic.safety]` 可选设施，宿主 libc++ 未提供，测试不依赖不比对；实现定义项以 GCC 6.4 为唯一基准，不把宿主 std 当基准）。**B 类（登记，不标）**：`allocator_arg_t`/`pointer_safety` 的 `is_trivial`/`is_pod`/`is_trivially_default_constructible` 仍为 0（C++98 用户声明构造载体；C++14 常量表达式不要求 trivial）；`allocator`/`new_allocator`/`allocator_traits`/`pointer_traits`/`align`/`get_pointer_safety` 族在 C++14 标准无 constexpr 要求（GCC 6.4 同）；`addressof`/`destroy`/`uninitialized_*` 实体在 `detail/container/memory.hpp`（container 写域；`addressof` 的 constexpr 面 C++17 才要求）；`default_delete`/`make_unique` owner=smart_ptr。**auto / 尾置返回**：公开 API **0 处** `auto`/`decltype(auto)`/尾置返回；全模块 `auto` 仅 12 处私有 SFINAE 探针（`detail/container/allocator.hpp` 10 处 + `detail/memory/allocator_traits.hpp` 2 处，均在 `#if CXX14_COMPILER_MSVC` 内，worker-7 交办审计，结论见 §3.3/§7：内部实现细节、不改、不构成公开 API 差异，1.1.5 五机报告 MSVC 19.52.37032 x64/x86 已全量编译通过 805 目标/382 测试，属历史数据引用、非本轮新实测）。**返回类型**：逐项审计与 GCC 6.4/C++14 对齐，本轮零改动。**测试侧零平台/编译器/配置宏、零分档、零 `#if`、零跳过/放宽、零 `cxx14::detail::` 引用。** |
| 测试 | 新增 `tests/cxx14/memory/memory_cxx14_constexpr_auto_test.cpp`（348 行 / 3 TEST / 38 条可执行 `static_assert` 语句（源文件 39 处含 `:224` 注释）/ 20 `EXPECT_EQ` + 18 `EXPECT_TRUE` + 3 `EXPECT_NE` + 1 `EXPECT_GT`（合计 42）/ 6 个契约标记 `memory:11/19/26/30/39/45`）；`tests/cxx14/memory` 合计 4 TU / 17 TEST / 1,027 行；`tests/unit/memory` 12 TEST TU + 1 辅助 TU / 87 TEST / 3,781 行；`tests/negative/memory` 13 项；memory 契约标记 153 个（14 个文件） |
| 验证 | `g++ 15.2.0` / `clang++ 22.1.2`：新 TU 3/3 PASS（两编译器严格档 0 告警）；`tests/cxx14/memory` 17/17 PASS（两编译器）；`tests/unit/memory` 87/87 PASS（两编译器 `-std=c++98` 严格档）；负向 13/13 PASS（两编译器）；C++98/C++11 头文件冒烟 4/4 PASS；红探针（基线头副本）g++ 4+5 errors / clang++ 4+3 errors → 修后探针 4/4 GREEN；`test_purity`/`check_contract_refs`/`check_test_includes`/`check_license_headers`/`platform_guard`/`layer_guard` 全 PASS（§6） |

> 说明：本机 Ubuntu 26.04.1 LTS x86_64（g++ 15.2.0 / clang++ 22.1.2）；GCC 6.4 源码（`third_party/gcc-6.4/`）为唯一统一基准，仅作仓库内源码对照、未在宿主机编译运行；宿主 `::std` 仅用于标准强制且各实现必须一致的可观察语义补充对照，实现定义项（如 `pointer_safety` 取值、可选 std 设施）锁 GCC 6.4、不把宿主 std 当基准；MSVC 未在本机实测，引用的是仓库内 1.1.5 五机报告历史数据（`docs/验证/1.1.5-five-machine.md`），不宣称新增 MSVC 实测；本报告结论只基于本轮真实执行的命令与输出；三机待重跑/待验证。

## 1. 审计口径与范围

- **审计对象（写域内全部头文件与测试面）**：
  - `include/cxx14/memory/memory.hpp`（聚合头，using 转发与 `cxx14::memory::` 别名）；
  - `include/cxx14/memory/allocator.hpp`（`allocator`/`new_allocator`/`allocator_traits`/`uses_allocator`/`allocator_arg_t`/`allocator_arg` 公开转发）；
  - `include/cxx14/detail/memory/align.hpp`：`cxx14::align`（`:55`，返回 `void*`，`CXX14_DETAIL_NOEXCEPT`）；
  - `include/cxx14/detail/memory/allocator_traits.hpp`：`cxx14::allocator_traits`（`:247`；静态成员 `allocate` `:273`/`:280`→`pointer`、`deallocate` `:289`→`void`、`max_size` `:301`→`size_type`+noexcept、`select_on_container_copy_construction` `:308`→`_Alloc`；`construct`/`destroy` 0~8 元由共享基类 `detail::container::__alloc_construct_ops` 提供）、`rebind_alloc`/`rebind_traits`、`__alloc_rebind`/`__alloc_traits`/`__alloc_rebind_traits` 扩展名；
  - `include/cxx14/detail/memory/pointer_traits.hpp`：`cxx14::pointer_traits` 主模板（`:96`，`pointer_to` `:106`→`pointer`）与 `pointer_traits<T*>` 特化（`:113`，`pointer_to` `:127`→`_Tp*`+noexcept）、`__ptr_rebind`；
  - `include/cxx14/detail/memory/uses_allocator.hpp`：`allocator_arg_t`（`:91`，构造 `:100`）、`allocator_arg`（`:105`）、`uses_allocator`（`:109`）、内部 `__uses_alloc*`/`__use_alloc`；
  - `include/cxx14/detail/memory/pointer_safety.hpp`：`pointer_safety`（`:42`，构造 `:57`、`operator _enum()` `:66`，实体在 `cxx14::detail::memory` 并由 `memory.hpp` using 提升）、`get_pointer_safety()`（`:107`）、`declare_reachable`（`:79`）、`undeclare_reachable`（`:86`→`_Tp*`）、`declare_no_pointers`（`:93`）、`undeclare_no_pointers`（`:99`）；
  - `include/cxx14/detail/memory/traits_probe.hpp`：内部成员存在性探测原语（`char`/`char(&)[2]` + `sizeof==1`，无 constexpr/auto）；
  - `include/cxx14/detail/container/allocator.hpp`：`new_allocator`/`allocator`/`__allocator_base`/`__alloc_rebind*`/`__alloc_construct_ops`/`__alloc_destroy_ops`/`__alloc_swap`/`__alloc_neq` 等（写域内共享支撑头）；
  - 测试：`tests/cxx14/memory/`（C++14 标准模式 4 TU）、`tests/unit/memory/`（C++98 载体 13 TU）、`tests/negative/memory/`（13 项）。
- **判定口径（1.1.6 brief）**：
  - **P0**：公开 API 在 C++14 标准中可/应 `constexpr` 且当前实现能常量求值，却被静默去掉；返回类型可观察错误；C++14 模式编译/常量求值失败；C++98 模式回归。
  - **P1/B**：C++98 载体无法表达；必须写清标准要求、本库边界、替代写法、证据；不得把 B 写成 A，也不得强行标注不可常量求值的入口。
  - **P2**：测试补齐、注释/契约/文档同步、跨模块对齐。
- **标准事实（C++14 / GCC 6.4，逐文件源码对照）**：
  - `[allocator.tag]`：`struct allocator_arg_t { explicit allocator_arg_t() = default; };` 与 `constexpr allocator_arg_t allocator_arg = allocator_arg_t();`（GCC 6.4 `bits/uses_allocator.h:45-48`）；C++14 下该类型为 literal type，`allocator_arg` 为常量表达式。
  - `[util.dynamic.safety]`：`enum class pointer_safety { relaxed, preferred, strict };` 为字面类型（scoped enum 无用户构造），`static_cast<int>(pointer_safety::strict)`、`p == pointer_safety::relaxed` 均为常量表达式（GCC 6.4 `memory:120-147` 仅枚举与空函数，无 constexpr 标注需求，但字面性来自枚举）。
  - `allocator`/`new_allocator`/`allocator_traits`/`pointer_traits`/`align`/`get_pointer_safety` 族：GCC 6.4 全量 grep 无 `constexpr`（除 `uses_allocator.h:48`）；宿主 libstdc++ 15 的 `allocator` 成员/`allocator_traits` 以 `_GLIBCXX20_CONSTEXPR` 仅在 C++20+ 展开；C++14 标准不要求这些函数 constexpr → 非 P0。
  - `addressof`：C++14 非 constexpr（C++17 起才 constexpr）；GCC 6.4 `bits/move.h:135-136` 为 `reinterpret_cast` 链、无 constexpr；实体在 `detail/container/memory.hpp`（container 写域）。
  - `uses_allocator_construction_args`（C++20）、`allocator_traits::allocate_bytes`（C++23）、`to_address`（C++20）、`destroy_at`/`uninitialized_move`/`uninitialized_default_construct`/`launder`/`align_val_t`（C++17）本库显式不提供（契约 #43 D 类，13 条负向锁定）。
- **属性基线结论**：全模块 C++14 标准下"应 constexpr 且能常量求值"的公开入口只有上述 2 个载体类型（4 个声明：`allocator_arg_t()`、`allocator_arg`、`pointer_safety(_enum)`、`operator _enum()`）；其余公开函数在 C++14 标准无 constexpr 要求，保持原样；无公开 `auto`/尾置返回/返回类型缺陷。

## 2. P0 修复

### P0-1 `allocator_arg_t` / `allocator_arg`（`uses_allocator.hpp`）

- **现象（修复前）**：`std::is_literal_type<cxx14::allocator_arg_t>::value == 0`，而 `std::is_literal_type<std::allocator_arg_t>::value == 1`；`constexpr cxx14::allocator_arg_t x = cxx14::allocator_arg;`、`constexpr cxx14::allocator_arg_t d{};` 均编译失败。
- **根因**：`allocator_arg_t` 为 C++98 可解析使用显式用户构造（`:100` `explicit allocator_arg_t() CXX14_DETAIL_NOEXCEPT { }`），1.1.3 只补了 `CXX14_DETAIL_NOEXCEPT`，未按 1.1.6 口径加 `CXX14_DETAIL_CONSTEXPR`；`allocator_arg` 为 `static const allocator_arg_t`（`:105`），非 `constexpr`。
- **修法**：
  - `:100` → `explicit CXX14_DETAIL_CONSTEXPR allocator_arg_t() CXX14_DETAIL_NOEXCEPT { }`；
  - `:105` → `static CXX14_DETAIL_CONSTEXPR allocator_arg_t allocator_arg = allocator_arg_t();`；
  - 注释同步说明 C++14 literal/常量求值对齐、C++98 宏空保持 `static const`。
- **修复前后可观察差异**：`is_literal_type` 0→1（GCC 6.4 基准；`std::allocator_arg_t` 为字面类型属标准强制可观察语义，宿主 std 补充对照同为 1）；`constexpr allocator_arg_t` 变量/默认构造/`constexpr` 函数返回可用；`decltype(allocator_arg)` 为 `const allocator_arg_t`（constexpr 隐含 const，标准强制形态）；`is_nothrow_default_constructible` 保持 true；`explicit` 阻断 `= {}` 与 `int` 转换保持；`is_trivial`/`is_trivially_default_constructible` 仍 0（B-1，见 §3）。
- **红→绿证据**（`/tmp/cxx14-116-probes/memory/constexpr_probe.cpp`，基线头副本 `/tmp/cxx14-116-probes/memory/red-include`）：
  - 修复前 g++：4 errors（`static assertion failed: cxx14::allocator_arg_t must be a literal type in C++14`、`cxx14/std literal_type parity`、`the type 'const cxx14::detail::memory::allocator_arg_t' of 'constexpr' variable 'cxx_arg' is not literal`、`'cxx_default' is not literal`）；clang++ 同为 4 errors；
  - 修复后 g++/clang++：`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -fsyntax-only` 均 exit 0（GREEN）。
- **代表项**：新 TU `MemoryConstexprAuto.AllocatorArgIsLiteralAndConstexpr`（`CONTRACT: memory:39`）：`is_literal_type` 对拍、`allocator_arg` const 类型、`make_allocator_arg()` 返回类型、noexcept 默认/拷贝构造、`!is_convertible<int, allocator_arg_t>`、运行期值/大小检查。
- **链接语义**：C++14 下命名空间作用域 `static constexpr` 对象为每 TU 内部链接副本；GCC 6.4 的 `constexpr allocator_arg_t allocator_arg` 在 C++14 亦为 const 对象（内部链接），故 `&cxx14::allocator_arg` 跨 TU 地址不保证唯一与 GCC 6.4/C++14 一致；C++17 `inline constexpr` 语义不在本库 C++14 标准模式承诺内。测试不比较跨对象地址。

### P0-2 `pointer_safety` 构造与 `operator _enum()`（`pointer_safety.hpp`）

- **现象（修复前）**：`std::is_literal_type<cxx14::pointer_safety>::value == 0`（GCC 6.4 参考 `memory:120-147` 为 scoped enum，天然字面类型；宿主 `std::pointer_safety` 为可选设施，不依赖）；`constexpr cxx14::pointer_safety p = cxx14::pointer_safety::relaxed;`、`static_cast<int>(cxx14::pointer_safety::strict)` 作常量表达式、`constexpr bool b = (p == pointer_safety::relaxed);` 均失败。
- **根因**：`pointer_safety` 是 C++98 的 struct 载体（`struct pointer_safety { enum _enum { relaxed, preferred, strict }; }`），1.1.3/1.1.5 补了 noexcept 与访问控制，但默认构造（`:57`）与转换运算符（`:66`）未标 constexpr，C++14 下无法常量初始化/转换/比较。
- **修法**：
  - `:57` → `CXX14_DETAIL_CONSTEXPR pointer_safety(_enum __e = relaxed) CXX14_DETAIL_NOEXCEPT : _M_e(__e) { }`；
  - `:66` → `CXX14_DETAIL_CONSTEXPR operator _enum() const CXX14_DETAIL_NOEXCEPT { return _M_e; }`；
  - 注释同步说明常量求值链（构造与转换需同时 constexpr，否则 `==` 仍报 call to non-constexpr）。
  - **实现教训**：首版误写 `pointer_safety(...) CXX14_DETAIL_CONSTEXPR CXX14_DETAIL_NOEXCEPT`（constexpr 放在声明符后），g++/clang++ 均报 `expected ';' at end of member declaration`；`constexpr` 是 decl-specifier，必须写在构造/转换运算符名字之前。
- **修复前后可观察差异**：`is_literal_type` 0→1（本库 literal 锁定；取值链锁 GCC 6.4 `memory:120-147` relaxed/preferred/strict=0/1/2；不依赖宿主可选 `std::pointer_safety`）；`constexpr pointer_safety`、`constexpr int`、常量表达式 `==`/`!=`/`static_cast<int>`/默认构造（=relaxed）/值初始化/枚举构造全部可用；`is_trivially_copyable` 保持 1（本库性质，测试锁定）；`is_trivial`/`is_pod`/`is_trivially_default_constructible` 仍 0（B-2，见 §3）；`noexcept` 构造/转换/比较保持（测试锁本库 noexcept）。
- **红→绿证据**（`/tmp/cxx14-116-probes/memory/ps_probe.cpp`）：
  - 修复前 g++：5 errors（`must be literal in C++14`、`literal parity`、`'cxx_ps' is not literal`、`call to non-'constexpr' function 'pointer_safety::operator _enum() const'`、`non-constant condition for static assertion`）；clang++：3 errors（literal 断言 ×2 + `constexpr variable cannot have non-literal type`）；
  - 修复后 g++/clang++ 严格档均 exit 0（GREEN）。
- **代表项**：新 TU `MemoryConstexprAuto.PointerSafetyLiteralAndConstexpr`（`CONTRACT: memory:45`）：literal 断言（本库）、`constexpr` 默认/值初始化/枚举构造、`static_cast<int>` 0/1/2、`==`/`!=` 常量真值、noexcept 构造/转换/比较、`!is_trivially_default_constructible` 与 `is_trivially_copyable` 边界、运行期值/比较断言。
- **C++98/C++11 回归**：`CXX14_DETAIL_CONSTEXPR` 在 C++98/C++11 档展开为空（`constexpr_spec.hpp`），头文件 `cxx98_smoke.cpp` 在 `-std=c++98` 与 `-std=c++11` 两编译器均 OK；C++98 单元测试 87/87 PASS（§5）。

## 3. P1/B 登记与专项审计

### 3.1 B 类登记表（不升级、不强行标注）

| 编号 | 形态 | 标准要求 | 本库处置 | 替代写法 | 证据 |
|---|---|---|---|---|---|
| **B-1** | `allocator_arg_t` 的 `is_trivial`/`is_trivially_default_constructible`/`is_pod` 为 0（std 为 1） | C++14 `[allocator.tag]` 仅要求 `explicit allocator_arg_t() = default;` 与 constexpr 对象；常量表达式不要求 trivial | 保留 C++98 用户声明构造（`= default` 非 C++98 语法）；1.1.3 已登记，1.1.6 复核维持 B；literal/constexpr 面已升级为 A | 不依赖 trivial/POD 判定的常量表达式与 `allocator_arg_t{}` 显式构造写法均可用；需要 trivial 判定的代码用 `std::allocator_arg_t` | `tests/cxx14/memory/memory_cxx14_special_members_test.cpp`（1.1.3 既有）；新 TU literal/constexpr 断言 |
| **B-2** | `pointer_safety` 的 `is_trivial`/`is_pod`/`is_trivially_default_constructible` 为 0（GCC 6.4 参考 scoped enum 为 1）；可默认构造（=relaxed）、可隐式转 `_enum`、C++98 档不声明 noexcept | C++14 `[util.dynamic.safety]` 为 scoped enum；C++98 无 scoped enum/noexcept 语法 | C++98 载体边界，1.1.3/1.1.5 已登记；1.1.6 补 literal/constexpr（A 面），trivial/POD 维持 B；C++14 档 `is_trivially_copyable`/`is_standard_layout` 由测试锁为本库性质（不依赖宿主可选 std 设施） | 常量求值/比较/`static_cast<int>`/`switch` 等 C++14 写法均可用；若需标准可选设施 `std::pointer_safety` 的严格 scoped enum 特征，可在提供该设施的 std 实现（如 libstdc++）上使用（libc++ 未提供，不依赖） | 新 TU `PointerSafetyLiteralAndConstexpr`；`tests/unit/memory/pointer_safety_test.cpp`；测试口径：不依赖 `std::pointer_safety` 可选类型（宿主 libc++ 未提供），只断言本库字面/标准布局/平凡可复制与 GCC 6.4 `memory:120-147` 参考取值 0/1/2；不声称 macOS/win/centos 新验证 |
| **B-3** | `allocator`/`new_allocator`/`allocator_traits`/`pointer_traits`/`align`/`get_pointer_safety` 族无 constexpr | C++14 标准不要求这些函数 constexpr；GCC 6.4 同（全量 grep 无 constexpr）；宿主 libstdc++ 15 仅在 C++20+ 对 allocator 成员启用（仅旁证，不跟随） | 不标；不跟随宿主 C++20 能力 | 常量上下文中使用载体/字面类型（如 `allocator_arg`、`pointer_safety`）；运行期使用分配器/对齐/指针工具 | GCC 6.4 源码对照（§1）；`tools` 全量 grep；新 TU 对返回类型/noexcept 断言 |
| **B-4** | `addressof`/`destroy`/`uninitialized_*` 非 constexpr（C++14） | C++14 `addressof` 非 constexpr（C++17 起才 constexpr）；`destroy`/`uninitialized_*` C++14 非 constexpr；GCC 6.4 同 | 实体在 `include/cxx14/detail/container/memory.hpp`（container 写域）；memory 仅 include/转发，不重复定义、不改 | 需要常量地址时用 C++14 常规取址/`&obj`（注意重载 `operator&` 语义差异）；运行期用 `cxx14::addressof` | `docs/验证/1.1.6/container.md`（owner=container）；`move` 报告 B-1 同源（tag 路径因 `addressof` 非 constexpr + `mutable` 不可常量求值） |
| **B-5** | `default_delete`/`make_unique` 的 constexpr 面 | owner=smart_ptr；`make_unique` C++14 非 constexpr；`default_delete` 非 constexpr | memory 侧仅 using 转发同一实体；不重复判定 | 见 smart_ptr 报告 | `docs/验证/1.1.6/smart_ptr.md`（owner=smart_ptr）；契约 #41 |
| **B-6** | C++20 `uses_allocator_construction_args`、C++23 `allocator_traits::allocate_bytes`、C++17 `destroy_at`/`uninitialized_move`/`uninitialized_default_construct`/`launder`/`align_val_t`、C++20 `to_address` | 后续标准新增；C++14 不提供 | 显式不提供（D 类，契约 #43），负向用例锁定 | 按 C++14 接口使用 `allocator_traits::construct`/`uninitialized_*`/`pointer_traits` | `tests/negative/memory/` 13/13 PASS |

### 3.2 返回类型审计（无改动）

逐项与 C++14/GCC 6.4 对拍，结论：全部一致，无需修改。代表项（新 TU `PublicApiReturnTypesAndCallSiteDeduction` 以 `static_assert(is_same)`/`decltype` 锁定）：

| API | 返回类型（审计结论） | 备注 |
|---|---|---|
| `cxx14::align(size_t, size_t, void*&, size_t&)` | `void*` + `noexcept` | 失败返回空且不改参数（既有契约 #30 B 边界） |
| `pointer_traits<int*>::pointer_to(int&)` | `int*` + `noexcept` | `pointer_traits<T*>` 特化，与 GCC 6.4 同 |
| `allocator_traits<allocator<int>>::allocate(a, n)` | `int*` | 经 `_Alloc::pointer` 选择 |
| `allocator_traits<...>::allocate(a, n, hint)` | `int*` | hint 良构转发/缺失回退双分支 |
| `allocator_traits<...>::max_size(a)` | `size_t` + `noexcept` | 1.1.5 P0 已补无条件 noexcept |
| `allocator_traits<...>::select_on_container_copy_construction(a)` | `allocator<int>` | SOCCC 成员分派/回退 |
| `allocator_traits<...>::deallocate(a, p, n)` | `void` | — |
| `allocator_traits<...>::construct/destroy`（0~8 元） | `void` | 共享基类 `__alloc_construct_ops` 提供 |
| `get_pointer_safety()` | `pointer_safety` + `noexcept` | 恒返回 relaxed |
| `undeclare_reachable(T*)` | `T*` | 返回原指针 |
| `declare_reachable`/`declare_no_pointers`/`undeclare_no_pointers` | `void` | 空操作 |
| `allocator_arg_t::operator`（无；仅 explicit 构造） | — | 无转换运算符，`!is_convertible<int, ...>` 锁定 |
| `pointer_safety::operator _enum()` | `_enum` | 载体设计：`static_cast<int>`/比较可用，非 `int` 返回（既有契约 #45 载体说明） |

- **`auto`/`decltype(auto)`/尾置返回**：公开头中 0 处；`grep -rn "\bauto\b"` 全写域仅 12 处私有探针（见 §3.3）。`auto`/`decltype(auto)` 调用点推导由新 TU 运行期 `auto`/`decltype(auto)` 变量对拍验证。

### 3.3 MSVC `static auto _S_test` 探针审计（worker-7 交办）

- **范围**：`include/cxx14/detail/container/allocator.hpp:633-843`（10 处：`__alloc_has_construct0`–`__alloc_has_construct8` 9 处 + `__alloc_has_destroy` 1 处，行号 633/654/675/696/717/738/759/780/801/842）与 `include/cxx14/detail/memory/allocator_traits.hpp:191-220`（2 处：`__alloc_has_allocate_hint` `:193`、`__alloc_has_max_size` `:216`）。全部位于 `#if CXX14_COMPILER_MSVC` 分支内。
- **形态**：`static auto _S_test(<args>, ...) -> decltype((<expr>, char()));` + 非 MSVC 分支 `static char _S_test(..., char(*)[sizeof((expr,0))])` 的 SFINAE 双分支；缺失时回退重载 `static char (&_S_test(...))[2]`；调用侧一律 `sizeof(_S_test<...>(...)) == 1` 判真。MSVC 分支返回 `char`（`sizeof==1`），回退返回 `char(&)[2]`（`sizeof==2`），语义与非 MSVC 分支完全一致。
- **为何存在**：MSVC 对参数数组界内 `sizeof` 表达式 SFINAE 的处理与 GCC/Clang 不同（易硬错误/不参与 SFINAE），故 MSVC 分支改用 C++11 `decltype` 尾置返回的表达式 SFINAE；这是内部探测原语的编译器兼容实现细节，不是公开 API。
- **审计结论**：**非 P0，不修改**。理由：① 仅私有静态成员模板，无公开可见签名/返回类型；② `auto` 在尾置返回下推导为 `char`，语义由 `sizeof==1` 消费，不存在公开 API 的 `auto` 推导差异；③ 无 constexpr 影响（探测在编译期，不涉及常量求值入口）；④ 历史来源为 1.1.5 之前提交 `ce6e24d59`/`9c068b7ba`（2026-12-03），非本轮引入；⑤ 1.1.5 五机报告 `docs/验证/1.1.5-five-machine.md:29-30,48-51,92` 记录 MSVC 19.52.37032 x64 与 x86 以 `/std:c++14 /utf-8 /EHsc /W4 /WX /O2` 全量 805 目标构建、382/382 测试通过，说明这些分支已在 MSVC 上真实编译并随 `allocator_traits`/容器 construct 路径实例化；⑥ 本轮未在宿主机 MSVC 复测（本机无 MSVC），不宣称新增 MSVC 实测。
- **交接**：建议 lead 在 1.1.6 集成说明/1.1.7 审计口径中记录为「MSVC 兼容内部 SFINAE 探针，允许的私有 `auto` 尾置返回例外」，并确保 1.1.6 三机验证包含 MSVC x64/x86 全量构建以持续覆盖；本轮未改这些行。

## 4. P2（测试/契约/文档）

- **P2-1 新增 C++14 对拍 TU** `tests/cxx14/memory/memory_cxx14_constexpr_auto_test.cpp`（348 行，GLOB 自动注册；标签沿用 `tests/cxx14/<module>/` 的 `cxx14_public;cxx14_std14;cxx14_module_memory`；只含公开聚合头 `<cxx14/memory/memory.hpp>`、`<cxx14/type_traits/type_traits.hpp>`、`<gtest/gtest.h>`、`<cstddef>`、`<memory>`、`<type_traits>`、`<utility>`；无平台/编译器/配置宏、无 `#if` 语义分支、无 `cxx14::detail::`、无 `using namespace std`；SPDX 头与仓库一致）：
  - 编译期：`allocator_arg_t`/`pointer_safety` literal 与 constexpr 断言（本库性质 + GCC 6.4 基准）、noexcept 断言、公开 API 返回类型与 `decltype` 断言（38 条可执行 `static_assert`，源文件 39 处含 `:224` 注释）；
  - 3 个 TEST（`:217`/`:241`/`:275`；6 个契约标记 `memory:11/19/26/30/39/45`，位于 `:216`/`:240`/`:271-274`）：`AllocatorArgIsLiteralAndConstexpr`、`PointerSafetyLiteralAndConstexpr`、`PublicApiReturnTypesAndCallSiteDeduction`（含 `auto`/`decltype(auto)` 调用点推导、`align` 实际对齐、`pointer_to` 取址、`allocate`/`deallocate`/`max_size`、`get_pointer_safety`/钩子调用）。
- **P2-2 契约文档同步（已改本模块自有契约文件 `docs/test-contract/memory.md`）**：
  - 行 #39（`:77`）：补 C++14 `CXX14_DETAIL_CONSTEXPR` literal/constexpr 与 `is_literal_type` 对拍、C++98 `static const` 退化、trivial 仍 0 的 B 边界，并补新 TU 锚点；
  - 行 #45（`:83`）：补 C++14 构造与 `operator _enum()` constexpr、`is_literal_type`（本库 literal；GCC 6.4 `memory:120-147` 参考值 0/1/2）与 `is_trivially_copyable`（本库性质锁定）、trivial/POD 仍 0、C++98 载体说明保留，并补新 TU 锚点；
  - 新增 `§11 1.1.6 constexpr / auto / 返回类型复核`（P0 两项、B 维持项、测试与未改声明）。
  - 说明：该文件为本模块契约文件，无跨模块/总览冲突；其余共享文档（`接口属性审查范围.md`、README、CHANGELOG、`tests/CMakeLists.txt`）未改。
- **P2-3 头注释同步**：`uses_allocator.hpp:90-105` 与 `pointer_safety.hpp:50-66` 补 1.1.6 constexpr 口径/常量求值链/载体差异说明（含 `is_trivial` 仍 0 的指向）。
- **P2-4 旧计数/自动快照**：`docs/test-contract/memory.md` 其余旧计数（如 `tests/unit/memory` 行数/`test-rewrite-memory.md` 历史归档引用）未逐一重写（仅改与 1.1.6 相关的 #39/#45 与 §11）；`docs/API分析/api-surface/` 自动快照未手工编辑，若需重生成由 lead 统一处理。
- **P2-5 跨模块对齐**：`utility` 报告 B-1 与 `move` 报告 B-1 的 `tag`/`addressof`/`mutable` 结论与 memory 的 B-4 同源一致（`addressof` C++14 非 constexpr、`mutable` 成员不可常量求值）；`container` 负责 `detail/container/memory.hpp` 的 `addressof`/`destroy`/`uninitialized_*`；`smart_ptr` 负责 `default_delete`/`make_unique`。本轮不改他模块文件。

## 5. 测试清单与结果

> 全部命令在本机 Ubuntu 26.04.1 LTS x86_64 真实执行；构建产物在 `/tmp/cxx14-116-build-worker8/`（独立路径，未触碰 `build-1.1.6` 或其它 worker 构建目录）；gtest 资产由 worker-8 在 `/tmp/cxx14-116-build-worker8/` 自建（`libgtest.a`、`gtest_main.o`，`-std=c++98`）。

| # | 测试 | 命令（摘要） | 结果 |
|---|---|---|---|
| 1 | 新 TU 编译（严格档） | `g++ / clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Ithird_party/googletest/include -c tests/cxx14/memory/memory_cxx14_constexpr_auto_test.cpp` | 两编译器 exit 0，0 告警 |
| 2 | 新 TU 运行 | 链接 `libgtest.a` + `gtest_main.o`，运行 `/tmp/cxx14-116-build-worker8/memory_constexpr_g++` 与 `memory_constexpr_clang++` | 两编译器均 **3/3 PASS**（`AllocatorArgIsLiteralAndConstexpr`、`PointerSafetyLiteralAndConstexpr`、`PublicApiReturnTypesAndCallSiteDeduction`） |
| 3 | `tests/cxx14/memory` 全量（4 TU） | 每 TU 以 g++/clang++ 严格档编译 + 链接运行（`memory_cxx14_explicit_traits_test`、`memory_cxx14_special_members_test`、`memory_noexcept_test`、`memory_cxx14_constexpr_auto_test`） | g++：2+4+8+3 = **17/17 PASS**；clang++：**17/17 PASS** |
| 4 | `tests/unit/memory`（C++98 载体） | `g++ / clang++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -isystem third_party/googletest/include -c tests/unit/memory/*.cpp`，链接 13 TU 运行 | 两编译器均 **87 tests from 13 test cases，87/87 PASS**（12 TEST TU + 1 辅助 TU `memory_smoke_test_tu2.cpp`） |
| 5 | 负向用例 | `python3 tools/run_negative_tests.py --repo . --module memory --cxx g++/clang++ --jobs 4 --gate` | 两编译器均 **13 项，FAIL 0** |
| 6 | 红探针（基线头副本） | 复制 `include` 到 `/tmp/cxx14-116-probes/memory/red-include`，用 `git show HEAD:` 还原 `uses_allocator.hpp`/`pointer_safety.hpp` 后编译 `constexpr_probe.cpp`/`ps_probe.cpp`（两编译器严格档） | allocator_arg：g++/clang++ 各 4 errors；pointer_safety：g++ 5 errors / clang++ 3 errors（均 exit 1，失败原因与 P0 现象一致） |
| 7 | 绿探针 | 同上两探针以 `-Iinclude` 编译（两编译器严格档） | **4/4 GREEN**（exit 0） |
| 8 | 头文件冒烟 | `cxx98_smoke.cpp`：`-std=c++98` 与 `-std=c++11`，g++/clang++，`-Wall -Wextra -Werror -pedantic-errors -Iinclude -fsyntax-only` | **4/4 OK** |
| 9 | 纯度门禁 | `python3 tools/test_purity.py --repo . --module memory --gate` | **16 项 PASS / 0 FAIL**（gtest TU 16、辅助 TU 1、负向 13、helper 2；R1–R16 全 0 违规） |
| 10 | 契约对账 | `python3 tools/check_contract_refs.py --repo . --module memory` | **5 项 PASS**；A/B 契约行 43 条；契约标记 153 个（14 文件），新 TU 6 个 |
| 11 | 包含粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（1,214 条 cxx14 include，允许 21 头；0 细粒度/detail include） |
| 12 | 许可头 | `python3 tools/check_license_headers.py --repo .` | `total=931 derived=68 self=863 bad=0` |
| 13 | 平台/层叠守卫 | `python3 tools/platform_guard.py --repo . --gate`；`python3 tools/layer_guard.py --repo . --gate` | 10 项 PASS / 0 FAIL；layer_guard：头文件 160、include 边 639、违规 0、悬空 0，PASS |

> 未跑项：未跑全量 cmake/ctest（按 brief 由 lead 统一跑，且避免与其它 worker 并发踩 `build-1.1.6`）；未跑 MSVC/三机（本机无 MSVC/centos6/macOS 环境，引用 1.1.5 五机历史数据仅作证据）；`coverage_report.py --module memory --gate` 未重跑（本轮未新增可执行库代码，仅加 constexpr 说明符与测试 TU；既有 1.1.5 覆盖率门禁数据不在本轮复测范围）。

## 6. 变更文件与验证证据

- **变更文件（写域内）**：
  - `include/cxx14/detail/memory/uses_allocator.hpp`（+7/−4）：`allocator_arg_t` 构造与 `allocator_arg` 加 `CXX14_DETAIL_CONSTEXPR` + 注释；
  - `include/cxx14/detail/memory/pointer_safety.hpp`（+15/−2）：构造与 `operator _enum()` 加 `CXX14_DETAIL_CONSTEXPR` + 注释；
  - `tests/cxx14/memory/memory_cxx14_constexpr_auto_test.cpp`（新增 348 行 / 3 TEST）；
  - `docs/test-contract/memory.md`（P2：行 #39/#45 + §11）；
  - `docs/验证/1.1.6/memory.md`（本报告，新增）。
- **未改**：其它模块头（`container`/`utility`/`smart_ptr` 等）、共享平台头（`detail/platform/**`、`constexpr_spec.hpp` 等）、`cxx14.hpp`/`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG、根文档、负向用例、既有测试、`build-1.1.6`。
- **验证证据摘要**：
  - 红→绿探针：`/tmp/cxx14-116-probes/memory/{constexpr_probe,ps_probe,cxx98_smoke}.cpp`；红基线 `/tmp/cxx14-116-probes/memory/red-include`（`git show HEAD:` 还原两文件）；
  - 构建/运行产物：`/tmp/cxx14-116-build-worker8/memory_constexpr_{g++,clang++}`、`/tmp/cxx14-116-build-worker8/mem/`（cxx14 memory 4 TU × 2 编译器）、`/tmp/cxx14-116-build-worker8/mem98/`（C++98 unit memory 13 TU × 2 编译器）；
  - 门禁输出见 §5 表 9–13（真实执行，无伪造/无跳过）。
- **并发环境说明**：本轮工作期间其它 worker 在共享工作树并行编辑（如 `smart_ptr/unique_ptr.hpp` 曾短暂处于编辑中间态导致探针瞬时失败，随后恢复）；本报告所有测试/门禁结果均为最终稳定态下重跑所得。
- **task-160 口径同步（2026-12-21，worker-2）**：按当前树实测同步本报告与 `docs/test-contract/memory.md`：测试 348 行 / 3 TEST / 38 条可执行 `static_assert`（源文件 39 处含 `:224` 注释）/ 42 `EXPECT_*` / 6 契约标记（`:216/:240/:271-274`），`tests/cxx14/memory` 合计 4 TU / 17 TEST / 1,027 行；Ubuntu 标签 24.04→26.04.1 LTS；`pointer_safety` 口径改为 GCC 6.4 唯一基准 + 本库性质、不依赖宿主可选 `std::pointer_safety`，不再称“与 std 对拍/macOS 预验证”；MSVC 五机数据保留为历史引用；未改任何代码/测试。

## 7. 跨模块发现 / 风险 / 1.1.7 交接

1. **MSVC `static auto _S_test` 探针（worker-7 交办）**：审计结论见 §3.3——12 处（`allocator.hpp` 10 + `allocator_traits.hpp` 2）均为 `#if CXX14_COMPILER_MSVC` 内私有 SFINAE 探针，`auto` 推导为 `char`、与回退 `char(&)[2]` 由 `sizeof==1` 消费，非公开 API、无 constexpr/返回类型影响；来源为 1.1.5 前既有提交（`ce6e24d59`/`9c068b7ba`，2026-12-03），1.1.5 五机报告 MSVC 19.52.37032 x64/x86 已全量 805 目标/382 测试通过；**不修改**，建议 lead 记录为允许的私有 `auto` 尾置返回例外，并在 1.1.6 三机验证保留 MSVC x64/x86 全量构建。已另发消息告知 worker-7/lead。
2. **`addressof` 与 `mutable` 的跨模块边界**：`detail/container/memory.hpp` 的 `addressof` 为 `reinterpret_cast` 链，C++14 非 constexpr（GCC 6.4 同，C++17 才 constexpr）；`move` 的 `tag::_M_ptr`/`rvalue::_M_live` 为 `mutable`，C++14 常量表达式禁止读写 `mutable` 成员。故 `move`/`utility` 的 tag 载体路径不可常量求值属 B 类，与 memory 无冲突；`memory` 的 `allocator_arg_t`/`pointer_safety` 不依赖 `addressof`，可独立 constexpr。
3. **`allocator_arg` 链接/地址语义**：C++14 下 `static constexpr` 与 GCC 6.4 的命名空间作用域 `constexpr` 对象均为每 TU 内部链接副本；若未来升 C++17 标准模式并承诺 `inline constexpr` 唯一地址语义，需重新评估（超出 1.1.6 范围，1.1.7 可登记）。
4. **C++98 载体 triviality**：`allocator_arg_t`/`pointer_safety` 的 `is_trivial`/`is_pod`/`is_trivially_default_constructible` 仍为 0，若要升级为 A 需在 C++98 下消除用户声明构造/析构，会牵动载体设计与访问控制（1.1.3 已登记 B），1.1.7 维持现状即可。
5. **`pointer_safety` 载体宽松度**：可默认构造（=relaxed）、可隐式转 `_enum`、与 int 比较比 C++14 宽松；既有契约 #45 B 边界，1.1.6 未改变；若未来要求严格 scoped enum 类型特征，需 C++11+ 档单独实现（B 类）。
6. **C++17+ 模式**：`CXX14_DETAIL_CONSTEXPR` 对 C++14+ 均展开；本库标准模式承诺为 C++14，未对 C++17/20 的 `std::addressof`/allocator constexpr 面做对齐测试；1.1.7 若扩标准档需统一评估（涉及 `move`/`utility`/`memory` 多模块）。
7. **负向用例未改**：13 条 memory 负向全部 PASS，无需新增/修订；`uses_allocator_construction_args` 等 C++20 名字仍由既有负向锁定。
8. **文档债**：`docs/test-contract/memory.md` 旧计数与历史归档引用未全面重写（仅 1.1.6 相关行）；自动生成的 `docs/API分析/api-surface/` 快照未手工编辑，由 lead 集成后统一重生成。
