# 1.1.9 memory 声明与链接审查报告

| 项 | 内容 |
|---|---|
| 版本 / 任务 | 1.1.9 / task-231（owner `w118b-1`） |
| 模块 | `memory`（`include/cxx14/memory/**`、`include/cxx14/detail/memory/**`、`include/cxx14/detail/container/allocator.hpp`） |
| 分支 / 基线 | `ver119/integration`；HEAD `966ce70c`（工作区含 lead/其它 worker 未提交改动；按 lead 指示在共享工作区落盘） |
| 日期 | 2026-12-23（10:46–11:17 重做并实测） |
| 结论 | **P0 = 2（已修并回归）**；P1 = 0；P2 = 4；B 新增 1 项（#47）；C/D 沿用；契约 45→47 行（A 34/B 11/C 1/D 1） |
| 改动文件 | 改 3：`include/cxx14/detail/container/allocator.hpp`（+113/−4，1628→1737 行）、`include/cxx14/detail/memory/allocator_traits.hpp`（+8/−5，仅注释）、`docs/test-contract/memory.md`（+32/−13，280→299 行）；新增 5：`tests/cxx14/memory/memory_cxx14_allocator_construct_test.cpp`（399 行 / 7 TEST / 9 标记）、`tests/cxx14/memory/memory_cxx14_odr_link_test.cpp`（247 行 / 5 TEST / 8 标记）+ 辅助 TU `memory_cxx14_odr_link_test_tu2.cpp`（232 行）、`tests/negative/memory/neg_cxx14_allocator_void_no_construct_member.cpp`（20 行）、`tests/negative/memory/neg_cxx14_allocator_traits_construct_move_only_lvalue.cpp`（37 行） |
| 验证 | 严格档 C++14 8 主 TU + 2-TU × g++ 15.2.0 / clang++ 22.1.2 全 PASS（40 TEST）；负向 22/22（两编译器）；CMake/Ninja 独立构建 20 目标 + `ctest -R memory` **20/20 PASS**；purity 16/16；contract refs 5/5（标记 197 个 / 18 文件）；includes / license / layer / platform 全 PASS；`git diff --check` rc=0 |
| 构建目录 | `/home/wpx/桌面/tmp/cxx14-119-build-w118b-1/`（`gt/` gtest 静态库、`build/` CMake+Ninja、`mem119/` 探针与日志）；同机 `flock /home/wpx/桌面/tmp/cxx14-build.lock` + `-j2`，不写 `/tmp` |

## 0. 结论摘要

| 类别 | 数量 | 内容 |
|---|---:|---|
| P0 | 2 | ① C++14 档 `allocator<T>`/`new_allocator<T>` 成员面缺变参 `construct` + 模板 `destroy`（GCC 6.4 C++11+ 分支/宿主 std 有，本库无；move-only 右值硬错、派生类析构不调用）；② `allocator_traits::construct` C++14 档无值类别转发（右值被绑定 `const&` 拷贝；move-only 硬错；自定义变参分配器钩子被按 `const&` 错位调用） |
| P1 | 0 | 无 C++98 边界回归/无老编译器新增分叉；C++98 档成员面与转发行为保持原样 |
| P2 | 4 | ① `allocator_traits.hpp` 头注释与 `__alloc_construct_ops` 注释旧口径更新；② 契约 §0/§1/§3/§8/§14 同步；③ 本报告；④ 探针环境说明（历史 `/tmp` 丢失，证据保留在 `mem119/`） |
| B | +1 | #47 `allocator<void>` 不提供 GCC 6.4 扩展 `construct`/`destroy`（标准最小面，负向双锁） |
| C/D | 沿用 | #18 `rebind_alloc`（C）、#43 C++17+ 接口（D） |

## 1. 范围与口径

- 按 `接口属性审查范围.md` §6 与任务描述：审计 `include/cxx14/memory/**`、`include/cxx14/detail/memory/**`、`include/cxx14/detail/container/allocator.hpp` 的 static/inline/friend/using/默认实参、`extern "C"`、`extern template`/显式实例化、匿名命名空间、ODR、静态数据成员类外定义、友元与重载、命名空间/可见性；与 `smart_ptr`/`type_traits` 边界只在报告登记，不改其文件。
- **基准**：`third_party/gcc-6.4/`（`bits/allocator.h`、`ext/new_allocator.h`、`bits/alloc_traits.h`、`bits/ptr_traits.h`、`bits/uses_allocator.h`、`bits/align.h`、`bits/stl_construct.h`、`bits/stl_uninitialized.h`、`bits/stl_tempbuf.h`、`bits/unique_ptr.h`）为唯一基准；宿主 libstdc++/libc++ 仅作标准强制可观察语义补充对照（`std::allocator` 的 C++14 成员面/转发语义为 C++14 标准强制可观察行为，GCC 6.4 与宿主一致）。
- 不新增公开设施、不伪造可选扩展；`allocator<void>` 的 GCC 扩展 `construct`/`destroy` 不提供，登记 B（#47）+ 负向锁定。
- `tests/CMakeLists.txt` 未改：新测试按 GLOB 自动注册，`memory_cxx14_odr_link_test_tu2.cpp` 按 `<stem>_*.cpp` 自动链接（主 TU `memory_cxx14_odr_link_test.cpp`）。
- 不可执行负向用 `tests/negative/memory/`（2 条新增，`NEG-STD: c++14` + `NEG-EXPECT` + `NEG-LINE`）。

## 2. 审计发现与 P0 修复

### 2.1 P0-1：C++14 分配器成员面（`allocator<T>` / `new_allocator<T>` 变参 `construct` + 模板 `destroy`）

**GCC 6.4 基准**：`ext/new_allocator.h:116-124`（`#if __cplusplus >= 201103L` 分支）为
`template<typename _Up, typename... _Args> void construct(_Up* __p, _Args&&... __args)` 与
`template<typename _Up> void destroy(_Up* __p)`；`bits/allocator.h:101-127` 的 `allocator<T>` 继承
`__allocator_base<T>`（= `__gnu_cxx::new_allocator<T>`）全部成员。C++98 分支为 1 元
`construct(pointer, const _Tp&)` + 非模板 `destroy(pointer)`。

**修前**（`mem119/dir_construct.cpp` / `probe_surface.cpp` 预修二进制）：
`cxx14::allocator<int>` → `ctor0=0 ctor1=1 ctor2=0 ctor3=0 destroy_derived=0`（std 对照 `1/1/1/1`）；
`cxx14::new_allocator<int>` 同；`allocator_traits<allocator<Base>>::destroy(a, Derived*)` →
`base=1 derived=0`（std `base=1 derived=1`）；`dir_construct.cpp`（`a.construct(p)` / `a.construct(p,3,4)`）
在 g++/clang++ 均编译失败（`no matching function for call to ... construct(int*&)` 等）。

**修复**：`include/cxx14/detail/container/allocator.hpp` 的 `new_allocator` 在 `#if CXX14_TT_CXX11`
分支提供变参 `construct(_Up*, _Args&&...)`（`::new((void*)__p) _Up(static_cast<_Args&&>(__args)...)`）
与模板 `destroy(_Up*)`（`__p->~_Up()`），C++98 档保留原 1 元 `construct` + 保引用重载 + 非模板
`destroy(pointer)`；`allocator<T>` 继承同一成员。`allocator<void>` 不加（见 #47）。

**修后**（`mem119/probe_surface_post_{g,clang++}.log`，严格档重编译）：两编译器
`cxx14::allocator<int>`/`new_allocator<int>` 均为 `ctor0=1 ctor1=1 ctor2=1 ctor3=1 destroy_derived=1`，
`allocator_traits<allocator<Base>>::destroy(a, Derived*)` → `base=1 derived=1`，与 std 对照逐项一致。

### 2.2 P0-2：`allocator_traits::construct` C++14 值类别转发

**修前**：C++14 档 `__alloc_construct_ops` 仍只有 C++98 风格 0~8 元固定重载
`construct(_Alloc&, _Up*, const _A1&...)`（+ `_A1&...` 左值重载），无转发模板。探针（`/tmp` 旧探针，
结论已固化进 `memory_cxx14_allocator_construct_test.cpp`；预修证据见 `mem119/fp_TRY_*.err`）：
- move-only 类型右值经 `allocator_traits<allocator<Mv>>::construct` → 硬错（`const&` 重载被选中，拷贝删除）；
- 右值 `Cp(5)` → `copies=1 moves=0`（std `copies=0 moves=1`）；
- 自定义变参 `fwd_alloc`（`template<U, Args...> construct(U*, Args&&...)`）被按 `const&` 分派，尾随实参错位（std 正常）；
- 左值/const 左值路径原本正确（`_A1&`/`const&` 重载），本次不回归。

**修复**：`__alloc_construct_ops` 的 C++14 档（`CXX14_TT_CXX11`）改为单一变参模板
`construct(_Alloc&, _Up*, _Args&&...)`：
- 探测 `__alloc_has_construct_fwd`（`decltype` 尾置返回表达式 SFINAE：`decltype((static_cast<_A*>(0)->construct(static_cast<_T*>(0), static_cast<_Args&&>(*static_cast<_B*>(0))...), char()))`，fallback `char(&)[2]`）——**探测修复**：旧 `sizeof` 形式在 Clang 对非末尾函数形参包恒 false，导致成员钩子被静默跳过（`mem119/dbg2` 两编译器修后均 `fwd<int&>=1 fwd<int>=1 fwd<const int&>=1`）；
- true → `__a.construct(__p, static_cast<_Args&&>(__args)...)`；false → `::new((void*)__p) _Up(static_cast<_Args&&>(__args)...)`；
- `tag<T>` 实参保持走 C++98 风格 0~8 元分派（`__alloc_is_move_tag` 排除），移动载体语义不变；
- `destroy` 按 0/1 元 `destroy(_Alloc&, _Up*)` 转发成员钩子或直接析构；
- C++98 档（`_A1&`/`const&` 0~8 元、`variadic::construct` 回退）逐字保留，避免 C++98 回归。

**修后**：探针与 `memory_cxx14_allocator_construct_test.cpp` 7/7 两编译器 PASS（move-only 右值、右值 move 计数、左值/const/右值值类别、自定义变参钩子、0 元与 >8 元构造、tag 载体）；`allocator_traits.hpp` 的 `max_size`/`rebind_traits`/`is_always_equal` 等其余成员未受影响（既有 unit 87 TEST 全 PASS）。

### 2.3 声明 / 链接 / ODR 逐项（P1=0）

| 审计点 | 结果 |
|---|---|
| `extern "C"` / `extern template` / 显式实例化 / 匿名命名空间 / 隐藏友元 / 函数内 `static` | memory 公开面与实现层均 **0 命中**（`grep` 见 §7）；不需要新增声明/定义 |
| `allocator_arg`（`uses_allocator.hpp:105` 命名空间级 `static CXX14_DETAIL_CONSTEXPR allocator_arg_t allocator_arg = allocator_arg_t();`） | 内部链接、每 TU 一份；GCC 6.4 C++14 `std::allocator_arg` 同为内部链接常量对象（`bits/uses_allocator.h`），语义一致；非 ODR 缺陷；2-TU 锁定跨 TU 地址互异、同 TU 内 `memory::allocator_arg` 同一实体 |
| 静态数据成员 | `__max_size_value_size::value`、`__alloc_*` 静态函数、`rebind_traits`（类外定义）、`__alloc_traits`/`__alloc_rebind_traits` 等均在头内定义或类外定义齐全；2-TU 链接无重复强符号/未定义符号 |
| 默认实参 | 2 处：`allocator::allocate(size_type n, const void* = static_cast<const void*>(0))`、`pointer_safety(pointer_safety::_enum = relaxed)`；与 GCC 6.4 一致；2-TU 比对 `allocate(n)` 与 `allocate(n, 0)` 可用且互异 |
| `using` / 命名空间可见性 | `memory.hpp` 顶层 using 10 项 + `cxx14::memory::` 别名集（#40）；`#if defined(CXX14_UNIQUE_PTR_H) using ::cxx14::make_unique;` 在聚合链上恒真（`memory.hpp` 先包含 `smart_ptr.hpp` → `unique_ptr.hpp:1403` 亦声明 `memory::make_unique`）；2-TU 锁定别名同一实体 |
| friend / 重载 | memory 无 friend；`allocator` 的 `operator==/!=` 同/跨 value_type 重载与 GCC 6.4 一致（既有 unit 覆盖） |
| ODR 可链接性 | 头内 inline/模板实体均 inline；无 C++14 内联变量（`allocator_arg` 为 `static` 内部链接）；2-TU 测试 21 个实体地址与 traits 成员跨 TU 相等（g++/clang++ 均 PASS） |

### 2.4 P2 清单

1. `detail/memory/allocator_traits.hpp` 头注释与 `detail/container/allocator.hpp` 的 `__alloc_construct_ops`/文件头注释更新为 1.1.9 口径（C++14 变参转发 / C++98 0~8 元）。
2. 契约 `docs/test-contract/memory.md`：§0 计数、#6/#9/#10/#21/#39/#40 更新、新增 #46/#47、§3 负向 20→22、§8 清单、新增 §14。
3. 本报告 `docs/验证/1.1.9/memory.md`。
4. 探针环境：历史 `/tmp` 探针丢失，`mem119/` 保留预修/修后探针源与日志（`probe_surface.cpp`、`probe_surface_post_*.log`、`fp_TRY_*.err`、`dir_construct*.cpp`）。

## 3. 负向测试（22 条；新增 2 条）

命令：`python3 tools/run_negative_tests.py --repo . --module memory --cxx g++`（`clang++` 同）→ 两编译器均
`总计 22 项：PASS 22，FAIL 0`（A 真实违规 0、C 0、B 0）。

| 新增 # | 用例 | NEG-STD | NEG-EXPECT（措辞无关） | 期望 / 锁定 |
|---|---|---|---|---|
| 21 | `tests/negative/memory/neg_cxx14_allocator_void_no_construct_member.cpp` | `c++14` | `no member named .construct.|has no member named .construct.|is not a member` | B 边界 #47：`allocator<void>` 无 `construct`，标准最小面 vs GCC 6.4 扩展 |
| 22 | `tests/negative/memory/neg_cxx14_allocator_traits_construct_move_only_lvalue.cpp` | `c++14` | `use of deleted function|call to deleted constructor|deleted function` | A 约束 #21：左值 move-only 必须走删除拷贝而非静默移动/退化 |

既有 20 条全部保持 PASS（不涉及 memory 公开面改动之外的行为变化）。

## 4. 2-TU 链接 / ODR 测试

文件：`tests/cxx14/memory/memory_cxx14_odr_link_test.cpp`（主 TU，5 TEST，247 行）+ `memory_cxx14_odr_link_test_tu2.cpp`（辅助 TU，232 行，自动链接，不改 CMake）；契约标记 `memory:46/21/39/40`（8 个）。

| TEST | 锁定内容 |
|---|---|
| `MemoryCxx14OdrLink.InlineTemplateEntitiesShareOneAddressAcrossTUs` | 21 个实体跨 TU 同地址：`allocator_traits<allocator<int>>::construct<int,int>` / `destroy<int>` / `allocate` / `deallocate` / `max_size` / `select_on_container_copy_construction`、`pointer_traits<int*>::pointer_to`、`align`、`addressof<int>`、`destroy<int*>`、`destroy_n`、`uninitialized_copy/copy_n/fill/fill_n/default_n`、`get_pointer_safety`、4 个 GC 钩子 |
| `AllocatorArgIsInternalPerTuAndAliasedWithinTu` | `allocator_arg` 内部链接（跨 TU 地址互异，匹配 GCC 6.4 `std::allocator_arg` 语义）；`&cxx14::allocator_arg == &cxx14::memory::allocator_arg`；类型 `const allocator_arg_t` |
| `TraitsAndAliasSurfaceParityAcrossTUs` | `rebind_traits`/`is_always_equal`/`pocma`/`uses_allocator`（含 `alloc_aware` 正例与 `int` 反例）/`allocator<void>::rebind`/`pointer_traits::rebind`/sizeof/别名同一实体 |
| `ConstructDestroyAndUninitializedWorkAcrossTUs` | 两 TU 各自实际调用 `construct` 0/1 元、`destroy`、`uninitialized_copy` 并核对结果（跨 TU 单一弱符号合并后可执行） |
| `AlignAndDefaultHintArgumentsAcrossTUs` | `align` 16 对齐运行时结果；`allocate(n)` 默认 hint 与显式 `allocate(n, 0)` 均可用且互异 |

说明：`uses_allocator<allocator<int>, allocator<int>>::value` 按标准为 false（`allocator<T>` 无 `allocator_type` 嵌套），故正例使用两 TU 同定义的 `memory_odr14::alloc_aware`（带 `allocator_type`），避免错误假设。

## 5. 正向测试与严格档验证

新增 `tests/cxx14/memory/memory_cxx14_allocator_construct_test.cpp`（399 行 / 7 TEST / 9 标记；契约 #6/#10/#21/#47）：

| TEST | 锁定内容 |
|---|---|
| `AllocatorAndNewAllocatorMemberVariadicConstruct` | `allocator`/`new_allocator` 直调 `construct` 0/2/2 元与 `destroy`；`allocator<void>` 类型与 `rebind` 最小面（#47） |
| `TemplateDestroyCallsDerivedDestructor` | `destroy(pDerived)` 经成员与 traits 两路径均调派生类析构（P0-1 回归：修前 derived=0） |
| `RvalueForwardingMatchesStdAllocator` | 右值实参移动计数与 std 对照一致（P0-2 回归：修前拷贝） |
| `PreservesLvalueConstAndRvalueCategories` | 左值/const 左值/右值三值类别分派正确（`L(int&)/L(const int&)/L(int&&)`） |
| `ForwardsToCustomAllocatorMemberHook` | 自定义变参 `construct(U*, Args&&...)` 钩子按值类别与尾随实参调用（P0-2 回归；含 Clang 探测误判回归） |
| `VariadicConstructSupportsZeroAndMoreThanEightArguments` | 0 元与 >8 元构造（突破 C++98 0~8 元上限） |
| `TagCarrierMovesThroughAllocatorTraits` | `cxx14::move` 的 `tag<T>` 载体仍走 0~8 元分派，移动语义正确 |

严格档（`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -isystem third_party/googletest/include`，g++ 15.2.0 / clang++ 22.1.2）：
8 个主 TU + 2-TU 全部编译运行通过：align_noreturn 6、allocator_construct 7、constexpr_auto 3、explicit_traits 2、special_members 4、virtual_final 5、memory_noexcept 8、odr_link 5 → **40/40 TEST PASS**（两编译器一致）。
C++98 回归：CMake 的 `tests/unit/memory/` 以 `-std=c++98` 编译（`build.ninja` 核实），12 主 TU / 87 TEST 经 ctest 全部 PASS。

## 6. 契约增量（`docs/test-contract/memory.md`，280→299 行）

- §0：公开头 2（183 行）不变；测试目录 `tests/cxx14/memory/` 6→8 主 TU + 1 辅助 TU / 28→40 TEST；负向 20→22；契约 45→47 行（A 34 / B 11 / C 1 / D 1）；完成状态加 1.1.9。
- §1 更新：#6（`construct(p, args...)` 变参 + 模板 `destroy`，1.1.9 P0-1）、#9（`allocator<void>` 标准最小面 + `construct` 负向 + GCC 扩展边界 → #47）、#10（C++14 变参成员 + C++98 1 元边界）、#21（C++14 单一变参转发/值类别、Clang 探测修复、tag 走 0~8 元）、#39（`allocator_arg` 内部链接 2-TU 锁定）、#40（`memory::` 别名 2-TU 同一实体）。
- §1 新增：#46（A）声明/链接/ODR 契约（含 2-TU 五项测试锚点）；#47（B）`allocator<void>` 不提供 GCC 扩展 `construct`/`destroy`。
- §3：负向清单 20→22，新增 #21/#22 行，运行口径改 22/22。
- §8：负向计数更新 + 新增 1.1.9 完成项。
- §14 新增：1.1.9 声明与链接复核（P0-1/P0-2 根因与修法、审计结论、测试/负向/验证口径、B/C/D 登记、未改清单）。

## 7. 工具、门禁与证据

- 契约对账：`python3 tools/check_contract_refs.py --repo . --module memory` → 5 项全 PASS（A/B 接口契约行 45 条；契约标记 **197 个 / 18 个文件**）。
- 纯净度：`python3 tools/test_purity.py --repo . --module memory --gate` → **16/16 PASS**（R1–R16 全 0）。
- 测试包含：`python3 tools/check_test_includes.py --repo .` → PASS（1517 条 cxx14 include，0 细粒度/detail include）。
- 许可头：`python3 tools/check_license_headers.py --repo .` → `total=1209 derived=68 self=1141 bad=0`。
- 层守卫：`python3 tools/layer_guard.py --repo .` → PASS（162 头 / 652 边 / 违规 0）。
- 平台守卫：`python3 tools/platform_guard.py --repo .` → 10 项 FAIL 0。
- 负向：g++/clang++ 各 22/22 PASS。
- 独立构建：`cmake -S . -B /home/wpx/桌面/tmp/cxx14-119-build-w118b-1/build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCXX14_BUILD_TESTS=ON` → rc=0；`ninja -j2` 20 个 memory 目标 44 步 rc=0；`ctest --test-dir build -R memory -j2` → **20/20 PASS**（12 unit + 8 cxx14；`cxx14_module_memory` 20 tests）。
- `git diff --check` rc=0。
- 探针/日志（`/home/wpx/桌面/tmp/cxx14-119-build-w118b-1/mem119/`）：`probe_surface.cpp`（成员面探测）、`probe_surface_post_{g++,clang++}.log`（修后输出）、`fp_TRY_*.err`（预修失败证据）、`dir_construct*.cpp`、`dbg2` 探测输出（`fwd<int&>=1 fwd<int>=1 fwd<const int&>=1`）。

## 8. 跨模块问题与 B/C/D 登记

- **B #47**：`allocator<void>` 的 C++14 `construct`/`destroy`（GCC 6.4 `bits/allocator.h:66-97` C++11+ 分支与宿主 `std::allocator<void>` 提供；标准 [default.allocator] 不要求）→ 本库按标准最小面不提供；负向 `neg_cxx14_allocator_void_no_construct_member.cpp` 锁定，与既有 `neg_allocator_void_no_allocate_member.cpp` 双向。
- **与 smart_ptr 边界**：`default_delete` 实体 owner=smart_ptr（`detail/memory/default_delete.hpp`）、`make_unique` 属 smart_ptr 写域，均未改；`allocate_shared` 走 `allocator_traits::construct`（本次 P0-2 修复使 C++14 档转发语义与 std 一致，对 smart_ptr 消费者正向影响，无接口变化）；`aligned_buffer`/over-aligned 问题不在本任务范围。
- **与 type_traits 边界**：`is_always_equal`/`is_empty` 依赖 type_traits 既有设施，未改。
- **与 container 边界**：`detail/container/allocator.hpp` 由 container 写域让渡给 memory（写域列表含该文件）；`detail/container/memory.hpp`（addressof/destroy/uninitialized_*）与 `detail/container/allocator_traits.hpp` 未改，其 1.1.9 复核归 container。
- **C/D 沿用**：C #18 `rebind_alloc`（C++14 alias 不可诚实模拟）；D #43 C++17+ 接口不提供；`pointer_traits` 主模板 vs GCC 6.4 `static_assert`/`__get_first_arg` 维持既有 K3 B/C 边界（不新增）。
- 跨模块问题：无新增；未触碰其它模块文件/共享平台头。

## 9. 未执行声明与遗留

- **未执行**：MSVC / macOS / ARM32 / CentOS6（g++4.4）等六机矩阵未在本机执行；`-m32`（i386）本轮未重跑（1.1.8 已做 i386 ABI 探针，本次改动为 allocator 成员面/traits 转发，不涉及字长分支，C++14 逻辑与字长无关）；覆盖率门禁未重跑（本任务未要求，既有记录见 §4）。
- **未在 /tmp 落盘**：按 lead 规则本机只用 `/home/wpx/桌面/tmp/...`；历史 `/tmp` 探针丢失，P0 预修证据以 `mem119/` 保留的预修错误日志与修后探针/测试固化。
- **工作区事件**：2026-12-23 08:39 外部清空工作区导致首轮 memory 改动丢失（lead 确认未重放），本任务全部改动于 10:46–11:17 重做并复验；`docs/验证/1.1.9/README.md` 索引由 lead/w118b-3 收口，未改。
- **遗留**：无 P0/P1 遗留；建议后续如需对齐 GCC 扩展，可在独立任务评估 `allocator<void>::construct`（当前明确 B 边界不提供）；`allocator_traits.hpp` 仅注释变动，无行为变更。
