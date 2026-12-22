# memory 模块 1.1.8 审查报告（标准属性 / 对齐 / TLS）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.8（标准属性 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`；对齐 `alignas`/`alignof`/`aligned_storage`/`max_align_t`/over-aligned/`operator new`；TLS `thread_local`） |
| 模块 | memory（公开头 `include/cxx14/memory/memory.hpp` 96 行、`include/cxx14/memory/allocator.hpp` 87 行，共 2 个；实现层 `include/cxx14/detail/memory/**`；**库文件 0 改动**） |
| 任务 | `task-197`（原 owner w118-4 失败后由 lead 重派 w118b-4 接续完成；复用其 scratch `/tmp/cxx14-118-worker4/` 中已纠正的探针，新增 4 条 C++14 负向，扩充并提交既有未跟踪正向 TU） |
| 分支 / 基线提交 | `ver118/integration` @ `069fe61a`（起点；工作区含 lead 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未 push） |
| 审查日期 | 2026-12-22 |
| 结论 | **P0 = 0（结构性：标准属性 / 对齐 / TLS 三族在 memory 公开面与实现层均无应修而未修项，库实现 0 改动）**；P1 = 0；P2 = 3（新增/补齐 C++14 正向证据 TU 1 个；新增 C++14 负向 4 条；契约 §0/§1/§3/§8/§13 与本报告同步）。契约行数仍 **45**（A 33 / B 10 / C 1 / D 1）；既有 B 行 10 项不变，**新增登记 B 类 3 项**（B-1.1.8-1 标准属性零消费点、B-1.1.8-2 TLS 无公开 API/无内部载体、B-1.1.8-3 `aligned_storage` >256 桶组合边界跨模块）；C 1 项、D 1 项不变 |
| 测试 | 新增/补齐 `tests/cxx14/memory/memory_cxx14_align_noreturn_test.cpp`（556 行 / 6 TEST / 3 test cases / 27 `static_assert` / 97 `EXPECT_*`/`ASSERT_*` / 19 条 `CONTRACT:` 标记）与 4 条 C++14 负向（`neg_memory_gc_hook_not_noexcept.cpp` 21 行、`neg_memory_get_pointer_safety_noexcept_revoked.cpp` 20 行、`neg_memory_alignas_non_power_of_two.cpp` 19 行、`neg_memory_allocate_shared_align_over_256_bucket.cpp` 28 行，均带 `NEG-STD: c++14`/`NEG-EXPECT`/`NEG-LINE`）；既有 `tests/cxx14/memory/` 5 TU（22 TEST）、`tests/unit/memory/` 12 主 TU + 1 辅助 TU（87 TEST）、既有负向 16 条未改动并重跑通过 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64 / Linux 7.0.0-31-generic）：新 TU 严格档 6/6 PASS（两编译器）；`tests/cxx14/memory/` 6 TU × 2 编译器 = 12 构建、每编译器 28/28 TEST PASS、0 告警；负向 20/20 PASS（两编译器）；独立 Ninja 构建 18 个 memory 目标 rc=0、`ctest -R memory` 18/18 PASS；`test_purity.py --module memory --gate` 16/16 PASS；`check_contract_refs.py --module memory` 5/5 PASS（180 标记 / 16 文件）；`check_test_includes.py` PASS；`git diff --check` rc=0；`-m32` 探针（`probe_mem118.cpp`、`probe_align_m32`、`probe_as_all_m32`）PASS |
| 文件清单 | 新增 1 个 C++14 正向 TU + 4 条 C++14 负向 + 本报告；修改 `docs/test-contract/memory.md`（§0 计数/口径、§1 行 #4/#5/#10/#26/#27/#30/#39/#45 证据与边界、§3 负向清单 16→20、§8 核对清单、新增 §13）；**未改** `include/cxx14/memory/**`、`include/cxx14/detail/memory/**`、`include/cxx14/detail/platform/**`、`detail/container/**`、`detail/error/**`、既有测试/负向、`tests/CMakeLists.txt`、`tools/**`、其它模块文件 |
| 独立构建/验证目录 | `/tmp/cxx14-118b4/`（`gtest/` 自建 `libgtest.a`/`libgtest_main.a`；`probes/` 探针源码与输出；`run/` 严格档可执行；`build/` 独立 CMake/Ninja 构建目录；未触碰共享构建目录） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 结构性 N/A：memory 公开面与实现层对三族均无应修而未修项——① 标准属性：memory 自身 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`/`CXX14_NORETURN` 0 命中，`CXX14_NORETURN`→`[[noreturn]]` 的唯一消费点在 error 模块 `detail/error/throw_helpers.hpp:69-71`（memory 的分配失败路径 `allocator.hpp:119/124/203` 间接调用 `__throw_bad_alloc`），不属 memory 误用；② 对齐：C++14 档 `CXX14_ALIGNOF` 已映射 `alignof`，over-aligned 分支（`alignof(T) > alignof(long double)`）与 `align()`、`allocator_traits::max_size` 的 `noexcept` 均与 GCC 6.4 一致，`alignas(32..512)` 分配实测对齐；③ TLS：标准无 TLS 接口、实现无内部 TLS 载体、无缺口可补，不新增公开 TLS API；修复 0 行 |
| **P1 / P1-B** | **0** | 无 C++98 可近似但本轮未做项；三族不适用/边界均登记 B（B-1.1.8-1..3 + 既有 B 行），不用 `private`/空实现/伪消费伪造可选设施 |
| **P2** | **3** | ①新增/补齐 C++14 正向证据 TU（扩为 6 TEST：对齐/异常规范/TLS/属性哨兵）；②新增 C++14 负向 4 条（16→20）；③同步 `docs/test-contract/memory.md`（§0/§1/§3/§8/§13）与本报告 |
| **B 类边界** | 既有 10 项不变 + **新增 3 项登记** | **B-1.1.8-1** 标准属性零消费点（memory 公开面不伪造 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`；`-Werror` 哨兵锁定）；**B-1.1.8-2** TLS：公开面无 `thread_local` API、实现无内部载体，C++14 用户自建、C++98 无载体（探针）；**B-1.1.8-3** `aligned_storage` 1..256 对齐桶组合边界（`allocate_shared`/`make_shared` 对 `alignas(512)` 硬错；owner=type_traits/smart_ptr，memory 自身 `allocator` 支持 `alignas(512)`，跨模块交接 §8） |
| **C 类（明确不提供）** | 1 项（不变） | `allocator_traits::rebind_alloc`（C++14 alias template，C++98 不可诚实模拟；负向 #1 既有） |
| **D 类（更晚标准接口）** | 1 项（不变） | C++17/20/23 后续接口（负向 #2–#9 既有） |

- **P0 = 0 判定依据（范围 §5）**：① 标准属性——grep 证明 memory 公开面/实现层 0 消费点，`-Werror` 严格档下完整使用公开面无诊断；无 `[[deprecated]]` 废弃成员、无 `[[carries_dependency]]` 顺序依赖消费点（C++14 [util.dynamic.safety] 仅 `get_pointer_safety() noexcept` 与 4 个非 `noexcept` GC 钩子，均已与 GCC 6.4 对齐并由正/负向锁定）；② 对齐——`alignof(T) > alignof(long double)` 走 `__aligned_alloc` 手工对齐且 `max_size()` 扣减头部（`allocator.hpp:106-138, 206, 219, 233`），C++14 档宏展开为标准 `alignof`/`alignas`；`align()` 为标准 `noexcept`；`pointer_traits<T*>::pointer_to` 与 `allocator_traits::max_size` 的 `noexcept` 与 GCC 6.4 一致；③ TLS——无公开 TLS 语义可错、无内部 TLS 载体；不新增公开 TLS API（范围 §5 明确不新增）。
- **范围对照**：`接口属性审查范围.md` §5 三族逐项落实；`docs/1.1.8计划书.md` memory 任务完成（审计 + 正/负证据 + 契约/报告 + 本机验证）；`docs/铁面测试规范.md` R1–R16 与 `tests/cxx14/README.md` 约束全部遵守（§7）。
- **1.1.6 / 1.1.7 语义保持**：库头 0 改动（`git diff --stat -- include/cxx14/memory include/cxx14/detail/memory` 为空）；1.1.6 constexpr/字面性口径（`pointer_safety`、`allocator_arg_t`）与宿主 `std::pointer_safety` 可选设施/不依赖不比对口径原样保持；1.1.7 virtual/override/final 结论保持；1.1.5 异常规范契约（`align()`/`get_pointer_safety()`/`pointer_to`/`max_size` 的 `noexcept`，GC 钩子非 `noexcept`）不变。
- **前序 worker 审阅**：w118-4 的 scratch 探针 `probe_mem118_fix.cpp:112` 曾误断 `noexcept(cxx14::declare_reachable(...))`（与 GCC 6.4 相反），旧二进制 `probe_mem118_g++` 保留 `FAIL ...probe_mem118.cpp:112`；其随后在 `probe_mem118.cpp:112` 纠正为 `!noexcept(...)` 并重建。本轮复核确认纠正方向正确（GCC 6.4 `<memory>:131-142` 4 钩子无 `noexcept`、`:147` `get_pointer_safety() noexcept`），用纠正后源重编 g++/clang++/`-m32` 均 `fails=0`，并以正/负向测试双向锁定（§2.1 第 8/11 项）。

## 1. 范围、口径与基线

- **依据**：`接口属性审查范围.md` §5（1.1.8 标准属性/对齐/TLS 专章）；`docs/1.1.8计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`；`docs/test-contract/memory.md`；`docs/验证/1.1.6/memory.md`、`docs/验证/1.1.7/memory.md`（前序基线）；`third_party/gcc-6.4/`（唯一参照基准）。
- **口径**：**P0** = 公开面/库头中标准属性误用或伪消费、对齐错误或 over-aligned 假承诺、TLS 语义错误/未登记缺口、破坏 C++98/严格档兼容；**P1** = C++98 可近似但本轮未做；**B** = 标准/编译器/平台边界或本模块无适用项（不写成 A、不伪造）；**P2** = 测试/契约/文档；**C/D** = 明确不提供/更晚标准接口。
- **环境**：Ubuntu 26.04.1 LTS x86_64（`Linux 7.0.0-31-generic`）；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`；`cmake 4.2.3`、`ninja 1.13.2`。严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`（C++14 TU）；C++98 单元目标经独立 Ninja 构建（构建层 `-std=c++98` + SYSTEM gtest 头）。GCC 6.4 仅作仓库源码参照，未实机运行。
- **T0/T1 依赖**（只读引用，未改共享平台头）：
  - `include/cxx14/detail/platform/compiler/attributes.hpp`（lead/T0 维护）：`:57-62` C++14 分支 `CXX14_ALIGNAS(n)`→`alignas(n)`、`CXX14_ALIGNOF(T)`/`CXX14_ALIGNOF_DIRECT(T)`→`alignof(T)`、`CXX14_NORETURN`→`[[noreturn]]`；C++98 走 `__attribute__((aligned(n)))`/`__alignof__(T)`/`__attribute__((noreturn))`。memory 公开头/实现层 0 引用这些宏（仅 `detail/container/allocator.hpp` 使用 `CXX14_ALIGNOF`，属 container 写域）。
  - `include/cxx14/detail/error/throw_helpers.hpp:69-71`（error 模块）：`CXX14_NORETURN inline void __throw_bad_alloc() { CXX14_DETAIL_ERROR_THROW(::std::bad_alloc()); }`；`CXX14_DETAIL_ERROR_THROW` 在异常开启时 `throw`、`-fno-exceptions` 时 `CXX14_BUILTIN_ABORT()`（`:33-35`）；`detail/container/throw_helpers.hpp:64` 转发，`allocator.hpp` 的 over-aligned 上界/分配失败路径调用（`:119/:124/:203`）。
- **前序基线事实**（未改，摘录）：公开头 2 个（合计 183 行）；`tests/cxx14/memory/` 1.1.7 后 5 TU / 22 TEST（本任务前仓库另有未跟踪的 `memory_cxx14_align_noreturn_test.cpp` 4 TEST 草案，未入契约计数）；`tests/unit/memory/` 12 主 TU + 1 辅助 TU / 87 TEST；`tests/negative/memory/` 1.1.7 后 16 条；契约 45 行（A 33 / B 10 / C 1 / D 1）；契约标记 161 个 / 15 文件。

## 2. 审计：标准属性 / 对齐 / TLS

### 2.1 方法与原始证据（全部本机真实执行）

1. **公开/实现层 grep**（`include/cxx14/memory/**` + `include/cxx14/detail/memory/**`）：`[[noreturn]]`=0、`[[deprecated`=0、`[[carries_dependency`=0、`CXX14_NORETURN`=0、`CXX14_ALIGNAS`=0、`CXX14_ALIGNOF`=0、`alignas`=0、`alignof`=0、`thread_local`=0、`__thread`=0。`noexcept` 19 行（含 include 路径与注释；真实声明均经 `CXX14_DETAIL_NOEXCEPT`，该宏 14 行）：`detail/memory/pointer_safety.hpp:11/:24/:51-52/:57/:62/:66/:104-105/:107`、`uses_allocator.hpp:31/:40/:95/:100`、`allocator_traits.hpp:31/:297-300/:302`、`align.hpp:31/:37-39/:56`、`pointer_traits.hpp:31/:124-126/:128`。
   - 全仓 `include/cxx14`：`[[noreturn]]` 5 行 = `attributes.hpp:39/:61` 宏映射 + 注释 `attributes.hpp:57`、`error/exception.hpp:17`、`concurrency/future.hpp:602`；`[[deprecated`/`[[carries_dependency` 0 行；`thread_local` 仅 `concurrency/thread.hpp:72` 注释（“`thread_local`/C++17 接口不做”）；`__thread` 仅 win32 `gthread.hpp` 中 `__threadid` 等标识符前缀（非 TLS 变量）。memory 公开面**无内部宏/detail 名消费**（purity R14=0）。
2. **T0 宏映射确认**：`attributes.hpp:57-62` C++14 分支（`CXX14_TT_CXX14`）将 `CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT`/`CXX14_NORETURN` 映射为标准 `alignas`/`alignof`/`alignof`/`[[noreturn]]`；C++98 走扩展。memory 侧唯一对齐宏用户是 container 写域的 `detail/container/allocator.hpp`（`:103/:206/:209/:219/:233/:234`），C++14 档即标准 `alignof` 拼写；本轮未改共享头。
3. **属性消费点与 `__throw_bad_alloc`**：memory 公开面/实现层无 `[[noreturn]]` 声明点；GCC 6.4 `memory`/`allocator`/`alloc_traits`/`ptr_traits`/`uses_allocator`/`stl_*` 亦无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`。分配失败/越界路径经 `allocator.hpp` 调用 `__throw_bad_alloc`（`:69-71` 带 `CXX14_NORETURN`）——这是 memory 组合面唯一间接的 `[[noreturn]]` 消费，属 error 模块实现；严格档 C++14（`[[noreturn]]` 生效）全部构建 0 诊断。
4. **GCC 6.4 对照**：`third_party/gcc-6.4/include/c++/6/memory:118-147`：`enum class pointer_safety { relaxed, preferred, strict };`、`declare_reachable(void*) { }`、`undeclare_reachable(_Tp* p) { return p; }`、`declare_no_pointers(char*, size_t) { }`、`undeclare_no_pointers(char*, size_t) { }`（4 钩子均**无** `noexcept`）、`inline pointer_safety get_pointer_safety() noexcept { return pointer_safety::relaxed; }`；`bits/align.h` `align(...) noexcept`（GCC 6.4 `<memory>:115`）；`bits/alloc_traits.h:366/:495` `max_size(...) noexcept`；`bits/ptr_traits.h:141` `pointer_traits<T*>::pointer_to` `noexcept`（主模板不标）；`ext/new_allocator.h` over-aligned 分配分支。宿主 libstdc++ 15 的 GC 钩子/`get_pointer_safety` 异常规范同形（仅作标准强制语义补充对照，不作基准）。
5. **主探针对齐/异常规范**（`/tmp/cxx14-118-worker4/probe_mem118.cpp`，已纠正方向；本轮用严格档重编并运行，输出存 `/tmp/cxx14-118b4/probes/probe_mem118_{g++,clang++}.out`）：g++/clang++ 输出**逐字节一致**、`fails=0`：
   ```
   == allocator over-aligned ==
     A32    align= 32 sizeof= 32 max_size=576460752303423486
     A64    align= 64 sizeof= 64 max_size=288230376151711742
     A128   align=128 sizeof=128 max_size=144115188075855870
     A256   align=256 sizeof=256 max_size=72057594037927934
     double align=  8 sizeof=  8 max_size=2305843009213693951
   == align() helper ==
   == noexcept checks ==
   == allocate_shared over-aligned ==
   fails=0
   ```
   探针断言（源码 `:22-62`、`:73-101`、`:103-124`）：over-aligned 分配地址满足 `alignof(T)`、`allocate(0)` 可释放、`allocate(max_size())` 抛 `bad_alloc`、`allocator_traits::construct/destroy` 在 over-aligned 存储上地址正确、`new_allocator` 直达路径对齐；`align()` 对 64/256 成功并更新 `ptr`/`space`，空间不足/非 2 幂/0 返回空且**不改参数**；`noexcept` 断言：`allocator<int>()`/拷贝、`a.max_size()`、`traits::max_size(a)`、`get_pointer_safety()`、`pointer_traits<int*>::pointer_to`、`align(8,1,...)` 为 `noexcept`，`!noexcept(declare_reachable(...))`；`allocate_shared<A64>` 地址 64 对齐。`-m32` 重编运行 `fails=0`（`A32..A256`、`double align=4`，`max_size` 减半，输出见 `/tmp/cxx14-118b4/probes/probe_mem118_g++_m32.out`）。
6. **宽对齐 `alignas(512)`/`alignas(4096)` + `align()` 探针**（`/tmp/cxx14-118b4/p512.cpp`，严格档 g++ 运行）：
   ```
   alloc512 mod=0 max=36028797018963966
   alloc4096 mod=0 max=4503599627370494
   align4096 ok=1 mod=0
   ```
   即 `allocator<alignas(512)>::allocate(2)` 地址 512 对齐、`max_size()=(SIZE_MAX-512-sizeof(void*))/512=36028797018963966`；`new_allocator<alignas(4096)>::allocate(1)` 4096 对齐；`align(4096, 8, ...)` 在 9000 字节缓冲内成功返回 4096 对齐地址。（对齐 512/4096 上界超 `aligned_storage` 256 桶但 `allocator`/`new_allocator`/`align` 仅做地址算术与 `malloc`/`operator new`，不受桶限制；`allocate_shared` 组合路径见第 8 项与 §8。）
7. **over-aligned 工厂边界探针**（`/tmp/cxx14-118-worker4/probe_overnew.cpp`；两编译器输出一致）：`make_unique mod64=48 make_shared mod64=0 allocate_shared mod64=0`——`cxx14::allocate_shared<A64>` 与 `make_shared<A64>` 地址 64 对齐；`make_unique<A64>` 走 `::new`，C++14 无 aligned-new，地址不保证对齐（`mod64=48`），与 GCC 6.4 C++14 同属标准/编译器边界，owner=smart_ptr（§8）。
8. **`aligned_storage` / `max_align_t` 对照探针**（`/tmp/cxx14-118-worker4/probe_cxx14_align.cpp`，严格档 g++ / clang++ / `-m32`）：
   - x86_64（g++；clang++ 仅 `std::allocate_shared<A64> mod64` 宿主值不同）：`cxx14::max_align_t align=16 size=48` vs `std::max_align_t align=16 size=32`；`AS<64,64>`=64/64、`AS<16,64>`=64/64、`AS<128,8>`=128/8、`AS<1,64>`=64/64；`AS<16>` 默认 16/16 与 std 同；`AS<64>` 默认 align=16 与 std 同；`rebind_traits<A64> align64=1`；`cxx14::allocate_shared<A64> mod64=0`（两编译器）。
   - `-m32`：`cxx14::max_align_t align=16 size=32` vs `std::max_align_t align=16 size=48`；`alignof(long double)=4`；`AS<16>` 默认 align=4 vs std 16、`AS<64>` 默认 align=4 vs std 16（`aligned_storage` 默认对齐差异，owner=type_traits）；显式对齐 `AS<64,64>` 等仍正确。
   - 结论：`max_align_t` 的 size/align 与 `aligned_storage` 默认对齐属 cstddef/type_traits 实现定义边界（1.1.8 其它模块报告处理）；memory 自身对齐面不受影响，跨模块交接 §8。
9. **TLS 探针**：正向由新 TU `MemoryCxx14Tls.ThreadLocalStorageCarriesIndependentMemoryObjects` 锁定（`thread_local cxx14::pointer_safety`、`thread_local cxx14::allocator<int>`、`thread_local` 每线程计数：主/子线程地址不同、子线程计数从 0 起、主线程保持原值、子线程独立分配地址可用）；C++98 探针（`/tmp/cxx14-118b4/probes/tls98_a.cpp`/`tls98_b.cpp`，`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors`）：`thread_local cxx14::pointer_safety` → g++ `identifier ‘thread_local’ is a keyword in C++11 [-Werror=c++11-compat]` + `‘thread_local’ does not name a type`、clang++ `unknown type name 'thread_local'`（+级联）；`__thread cxx14::pointer_safety`（动态初始化）→ g++ `non-local variable ‘g_tls_ps’ declared ‘__thread’ needs dynamic initialization`、clang++ `initializer for thread-local variable must be a constant expression`（均 rc=1）→ C++98 无 TLS 载体（B-1.1.8-2）。
10. **`-fno-exceptions` 探针**（`/tmp/cxx14-118-worker4/probe_noexc.cpp`，只 include `cxx14/memory/allocator.hpp`；严格档 + `-fno-exceptions`）：g++/clang++ 均输出 `noexc-memory-ok` rc=0（`alignas(64)` 分配/释放可用，不依赖异常机制）。（未测 `__throw_bad_alloc` 在 `-fno-exceptions` 下 abort 的死亡路径；该路径由 error 模块 `CXX14_DETAIL_ERROR_THROW`→`CXX14_BUILTIN_ABORT` 实现，见 §9 未执行声明。）
11. **新增 4 条 C++14 负向实测诊断**（`-std=c++14 -Iinclude -c`，`NEG-EXPECT` 命中且 `NEG-LINE` ±3 内）：
    - `neg_memory_gc_hook_not_noexcept.cpp`（`NEG-LINE` 19，诊断 18 行）：g++ `error: static assertion failed: GC hook must not be noexcept (GCC 6.4 memory:131)`；clang++ `error: static assertion failed due to requirement 'noexcept(cxx14::declare_reachable(static_cast<void *>(0)))': GC hook must not be noexcept (GCC 6.4 memory:131)`。
    - `neg_memory_get_pointer_safety_noexcept_revoked.cpp`（`NEG-LINE` 18，诊断 17 行）：g++ `error: static assertion failed: get_pointer_safety must be noexcept (GCC 6.4 memory:147)`；clang++ `static assertion failed due to requirement '!noexcept(cxx14::get_pointer_safety())'`。
    - `neg_memory_alignas_non_power_of_two.cpp`（`NEG-LINE` 17）：g++ `error: requested alignment ‘3’ is not a positive power of 2`；clang++ `error: requested alignment is not a power of 2`。
    - `neg_memory_allocate_shared_align_over_256_bucket.cpp`（`NEG-LINE` 25）：g++ `include/cxx14/type_traits/type_traits.hpp:5559:8: error: invalid use of incomplete type ‘struct cxx14::detail::aligned_storage_impl<512, 512>’` + `include/cxx14/detail/platform/support/aligned_buffer.hpp:36:67: error: no type named ‘type’ in ‘struct cxx14::aligned_storage<512, 512>’`；clang++ `include/cxx14/type_traits/type_traits.hpp:5559:26: error: implicit instantiation of undefined template 'cxx14::detail::aligned_storage_impl<512, 512>'`。
    - 对照探针（`/tmp/cxx14-118b4/p512s.cpp`，`make_shared<A512>`）同样在 `type_traits.hpp:5559`/`aligned_buffer.hpp:36` 硬错（g++/clang++ rc=1），确认桶边界归属 type_traits/smart_ptr 而非 memory 分配器（§8）。
12. **既有测试/契约回归**：`tests/cxx14/memory/` 其余 5 TU、`tests/unit/memory/` 12 主 TU、既有 16 条负向均未改并重跑通过（§7）。
13. **审阅结论（scratch + 既有未跟踪测试）**：w118-4 曾留下未跟踪的 `memory_cxx14_align_noreturn_test.cpp`（4 TEST，无 `CONTRACT:` 标记，覆盖 over-aligned 32/64/128/256、`align()`、异常规范、属性哨兵，缺 TLS/512 宽对齐/`allocate_shared` 组合）；本轮补齐为 6 TEST（新增 `MemoryCxx14Tls`、`AllocateSharedOverAlignedThroughAllocatorPath`、512 宽对齐与 `align()` 宽对齐、`alignas(4096)`），修正一处 `-Werror=dangling-else`（`if (z != 0)` 未加括号）与 `unique_ptr` 复制初始化错误（改直接初始化），并加 19 条 `CONTRACT:` 标记；同时新增 4 条负向。scratch 探针方向错误已按 §0「前序 worker 审阅」纠正后使用。

### 2.2 逐项结论

| 族 | 公开面/实现层事实 | 判定 | 证据 |
|---|---|---|---|
| 标准属性 `[[noreturn]]` | memory 0 声明点；分配失败路径间接调用 error 模块 `__throw_bad_alloc`（`CXX14_NORETURN`）；严格档 C++14 0 诊断 | 不适用/间接消费；0 修复 | §2.1 第 1/3 项；`ExceptionSpecificationsMatchGCC64Reference`、`PublicSurfaceIsUsableWithoutAttributeConsumption` |
| 标准属性 `[[deprecated]]` | memory 0 命中；C++14 [util.dynamic.safety]/[allocator] 无废弃成员；1.1.6/1.1.7 未引入 | 不适用；B-1.1.8-1 | §2.1 第 1 项；`PublicSurfaceIsUsableWithoutAttributeConsumption` |
| 标准属性 `[[carries_dependency]]` | memory 0 命中；无 `memory_order_consume`/依赖链消费点 | 不适用；B-1.1.8-1 | §2.1 第 1 项 |
| 对齐 `alignas`/`alignof` | C++14 档 `CXX14_ALIGNOF`→`alignof`；over-aligned 分支按标准拼写生效；`alignas(32..512)` 分配对齐实测；非 2 幂 `alignas` 编译期拒绝 | 合规；0 修复 | §2.1 第 5–8/11 项；`OverAlignedTypesThroughAllocatorPaths`、`AlignHelperStandardAlignmentsAndBoundaries`、负向 #19 |
| 对齐 `aligned_storage`/`max_align_t` | memory 不经 `aligned_storage`/`max_align_t`；`allocate_shared<alignas(512)>` 经 `aligned_buffer.hpp:36` 触及 1..256 桶硬错（owner=type_traits/smart_ptr）；`allocator` 自身支持 512/4096 | 跨模块边界；B-1.1.8-3 + §8 | §2.1 第 6/8/11 项；`AllocateSharedOverAlignedThroughAllocatorPath`、负向 #20 |
| 对齐 `operator new`/over-aligned | `__aligned_alloc` 手工对齐 + `max_size()` 扣减 + `allocate(max_size())` bad_alloc；`make_unique<alignas(64)>` 不保证对齐（C++14 无 aligned-new，owner=smart_ptr） | memory 合规；工厂边界 B/§8 | §2.1 第 5–7 项；`OverAlignedTypesThroughAllocatorPaths` |
| 异常规范 | `align()`、`get_pointer_safety()`、`pointer_traits<T*>::pointer_to`、`allocator_traits::max_size` 为 `noexcept`；4 个 GC 钩子按 GCC 6.4 非 `noexcept`；主模板 `pointer_to` 不标 | 合规；0 修复 | §2.1 第 4/5/11 项；`ExceptionSpecificationsMatchGCC64Reference`、负向 #17/#18 |
| TLS `thread_local` | 公开面无 TLS 接口、实现无内部 TLS 载体；C++14 用户自建每线程实例独立；C++98 无载体 | 不适用/无缺口；B-1.1.8-2 | §2.1 第 9 项；`ThreadLocalStorageCarriesIndependentMemoryObjects` |

## 3. P0 判定与修复

- **P0 = 0 项**：逐项审计未发现应修而未修的公开面/实现层缺陷。库头 0 改动（`git diff --stat -- include/cxx14/memory include/cxx14/detail/memory` 为空）；`include/cxx14/**` 全部未改。
- **既有实现已合规的关键点**（本轮只锁定、不修改）：
  - `detail/container/allocator.hpp:106-138` over-aligned 分配/释放与 `:206/:219/:233-234` `alignof` 分支（`CXX14_ALIGNOF` 在 C++14 档即 `alignof`）；
  - `detail/memory/align.hpp:56` `align(...) CXX14_DETAIL_NOEXCEPT`（C++14 即 `noexcept`；非 2 幂/0 文档化边界）；
  - `detail/memory/pointer_traits.hpp:128` `<T*>` 特化 `pointer_to` `noexcept`、主模板不标（GCC 6.4 同）；
  - `detail/memory/allocator_traits.hpp:302` `max_size(...) CXX14_DETAIL_NOEXCEPT`；
  - `detail/memory/pointer_safety.hpp:79/:86/:93/:99` 4 钩子非 `noexcept`、`:107` `get_pointer_safety() CXX14_DETAIL_NOEXCEPT`。
- **P0 修复 = 0**：无需修改库源码；未新增公开 TLS API、未伪造属性消费点、未新增宏。

## 4. 测试变更

### 4.1 正向 TU：`tests/cxx14/memory/memory_cxx14_align_noreturn_test.cpp`（新增/补齐，556 行）

- 结构：3 test cases / 6 TEST / 27 `static_assert` / 97 `EXPECT_*`/`ASSERT_*` / 19 条 `CONTRACT:` 标记；含 `#include <gtest/gtest.h>` + 公开聚合头 `<cxx14/memory/memory.hpp>` + 标准头（`<cstddef>/<new>/<thread>/<type_traits>` 等），0 内部宏/detail 名/条件编译（purity R1–R16 全 0）。
- TEST 清单（行号为当前文件）：
  - `:180` `MemoryCxx14Align.OverAlignedTypesThroughAllocatorPaths`（标记 #4/#5/#10）：`alignas(32/64/128/256/512)` 经 `allocator`/`new_allocator`/`allocator_traits` 分配地址满足 `alignof(T)`；`allocate(0)`；`allocate(max_size())` 抛 `bad_alloc`；`construct/destroy` 在 over-aligned 存储；512 宽对齐。
  - `:224` `MemoryCxx14Align.AlignHelperStandardAlignmentsAndBoundaries`（#30）：`align()` 在 `alignas(4096)` 缓冲内 512/1024/2048/4096 宽对齐成功；空间不足/非 2 幂/0/回绕返回空且不改参数；精确贴合。
  - `:335` `MemoryCxx14Align.ExceptionSpecificationsMatchGCC64Reference`（#26/#27/#30/#39/#45）：`noexcept(align)`、`noexcept(get_pointer_safety())`、`!noexcept(declare_reachable/undeclare_reachable/declare_no_pointers/undeclare_no_pointers)`、`noexcept(pointer_traits<T*>::pointer_to)`、主模板 `pointer_to` 无 `noexcept`、`noexcept(allocator_traits::max_size)`、`noexcept(allocator_arg_t())`、`allocator_arg` 类型/常量表达式。
  - `:389` `MemoryCxx14Align.AllocateSharedOverAlignedThroughAllocatorPath`（#4/#10）：`allocate_shared<alignas(32/64/128/256)>` 地址对齐、`make_shared` 对齐、`rebind_traits<A64>` 分配对齐。
  - `:411` `MemoryCxx14Tls.ThreadLocalStorageCarriesIndependentMemoryObjects`（#45）：`thread_local cxx14::pointer_safety`/`thread_local cxx14::allocator<int>`/`thread_local` 计数每线程独立，`std::thread` 子线程与主线程隔离、子线程独立分配释放。
  - `:476` `MemoryCxx14Attr.PublicSurfaceIsUsableWithoutAttributeConsumption`（#31/#32/#34/#38/#39/#41/#45）：`-Werror` 下完整调用 `addressof`/`uninitialized_fill`/`uses_allocator`/`allocator_arg`/`make_unique`/GC 钩子/`pointer_safety` 等公开面，作为属性零消费哨兵。
- 严格档结果：g++ 15.2.0 与 clang++ 22.1.2 各 6/6 PASS（3 test cases），0 告警（§7）。

### 4.2 负向 4 条（`tests/negative/memory/`，`NEG-STD: c++14`）

| # | 文件 | 行数 | NEG-LINE | 锁定契约点 | 诊断（g++ / clang++） |
|---|---|---|---|---|---|
| 17 | `neg_memory_gc_hook_not_noexcept.cpp` | 21 | 19（诊断 18 行） | 4 GC 钩子按 GCC 6.4 非 `noexcept`（反命题必失败） | `static assertion failed: GC hook must not be noexcept (GCC 6.4 memory:131)` / `static assertion failed due to requirement 'noexcept(cxx14::declare_reachable(static_cast<void *>(0)))'` |
| 18 | `neg_memory_get_pointer_safety_noexcept_revoked.cpp` | 20 | 18（诊断 17 行） | `get_pointer_safety()` 为 `noexcept`（反命题必失败） | `static assertion failed: get_pointer_safety must be noexcept (GCC 6.4 memory:147)` / `static assertion failed due to requirement '!noexcept(cxx14::get_pointer_safety())'` |
| 19 | `neg_memory_alignas_non_power_of_two.cpp` | 19 | 17 | `alignas(N)` 非 2 幂编译期拒绝 | `requested alignment ‘3’ is not a positive power of 2` / `requested alignment is not a power of 2` |
| 20 | `neg_memory_allocate_shared_align_over_256_bucket.cpp` | 28 | 25 | `allocate_shared<alignas(512)>` 超 `aligned_storage` 256 桶硬错（B 边界，跨模块） | `type_traits.hpp:5559` incomplete `aligned_storage_impl<512,512>` + `aligned_buffer.hpp:36` / `implicit instantiation of undefined template 'cxx14::detail::aligned_storage_impl<512, 512>'` |

负向 16 → 20；两编译器 `run_negative_tests.py --module memory` 均 **20/20 PASS，FAIL 0**（§7）。`NEG-EXPECT` 措辞无关、`NEG-LINE` 行内定位、无平台/编译器条件、无内部宏。

### 4.3 既有测试

- `tests/cxx14/memory/` 既有 5 TU（22 TEST）+ 新 TU（6 TEST）= 6 TU / 28 TEST；`tests/unit/memory/` 12 主 TU + 1 辅助 TU / 87 TEST；既有负向 16 条；全部未改并重跑通过。
- `tests/integration/` 跨模块断言未改。

## 5. B 类边界与 C 类

- **既有 B 行（10 项）不变**：#5 `allocator::max_size`（K1/K2）、#10 `new_allocator`（GNU 扩展）、#16 `is_always_equal`、#24/#25 `__alloc_rebind`/`__alloc_traits` 扩展名、#28 `pointer_traits` 模板指针 `element_type`（K3）、#29 `__ptr_rebind`、#36 `uninitialized_default_n`、#37 `destroy` 扩展、#40 `cxx14::memory::` 别名组织、#41 `make_unique` 工厂；边界描述未改，仅 #4/#5/#10/#26/#27/#30/#39/#45 的「测试用例/边界/异常保证」列追加 1.1.8 证据。
- **新增 B 登记 3 项**（文档化，不新增契约行、不伪造）：
  - **B-1.1.8-1 标准属性零消费点**：memory 公开面/实现层无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 消费点；`[[noreturn]]` 仅经 error 模块 `__throw_bad_alloc` 间接生效。不伪造公开属性声明；`-Werror` 下公开面哨兵锁定。证据：§2.1 第 1/3 项、`PublicSurfaceIsUsableWithoutAttributeConsumption`。
  - **B-1.1.8-2 TLS 无公开 API/无内部载体**：标准不要求、实现无 TLS 状态；不新增公开 TLS API；C++14 用户可用 `thread_local` 自建每线程实例（新 TU 锁定），C++98 无载体（`tls98_a/b` 探针）。证据：§2.1 第 9 项、`ThreadLocalStorageCarriesIndependentMemoryObjects`。
  - **B-1.1.8-3 `aligned_storage` 1..256 对齐桶组合边界（跨模块）**：`allocate_shared<alignas(512)>`/`make_shared<alignas(512)>` 在 `aligned_buffer.hpp:36` → `aligned_storage<512,512>` 实例化期硬错；memory 自身 `allocator`/`new_allocator`/`align` 对 `alignas(512)`/`alignas(4096)` 正常。owner=type_traits/smart_ptr；负向 #20 锁定当前诚实拒绝，若对齐桶扩展需同步复核。证据：§2.1 第 6/8/11 项、`AllocateSharedOverAlignedThroughAllocatorPath`。
- **C 类 1 项**：`allocator_traits::rebind_alloc`（C++14 alias template，C++98 不可诚实模拟；负向 #1 既有；`__alloc_rebind`/`rebind_traits` 替代）。
- **D 类 1 项**：C++17/20/23 后续接口（`destroy_at`/`uninitialized_move`/`uninitialized_default_construct`/`launder`/`align_val_t`/`to_address`/`uses_allocator_construction_args`/`allocate_bytes`；负向 #2–#9 既有）。

## 6. P1/P2 与文档交接

- **P1 = 0**：三族无 C++98 可近似未做项；TLS 不新增公开 API（范围 §5 明确要求）。
- **P2 = 3**：
  1. 正向 TU：`tests/cxx14/memory/memory_cxx14_align_noreturn_test.cpp`（556 行 / 6 TEST / 19 `CONTRACT:` 标记；从 4 TEST 草案补齐 TLS、512 宽对齐、`allocate_shared` 组合、属性哨兵）。
  2. 负向：新增 4 条 `NEG-STD: c++14` 用例（#17–#20）。
  3. 文档：`docs/test-contract/memory.md` 更新（§0 计数/口径、§1 行 #4/#5/#10/#26/#27/#30/#39/#45、§3 负向 16→20、§8 核对清单、新增 §13）；新建本报告 `docs/验证/1.1.8/memory.md`。
- **契约对账**：`check_contract_refs.py --repo . --module memory` → 契约 1 个、A/B 行 43、B 边界行 0、标记 **180 个 / 16 文件**（1.1.7 基线 161/15；新增 TU 19 条），5/5 PASS；未新增/删除契约行（仍 45 行，A 33 / B 10 / C 1 / D 1）。
- **共享文件与其它模块**：`docs/test-contract/memory.md` 与本报告为 memory 模块文档写域内修改；未改 `tools/**`、`tests/CMakeLists.txt`、`include/cxx14/**`、其它模块文档/测试；跨模块发现写 §8 交接 lead。

## 7. 验证与证据

> 全部为本机真实执行（2026-12-22）；命令中 `$G` = `/tmp/cxx14-118b4/gtest`（自建 gtest 1.8.1 静态库 `libgtest_main.a`/`libgtest.a`）。

1. **严格档 C++14 全套（两编译器）**：
   ```bash
   for f in tests/cxx14/memory/*_test.cpp; do
     g++/clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread \
       -Iinclude -Ithird_party/googletest/include $f $G/libgtest_main.a $G/libgtest.a -o exe
     ./exe
   done
   ```
   结果：6 TU × 2 编译器 = 12 构建全部 rc=0、0 告警；每编译器 **28/28 TEST PASS**：`align_noreturn` 6、`constexpr_auto` 3、`explicit_traits` 2、`special_members` 4、`virtual_final` 5、`memory_noexcept` 8。
2. **负向**：
   ```bash
   python3 tools/run_negative_tests.py --repo . --module memory --cxx g++
   python3 tools/run_negative_tests.py --repo . --module memory --cxx clang++
   ```
   结果：两编译器均 `20 项，FAIL 0 项`（16 既有 + 4 新增全 PASS）。
3. **独立构建 + ctest（memory 目标）**：
   ```bash
   cmake -S . -B /tmp/cxx14-118b4/build -G Ninja -DCMAKE_BUILD_TYPE=Release   # rc=0
   ninja -C /tmp/cxx14-118b4/build <18 个 memory 测试目标>                    # rc=0，0 warning/error
   ctest --test-dir /tmp/cxx14-118b4/build -R memory --output-on-failure        # 18/18 PASS
   ```
   结果：`100% tests passed, 0 tests failed out of 18`；标签 `cxx14_module_memory` 18、`cxx14_public` 18、`cxx14_std14` 6。18 = 12 个 `tests/unit/memory/` 主 TU（87 TEST）+ 6 个 `tests/cxx14/memory/` TU（28 TEST）。
4. **契约 / 纯净度 / 包含 / 空白**：
   ```bash
   python3 tools/check_contract_refs.py --repo . --module memory   # 5/5 PASS；180 标记 / 16 文件
   python3 tools/test_purity.py --repo . --module memory --gate    # 16/16 PASS；R1..R16=0
   python3 tools/check_test_includes.py --repo .                   # PASS（0 条细粒度/detail include）
   git diff --check                                                # rc=0
   git diff --stat -- include/cxx14/memory include/cxx14/detail/memory  # 空
   ```
5. **探针证据**：见 §2.1 第 5–11 项（`probe_mem118` g++/clang++ 输出一致 `fails=0`、`-m32` `fails=0`；`p512` 512/4096 对齐；`probe_overnew` `make_unique mod64=48`；`probe_cxx14_align` 的 `max_align_t`/`aligned_storage` 差异；`-fno-exceptions` `noexc-memory-ok`；C++98 TLS 失败；4 负向诊断）。
6. **既有测试回归**：`tests/cxx14/memory/` 既有 5 TU、`tests/unit/memory/` 87 TEST、既有 16 条负向经上述 ctest/负向脚本全绿。
7. **说明（诚实的失败/调整记录）**：直接以 `-std=c++98 -pedantic-errors` 编译单元测试源会被 gtest 1.8.1 头自身触发诊断；项目构建层以 SYSTEM 引入 gtest 头并按 `-std=c++98` 构建，故 unit 套件用 CMake/Ninja 独立构建验证（未改测试或构建配置）。新 TU 首次严格编译发现 `-Werror=dangling-else`（旧草案 `if (z != 0)`）与 `unique_ptr` 复制初始化错误，已修正后全绿。

## 8. 跨模块风险交接

| 发现 | 现象/证据 | owner / 交接 |
|---|---|---|
| `aligned_storage` 1..256 对齐桶 | `aligned_storage<512,512>` 未定义（`type_traits.hpp:5559` 仅特化 1/2/4/8/16/32/64/128/256）；`make_shared<A512>`、`allocate_shared<A512>` 在 `aligned_buffer.hpp:36` 实例化期硬错 | type_traits / smart_ptr / platform（`aligned_buffer.hpp`）；memory 自身 `allocator`/`align` 支持 `alignas(512)`/`4096`；负向 #20 锁定现状，桶扩展时需复核 |
| `make_unique` over-aligned | `make_unique<A64>` `mod64=48`（`::new` 路径；C++14 无 aligned-new） | smart_ptr（`make_unique` owner）；与 GCC 6.4 同属标准/编译器边界；memory 侧仅通过 #41 转发 |
| `max_align_t` 形态 | x86_64 `cxx14::max_align_t` size=48 vs std 32（align 均 16）；m32 size=32 vs std 48 | cstddef（1.1.8 模块报告）；不属 memory 写域 |
| `aligned_storage` 默认对齐 | m32 `cxx14::aligned_storage<16>` 默认 align=4（`alignof(long double)`）vs std 16 | type_traits（1.1.8 模块报告）；显式对齐桶 `AS<64,64>` 等正确 |
| `[[noreturn]]` 消费点 | `__throw_bad_alloc` 在 `detail/error/throw_helpers.hpp:69-71`；memory 分配失败路径间接调用 | error 模块（T0/error owner）；memory 无直接 `[[noreturn]]` 声明点 |
| `allocate_shared` 对齐 | `cxx14::allocate_shared<A64>` mod64=0（两编译器）；宿主 `std::allocate_shared<A64>` mod64 g++=16 / clang++=0（宿主实现定义，不作基准） | smart_ptr；1.1.8 其它模块已登记项可交叉引用 |
| attributes 平台头 | `attributes.hpp:57-62` C++14 映射已由 lead/T0 完成；memory 只读引用（0 直接宏引用） | lead/T0；未改 |
| TLS | memory 无 TLS 需求；全仓无 memory 相关 `thread_local` | 并发模块 `thread.hpp:72` 注释说明 C++17 接口不做；TLS 基建非 memory 职责 |

## 9. 结论

- **P0 = 0、P1 = 0**；memory 1.1.8 三族审查通过，库实现 0 改动；P2 三项完成（正向证据 TU、4 条负向、契约/报告同步）。
- **B 类登记**：新增 B-1.1.8-1（属性零消费点）、B-1.1.8-2（TLS 无 API/无载体）、B-1.1.8-3（`aligned_storage` 256 桶组合边界，跨模块）；既有 B 10 项不变；C 1 项、D 1 项不变；契约 45 行不变。
- **1.1.6/1.1.7 口径保持**：`pointer_safety` 仍按 GCC 6.4 `<memory>:118-147` 取值/异常规范/字面性口径，不依赖宿主可选 `std::pointer_safety`；1.1.7 virtual/override/final 结论不变；1.1.5 `noexcept` 契约不变。
- **未执行声明**：① GCC 6.4 未实机运行（仅 `third_party/gcc-6.4/` 源码对照）；② 未跑三机/Windows-MSVC/其它编译器矩阵；本机仅 x86_64 g++ 15.2.0、clang++ 22.1.2，`-m32` 仅覆盖 `probe_mem118`（`fails=0`）与既有 `probe_align_m32`/`probe_as_all_m32` 探针，未跑 32 位完整 gtest 套件；③ 未跑 `coverage_report.py`（无库代码改动，沿用历史口径与 1.1.7 基线）；④ 未跑全仓 ctest/全量门禁（仅 memory 18 目标与相关门禁）；⑤ 未跑 mutation/先红后绿；⑥ `-fno-exceptions` 仅验正常 over-aligned 分配/释放（`noexc-memory-ok`），未测 `__throw_bad_alloc` 的 abort 死亡路径（error 模块实现）；⑦ 未改 `include/cxx14/**` 与共享平台头，跨模块项已列 §8 移交 lead。
