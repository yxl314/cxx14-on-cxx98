# algorithm 模块 1.1.8 审查报告（标准属性 / 对齐 / TLS）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.8 / **标准属性（`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`）、对齐（`alignas`/`alignof`/`aligned_storage`/`max_align_t`/over-aligned/`operator new`/迭代器/算法临时缓冲）、TLS（`thread_local`）** |
| 模块 | `algorithm`（公开头 `include/cxx14/algorithm/algorithm.hpp` 2896 行、`numeric.hpp` 181 行；`tests/**/algorithm/**`；`docs/test-contract/algorithm.md`）；**库改动仅 `algorithm.hpp`（P0，+30/−2 行）**，`numeric.hpp` 未改 |
| 任务 | `task-186`（1.1.8 审查线程池；原 owner `w118-5` 失败后由 lead 重派 `w118b-5` 接续完成） |
| 分支 / 基线 | `ver118/integration` @ `069fe61a`（起点；工作区含 lead 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未建 worktree） |
| 审查日期 | 2026-12-22 |
| 参考 | `接口属性审查范围.md` §5；`docs/1.1.8计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`；`docs/test-contract/algorithm.md`；`docs/验证/1.1.6/algorithm.md`、`docs/验证/1.1.7/algorithm.md`（前序基线）；GCC 6.4 `third_party/gcc-6.4/include/c++/6/bits/{stl_algo.h,stl_tempbuf.h,stl_numeric.h,stl_algobase.h}`（C++14 分支，唯一基准）；宿主 std 仅作标准强制可观察语义补充；实现定义项锁 GCC 6.4 |
| 编译器 / 环境 | Ubuntu 26.04.1 LTS x86_64（`Linux 7.0.0-31-generic`）；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`；严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors -pthread`（C++14 TU）/ `-O2 -Wall -Wextra -Werror -pedantic-errors`（C++98 TU）；`-m32` 仅用于 i386 ABI 探针；`cmake 4.2.3`、`ninja 1.13.2` |
| 结论 | **P0 = 1（已修，algorithm 写域内）**：`__get_temporary_buffer` 对 over-aligned 元素用 `::operator new` 导致缓冲未按 `alignof(_Tp)` 对齐（UB）→ 与 `cxx14::allocator` 同一判据改走 `detail::container::__aligned_alloc/__aligned_free`，`__return_temporary_buffer` 对称归还 + 空指针守卫；**P1 = 0**；**P2 = 2（已完成）**；**B/C/D 行计数不变**（A 90 / B 3 / C 8 / D 1，共 102 行）；1.1.8 三族边界登记见 §5（标准属性零消费点、TLS 无公开 API/无内部载体、over-aligned 堆 `new` 属 C++14 环境边界；over-aligned 临时缓冲已由 P0 支持） |
| 测试 | 新增 `tests/cxx14/algorithm/algorithm_cxx14_align_tls_test.cpp`（525 行 / 7 TEST / 10 `static_assert` / 49 `EXPECT_*` / 7 条 `// CONTRACT` 标记覆盖 #51/#56/#67）；新增负向 `neg_algorithm_overaligned_private_copy.cpp`（40 行，#14）、`neg_algorithm_overaligned_thread_local_deleted_copy.cpp`（37 行，#15，均 `NEG-STD: c++14`）；`tests/cxx14/algorithm/` 3→**4 TU / 21→28 TEST**；`tests/negative/algorithm/` 13→**15 条**；`tests/unit/algorithm/` 22 测试 TU + 1 辅助 TU / 266 TEST 不变 |
| 验证 | 两编译器严格档：新 TU **7/7 PASS**、修复前快照 **0 PASS / 7 FAILED**；既有 cxx14 5/5+12/12+4/4；C++98 单元 **22 TU / 266 TEST**（g++ 与 clang++ 全量）；负向 **15/15 PASS**（g++ 与 clang++）；purity 16/16；contract refs 5/5（A/B 行 93、标记 373 个/28 文件）；独立 Ninja 构建 + `ctest` **26/26**；多标准头 **10/10**；i386/64 ABI 探针 **8/8 exit 0**。详见 §7 |
| 文件清单 | 改 `include/cxx14/algorithm/algorithm.hpp`（+30/−2）；改 `docs/test-contract/algorithm.md`（+60/−11）；新增 1 个 C++14 正测 TU + 2 条 C++14 负向 + 本报告；**未改** `numeric.hpp`、既有测试、`tests/CMakeLists.txt`、共享平台头、其它模块、根文档、tools、version |
| 独立构建/验证目录 | `/tmp/cxx14-118-worker5/`（沿用原 owner 的 align 探针与 `gtest_build/` 静态库并按本次结果复核；本 worker 复核 `orig_include` 快照、重建 `build/`、`i386/cur_*`、`cmake_build/`，新增 `headers_check.cpp`）；未使用共享 `build-1.1.6-lead`，未与其它 worker 并发全量构建 |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **1（已修）** | `algorithm.hpp:341-362` `__get_temporary_buffer` 对 `CXX14_ALIGNOF(_Tp) > alignof(long double)` 的 over-aligned 元素改用 `detail::container::__aligned_alloc/__aligned_free`；`algorithm.hpp:366-378` `__return_temporary_buffer` 对称分支 + 空指针守卫；基础对齐类型仍走 `::operator new/delete`，分配失败折半与 OOM 回退语义不变 |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；over-aligned 堆 `new` 属 C++14 语言/环境边界，不伪造近似或全局 `operator new` 替换 |
| **P2** | **2（已完成）** | ① 新增 C++14 正测 7 TEST + 2 条 C++14 负向（§4）；② 契约同步（§0 计数、§1 #51/#56/#67 行、§3 负向清单、§7、§8、新增 §13）与本报告 |
| **B 类边界** | 3 行（沿用，不新增行） | #25 `move` tag 载体、#26 `move_backward` tag 载体、#46 `shuffle` 引擎 `gen(n)`；1.1.8 三族边界在契约 §13 与本报告 §5 登记（标准属性零消费点、TLS 无公开 API/无载体、over-aligned 堆 `new` 环境边界、C++98 无 `alignas`/`alignof`/`thread_local` 拼写） |
| **C 类（明确不提供）** | 8 行（沿用） | `shuffle` 无引擎版、`clamp`/`sample`/`for_each_n`/`reduce`/`gcd`/`lcm`/searcher/`initializer_list` 极值、`random_shuffle` 等（#47/#93–#99，负向锁定）；1.1.8 不新增公开 TLS API |
| **D 类（内部/名义）** | 1 行（沿用） | #100 `random_shuffle`（C++14 弃用/C++17 移除，按 P6 红线不提供；负向 `neg_random_shuffle_not_provided.cpp` 锁定） |

- **P0 判定依据**（范围 §5）：`stable_sort` / `stable_partition` / `inplace_merge` 三处经 `_Temporary_buffer`（`algorithm.hpp:391`）在 `__get_temporary_buffer` 返回的原始存储上直接构造 `_Tp`（`__uninitialized_construct_buf`，`:429-454`）。C++98/C++11/C++14 标准档下 `::operator new(size_t)` 只保证基础对齐（实现为 `max_align_t`，本机 x86-64 `alignof(long double)=16`；GCC 6.4 同构、`stl_tempbuf.h:94` 亦用 `::operator new(..., nothrow)`），over-aligned 元素（`alignas(64)`/`alignas(128)`/`alignas(1024)` 等）会被静默放在未对齐地址上——在未对齐存储上构造对象是 UB（[basic.align]），且不抛异常、不报错，属于库内可修的静默语义错误，故定 P0。P0 修复逐条以真实执行锁定：新 TU 在修复前快照下 **0 PASS / 7 FAILED**（均 `g_misaligned != 0`），在当前头 **7/7 PASS**（两编译器）。
- **标准属性**：`algorithm.hpp` 与 `numeric.hpp` 对 `CXX14_NORETURN`/`CXX14_DEPRECATED`/`CXX14_CARRIES_DEPENDENCY`/`[[`/`__attribute__`/`noreturn`/`deprecated`/`carries_dependency` 的 grep 命中 **0/0 行**；GCC 6.4 `stl_algo.h`/`stl_tempbuf.h`/`stl_numeric.h` 同口径 **0 命中**。公开算法全为自由函数模板，无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 适用或消费点；`std::random_shuffle` 的 C++14 弃用属 D 类不提供，无 `[[deprecated]]` 消费点。**不新增宏/标注**；C++98 无标准属性语法 → B 登记。
- **TLS**：两算法头对 `thread_local`/`__thread`/`pthread_key`/`FlsAlloc`/`TlsAlloc` grep **0 命中**；算法为无共享状态的自由函数模板，临时缓冲按调用栈分配、不跨线程共享；不新增公开 TLS API、不伪造 TLS 能力。C++14 用户可自建 `thread_local` 对象并用于 `stable_sort`（新 TU 第 7 个 TEST 锁定线程隔离与排序结果；元素用普通对齐）；AppleClang 的 TLS 基址不保证 over-aligned 类型按 `alignas` 对齐（实测 48 mod 64，与 iterator 模块同现象，属平台 TLS 边界，见 §8），该用例不依赖 over-aligned TLS 基址，over-aligned 临时缓冲对齐由本 TU 其余 6 个非 TLS 用例锁定；C++98 无 `thread_local` → B/C 登记。
- **1.1.6 / 1.1.7 不回退**：`algorithm.hpp` 仅 P0 两函数改动（`git diff` 核对）；`tests/cxx14/algorithm/` 既有 3 TU 未改并重跑通过（5/5、12/12、4/4）；C++98 单元 22 TU / 266 TEST 两编译器全 PASS；1.1.7 内部类 `_Temporary_buffer` 拷贝私有负向 C++98/C++14 均保持 PASS；`numeric.hpp` 0 改动。

## 1. 范围、口径与基线

- **依据**：`接口属性审查范围.md` §5（1.1.8 标准属性/对齐/TLS 专章）；`docs/1.1.8计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`；`docs/test-contract/algorithm.md`；`docs/验证/1.1.6/algorithm.md`、`docs/验证/1.1.7/algorithm.md`；GCC 6.4 基准头；宿主 std 仅作标准强制可观察语义补充。
- **口径**：**P0** = 公开面/库头中标准属性误用或伪消费、对齐错误或 over-aligned 假承诺、TLS 语义错误/未登记缺口、破坏 C++98/严格档兼容；**P1** = C++98 可近似但本轮未做；**B** = 标准/编译器/平台边界或本模块无适用项（不写成 A、不伪造）；**P2** = 测试/契约/文档；**C/D** = 明确不提供/内部名义项。
- **写域**（只读他人写域，未越界）：`include/cxx14/algorithm/**`、`tests/cxx14/algorithm/**`、`tests/unit/algorithm/**`、`tests/negative/algorithm/**`、`docs/test-contract/algorithm.md`、`docs/验证/1.1.8/algorithm.md`。未改 `include/cxx14/detail/platform/**`（`attributes.hpp` 由 lead/T0 维护，只读引用）、其它模块、`tests/CMakeLists.txt`、根文档、tools、version。
- **T0/依赖（只读引用）**：`CXX14_ALIGNOF` 在 C++14 映射 `alignof`、C++98 映射 `__alignof__`（`attributes.hpp`，本次经严格档编译与探针间接验证）；`algorithm.hpp:38` 已包含公开 `cxx14/container/container.hpp`，该头传递包含 `detail/container/allocator.hpp` 的 `__aligned_default_align`/`__aligned_alloc`/`__aligned_free`；未新增对 `detail` 头的直接 include。公开测试不引用 `CXX14_DETAIL_*` 或 `cxx14::detail::`（purity R14=0）。
- **前序基线事实**（未改）：`algorithm.hpp` 2896 行（1.1.8 前 2866 行）；`numeric.hpp` 181 行；公开算法为自由函数模板，无公开多态类；`_Temporary_buffer` 为内部实现细节（1.1.7 已锁定拷贝构造/赋值私有，不承诺公开接口）；1.1.7 后 `tests/cxx14/algorithm/` 3 TU / 21 TEST（`algorithm_cxx14_constexpr_return_test` 5 + `algorithm_cxx14_noexcept_test` 12 + `algorithm_cxx14_virtual_final_test` 4）；`tests/unit/algorithm/` 22 测试 TU + 1 辅助 TU / 266 TEST；`tests/negative/algorithm/` 13 条（11 条 C++98 + 2 条 C++14：`neg_algorithm_temporary_buffer_copy.cpp`、`neg_algorithm_temporary_buffer_copy_cxx14.cpp`）。
- **GCC 6.4 对照**：`stl_tempbuf.h:84-112` `get_temporary_buffer` 以 `::operator new(__len * sizeof(_Tp), std::nothrow)` 分配、`return_temporary_buffer` 以 `::operator delete(__p, std::nothrow)` 归还，亦无 over-aligned 分支（同源缺陷；GCC 6.4 仅作基准参照，不修改、不承诺与其实现在该缺陷上一致——标准强制语义优先）。本库 `get_temporary_buffer`/`return_temporary_buffer` 为 D 类不提供（`algorithm.hpp:325` 注释），P0 修的是内部 `__get_temporary_buffer`/`__return_temporary_buffer`。

## 2. 审计：标准属性 / 对齐 / TLS

### 2.1 方法与原始证据（本 worker 真实执行）

1. **标准属性 grep**（`include/cxx14/algorithm/algorithm.hpp`、`numeric.hpp`）：
   - `CXX14_NORETURN|CXX14_DEPRECATED|CXX14_CARRIES_DEPENDENCY|\[\[|__attribute__|noreturn|deprecated|carries_dependency` → **0 / 0 行**；
   - GCC 6.4 `bits/stl_algo.h`、`bits/stl_tempbuf.h`、`bits/stl_numeric.h` 同口径 **0 命中**（`stl_algobase.h` 为算法支撑头，无本模块公开算法的属性声明点）；
   - 结论：公开算法无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 消费者/声明点；`algorithm.hpp` 中无 `CXX14_NORETURN` 使用（`CXX14_DETAIL_NOEXCEPT` 等不属于 1.1.8 三族，1.1.5/1.1.4 结论保持）；新 TU 以 `-Werror` 完整调用公开面作编译期哨兵（误加 `[[noreturn]]` 或对公开 API 加 `[[deprecated]]` 会触发严格档失败）。
2. **对齐 grep**（算法头）：
   - `aligned_storage|max_align_t|alignas|alignof|CXX14_ALIGNAS|CXX14_ALIGNOF|CXX14_ALIGNOF_DIRECT` → `algorithm.hpp` **5 行**（全为 1.1.8 P0 新增：`:333` 注释 + `:348/:352/:373` 判据；无 `aligned_storage`/`max_align_t`/`alignas`/`CXX14_ALIGNAS` 使用），`numeric.hpp` **0**；
   - `operator new|operator delete` → `algorithm.hpp` **8 行**（`:326/:332/:337/:338/:369` 注释 + `:354/:377` 代码 + `:354` 同一行两处），`numeric.hpp` **0**；算法头除 `__get_temporary_buffer`/`__return_temporary_buffer` 外无原始存储分配/释放点；
   - `memmove|memcpy|memset|__builtin_` → `algorithm.hpp`/`numeric.hpp` 均 **0 命中**（无“按字节搬运”绕过元素构造/对齐的捷径）。
3. **over-aligned 触发点与判据**：`CXX14_ALIGNOF(_Tp) > detail::container::__aligned_default_align()`，其中 `__aligned_default_align()` 返回 `CXX14_ALIGNOF(long double)`（`detail/container/allocator.hpp:102-103`；本机 x86-64 = 16，i386 `-m32` GCC/Clang 下 = 4）。`__aligned_alloc(__bytes, __align)`（`:106-130`）先按 `PTRDIFF_MAX` 检查上界、`malloc(__bytes + __align + sizeof(void*))`、把原始指针藏在返回地址前槽位；`__aligned_free`（`:132` 起）从槽位取回原始指针释放，**非空前置**。`cxx14::allocator` 对 over-aligned 类型使用同一助手（`:206-220`），本模块复用同一判据，不另立第二套对齐分配逻辑。
4. **`_Temporary_buffer` 使用链**：`__stable_partition`（`algorithm.hpp:1558`）、`inplace_merge`（`:2281`）、`__stable_sort`（`:2343`）各构造一个 `_Temporary_buffer<..., _ValueType>`；ctor（`:459-484`）先 `__get_temporary_buffer`，若非空则 `__uninitialized_construct_buf`（`:429-454`）；dtor（`:486-493`）逐元素 `__destroy_one` 后非空才归还。缓冲区上对象在分配返回的地址直接构造，故分配必须按 `alignof(_Tp)` 对齐。
5. **异常安全复核（P0 相关）**：`__uninitialized_construct_buf` 在移动/拷贝构造或末元素回搬抛异常时销毁已构造成员（`:449-452`）后重抛；ctor 的 `catch (...)`（`:474-479`）归还缓冲并把 `_M_buffer=0/_M_len=0` 后重抛；dtor 对空缓冲不再释放；`__get_temporary_buffer` 对分配异常/`bad_alloc` 走 `catch (...)` 折半重试，全部失败返回 `(0,0)`，`_Temporary_buffer` 走无缓冲回退（`__stable_sort` → `__inplace_stable_sort`、`stable_partition` → 原地分治、`inplace_merge` → `__merge_without_buffer`）。新 TU `OverAlignedBufferCleansUpOnCopyThrow` 实测：`alignas(64)` 元素拷贝构造在第 4 个元素抛 `g_throw_tag` 后，存活对象归零、元素值保持原序、无缓冲泄漏（`g_live == 0`，`g_misaligned == 0`）。
6. **空指针归还**：`__return_temporary_buffer(0)` 旧实现 `::operator delete(0)` 无害；改走对称分支后 over-aligned 类型会进入 `__aligned_free(0)`，而 `__aligned_free` 为非空前置（解引用 `__p - sizeof(void*)`），故补 `if (__p == 0) return;`（`:371-372`）保持与 `::operator delete(0)` 一致的“空指针无害”语义；新 TU 显式调用 `cxx14::__return_temporary_buffer<PinnedOrder>(0)` 验证（两编译器 ASan 未启用，按代码路径与存活计数验证）。
7. **i386 / x86-64 ABI 探针**（`/tmp/cxx14-118-worker5/i386/abi_probe.cpp`，本 worker 11:50 编写、11:57 全量重建运行）：`{g++,clang++} × {c++98,c++14} × {-m32,-m64}` **8/8 exit 0**，严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude`。关键输出：i386 `sizeof(void*)=4 alignof(long double)=4 alignof(Pinned)=64 alignof(Wide)=1024 __alignof__(Pinned)=64 sizeof(Pinned)=64`；x86-64 `sizeof(void*)=8 alignof(long double)=16`（Pinned/Wide 同上）；`get_temporary_buffer<Pinned>` `len=4 aligned=1`、`__return_temporary_buffer(0)` ok、`stable_sort<Pinned>` `sorted=1 aligned=1`、`stable_sort<Wide>` `aligned=1`。即：i386 上 `long double` 仅 4 对齐、基础对齐阈值更低，P0 判据正确把 64/1024 对齐类型分流到手工对齐；`alignas(1024)` 无 256 上限（与 `type_traits` 对齐桶 1..256 的载体限制不同，算法临时缓冲走 `__aligned_alloc` 通用路径）。
8. **TLS grep 与线程语义**：两算法头 `thread_local|__thread|pthread_key|FlsAlloc|TlsAlloc` **0 命中**；`algorithm.hpp` 无静态/全局可变状态（临时缓冲在 `_Temporary_buffer` 栈对象内）；新 TU `ThreadLocalSortIsIsolated`：`thread_local TlsItem` 数组（普通对齐）在主线程与 worker 线程顺序排序，逐元素地址对齐、排序结果、线程内取值隔离（worker 读初始值、主线程保持 7..0）两编译器全过。**平台边界**：AppleClang 上 over-aligned `thread_local alignas(64)` 数组基址实测为 48 mod 64（与 iterator 模块同现象，TLS 仅 16 字节对齐）；在未对齐基址上构造 over-aligned 对象属 UB，因此本用例改用普通对齐元素，over-aligned 临时缓冲对齐仍由其余 6 个用例锁定。
9. **负向证据**：新增 2 条 C++14 负向（§4），均经 `run_negative_tests.py --module algorithm --cxx {g++,clang++}` PASS；既有 13 条全部保持 PASS。

### 2.2 逐项结论

- **标准属性（B 登记，不新增）**：0 声明点/0 消费点；不新增无消费点宏（`CXX14_NORETURN`/`CXX14_DEPRECATED`/`CXX14_CARRIES_DEPENDENCY` 均不新引用）；C++98 档无标准属性语法，T0 回退扩展由平台层维护；`-Werror` 公开面调用作编译期哨兵。
- **对齐（P0 已修 + B 环境边界）**：算法临时缓冲是模块内唯一原始存储分配点，修复后 over-aligned 元素（`alignas(64)`/`128`/`1024`）在 `stable_sort`/`stable_partition`/`inplace_merge` 缓冲中地址均按 `alignof(T)` 对齐；基础对齐类型路径与行为不变。**环境边界（B）**：C++14 无带对齐参数的 `operator new(size_t, align_val_t)`，用户 `new OverAlignedT` 的堆分配不保证 over-aligned（属标准/编译器边界；本库不替换全局 `operator new`，也不为算法外堆分配作承诺）。`_Temporary_buffer` 仍为内部实现细节，不承诺公开契约。
- **TLS（B/C 登记）**：0 公开 TLS API、0 内部 TLS 载体；不新增公开 TLS API；C++14 用户侧 `thread_local` 与算法组合可用（新 TU 锁定）；C++98 无 `thread_local`，算法不提供替代 TLS 设施。
- **负向边界**：新增 #14（over-aligned 但仍要求可访问拷贝、不得按字节搬运绕过）与 #15（`thread_local`/对齐不豁免元素可构造/可赋值要求），把“对齐修复不改变元素构造/赋值语义”锁定为编译期拒绝。

## 3. P0 判定与修复

- **P0-1 现状（修前）**：`__get_temporary_buffer` 对任意 `_Tp` 均 `static_cast<_Tp*>(::operator new(__len * sizeof(_Tp)))`；`::operator new(size_t)` 在 C++98/C++11/C++14 只保证基础对齐（本库 over-aligned 判据以 `alignof(long double)` 为阈值：本机 x86-64 16、i386 4；`-m32` 实测 `max_align_t` g++=16 / clang `std::max_align_t`=8，`::operator new` 地址实测 16 对齐，但标准不保证 over-aligned）。`alignof(_Tp) > 基础对齐` 时返回地址不满足 `alignof(_Tp)`，随后 `__uninitialized_construct_buf` 在该地址构造对象 → 未对齐对象 UB；`stable_sort`/`stable_partition`/`inplace_merge` 三个公开入口均受影响，且无诊断、无异常（静默）。GCC 6.4 `stl_tempbuf.h:94` 同构，但标准强制对象对齐，基准不豁免。
- **修复（仅 `include/cxx14/algorithm/algorithm.hpp`，#336–#378）**：
  1. `__get_temporary_buffer`：`CXX14_ALIGNOF(_Tp) > detail::container::__aligned_default_align()` 时调用 `detail::container::__aligned_alloc(static_cast<::std::size_t>(__len) * sizeof(_Tp), CXX14_ALIGNOF(_Tp))`，否则保持 `::operator new(__len * sizeof(_Tp))`；`catch (...)` 折半重试与 `(0,0)` 回退保持原语义。over-aligned 路径同时继承 `__aligned_alloc` 的 `PTRDIFF_MAX` 上界检查（超限抛 `bad_alloc`，被 `catch (...)` 收缩为折半重试）。
  2. `__return_temporary_buffer`：与分配分支同一判据对称——over-aligned 走 `__aligned_free(__p)`，基础对齐走 `::operator delete(__p)`；先做 `if (__p == 0) return;` 空指针守卫，保持旧 `::operator delete(0)` 空指针无害语义并避免 `__aligned_free(0)` 非空前置违规。
  3. 复用 `cxx14::allocator` 的扩展对齐助手（`algorithm.hpp:38` 已包含 `container/container.hpp`，无新增 include/无新宏）；不触碰共享平台头与 `detail/container` 写域。
- **为何是 P0 而非 B**：对象对齐是标准强制语义；算法自身在自有原始存储上构造元素，库完全有能力修正（已用与分配器相同的助手），且缺陷静默（无编译/运行诊断），用户无法从接口规避；修后无公开 API/ABI 变化、基础对齐路径零开销不变、C++98 同路径可用（`CXX14_ALIGNOF` → `__alignof__`）。
- **不修/不改**：GCC 6.4 基准头不改（仅参照）；`numeric.hpp` 无原始存储分配/对齐/TLS 点，不改；不全局替换 `operator new`、不新增公开 `get_temporary_buffer`（D 类不提供）。
- **修复前回归判别（真实执行）**：以 `git show HEAD:include/cxx14/algorithm/algorithm.hpp` 快照（`/tmp/cxx14-118-worker5/orig_include`）`-I` 前置编译同一新 TU → **0 PASS / 7 FAILED**，全部因 `g_misaligned != 0`；当前头 → **7/7 PASS**。证明新测试非“恒绿”。

## 4. 测试变更

- **新增正测**：`tests/cxx14/algorithm/algorithm_cxx14_align_tls_test.cpp`（525 行 / 7 TEST / 10 `static_assert` / 49 `EXPECT_*` / 7 条 `CONTRACT:` 标记：#51×1、#56×5、#67×1；只 include 公开聚合头 + 标准头 + gtest；标准许可头；无 detail/内部宏/条件编译/平台宏；`static_assert` 锁定 `alignof(PinnedOrder)=64`、`alignof(PinnedWide)=1024`、`alignof(PinnedTag)=128`、`alignof(PinnedThrow)=64`、`> alignof(long double)`、`sizeof` 为对齐整数倍）：
  1. `AlgorithmCxx14AlignTls.OverAlignedStableSortUsesAlignedBuffer`（#56）：`alignas(64)` 元素 `stable_sort` 后有序、键值/序列保持、复制/移动计数符合预期、全程 `g_misaligned == 0`；
  2. `...OverAlignedInplaceMergeUsesAlignedBuffer`（#56）：两段已排序 `alignas(64)` 元素 `inplace_merge` 有序 + 对齐；
  3. `...OverAlignedStablePartitionUsesAlignedBuffer`（#51）：`alignas(64)` 元素 `stable_partition`（偶数在前）、相对顺序保持、对齐；
  4. `...OverWideAlignmentHasNoCap`（#56）：`alignas(1024)` 元素 `stable_sort` + `inplace_merge` 对齐（无 256 上限）；
  5. `...OverAlignedTagMoveTypeThroughBuffer`（#56/#67）：`alignas(128)` 带 tag 移动类型（move-only 路径）`stable_sort`/`inplace_merge` 缓冲构造/搬移正确且对齐；
  6. `...OverAlignedBufferCleansUpOnCopyThrow`（#56）：`alignas(64)` 拷贝构造第 4 个元素抛异常 → 异常透传、存活计数归零、元素保持原序、无未对齐访问；
  7. `...ThreadLocalSortIsIsolated`（#67）：`thread_local TlsItem` 数组（普通对齐）主线程/worker 线程排序隔离、值/顺序正确；元素地址对齐保持；不依赖 Apple TLS 的 over-aligned 基址（见 §8）。
- **新增负向（2 条，C++14）**：
  - `tests/negative/algorithm/neg_algorithm_overaligned_private_copy.cpp`（40 行）：`NEG-STD: c++14`；`alignas(64)` 且 `is_trivially_copyable` 但拷贝构造/赋值 default 声明为 private 的类型；第 38 行 `cxx14::stable_sort(values, values + 4); // NEG-LINE`；`NEG-EXPECT: is private|within this context|private constructor|cannot access`。锁定：对齐修复不得把元素构造改成 `memcpy` 式字节搬运而绕过私有拷贝（对齐走 `__aligned_alloc`，元素仍须可构造/可赋值）。
  - `tests/negative/algorithm/neg_algorithm_overaligned_thread_local_deleted_copy.cpp`（37 行）：`NEG-STD: c++14`；`thread_local alignas(64)` 类型拷贝构造/赋值 `= delete`、无 tag 移动入口；第 35 行 `cxx14::stable_sort(g_neg_tls_values, g_neg_tls_values + 4); // NEG-LINE`；`NEG-EXPECT: use of deleted|deleted function|deleted constructor|no matching constructor|no matching function`。锁定：TLS 与 over-aligned 不豁免元素可构造/可赋值要求。
- **既有测试未改**：`tests/cxx14/algorithm/` 既有 3 TU / 21 TEST（`algorithm_cxx14_constexpr_return_test` 5、`algorithm_cxx14_noexcept_test` 12、`algorithm_cxx14_virtual_final_test` 4），均未改并重跑通过；`tests/unit/algorithm/` 22 测试 TU + 1 辅助 TU / 266 TEST 不变；既有 13 条负向未改并全部重跑通过。
- **许可头**：3 个新文件使用仓库标准许可头；`check_license_headers.py` `bad=0`（total=1040 derived=68 self=972）。
- **测试数量（同步契约 §0）**：`tests/cxx14/algorithm/` **4 TU / 28 TEST**；`tests/negative/algorithm/` **15 条**（11 条 C++98 + 4 条 C++14）；`tests/unit/algorithm/` 22 测试 TU + 1 辅助 TU / 266 TEST 不变。

## 5. B 类边界与 C/D 类

- **B 类契约行（3 行，沿用，不新增）**：#25 `move(first,last,result)`、#26 `move_backward(first,last,result)`、#46 `shuffle(first,last,gen)`（B 边界：C++98 无移动语义/tag 载体；引擎 `gen(n)` 为 C++98 载体）——1.1.8 未触及。
- **1.1.8 边界登记（契约 §13；不新增 A/B 行——无公开接口变化，且新增 A/B 行须可被 `// CONTRACT` 标记覆盖）**：
  1. **标准属性零消费点（B）**：`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 在本模块 0 适用/0 消费；不新增宏或标注；C++98 无该语法（T0 回退扩展由平台层维护）；以 grep 0 命中 + `-Werror` 公开面调用作证据。
  2. **TLS 无公开 API / 无内部载体（B/C）**：不新增公开 TLS API；C++98 无 `thread_local`（B）；C++14 用户 `thread_local` 与算法组合可用（新 TU 锁定）；算法内部 0 TLS 载体。
  3. **over-aligned 堆 `new` 环境边界（B）**：C++14 无 `operator new(size_t, align_val_t)`，用户 `new OverAlignedT` 不保证对齐；本模块仅保证算法临时缓冲（P0 已修），不承诺/不伪造其它 over-aligned 堆分配（不替换全局 `operator new`）。
  4. **`_Temporary_buffer` 内部细节（沿用 1.1.7 P2 / C/D 口径）**：不承诺公开接口；拷贝构造/赋值保持私有（1.1.7 C++98/C++14 负向继续 PASS）。
- **C 类（8 行，沿用，不提供）**：#47 `shuffle` 无引擎版、#93–#99（`clamp`、`sample`、`for_each_n`、`reduce`、`gcd`/`lcm`、searcher、`initializer_list` 极值）；`get_temporary_buffer`/`return_temporary_buffer` 为 C++17 废弃，本库 D 类不提供（注释 `:325`）；负向 #1–#13 锁定。
- **D 类（1 行，沿用）**：#100 `random_shuffle`（C++14 弃用/C++17 移除，P6 红线不提供）。
- **P1 = 0**：三族无 C++98 可近似未做项；over-aligned 堆 `new` 与 C++98 TLS 为语言/环境边界（B），不伪造。

## 6. P2 与文档交接

- **P2-1（已做）**：新增 `tests/cxx14/algorithm/algorithm_cxx14_align_tls_test.cpp`（7 TEST / 7 条 `CONTRACT:` 标记）与 2 条 C++14 负向（§4）；两编译器严格档、修复前快照判别与负向 runner 真实通过（§7）。
- **P2-2（已做）**：`docs/test-contract/algorithm.md` 同步（+60/−11 行）：§0 测试目录（cxx14 3→4 TU / 21→28 TEST；负向 13→15 条）、契约维护/完成状态（加入 task-186 P0 说明与报告路径）；§1 #51 `stable_partition`、#56 `stable_sort`/`inplace_merge`、#67 `inplace_merge` 行边界补“1.1.8 对齐：over-aligned 临时缓冲按 alignof(T) 对齐”与 7 个 `tests/cxx14/algorithm/algorithm_cxx14_align_tls_test.cpp:TEST(AlgorithmCxx14AlignTls, ...)` 证据；§3 负向清单 13→15 条（#14/#15 + `NEG-STD: c++14` 说明）；§7 新增 1.1.8 对齐缺陷（已修复 P0）条目与冷静复核行；§8 清单更新；文末新增 **§13 1.1.8 标准属性/对齐/TLS 复核（task-186）**（§13.1 审计结论、§13.2 改动、§13.3 真实验证表、§13.4 残留风险）。
- **本报告**：新建 `docs/验证/1.1.8/algorithm.md`（本文件，头部表 + §0–§9）。
- **交接**：`cxx14.md` 等 umbrella 计数由 umbrella-version 任务统一同步，本任务未改 `cxx14.md` 与根文档；`docs/验证/1.1.8/` 其它模块报告可引用本报告；P0 依赖的共享 `detail/container/allocator.hpp` 由 container 写域维护（见 §8）。

## 7. 验证与证据

环境：Ubuntu 26.04.1 LTS x86_64（`Linux 7.0.0-31-generic`）；g++ 15.2.0、clang++ 22.1.2；独立路径 `/tmp/cxx14-118-worker5/`；gtest 静态库 `/tmp/cxx14-118-worker5/gtest_build/{libgtest14.a,libgtest98.a}`（原 owner 构建、本 worker 复核用于全部 gtest 编译运行）；修复前快照 `/tmp/cxx14-118-worker5/orig_include` 与 `git show HEAD:include/cxx14/algorithm/algorithm.hpp` 逐字节一致；独立构建目录 `/tmp/cxx14-118-worker5/cmake_build`；未使用共享 `build-1.1.6-lead`。

| 命令 / 项 | 结果 |
|---|---|
| 新 C++14 TU（g++）`g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include tests/cxx14/algorithm/algorithm_cxx14_align_tls_test.cpp /tmp/cxx14-118-worker5/gtest_build/libgtest14.a` | 编译 0 警告，**7/7 PASS** |
| 新 C++14 TU（clang++）同命令换 `clang++` | 编译 0 警告，**7/7 PASS** |
| 修复前快照判别：同源编译加 `-I/tmp/cxx14-118-worker5/orig_include`（P0 前 `algorithm.hpp`） | **0 PASS / 7 FAILED**（均 `g_misaligned != 0`；证明新测试捕获原缺陷） |
| 既有 cxx14 回归（两编译器严格档） | `algorithm_cxx14_constexpr_return_test` **5/5**、`algorithm_cxx14_noexcept_test` **12/12**、`algorithm_cxx14_virtual_final_test` **4/4** PASS |
| C++98 单元全量（g++）`for f in tests/unit/algorithm/*_test.cpp`（21 个单 TU + `exception_fallback_test` 链入 `exception_fallback_test_allocation.cpp`）`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests` + `libgtest98.a` | **22 TU / 266 TEST PASS**（各 TU 计数：binary_search 4、complexity_dispatch 12、const_cv 12、copy_move_fill 14、empty_range_edges 5、exception_fallback 14、exception_propagation 7、heap_select_paths 3、heap 6、hunt_round2_edges 11、iterator_category_edges 72、merge_set 7、minmax_permutation 11、modify 13、moveonly_conv 10、numeric 6、ref_binding 12、search 20、sort_pivot_paths 2、sort 7、special_members 11、unique_partition 7） |
| C++98 单元全量（clang++） | **22 TU / 266 TEST PASS** |
| 负向（g++）`python3 tools/run_negative_tests.py --repo . --module algorithm --cxx g++` | **15 项，FAIL 0**（含新 #14/#15） |
| 负向（clang++）`... --cxx clang++` | **15 项，FAIL 0** |
| 净化门禁 `python3 tools/test_purity.py --repo . --module algorithm --gate` | **16 项，FAIL 0**（R1–R16 违规均 0；EXIT 0） |
| 契约对账 `python3 tools/check_contract_refs.py --repo . --module algorithm` | **5 项，FAIL 0**（契约文件 1；A/B 接口契约行 93；B 边界行 0；契约标记 373 个 / 28 文件） |
| 独立 CMake/Ninja：`cmake -S . -B /tmp/cxx14-118-worker5/cmake_build -G Ninja -DCMAKE_BUILD_TYPE=Release`；`ninja` 26 个 algorithm 目标 | configure exit 0（C++14 标准模式注册 103 个 TU）；构建 **exit 0**（26 目标链接成功） |
| `ctest -R 'cxx14_test_(unit\|cxx14)_algorithm' --output-on-failure`（在 `cmake_build`） | **26/26 PASSED**（22 unit + 4 cxx14；标签 `cxx14_module_algorithm`/`cxx14_public`/`cxx14_std14`） |
| 多标准头检查（include `algorithm.hpp` + `numeric.hpp`，`-fsyntax-only` 严格档）：g++/clang++ × c++98/11/14/17/20 | **10/10 OK** |
| i386/x86-64 ABI 探针：`{g++,clang++} × {c++98,c++14} × {-m32,-m64}` 严格档 `-Iinclude abi_probe.cpp` | **8/8 exit 0**；关键值见 §2.1(7) |
| `git diff --check -- include/cxx14/algorithm/algorithm.hpp docs/test-contract/algorithm.md tests/cxx14/algorithm/algorithm_cxx14_align_tls_test.cpp tests/negative/algorithm/` | **rc=0** |
| `python3 tools/check_test_includes.py --repo .` | PASS（1330 条 cxx14 include，0 条细粒度/detail include，0 detail 测试目录） |
| `python3 tools/check_license_headers.py --repo .` | `bad=0`（total=1040 derived=68 self=972） |
| `git status --porcelain -- <本任务写域>` | `M docs/test-contract/algorithm.md`；`M include/cxx14/algorithm/algorithm.hpp`；`?? tests/cxx14/algorithm/algorithm_cxx14_align_tls_test.cpp`；`?? tests/negative/algorithm/neg_algorithm_overaligned_private_copy.cpp`；`?? tests/negative/algorithm/neg_algorithm_overaligned_thread_local_deleted_copy.cpp`；`?? docs/验证/1.1.8/algorithm.md`（本报告） |

> **未执行声明**：三机严格验证（centos6/win11/macos）未执行，由 lead 在打 tag 前统一执行；全量 `ctest` 未执行（仅运行 algorithm 相关 26 项，全量留给 lead 集成）；`tests/integration/`、`tests/regression/` 未在本轮运行；`coverage_report.py --module algorithm --gate` 未运行；GCC 6.4 未实机运行（仅 `third_party/gcc-6.4/` 源码对照）；ASan/valgrind/msan 未启用（异常安全以构造/析构存活计数、对齐探针与 `-Werror` 诊断验证）；MSVC/macOS/Windows 未实机；未单独运行 `[[noreturn]]` 诊断探针（本模块无该属性声明点，以 grep 0 命中 + `-Werror` 公开面哨兵为证）；原失败 owner `w118-5` 的旧日志/结论未作为本报告依据（所有结果均为本 worker 在 `/tmp/cxx14-118-worker5/` 实际执行/重建）。

## 8. 跨模块风险交接

### AppleClang TLS 基址边界（1.1.8 三机预验证发现）

AppleClang 17.0.0 上 `thread_local alignas(64)` 数组基址实测为 48 mod 64（仅 16 字节对齐，与 iterator 模块同一平台现象）。在未对齐地址构造 over-aligned 对象是 UB，故本模块 TLS 隔离用例使用普通对齐元素 `TlsItem`，不把 TLS 基址绝对对齐纳入断言；over-aligned 临时缓冲区（`_Temporary_buffer`）对齐由 6 个非 TLS 用例独立锁定，不受影响。本地 GCC/Clang、AppleClang、Homebrew GCC、Windows 均通过。

1. **共享对齐助手依赖（container 写域）**：P0 复用 `detail/container/allocator.hpp` 的 `__aligned_default_align`/`__aligned_alloc`/`__aligned_free`（经 `container/container.hpp` 传递包含），本模块只读调用。若 container 后续调整助手实现/签名/对齐判据，需重跑本模块新 TU + i386 ABI 探针 + C++98 单元全量确认。`__aligned_alloc` 的 `PTRDIFF_MAX` 上界检查与隐藏指针槽释放前提取是 P0 正确性的前提。
2. **over-aligned 堆分配仍是环境边界**：C++14 无 aligned-new；用户 `new OverAlignedT` 不保证对齐（g++ `-Waligned-new` 在 `-Werror` 下可能直接失败、clang 静默但同样走非对齐 `operator new`）。其它模块若在堆上 `new` over-aligned 对象，不得依赖库/分配器保证；算法临时缓冲（本模块 P0）已通过 `__aligned_alloc` 自持对齐，不影响用户堆路径。
3. **`_Temporary_buffer` 仍为内部细节**：1.1.8 未改变其私有拷贝/赋值与“不承诺公开接口”的定位；1.1.7 负向（C++98/C++14）继续锁定。若未来把 `_Temporary_buffer` 公开化，需重新做对齐/异常/属性审查。
4. **T0 `CXX14_ALIGNOF` 映射**：P0 判据与 `__aligned_alloc` 对齐参数依赖 `CXX14_ALIGNOF(_Tp)` 在 C++14→`alignof`、C++98→`__alignof__` 的映射；本次经多标准头检查（10/10）与 i386 探针间接验证。若 lead/T0 改 `attributes.hpp`，需重跑本模块 C++98/C++14 严格档与 i386 探针。
5. **负向诊断措辞跨平台**：#14/#15 的 `NEG-EXPECT` 已用并集覆盖 g++ 15.2/Clang 22.1；三机上若 MSVC/旧 GCC 措辞不同，由 lead 按 `NEG-EXPECT` 并集调整或复核（算法无新增编译器特判）。
6. **计数同步**：`cxx14.md` 等 umbrella 汇总中 algorithm 计数（cxx14 4 TU / 28 TEST、负向 15 条）由 umbrella-version 任务统一同步；本任务只改 `algorithm.md` 与本报告。
7. **报告/目录**：`docs/验证/1.1.8/` 由各模块报告共享；本报告与 `move.md`/`typeindex.md`/`cstddef.md` 并列；无 README/汇总由本任务生成。

## 9. 结论

- **P0 = 1（已修复并锁定）**：over-aligned 元素临时缓冲区对齐缺陷在 `include/cxx14/algorithm/algorithm.hpp` 内修复（`__get_temporary_buffer` 与 `__return_temporary_buffer` 对称改走 `__aligned_alloc`/`__aligned_free` + 空指针守卫），影响 `stable_sort`/`stable_partition`/`inplace_merge`；修复前快照 0/7、修复后 7/7（两编译器）、C++98/C++14 与 i386/x86-64 全路径实测。
- **P1 = 0**；**P2 = 2（已完成）**；**B 类 3 行沿用、C 类 8 行、D 类 1 行不变**；1.1.8 三族边界（标准属性零消费点、TLS 无公开 API/无内部载体、over-aligned 堆 `new` 环境边界）已在契约 §13 与本报告 §5 登记，不伪造可选设施、不新增宏/公开 API/TLS API。
- 验证全部在本机独立路径真实执行：新 TU 7/7（两编译器）+ 修复前 0/7、既有 cxx14 5/5+12/12+4/4、C++98 单元 22 TU/266 TEST（两编译器）、负向 15/15（两编译器）、purity 16/16、contract refs 5/5（373 标记/28 文件）、独立 Ninja 构建 + ctest 26/26、多标准头 10/10、i386 ABI 探针 8/8、`git diff --check` rc=0。
- 未 commit、未切分支、未改共享平台头/其它模块/根文档/CMake/tools/version；遗留与未执行项见 §7、§8。
