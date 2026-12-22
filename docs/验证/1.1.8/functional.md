# functional 模块 1.1.8 审查报告（标准属性 / 对齐 / TLS）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.8 / **标准属性（`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`）、对齐（`alignas`/`alignof`/`aligned_storage`/`max_align_t`/over-aligned/`operator new`）、TLS（`thread_local`）** |
| 模块 | `functional`（公开头 8 个：`include/cxx14/functional/{functional,bind,function,function_objects,invoke,mem_fn,reference_wrapper,result_of}.hpp`，合计 19371 行；内部头 2 个：`detail/container/functional.hpp` 375、`detail/container/functional_hash.hpp` 258 行；`tests/**/functional/**`；`docs/test-contract/functional.md`）；**库改动仅 `include/cxx14/functional/function.hpp`（P0-1/P0-2，+104/−12 行）** |
| 任务 | `task-195`（1.1.8 审查线程池；owner `w118b-5`；与 `tests/functional` 其它 worker 的许可头改动隔离） |
| 分支 / 基线 | `ver118/integration` @ `069fe61a`（起点；工作区含 lead 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未建 worktree） |
| 审查日期 | 2026-12-22 |
| 参考 | `接口属性审查范围.md` §5；`docs/1.1.8计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`；`docs/test-contract/functional.md`；`docs/验证/1.1.6/functional.md`、`docs/验证/1.1.7/functional.md`（前序基线）；GCC 6.4 `third_party/gcc-6.4/include/c++/6/{functional,bits/functexcept.h,bits/c++config.h,bits/stl_function.h}`（C++14 分支，唯一基准）；宿主 std 仅作标准强制可观察语义补充；实现定义项锁 GCC 6.4 |
| 编译器 / 环境 | Ubuntu 26.04.1 LTS x86_64（`Linux 7.0.0-31-generic`）；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`；严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors -pthread`（C++14 TU）/ `-O2 -Wall -Wextra -Werror -pedantic-errors`（C++98 TU）；`-m32` 仅用于 i386 ABI 探针；`cmake 4.2.3`、`ninja 1.13.2` |
| 结论 | **P0 = 2（均已修，functional 写域内）**：① 空调用异常路径在 `-fno-exceptions` 下因裸 `throw` 编译硬错（GCC 6.4 经内部 `__throw_bad_function_call` + `_GLIBCXX_THROW_OR_ABORT` 转 `abort`）→ 新增内部 `cxx14::__throw_bad_function_call()`（`CXX14_NORETURN`，异常档 `throw`、`-fno-exceptions` 档 `abort`），9 档 `operator()` 改调；② over-aligned 可调用体/`bind` 结果经 `new`/`delete` 堆存储未按 `alignof(_Functor)` 对齐（`::operator new` 仅保证基础对齐，未对齐存储上构造/调用 UB）→ 复用 `detail::container::__aligned_alloc/__aligned_free`，按 `CXX14_ALIGNOF(_Functor) > CXX14_ALIGNOF(long double)` 分派，含异常安全释放配对；**P1 = 0**；**P2 = 4（已完成/登记）**；**B/C/D 行计数不变**（A 38 / B 16 / C 2 / D 2，共 58 行）；1.1.8 三族边界登记见 §5 |
| 测试 | 新增 `tests/cxx14/functional/functional_cxx14_align_tls_test.cpp`（578 行 / 7 TEST / 15 `static_assert` / 94 条 `EXPECT_*`·`ASSERT_*` / 7 条 `// CONTRACT` 标记覆盖 20 个契约行引用）；新增负向 `tests/negative/functional/neg_functional_overaligned_private_copy.cpp`（43 行，#22）、`neg_functional_overaligned_callable_required.cpp`（36 行，#23；均 `NEG-STD: c++14`）；`tests/cxx14/functional/` 7→**8 TU / 33→40 TEST**；`tests/negative/functional/` 21→**23 条**；`tests/unit/functional/` 14 TU / 111 TEST 不变 |
| 验证 | 两编译器严格档：新 TU **7/7 PASS**；修复前快照 g++ 严格档编译失败（12 error，`-Werror=aligned-new=`）且放宽告警后运行 **4 FAILED / 3 PASSED**、clang++ 运行 **2 FAILED / 5 PASSED**；既有 cxx14 7 TU / 33 TEST 两编译器 PASS；C++98 单元 **14 TU / 111 TEST** 两编译器 PASS；负向 **23/23 PASS**（g++ 与 clang++）；purity **16/16**；contract refs **5/5**（A/B 行 54、标记 198 个/22 文件）；独立 Ninja 构建 27 目标 + `ctest -R functional` **27/27**；多标准单头矩阵 **48/48**；i386/x86-64 ABI 探针 **8/8 exit 0**；`-fno-exceptions` 探针两编译器 PASS；ASan/LSan 两编译器 **7/7 PASS**。详见 §7 |
| 文件清单 | 改 `include/cxx14/functional/function.hpp`（+104/−12）；改 `docs/test-contract/functional.md`（+42/−16）；新增 1 个 C++14 正测 TU + 2 条 C++14 负向 + 本报告；**未改** 其它 functional 头、既有测试、`tests/CMakeLists.txt`、共享平台头、其它模块、根文档、tools、version |
| 独立构建/验证目录 | `/tmp/cxx14-118b-w5/`：`functional/`（`align_probe.cpp`、`i386_align_probe.cpp`、`fno_exc_align_probe.cpp`、`bind_align_probe.cpp`、`build_prefix.sh`、`full.sh`、`prefix_inc/`、`logs/`）、`logs/`（`align_tls_*`、`asan_*`、`ctest_functional.log`、`full_final.log` 等）、`build/`、`cmake_build/`；`gtest_build/{libgtest14.a,libgtest98.a}`；未使用共享 `build-1.1.6-lead`，未与其它 worker 并发全量构建 |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **2（已修）** | **P0-1** 空调用异常路径：`function.hpp:110-131` 新增 `CXX14_NORETURN inline void cxx14::__throw_bad_function_call()`（异常档 `throw bad_function_call()`；`-fno-exceptions` 档 `CXX14_BUILTIN_ABORT()`），9 档 `operator()` 的 `throw bad_function_call();` 改调（现 `:3097/:3306/:3515/:3724/:3933/:4142/:4351/:4560/:4769`）；**P0-2** over-aligned 堆目标：`function.hpp:79` 引入 `detail/container/allocator.hpp`；`:2666-2731` 新增 `__functor_is_over_aligned`、`__allocate_functor`、`__deallocate_functor`；`_Base_manager::_M_clone(false_type)`（`:2768-2775`）、`_M_destroy(false_type)`（`:2783-2788`）、`_M_init_functor(false_type)`（`:2864-2869`）改调对齐分配/释放；基础对齐仍走原生 `new`/`delete`；`_Local_storage` 保持 `false_type`（无 SBO） |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；无新增 B 行（新增 A/B 行须可被 CONTRACT 标记覆盖，本次新测试覆盖既有行） |
| **P2** | **4（已完成/登记）** | ① 新增 C++14 正测 7 TEST + 2 条 C++14 负向（§4）；② 契约同步（§0 计数、§1 #28/#32/#33/#35/#37/#40/#42/#44 行、§3 负向 #22/#23、§7、新增 §12）与本报告；③ GCC 6.4 实机未跑（源码比对 + 宿主严格档，沿用 1.1.7 口径）；④ 全量 ctest 未跑（仅本模块相关 27 目标），`-fno-rtti` 未重测（1.1.6 P2 保留） |
| **B 类边界** | 16 行（沿用，不新增行） | 既有 B 行（#11/#13/#17/#21/#23/#24/#27/#29/#33/#36/#37/#40/#41/#43/#51/#52/#53，含 1.1.7 口径）；1.1.8 三族边界在契约 §12 与本报告 §5 登记：C++98/11 无标准属性语法（`CXX14_NORETURN` 宏载体）、`function` 无 SBO 恒堆存储、C++14 用户 `new over_aligned_type` 不保证 over-aligned（环境/语言边界）、C++98 无 `thread_local`、内部 `__throw_bad_function_call` 非公开 API |
| **C 类（明确不提供）** | 2 行（沿用） | #14 `cxx14::__invoke` 公开别名（仅 `detail::functional::__invoke`）、#49 `nullptr_t` 构造（C++98 无该类型）；1.1.8 不新增公开 TLS API |
| **D 类（废弃/不提供）** | 2 行（沿用） | #50 `function` allocator 扩展（C++14 弃用/C++17 移除，按 P6 红线不提供）、#54 `not_fn`/`default_searcher` 等 C++17 设施；负向锁定 |

- **P0 判定依据**（范围 §5）：
  - **P0-1**：`-fno-exceptions` 是 1.1.6/1.1.7 已登记的 B 类配置边界（GCC 6.4 `bits/c++config.h:133-138` `_GLIBCXX_THROW_OR_ABORT` 使 `throw` 路径转 `abort`，`<functional>` 在该模式可编译）；本库 9 档 `function::operator()` 直接 `throw bad_function_call();`，任何实例化都会触发 `error: exception handling disabled`（GCC）/`cannot use 'throw' with exceptions disabled`（Clang）——这是库头内可修的编译硬错（GCC 6.4 同场景可编译、空调用运行期 `SIGABRT`），且与 1.1.7 `bad_function_call` 的 `noexcept`/虚覆盖语义正交。**定 P0**：修复后 `-fno-exceptions` 可编译、空调用 `abort`；异常档语义不变（仍抛 `bad_function_call`）。
  - **P0-2**：`_Base_manager` 的堆路径用 `new _Functor(...)`/`delete`；C++98/11/14 的 `::operator new(size_t)` 只保证基础对齐（本机 `alignof(long double)=16`；GCC 6.4 `functional:1571/1586/1647` 同形，`_M_max_align` 仅用于 SBO 判据）。`alignof(_Functor) > alignof(long double)` 的可调用体（如 `alignas(64)` functor、含 `alignas(64)` 绑定实参的 `bind` 结果，`_Bind` `alignof`=64）被静默放到未对齐地址：在未对齐存储上构造/调用对象是 UB（[basic.align]），且不抛异常、不报错，属于库内可修的静默语义错误。**定 P0**：修复前新 TU 在 g++ 严格档（`-Werror=aligned-new=`）直接编译失败、放宽告警后运行 4 FAILED；clang++ 运行 2 FAILED；修复后两编译器 7/7 PASS；`-fno-exceptions` 探针仍可构造/调用；ASan/LSan 无泄漏。范围明确「不新增公开 TLS API；over-aligned 堆 `new` 属 C++14 环境边界」——本 P0 只修库内 `function` 自己的分配释放路径，不接管用户 `operator new`。
- **标准属性**：10 个头对属性语法/宏 grep 命中仅 `function.hpp:114/118/120` 注释与 `:124-125` 内部助手 `CXX14_NORETURN`（`CXX14_NORETURN` 定义于只读平台头 `detail/platform/compiler/attributes.hpp:39/47/61/116`：C++14+ 为 `[[noreturn]]`，C++98/11 为 `__attribute__((noreturn))`/`__declspec(noreturn)`）；`[[deprecated]]`/`[[carries_dependency]]` 0 命中；`bad_function_call::what()` 保持 1.1.7 `CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE`（`function.hpp:107-108`）。公开 functional API 无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 消费点；**不新增宏/标注**；C++98/11 无标准属性语法 → B 登记（§5）；内部 `cxx14::__throw_bad_function_call` 为 `__` 前缀内部名（对齐 GCC 6.4 `std::__throw_bad_function_call`），不进入公开契约表、不冒充公开 API。
- **对齐**：除 P0-2 外，`function` 恒堆存储、无 SBO（`_Local_storage` 为 `false_type`；`sizeof(function<int()>)`=32、`alignof`=8 与 1.1.7 基准一致；宿主 `std::function` 尺寸不锁）；`_M_max_align = CXX14_ALIGNOF(_Nocopy_types)` 仅保留为既有 SBO 判据（死路径）；`_M_clone/_M_destroy` 的 `true_type` 重载原位构造/析构（死路径）保留；`bind` 直达对象 `alignof(_Bind)`=64 由编译器栈对齐保证（新测试断言 `&bound % 64 == 0`）；over-aligned 无 64/256 桶上限，`alignas(128)` 亦走 `__aligned_alloc`；基础对齐（`alignas(16)`）仍走原生 `new`；C++14 用户直接 `new over_aligned_type` 仍不保证 over-aligned（环境/语言边界，B）；i386 ABI：`long double` 对齐 4，`alignof(Over64/Over128)`=64/128，function/bind 对齐在 `{g++,clang++} × {c++98,c++14} × {-m32,-m64}` 8/8 探针成立。
- **TLS**：functional 10 头对 `thread_local`/`__thread`/`pthread_key`/`FlsAlloc`/`TlsAlloc` grep **0 命中**；无公开 TLS API、无内部 TLS 载体；不新增公开 TLS API。C++14 用户可 `thread_local cxx14::function<...>` 与 `thread_local` over-aligned 对象（新 TU 第 6 个 TEST 锁定每线程独立默认构造/赋目标、目标 64 对齐、线程内空调用仍抛 `bad_function_call`）；C++98 无 `thread_local` → B 登记（§5）。
- **1.1.6 / 1.1.7 不回退**：`function.hpp` 仅 P0-1/P0-2 改动（`git diff` 核对）；`bad_function_call` 虚析构/`what()` `noexcept` 虚覆盖不变；`git diff` 中 `tests/functional` 其余 `M` 文件均为其它 worker 的许可头替换（`@@参考实现EXC@@` → `GCC-exception-3.1`/`未改造自 GCC 源码`），本 worker 未触碰；既有 cxx14 7 TU / 33 TEST、unit 14 TU / 111 TEST 全部重跑 PASS。

## 1. 范围、口径与基线

- **依据**：`docs/接口属性审查范围.md` §5（1.1.8 标准属性/对齐/TLS 专章）；`docs/1.1.8计划书.md`；`docs/铁面测试规范.md` R1–R16；`tests/cxx14/README.md`；`docs/test-contract/functional.md`；`docs/验证/1.1.6/functional.md`、`docs/验证/1.1.7/functional.md`；GCC 6.4 基准头；宿主 std 仅作标准强制可观察语义补充。
- **写域**：仅 `include/cxx14/functional/**`、`tests/cxx14/functional/**`、`tests/unit/functional/**`、`tests/negative/functional/**`、`docs/test-contract/functional.md`、`docs/验证/1.1.8/functional.md`。实际改动：`include/cxx14/functional/function.hpp`（P0-1/P0-2）、`docs/test-contract/functional.md`、新增 1 个正测 TU + 2 条负向 + 本报告；未触碰共享平台头（`include/cxx14/detail/platform/**` 只读引用 `CXX14_NORETURN`/`CXX14_BUILTIN_ABORT`/`CXX14_COMPILER_HAS_EXCEPTIONS` 等既有宏）、`detail/container/allocator.hpp`（只读复用）、其它模块、根文档、CMake、tools、version。
- **基线状态**：`ver118/integration` @ `069fe61a`；1.1.7 后 `function.hpp` 5675 行、公开头合计 19279 行、`tests/cxx14/functional/` 7 TU / 33 TEST、负向 21；本轮改动前四组合严格档编译基线与既有测试全绿（`/tmp/cxx14-118b-w5/functional/logs/`、`logs/baseline.log`）。
- **1.1.8 写入的 P0 前置**：接手时 `function.hpp` 已有未提交 P0-1/P0-2 改动（由前序 worker 落盘）；本 worker 逐行复核 diff、重建修复前快照（`prefix_inc` + `git show HEAD:include/cxx14/functional/function.hpp`）验证判别力、补强异常安全与负向/契约/报告，未修改他人写域文件。

## 2. 审计：标准属性 / 对齐 / TLS

### 2.1 方法与原始证据（本 worker 真实执行）

1. **标准属性 grep（本库 10 个头）**：`grep -nE 'CXX14_NORETURN|CXX14_DEPRECATED|CXX14_CARRIES_DEPENDENCY|\[\[|__attribute__|__declspec|noreturn|deprecated|carries_dependency'` 命中仅 `function.hpp:114/118/120` 注释 + `:124` `CXX14_NORETURN`（内部助手）；`[[deprecated]]`/`[[carries_dependency]]` 0 命中；其它 9 头 0 命中。`bad_function_call::what()`（`:107-108`）为 `noexcept` 虚覆盖（`CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE`），1.1.7 成果保持。
2. **GCC 6.4 基准 grep**：`third_party/gcc-6.4/include/c++/6/functional`、`bits/functexcept.h`、`bits/stl_function.h`：`[[noreturn]]|[[deprecated]]|[[carries_dependency]]|thread_local|__thread|alignas|aligned_storage|max_align_t` 0 命中（仅 `functional:1533/1542/1543` `__alignof__`，用于 `_M_max_align`/`_Local_storage` 判据）；`functional:1571` `new _Functor(*__source._M_access<_Functor*>());`、`:1586` `delete __victim._M_access<_Functor*>();`、`:1647` `new _Functor(std::move(__f));`、`:2126` `__throw_bad_function_call();`；`bits/functexcept.h:105` `__throw_bad_function_call() __attribute__((__noreturn__));`；`bits/c++config.h:133-138` `_GLIBCXX_THROW_OR_ABORT`（`-fno-exceptions` 下 `abort`）。
3. **对齐/分配 grep（本库 10 头）**：`aligned_storage|max_align_t|alignas|alignof|CXX14_ALIGNAS|CXX14_ALIGNOF|__aligned_alloc|__aligned_free|operator new|::new|new _Functor|new \(` 命中：`function.hpp:2666-2731` 新增助手/注释；`_Any_data` 死路径 placement new（`:2747/:2764/:2860`）；P0 后无其它堆分配点。TLS grep（`thread_local|__thread|pthread_key|FlsAlloc|TlsAlloc`）0 命中。
4. **修复前快照**：`cp -a include /tmp/cxx14-118b-w5/functional/prefix_inc` + `git show HEAD:include/cxx14/functional/function.hpp > prefix_inc/cxx14/functional/function.hpp`。g++ 严格档编译：`error: 'new' of type '{anonymous}::OverAlignedFunctor' with extended alignment 64 [-Werror=aligned-new=]`（`function.hpp:2776:42`、`:2685:11` 等，共 12 条 `error:`）；`-Wno-aligned-new` 后运行 **4 FAILED / 3 PASSED**：`OverAlignedFunctorStoredAndCopiedAligned`（`gp`/`fp` 48、`wp`%128=64 等）、`OverAlignedBindResultStoredAligned`（`g_bound_arg_mod`=16/32/48）、`OverAlignedLifecyclePairsAllocationAndRelease`（`misaligned`=1/2/3/4/6…、`live` 不符）、`ThreadLocalFunctionAndOverAlignedTlsIsolated`（`mp`%64=48）；`EmptyCall`/`CopyThrow`/`PublicSurface` PASS。clang++ 严格档 rc=0（无 aligned-new 告警），运行 **2 FAILED / 5 PASSED**：`OverAlignedFunctor...`（48/48）、`ThreadLocal...`（48）；`OverAlignedBindResult...` 通过（见 §6 P2-④：clang 修复前堆块恰为 64 对齐，非判别项）。`bind_align_probe.cpp` 实测修复前：g++ 8 次 `new` 的 `arg%64` = 0/16/32/48…；clang++ 全 0（环境分配差异，如实记录）。日志：`logs/prefix_g_strict.log`、`logs/prefix_g_run.log`、`logs/prefix_clang_strict.log`、`logs/prefix_clang_run.log`。
5. **`-fno-exceptions` 探针**（`functional/fno_exc_align_probe.cpp`：`function<Over64>` 与 `bind(BoundArg)`；`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -fno-exceptions`）：两编译器编译 rc=0、运行 rc=0，输出 `function<Over64>: addr%64=0 call=15`、`function<bind(BoundArg)>: call=46`；修复前同模式对 `function<Over64>` 报 `exception handling disabled`/`cannot use 'throw' with exceptions disabled`（P0-1）且 `new` 未对齐（P0-2）。
6. **i386/x86-64 ABI 探针**（`functional/i386_align_probe.cpp`；`__attribute__((aligned(64/128)))` 兼容 C++98；`{g++,clang++} × {c++98,c++14} × {-m32,-m64}` 严格档）：**8/8 exit 0**，日志 `logs/i386_align_probe.log`；i386：`sizeof(void*)=4 alignof(long double)=4`，x86-64：`8/16`；两平台 `alignof(Over64)=64 alignof(Over128)=128`；`function<Over64>: addr%64=0 call=8`、`function<Over128>: addr%128=0 call=9`、`function<bind(BoundArg)>: call=46`。
7. **多标准单头矩阵**：8 个公开头 × `{g++,clang++}` × `{c++98,c++11,c++14}` 严格档 `-Iinclude -fsyntax-only`：**48/48 PASS**（日志 `functional/logs/hdr_*`）。
8. **ASan/LSan**（`-O1 -g -fsanitize=address -fno-omit-frame-pointer`）：clang++ 直接运行 **7/7 PASS**；g++ 需 `LD_PRELOAD=$(g++ -print-file-name=libasan.so)`（否则 `ASan runtime does not come first in initial library list`），preload 后 **7/7 PASS**；两编译器 `--gtest_filter='*OverAlignedCopyThrowPropagates*'` + `ASAN_OPTIONS=detect_leaks=1` 均 PASS（无 LeakSanitizer/ASan 报告），日志 `logs/asan_g.log`、`logs/asan_clang.log`、`logs/asan_leak_g++.log`、`logs/asan_leak_clang++.log`。
9. **独立构建**：`cmake -S . -B /tmp/cxx14-118b-w5/cmake_build -G Ninja -DCMAKE_BUILD_TYPE=Release` rc=0（cxx14 标准模式 116 TU；发现版本 1.1.7）；functional 相关 27 目标构建 rc=0；`ctest -R functional -LE cxx14_timing --output-on-failure -j 4` → **27/27 passed**（`cxx14_module_functional` 26、`cxx14_integration` 1、`cxx14_regression` 4、`cxx14_std14` 8）；日志 `logs/ctest_functional.log`、`logs/ninja_align_tls.log`。
10. **负向/门禁**：`run_negative_tests.py --module functional --cxx g++` 与 `--cxx clang++` 均 **23 项 FAIL 0**（`functional/logs/neg_g++.log`、`neg_clang++.log`）；`test_purity.py --module functional --gate` **16 项 FAIL 0**（gtest TU 26、负向 23、helper 3、合计 52 源文件；C++14 目录 8 个）；`check_contract_refs.py --module functional` **5 项 FAIL 0**（A/B 行 54、标记 198 个/22 文件）；`check_test_includes.py --repo .` PASS（1382 条 cxx14 include、0 detail include）；`check_license_headers.py --repo .` `total=1087 derived=68 self=1019 bad=0`；`git diff --check` rc=0。

### 2.2 逐项结论

| 属性族 | 结论 | 证据 |
|---|---|---|
| 标准属性 `[[noreturn]]` | 公开 functional API 无适用/消费点；内部 `cxx14::__throw_bad_function_call` 以 `CXX14_NORETURN` 标注（C++14+ 为 `[[noreturn]]`，C++98/11 为编译器属性）；`bad_function_call::what()` 保持 `noexcept` 虚覆盖（1.1.7） | §2.1-1/2；`function.hpp:110-131`、`:107-108`；GCC 6.4 `bits/functexcept.h:105`、`functional:2126` |
| `[[deprecated]]` | 无适用项（本库无 C++14 弃用公开接口；`function` allocator 接口为 D 类不提供，无 `[[deprecated]]` 消费点） | §2.1-1；GCC 6.4 grep 0 命中 |
| `[[carries_dependency]]` | 无适用项（无 `memory_order_consume` 依赖链公开接口） | §2.1-1；GCC 6.4 grep 0 命中 |
| over-aligned / `operator new` | **P0-2 已修**：`function` 堆目标按 `alignof(_Functor)` 对齐（64/128 等）；基础对齐仍原生 `new`；无 SBO；C++14 用户 `new over_aligned_type` 仍属环境边界（B） | §2.1-3/4/5/6；`function.hpp:2666-2731`、`:2768-2788`、`:2864-2869` |
| `aligned_storage` / `max_align_t` | functional 公开头不使用 `std::aligned_storage`/`std::max_align_t`，不伪造；`function` 无 SBO，不承诺 `aligned_storage` 式局部存储 | §2.1-3；`_Local_storage`=`false_type`（`function.hpp:2753`） |
| 临时缓冲/迭代器 | functional 不涉及算法临时缓冲/迭代器对齐（无相关公开 API）；`bind` 结果对象对齐由编译器栈对齐保证，堆目标由 P0-2 保证 | §2.1-4/6；新 TU `OverAlignedBindResultStoredAligned` |
| TLS | 无公开 TLS API、无内部 TLS 载体；不新增公开 TLS API；C++14 用户 `thread_local` 组合可用并锁定线程隔离；C++98 无 `thread_local`（B） | §2.1-3；新 TU `ThreadLocalFunctionAndOverAlignedTlsIsolated` |

## 3. P0 判定与修复

### 3.1 P0-1：空调用异常路径 `-fno-exceptions` 编译硬错

- **位置**：`include/cxx14/functional/function.hpp`；9 个 `operator()` 特化的 `_M_empty()` 分支原直接 `throw bad_function_call();`（现 `:3097/:3306/:3515/:3724/:3933/:4142/:4351/:4560/:4769`）。
- **定级**：P0。非异常档（`-fno-exceptions`）是 1.1.6/1.1.7 已登记 B 类配置边界（GCC 6.4 在 `-fno-exceptions` 下 `<functional>` 可编译，空调用经 `_GLIBCXX_THROW_OR_ABORT` → `abort`）；本库裸 `throw` 使任何 `function::operator()` 实例化即编译失败（GCC `exception handling disabled`、Clang `cannot use 'throw' with exceptions disabled`），且属库头内可修问题；同时对齐标准属性 `[[noreturn]]`（空调用路径必不返回）与 GCC 6.4 内部 `__throw_bad_function_call` 形态。
- **修复**（`function.hpp:110-131`，新增；9 处调用点替换）：
  ```cpp
  CXX14_NORETURN inline void
  __throw_bad_function_call()
  {
  #if CXX14_COMPILER_HAS_EXCEPTIONS
    throw bad_function_call();
  #else
    CXX14_BUILTIN_ABORT();
  #endif
  }
  ```
  助手定义在 `bad_function_call` 之后、`cxx14` 命名空间内（`bad_function_call` 定义于本模块，不依赖 error 模块 `throw_helpers`；`__throw_bad_function_call` 经 grep 确认 `include/` 内仅此一处，无重名）；`CXX14_NORETURN`/`CXX14_BUILTIN_ABORT`/`CXX14_COMPILER_HAS_EXCEPTIONS` 均为只读平台头既有宏（`attributes.hpp:39/47/61/116`、`builtins.hpp:58/122`、`traits.hpp:58/60`），**未新增宏**，无 `#if __cplusplus`/编译器/平台条件（`#if CXX14_COMPILER_HAS_EXCEPTIONS` 为既有平台抽象宏）。
- **行为**：异常档（默认）仍抛 `bad_function_call`，`what()`/`std::exception` 捕获/`noexcept` 语义不变；`-fno-exceptions` 档编译通过、空调用 `abort()`（实测 `SIGABRT`，rc=134）。修复前探针：g++ `error: exception handling disabled, use '-fexceptions' to enable`（`function.hpp:3005` 附近旧行号）；clang++ `error: cannot use 'throw' with exceptions disabled`。`std::function` 对照：`-fno-exceptions` 可编译、空调用 abort。
- **测试**：`EmptyCallThrowsBadFunctionCall`（`functional:32,34,44`）验证 0 元/多参/void 结果一致抛 `bad_function_call`、`!noexcept(operator())`、`bad_function_call` 派生 `std::exception`、`what()` `noexcept`；`ThreadLocalFunctionAndOverAlignedTlsIsolated` 验证线程内空调用仍抛；`-fno-exceptions` 探针（非 gtest TU，不入测试目录）验证编译/运行。

### 3.2 P0-2：over-aligned 堆目标未对齐

- **位置**：`_Function_base::_Base_manager` 的 `_M_init_functor`/`_M_clone`/`_M_destroy`（`function.hpp:2768-2788`、`:2864-2869`）；`_Any_data` 存储指针。
- **定级**：P0。C++14 `::operator new(size_t)` 只保证基础对齐（本机 `alignof(long double)=16`），`alignof(_Functor)` 为 64/128/1024 的 functor 或含 `alignas` 绑定实参的 `bind` 结果（`_Bind` `alignof`=64）被静默放到未对齐地址；未对齐存储上构造/调用是 UB。GCC 6.4 `functional:1571/1586/1647` 同形且 `_M_max_align` 仅用于 SBO 判据；修复不改变无 SBO 口径与基础对齐路径。
- **修复**：
  - `function.hpp:79` 新增 `#include <cxx14/detail/container/allocator.hpp>`（复用容器模块既有 `__aligned_alloc/__aligned_free`；该助手与 algorithm P0 同一实现，只读依赖，不改动）。
  - `function.hpp:2666-2731` 新增（`detail::functional` 内）：
    - `__functor_is_over_aligned<_Functor>`：`integral_constant<bool, (CXX14_ALIGNOF(_Functor) > CXX14_ALIGNOF(long double))>`（与 `allocator`/`algorithm` 同一判据）；
    - `__allocate_functor(const _Functor& __f, false_type)`：`new _Functor(__f)`；
    - `__allocate_functor(const _Functor& __f, true_type)`：`__raw = __aligned_alloc(sizeof(_Functor), CXX14_ALIGNOF(_Functor))`；`CXX14_COMPILER_HAS_EXCEPTIONS` 档以 `try { return ::new (__raw) _Functor(__f); } catch (...) { __aligned_free(__raw); throw; }`，无异常档直接 placement new；
    - `__deallocate_functor(_Functor* __p, false_type)`：`delete __p`；
    - `__deallocate_functor(_Functor* __p, true_type)`：`__p->~_Functor(); __aligned_free(__p);`（先显式析构再归还原始块，配对）。
  - `_Base_manager`：`_M_clone(false_type)`（`:2768-2775`）→ `__allocate_functor`；`_M_destroy(false_type)`（`:2783-2788`）→ `__deallocate_functor`；`_M_init_functor(false_type)`（`:2864-2869`）→ `__allocate_functor`；`true_type` 重载保持原位构造/析构（`_Local_storage` 仍 `false_type`，死路径）；`_ReF_manager` 等未改；`_M_max_align` 保留。
- **异常安全/配对**：构造抛异常（模板构造路径 `_M_init_functor`）→ `__aligned_free` 原始块后重抛，原目标未构造、无泄漏；function 拷贝构造（`_M_clone`）目标拷贝抛异常 → `__aligned_free` 原始块后重抛，源 function 不变；析构/赋值/swap 释放均经 `__deallocate_functor(true_type)` 配对（先析构后 free）；`live`/`misaligned` 计数与 ASan/LSan 验证无泄漏/无重复释放/无未对齐 `this`。
- **行为/边界**：基础对齐（`alignof <= alignof(long double)`，含 `alignas(16)`）仍走 `new`/`delete`；over-aligned 无 64/256 桶上限（`alignas(128)` 走 `__aligned_alloc`）；`sizeof(function<int()>)`=32、`alignof`=8 不变（无 SBO）；`-fno-exceptions` 下 over-aligned `function`/`bind` 仍可构造调用（`__allocate_functor` 的异常保护在该档被 `CXX14_COMPILER_HAS_EXCEPTIONS` 剔除，直接 placement new）；用户直接 `new over_aligned_type` 仍不受保证（环境/语言边界，B，不接管 `operator new`）。
- **判别力**：修复前快照见 §2.1-4（g++ 严格档失败 12 error、放宽告警 4 FAILED；clang++ 2 FAILED）；修复后两编译器 7/7 PASS；负向 #22/#23 锁定可调用体/CopyConstructible 约束不因 P0-2 放松。

## 4. 测试变更

- **新增正测**：`tests/cxx14/functional/functional_cxx14_align_tls_test.cpp`（578 行；7 TEST / 15 `static_assert` / 94 条 EXPECT·ASSERT / 7 条 `// CONTRACT` 标记覆盖 20 个契约行引用；标记行 223/291/332/365/409/485/543；仅包含公开聚合头、标准头、gtest；无条件编译/`detail` include/内部宏/`using namespace std`；`-Werror` 零告警）：
  1. `EmptyCallThrowsBadFunctionCall`（`:223`，`functional:32,34,44`）：0 元/多参/void 结果的空调用均抛 `bad_function_call` 且可经 `std::exception` 捕获；`!noexcept(operator())`；`bad_function_call` 派生 `std::exception`、`what()` `noexcept` 且非空；`std::exception_ptr` 往返。**P0-1 判别**。
  2. `OverAlignedFunctorStoredAndCopiedAligned`（`:291`，`:33,35,37`）：`alignas(64)`/`alignas(128)` 目标经构造、拷贝、模板赋值后 `target<>()` 地址满足 64/128 对齐；`alignas(16)` 基础对齐仍对齐；深拷贝地址独立、`operator()` 结果正确。**P0-2 判别**。
  3. `OverAlignedBindResultStoredAligned`（`:332`，`:28,37`）：含 `alignas(64)` 绑定实参的 `bind` 结果 `alignof`=64、栈上直达 `&bound % 64 == 0`、调用点绑定实参 `% 64 == 0`；8 个同时存活的 `function` 目标逐个验证；拷贝后仍对齐。**P0-2 判别**（修复前 g++ 失败；clang 环境碰巧对齐，见 §6 P2-④）。
  4. `OverAlignedLifecyclePairsAllocationAndRelease`（`:365`，`:35,40,42`）：`TrackedFunctor`（`alignas(64)`，计数 `live`/`misaligned`）经构造、拷贝、模板赋值、swap、析构后 `live` 归零、`misaligned` 为 0；覆盖空 function 交换等路径。
  5. `OverAlignedCopyThrowPropagates`（`:409`，`:37`）：`ThrowingCopyFunctor`（`alignas(64)`，按 `throw_on_copy` 控制第 N 次拷贝抛 `ThrowCopy`）——模板构造（`_M_init_functor`）连续两次抛异常仅源存活；function 拷贝构造（`_M_clone`，第 2 次拷贝抛）失败后源目标仍可调用（`holder()`=4）、`live`=1、析构后归零；ASan/LSan 过滤运行验证无泄漏。
  6. `ThreadLocalFunctionAndOverAlignedTlsIsolated`（`:485`，`:33,44`）：`thread_local cxx14::function<int(int)>` 与 `thread_local TlsOverAlignedSlot`（`alignas(64)`）；主线程目标调用与槽地址 64 对齐；工作线程默认构造为空、空调用抛 `bad_function_call`、独立赋目标/槽值、地址 64 对齐；主线程与工作线程值互不串扰。
  7. `PublicSurfaceAndAttributeSentinel`（`:543`，`:6,15,20,28,32,53`）：公开面/类型属性哨兵——`function`/`reference_wrapper`/`bind` 结果/`mem_fn` 结果非多态、无虚析构；`bad_function_call` 类型属性；`function<int()>` 尺寸/对齐；`is_constructible`/`is_assignable` 等编译期属性与 `invoke`/`mem_fn`/`result_of` 基础可调用性；不锁宿主实现定义尺寸/文案。
- **新增负向**（`tests/negative/functional/`；均 `NEG-STD: c++14` + `NEG-EXPECT`/`NEG-LINE`，各恰好 1 条 NEG-EXPECT + NEG-LINE）：
  - `neg_functional_overaligned_private_copy.cpp`（43 行，#22）：`alignas(64)` 类型私有拷贝构造，`cxx14::function<int()> __fn(__f);` 必须被拒绝（锁定 over-aligned 分配不放松 CopyConstructible；`NEG-EXPECT` 覆盖 `is private`/`private within this context`/`private constructor`/`calling a private constructor`/`deleted` 等 GCC/Clang 措辞）。修复前首跑 clang 措辞为 `calling a private constructor`，已并入正则。
  - `neg_functional_overaligned_callable_required.cpp`（36 行，#23）：`alignas(64)` 但无 `operator()` 的数据类型，`cxx14::function<int()> __fn(__f);` 必须被 Lvalue-Callable SFINAE 拒绝（锁定 P0-2 不绕开可调用性约束；`NEG-EXPECT` 覆盖 `no match`/`no matching function`/`no matching constructor`/`invalid`/`no viable`/`too many arguments`/`enable_if` 等）。
- **既有测试**：未修改既有 functional 测试内容（`git diff` 中既有 `M` 为其它 worker 许可头替换，非本任务）；全部重跑通过（§7）。`tests/cxx14/functional/` 7→8 TU、33→40 TEST；负向 21→23；`unit/functional` 14 TU / 111 TEST 不变；`tests/CMakeLists.txt` 未改（cxx14 目录按全局 glob 注册，独立构建实测 8 个 cxx14 functional 目标）。

## 5. B 类边界与 C/D 类

- **A/B/C/D 计数不变**：A 38 / B 16 / C 2 / D 2（共 58 行）；本次无新增 A/B 行、无改判；C/D 行仍为 #14/#49、#50/#54（负向锁定不变）。
- **1.1.8 三族 B 边界登记**（写入契约 §12 与本报告；不冒充 A、不伪造近似）：
  1. 标准属性：C++98/C++11 无 `[[noreturn]]` 语法，`CXX14_NORETURN` 在旧档为空/编译器属性载体（C++14+ 为 `[[noreturn]]`）；公开 API 无适用属性；内部 `cxx14::__throw_bad_function_call` 为 `__` 前缀内部名（对齐 GCC 6.4 `std::__throw_bad_function_call`），非公开契约、不保证跨版本稳定；本模块不新增宏。
  2. 对齐：`function` 无 SBO、恒堆存储（`_Local_storage` 为 `false_type`；`sizeof`/`alignof` 与 1.1.7 一致）；`_M_max_align` 保留为既有 SBO 判据（死路径）；C++14 用户直接 `new over_aligned_type` 仍不保证 over-aligned（语言/环境边界，本库不接管全局 `operator new`）；`bind` 直达对象依赖编译器栈对齐。
  3. TLS：不新增公开 TLS API；functional 无内部 TLS 载体；C++98 无 `thread_local` 关键字/语义；C++14 用户 `thread_local` 组合按标准工作。
- **P1-B**：无新增未做近似项。

## 6. P2 与文档交接

- **P2 清单**：
  1. 新增 C++14 正测 7 TEST、2 条 C++14 负向（§4）——已完成并验证。
  2. 契约同步（`docs/test-contract/functional.md`，+42/−16，428 行）：§0 公开头 `function.hpp` 5675→5767、合计 19279→19371，测试目录 cxx14 7 TU/33 TEST→8 TU/40 TEST，负向 21→23，契约维护/完成状态补 1.1.8（task-195）与报告路径；§1 #28/#32/#33/#35/#37/#40/#42/#44 行补 1.1.8 语义/边界与新增测试证据（标记覆盖既有行，无新 A/B 行）；§3 负向标题 21→23、新增 #22/#23、运行器证据补 1.1.8 两编译器 23/23；§7 核对清单更新 cxx14 8 TU/40 TEST、负向 23、1.1.8 重跑结果；新增 §12「1.1.8 属性族复核（task-195）」；§10/§11 历史快照保留并在 §12 文末注明。本报告 `docs/验证/1.1.8/functional.md` 新建。**已完成**。
  3. GCC 6.4 实机未跑（沿用 1.1.7 口径）：以 GCC 6.4 源码比对（`functional:1571/1586/1647/2126`、`bits/functexcept.h:105`、`bits/c++config.h:133-138`）与宿主 GCC 15.2.0/Clang 22.1.2 严格档实测代替；源码证据已记入 §2.1-2。
  4. 全量 ctest 未跑：仅独立构建目录构建 functional 相关 27 目标并跑 `ctest -R functional`（27/27）；`integration`/`regression` 含 functional 相关目标（4+1）已随之通过；未跑三机/全量 ctest；`-fno-rtti` 未重测（1.1.6 P2 保留）；`coverage_report.py --module functional --gate` 未重跑（未改覆盖率口径/未新增例外登记）。
- **备注（P2-④ 如实登记）**：修复前快照下 `OverAlignedBindResultStoredAligned` 在 g++ 失败（`new` 返回 16 对齐），而在 clang++ 通过（实测同进程 8 次 `new` 恰全为 64 对齐，属运行期分配器行为，非库保证）；该测试的判别力不作为唯一依据，P0-2 判别由 `OverAlignedFunctorStoredAndCopiedAligned` 与 `ThreadLocalFunctionAndOverAlignedTlsIsolated`（修复前两编译器均失败）以及 g++ 严格档 `-Werror=aligned-new=` 编译失败共同保证；修复后两编译器全对齐，无不确定性。
- **文档交接**：`docs/验证/1.1.7/functional.md`、`docs/验证/1.1.6/functional.md` 未改（历史记录）；根文档/README/计划书/工具/CMake 未改。

## 7. 验证与证据

| 验证项 | 命令（工作目录 `/home/wpx/桌面/tmp/cxx14-111-base`；`W=/tmp/cxx14-118b-w5`） | 结果 |
|---|---|---|
| 新 TU 严格档（g++/clang++） | `{g++,clang++} -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include tests/cxx14/functional/functional_cxx14_align_tls_test.cpp $W/gtest_build/libgtest14.a -o $W/build/align_tls_<cxx>`；运行 `$W/build/align_tls_<cxx>` | 两编译器编译 0 告警；均 **7/7 PASS**（日志 `$W/logs/align_tls_g++.log`、`align_tls_clang++.log`） |
| 修复前快照判别 | `prefix_inc` = 当前 `include/` + `git show HEAD:include/cxx14/functional/function.hpp`；g++ 严格档（期望失败）/`-Wno-aligned-new` 运行；clang++ 严格档+运行 | g++ 严格档 rc=1（12 error，`-Werror=aligned-new=`）；g++ 运行 **4 FAILED / 3 PASSED**；clang++ 严格档 rc=0、运行 **2 FAILED / 5 PASSED**（日志 `$W/logs/prefix_{g,clang}_*`） |
| 既有 cxx14 正测 | `bash $W/functional/full.sh` | 8 TU 全 PASS 两编译器（`align_tls` 7、`a_review` 7、`constexpr` 3、`lvalue_ref_result` 3、`override` 4、`return_type` 6、`trait_parity` 2、`noexcept` 8 = **40 TEST**） |
| C++98 单元 | 同上（`-std=c++98`，`libgtest98.a`） | g++ `14/14 TU passed`；clang++ `14/14 TU passed`（**14 TU / 111 TEST**） |
| 负向 | `python3 tools/run_negative_tests.py --repo . --module functional --cxx g++` 与 `--cxx clang++` | 均 **23 项，FAIL 0**（日志 `$W/functional/logs/neg_g++.log`、`neg_clang++.log`） |
| 纯净度 | `python3 tools/test_purity.py --repo . --module functional --gate` | **16 项，FAIL 0**；gtest TU 26、负向 23、helper 3、合计 52 源文件（C++14 目录 8 个） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module functional` | **5 项，FAIL 0**；契约文件 1、A/B 行 **54**、B 边界行 0、标记 **198 个（22 个文件）** |
| 测试包含/许可 | `python3 tools/check_test_includes.py --repo .`；`python3 tools/check_license_headers.py --repo .` | includes PASS（1382 条 cxx14 include、0 detail）；license `total=1087 derived=68 self=1019 bad=0` |
| 独立构建 + ctest | `cmake -S . -B $W/cmake_build -G Ninja -DCMAKE_BUILD_TYPE=Release`；`ninja` 27 个 functional 目标；`ctest -R functional -LE cxx14_timing --output-on-failure -j 4` | configure rc=0；构建 rc=0；**27/27 passed**（`100% tests passed, 0 tests failed out of 27`；日志 `$W/logs/ctest_functional.log`、`ninja_align_tls.log`） |
| 多标准单头 | 8 公开头 × g++/clang++ × c++98/11/14，`-O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -fsyntax-only` | **48/48 PASS**（日志 `$W/functional/logs/hdr_*`） |
| i386/x86-64 ABI | `$W/functional/i386_align_probe.cpp` × g++/clang++ × c++98/14 × `-m32/-m64` 严格档 | **8/8 exit 0**；i386 `alignof(long double)=4`；`function<Over64>` 0 mod 64、`function<Over128>` 0 mod 128、`bind` 调用正确（日志 `$W/functional/logs/i386_align_probe.log`） |
| `-fno-exceptions` | `fno_exc_align_probe.cpp`，`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -fno-exceptions` | 两编译器编译/运行 rc=0；`function<Over64>: addr%64=0 call=15`。（修复前同模式编译失败，见 §3.1） |
| ASan/LSan | `-O1 -g -fsanitize=address -fno-omit-frame-pointer`；g++ 以 `LD_PRELOAD=$(g++ -print-file-name=libasan.so)`；`ASAN_OPTIONS=detect_leaks=1` 全量 + `--gtest_filter='*OverAlignedCopyThrowPropagates*'` | 两编译器 **7/7 PASS**；拷贝抛异常过滤用例 PASS、无 LeakSanitizer/ASan 报告（日志 `$W/logs/asan_*.log`） |
| diff/格式 | `git diff --check -- include/cxx14/functional/function.hpp tests/cxx14/functional/functional_cxx14_align_tls_test.cpp tests/negative/functional docs/test-contract/functional.md` | rc=0 |
| 改动统计 | `git diff --stat -- include/cxx14/functional/function.hpp docs/test-contract/functional.md` | `function.hpp` +104/−12；`functional.md` +42/−16；新增 1 正测 + 2 负向 + 本报告 |

> **未执行声明**：① 三机验证（仅本机 `x86_64` + `-m32` 探针）；② 全量 `ctest`/全量构建（仅独立目录构建 functional 相关 27 目标并运行 `ctest -R functional`；未动共享 `build-1.1.6-lead`）；③ GCC 6.4 实机运行（仅源码比对，见 §2.1-2）；④ `-fno-rtti` 配置未重测（1.1.6 P2 保留）；⑤ `coverage_report.py --module functional --gate` 未重跑（未改覆盖率口径、未新增例外）；⑥ 未跑集成/回归全套（仅随 ctest 的 functional 相关 5 个目标通过）；⑦ 未测试非 GCC/Clang 编译器与 Windows/MSVC 路径（`__declspec(noreturn)` 仅源码核对平台头定义）。

## 8. 跨模块风险交接

- **对 container 内部助手的依赖**：`function.hpp` 现只读依赖 `include/cxx14/detail/container/allocator.hpp` 的 `__aligned_alloc/__aligned_free`（与 algorithm P0 同一实现）。若 container 模块调整该助手上界/异常语义（如超 `PTRDIFF_MAX` 抛 `bad_alloc`、`malloc` 失败抛 `bad_alloc`），functional 的 over-aligned `function` 构造将同步表现（异常档传播 `std::bad_alloc`，`-fno-exceptions` 档由 `__throw_bad_alloc` 的既有 abort 行为决定）；本次未改该头，无需 container worker 配合。
- **共享平台宏**：`CXX14_NORETURN`/`CXX14_BUILTIN_ABORT`/`CXX14_COMPILER_HAS_EXCEPTIONS`/`CXX14_ALIGNOF` 均只读引用 `detail/platform/**`；若 lead/T0 调整平台属性宏，`__throw_bad_function_call` 的 `[[noreturn]]` 展开随之变化（C++14 档应仍为 `[[noreturn]]`）；`CXX14_BUILTIN_ABORT` 缺失时 `-fno-exceptions` 路径编译失败，需 T0 保持该宏。
- **内部符号命名**：`cxx14::__throw_bad_function_call` 位于 `cxx14` 命名空间（非 `detail`），与 GCC 6.4 `std::__throw_bad_function_call` 及本库 `smart_ptr` 的 `__throw_bad_weak_ptr` 同形；经 grep `include/` 仅 `function.hpp` 定义，无重名；其为内部名，不进入公开契约/不承诺稳定，后续模块不应依赖。
- **功能行为交接**：`function` 仍无 SBO、恒堆分配（与 1.1.7 一致）；over-aligned 目标对齐修复不改变基础对齐路径性能/行为；`-fno-exceptions` 空调用由编译硬错改为运行期 `abort`（`SIGABRT`），与 GCC 6.4 行为对齐；调试/测试若依赖“空调用抛 `bad_function_call`”，仅异常档成立。
- **其它模块**：未改 `tests/functional` 其它文件的许可头（其它 worker 在改，`git status` 中 `M` 属他人写域，勿回退）；未改 `docs/验证/1.1.6|1.1.7/functional.md`；伞头/集成目标随 ctest 通过（`xintegration_functional_tuple_test` 等 5 个相关目标）。

## 9. 结论

- **P0 = 2（已修，均在 functional 写域内）**：① 空调用异常路径补齐内部 `cxx14::__throw_bad_function_call()`（`CXX14_NORETURN`；异常档 `throw bad_function_call()`、`-fno-exceptions` 档 `CXX14_BUILTIN_ABORT()`），9 档 `operator()` 改调；修复前 `-fno-exceptions` 编译硬错 → 修复后可编译、空调用运行期 abort，异常档语义不变；② over-aligned 目标经 `function` 堆存储改走 `detail::container::__aligned_alloc/__aligned_free`（`alignof(_Functor) > alignof(long double)` 判据，覆盖 64/128；`_M_init_functor/_M_clone/_M_destroy` 的 `false_type` 路径；基础对齐仍原生 `new`/`delete`；异常安全先释放再重抛；无 SBO 口径不变）；修复前 g++ 严格档 `-Werror=aligned-new=` 编译失败/运行 4 FAILED、clang++ 运行 2 FAILED → 修复后两编译器 7/7 PASS，`-fno-exceptions` 可用，ASan/LSan 无泄漏。
- **P1 = 0**；**P2 = 4（均完成/如实登记）**：测试、契约/报告、GCC 6.4 实机未跑、全量 ctest 未跑（含 `-fno-rtti`/coverage 未重测）；B/C/D 计数不变（A 38 / B 16 / C 2 / D 2 = 58 行），1.1.8 三族边界登记于契约 §12 与报告 §5。
- **标准属性**：公开 API 零消费点；内部助手使用 `CXX14_NORETURN`（C++14 `[[noreturn]]`，旧档编译器属性）；未新增宏/标注；C++98/11 无标准属性语法登记为 B。
- **对齐**：over-aligned `function`/`bind` 堆目标已按 `alignof` 对齐（64/128 及基础对齐路径回归通过）；无 SBO/无 `aligned_storage` 承诺；用户 `new over_aligned_type` 为 C++14 环境边界（B）；i386/x86-64 ABI 探针 8/8。
- **TLS**：无公开 TLS API、无内部载体、不新增公开 TLS API；C++14 用户 `thread_local` 组合与线程隔离测试通过；C++98 无 `thread_local` 登记为 B。
- **1.1.6/1.1.7 不回退**：既有 cxx14 8 TU/40 TEST、C++98 单元 14 TU/111 TEST、负向 23/23、purity 16/16、contract 5/5、ctest functional 27/27、多标准 48/48、头文件/许可/diff 门禁全部通过；`bad_function_call` 1.1.7 属性保持；其它 worker 写域未触碰。
- **风险**：对 `detail/container/allocator.hpp` 的 `__aligned_alloc/__aligned_free` 与平台宏 `CXX14_NORETURN`/`CXX14_BUILTIN_ABORT`/`CXX14_COMPILER_HAS_EXCEPTIONS` 为只读依赖，已交接 §8；GCC 6.4 实机与全量 ctest 未跑已声明 §7。
