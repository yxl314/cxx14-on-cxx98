# umbrella/version 模块 1.1.8 审查报告（标准属性 / 对齐 / TLS）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.8（标准属性 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`；对齐 `alignas`/`alignof`/`aligned_storage`/`aligned_union`/`max_align_t`/over-aligned；TLS `thread_local` 与内部 TLS 载体；伞头 F7 宏纪律/宏残留白名单/版本入口） |
| 模块 | umbrella-version（公开聚合头 `include/cxx14/cxx14.hpp` 54 行、版本头 `include/cxx14/version.hpp` 51 行、平台层 `include/cxx14/detail/platform/**` 的宏残留/属性映射使用面；**本轮库文件仅 `cxx14.hpp` 注释 1 处改动（52→54 行，无语义/包含顺序变化）**；`version.hpp` 与 `detail/platform/**` 均 0 改动） |
| 任务 | `task-203`（1.1.8 审查线程池；原 task-201 `type_traits` 完成后按 lead 指示领取） |
| 分支 / 基线提交 | `ver118/integration` @ `069fe61a`（起点；共享工作区 `/home/wpx/桌面/tmp/cxx14-111-base` 含 lead 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未 push / 未 ssh） |
| 审查日期 | 2026-12-22 |
| 结论 | **P0 = 0**（本模块自身）；**P1 = 0**；**P2 = 4**（①F7 宏纪律注释对齐公开宏白名单；②契约 `cxx14.md` 新增 #22–#25、§7 B-9、负向清单与 §0 计数同步；③新增 C++14 正向 TU 6 TEST + 1 条 `NEG-STD: c++14` 负向；④版本 bump 与 API 快照刷新由 lead 在 1.1.8 收口统一执行——已在契约 §0 写明必改项）；**B 类边界 3 项**（契约 #23、§7 B-9 两处归并）+ **C 类 2 项**（契约 #24 TLS 公开 API 不提供；#25 C++14 `_t` 别名 `aligned_storage_t`/`aligned_union_t` 不提供）；宏残留复测 **512（g++）/ 513（clang++）** 与 1.1.7 相同 |
| 关键跨模块事实 | 协作 `type_traits` 1.1.8 **P0**（`aligned_union::alignment_value` 缺类外定义，GCC 6.4 `type_traits:2105-2106` 参照）已在 task-201 修复并由本任务经伞头 ODR 使用验收（`&AUnion::alignment_value`、`-O0`/`-O2` 两编译器 6/6 PASS） |
| 测试 | 新增 `tests/cxx14/cxx14/umbrella_cxx14_align_attr_tls_test.cpp`（429 行 / 6 TEST / 24 处编译期断言（22 `static_assert` + 2 `CXX14_STATIC_ASSERT`）/ 55 处 `EXPECT_*/ASSERT_*` / 5 个 `// CONTRACT:` 标记：#22 ×4、#23 ×1）；新增负向 `tests/negative/cxx14/neg_cxx14_aligned_storage_alias_not_provided.cpp`（18 行，`NEG-STD: c++14`）；`tests/cxx14/cxx14/` 2→3 TU、7→13 TEST；`tests/negative/cxx14/` 13→14 条；`tests/unit/cxx14/` 21 主 TU + 25 辅助 TU / 106 TEST 未改；`tests/regression/cxx14/` 3 TU / 7 TEST 未改 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64 / Linux 7.0.0-31-generic）：新 TU 严格档 `-O2` 与 `-O0` 各 6/6 PASS（0 warning）；负向 14/14 PASS（两编译器）；独立 Ninja 构建 + `ctest`：umbrella 相关 27/27 PASS（21 unit cxx14 + 3 cxx14/cxx14 + 3 regression cxx14）；i386（`-m32`）伞头属性/对齐/TLS 探针 4/4 `PROBE-I386-UMBRELLA-OK`；purity 16/16、contract refs 5 项 PASS（16 A/B 行、129 标记/32 文件）、test includes PASS（1380 条/21 头）、license bad=0（1085 条）、layer PASS（161 头）、platform 10 项 FAIL 0；宏残留 512/513；`git diff --check` rc=0 |
| 文件清单 | 修改 `include/cxx14/cxx14.hpp`（+4/−2，52→54 行，仅 F7 注释）；修改 `docs/test-contract/cxx14.md`（+24/−9，182→197 行）；新增 `tests/cxx14/cxx14/umbrella_cxx14_align_attr_tls_test.cpp`（429 行）；新增 `tests/negative/cxx14/neg_cxx14_aligned_storage_alias_not_provided.cpp`（18 行）；新增本报告。**未改** `include/cxx14/version.hpp`、`include/cxx14/detail/platform/**`、其它公开头、`tests/unit/cxx14/**`、`tests/regression/cxx14/**`、`tests/negative/cxx14/` 既有 13 条、`docs/API分析/**`、`docs/1.1.8计划书.md`、`接口属性审查范围.md`、CMake、tools、根文档 |
| 独立构建/验证目录 | `/tmp/cxx14-118b-1/`（`gt/` 自建两编译器 gtest 静态库；`build/` 独立 CMake/Ninja 构建目录）；`/tmp/cxx14-118b-1-umb/`（`probe_i386_umbrella.cpp`、严格档编译日志、`measure.py` 宏残留复测脚本；均不入库） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 本模块公开面（伞头 20 include + 注释）无标准属性/对齐/TLS 的应修未修项：用户 `alignas`/`alignof`、`aligned_storage`/`aligned_union`、`max_align_t`、`[[noreturn]]`/`[[deprecated]]`、`thread_local` 经伞头在 C++14 档均按标准语义可用（真实探针 + 6 TEST 双编译器 `-O2`/`-O0` 实证）；公开 `[[noreturn]]` 消费点（`throw_with_nested`/`rethrow_exception`/`nested_exception::rethrow_nested`）重抛/包装后不返回；`aligned_union::alignment_value` 的 ODR 使用经伞头正常（协作 type_traits P0 已修）；`version.hpp` 仍 1.1.7 属 release bump 待办（非缺陷） |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；三族边界（`[[carries_dependency]]` 宿主差异、内部 ABI 头 GNU 属性、TLS 载体平台实现、无公开 TLS API、`_t` 别名不提供）登记为 B/C（契约 #23/#24/#25、§7 B-9），不新增/不伪造公开属性或 TLS 设施 |
| **P2** | **4** | ①`cxx14.hpp` F7 注释改写为指向契约 §1 #7/§7 B-8 的公开宏完整白名单（不改语义）；②契约 `cxx14.md` 同步（§0 计数、#22–#25、§4 负向 14、§7 B-9、§8 清单）；③新增 C++14 正向 TU 6 TEST + 1 条 C++14 负向；④版本 bump（`version.hpp` + 两处 `EXPECT_EQ(7, CXX14_VERSION_PATCH)` + API 快照重生成）由 lead 收口——契约 §0 已列必改项 |
| **B 类边界** | **3 项登记（#23、B-9，含 2 子项）** | `[[deprecated]]`/`[[carries_dependency]]` 无公开消费点；库内 `[[noreturn]]` 全经 `CXX14_NORETURN`（C++14 `[[noreturn]]`、C++98/11 `__attribute__((noreturn))`），`detail/platform/abi/itanium.hpp:111` 的 `__cxa_throw` 声明用 GNU `__attribute__((__noreturn__))`（ABI 头内部）；`[[carries_dependency]]` 用户可用性随宿主（g++ 15.2 `-Werror` 报 `'carries_dependency' attribute ignored [-Werror=attributes]`，clang++ 22.1 接受）；`[[deprecated]]` 声明须放全局作用域且不引用（匿名命名空间内会触发 `-Wunused-function`）；`alignas(512)` 局部对象在 x86-64/i386 两编译器可用，但 C++14 无 over-aligned `new`（g++ `-Werror=aligned-new` 拒绝 `new aligned_storage<256,256>::type`，属语言边界，库 allocator 以手工对齐分配路径处理） |
| **C 类（明确不提供）** | **2** | 契约 #24：`cxx14::thread_local`/TLS 公开 API 不提供（TLS 是语言关键字；内部载体仅 `detail/platform/os/`，唯一公开消费路径 `notify_all_at_thread_exit`）；契约 #25：C++14 `_t` 别名模板 `aligned_storage_t`/`aligned_union_t` 不提供（与 type_traits C07/C08 同口径） |
| **宏残留（#7/B-8）** | **512（g++）/ 513（clang++）** | 与 1.1.7 冻结值**完全相同**（无新增/删除宏）；分类：公开能力宏 143 + 内部实现宏 126（clang 127）+ `CXX14_DETAIL_*` 53 + B13 定宽整型族 55 + guard 135 = 512（clang 多 1 个 `CXX14_TT_*` 内部宏）；`cxx14.hpp` 注释改动未引入任何新宏 |

- **范围对照**：`接口属性审查范围.md` §5（1.1.8 标准属性/对齐/TLS；§5.2 A–D 审计内容；§5.3 P0/P1/P2 口径）、`docs/1.1.8计划书.md`（20 模块/8 worker/报告 9 节模板/不写宿主 std 实现定义差异/不触碰 version 与根文档）、`docs/铁面测试规范.md`、`tests/cxx14/README.md`、`docs/test-contract/cxx14.md`、`docs/验证/1.1.7/umbrella-version.md`。本模块职责：伞头/版本入口/平台层宏残留与属性映射使用面核查、契约与负向用例、报告（umbrella-version 在计划书 §4 中为轻量模块）。
- **前序完成**：task-201（type_traits 1.1.8）已先完成并回报 lead（P0 `aligned_union::alignment_value` 类外定义；契约 +65/−11；报告 `docs/验证/1.1.8/type_traits.md`）；本任务只经伞头验证该修复，不改 type_traits 文件。
- **验证概览**：新 cxx14 TU **6/6 PASS × {g++, clang++} × {-O2, -O0}**（0 warning）；负向 cxx14 **14/14 PASS**（两编译器）；`ctest` 27/27 PASS（21 unit cxx14 + 3 cxx14/cxx14 + 3 regression cxx14）；i386 探针 4/4；purity 16/16；contract refs 5 项 PASS；includes/license/layer/platform 全 PASS；宏残留 512/513；`git diff --check` rc=0。全量 `ctest`（C++ 447 项 + infra 13 = 460 项）/覆盖率/三机由 lead 集成时统一跑。

## 1. 范围、口径与基线

- 依据：`接口属性审查范围.md` §5、`docs/1.1.8计划书.md`、`docs/铁面测试规范.md`、`tests/cxx14/README.md`、`docs/test-contract/cxx14.md`、`docs/验证/1.1.7/umbrella-version.md`、`docs/验证/1.1.8/container.md`（报告格式基线）。
- 审查口径：**P0** = 公开面标准属性/对齐/TLS 的可观察错误（`[[noreturn]]` 未生效、`alignas`/`alignof` 宏映射破坏、over-aligned 容器/类型地址不对齐、TLS 公开 API 缺口误报等）；**P1** = C++98 可近似但本轮未做；**B** = 宿主/平台/编译器差异与库内部非公开使用，不写 A；**P2** = 测试/契约/文档；**C** = 明确不提供。
- 基线环境：`Linux 7.0.0-31-generic` x86_64，Ubuntu 26.04.1 LTS；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`；严格档统一 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`（部分验证加 `-O0`/`-m32`）。GCC 6.4 仅仓库源码对照（`third_party/gcc-6.4/include/c++/6/`：`type_traits:2031-2106`、`bits/nested_exception.h`、`bits/stl_list.h:112`、`bits/stl_tree.h:153`、`bits/forward_list.h:103`、`bits/hashtable_policy.h:246/1387`），未实机。
- 工作树基线：`HEAD = 069fe61a`（1.1.8 启动后共享工作区含 lead 与其它 worker 的未提交改动）；`version.hpp` 仍 1.1.7（`PATCH = 7`、`"1.1.7"`、注释 `10107`），release bump 由 lead 统一执行；`include/` 161 头；`tests/cxx14/` 1.1.7 冻结 96 TU，1.1.8 工作树快照 **116 个 `*_test.cpp`**（2026-12-22 12:57 实测；随并发 worker 增长）；`tests/cxx14/cxx14/` 3 TU / 13 TEST；`tests/negative/cxx14/` 14 条；`tests/unit/cxx14/` 21 主 TU + 25 辅助 TU / 106 TEST；`tests/regression/cxx14/` 3 TU / 7 TEST。
- 写域与目录约定：task-203 writeScopes 为 `tests/cxx14/umbrella`、`tests/negative/umbrella`，但仓库实际约定（`tests/README.md`、`tests/negative/README.md` 说明按 `tests/negative/<module>/`，cxx14 溢出关键词负向均落 `tests/negative/cxx14/`）下这两个目录不存在；经核查 `tests/cxx14/cxx14/`（2 个 1.1.7 伞头 C++14 TU）与 `tests/negative/cxx14/`（1.1.7 的 5 条伞头负向）为既有落点，本任务按既有约定落盘并在此说明，避免新建空模块目录。

## 2. 审计：伞头 / version / 宏残留 / 属性映射 / 对齐 / TLS

### 2.1 方法与原始证据（全部本机真实执行）

- 严格档编译运行（`/tmp/cxx14-118b-1-umb/`）：新 TU 以 `{g++,clang++} -std=c++14 {-O2,-O0} -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Ithird_party/googletest/include` 编译并链接 `/tmp/cxx14-118b-1/gt/libgtest{,_main}.$c.a`；4 组均 rc=0、0 warning、`[ PASSED ] 6 tests`。
- i386/宿主 ABI 探针 `probe_i386_umbrella.cpp`（经 `<cxx14/cxx14.hpp>`，不引用 detail）：`alignas(64)/alignas(256)/alignas(512)` 局部对象地址对齐、`aligned_storage<64,64>`/`aligned_storage<256,256>` 的 `alignof`/`sizeof` 与 placement new 地址对齐、`aligned_union<16, U256, int>::alignment_value` 的 ODR 取址、`max_align_t` 对齐 ≥ `long double`/`double`/`void*`、`thread_local` 跨线程隔离、`[[noreturn]]` 抛出后不返回；`{g++,clang++} × {-m64,-m32}` 4 组均 rc=0 并打印 `PROBE-I386-UMBRELLA-OK`。
- 宏残留复测（`/tmp/cxx14-118b-1-umb/measure.py include c++98`，空 TU 与 `#include <cxx14/cxx14.hpp>` TU 的 `-E -dM` 差集过滤 `include/cxx14/**.hpp`）：g++ 512 / clang++ 513（与 1.1.7 冻结值一致）；分类见 §0。
- 属性消费点 grep（全库）：公开头/平台头无 `[[deprecated]]`、`[[carries_dependency]]` 使用；`CXX14_NORETURN` 消费点：`error/exception.hpp`（`rethrow_exception`、`nested_exception::rethrow_nested`、`throw_with_nested`）、`concurrency/future.hpp`、`detail/error/throw_helpers.hpp`；`detail/platform/abi/itanium.hpp:111` 的 `__cxa_throw` 声明为 GNU `__attribute__((__noreturn__))`（ABI 头内部，非公开 API）；`detail/platform/compiler/attributes.hpp` 在 C++14 档映射 `CXX14_ALIGNAS(n)`→`alignas(n)`、`CXX14_ALIGNOF(T)`→`alignof(T)`、`CXX14_ALIGNOF_DIRECT(T)`→`alignof(T)`、`CXX14_NORETURN`→`[[noreturn]]`、`CXX14_ALIGNED_TYPE` 保持 `T __attribute__((aligned(n)))`（MSVC 支路 `__declspec`），C++98 档回退 GNU 属性（`__attribute__((aligned(n)))`/`__alignof__`/`__attribute__((noreturn))`）；`detail/platform/compiler/traits.hpp:36` 仅注释中出现 "deprecated"，无实际属性使用。
- TLS grep：全库无 `cxx14::thread_local`/公开 TLS API；内部 TLS 载体仅在 `detail/platform/os/*`（`native_key_t`、`__gthread_key_*`、`FlsAlloc` 垫片），唯一公开消费路径为 `notify_all_at_thread_exit`（`concurrency/condition_variable.hpp` 线程退出回调）。
- GCC 6.4 对照：`aligned_storage`（`type_traits:2031-2052`，union `__data[_Len]` + `struct __attribute__((__aligned__((_Align)))) {} __align`，默认 Align 为最大对齐）；`aligned_union`（`type_traits:2090-2106`，`_S_len = max(Len, sizeof...)`、`alignment_value` 类外定义 `:2105-2106`）；`nested_exception`（`bits/nested_exception.h`，`nested_ptr()==0` 时 `rethrow_nested()` 调 `terminate`）。

### 2.2 逐项结论

- **标准属性**：`[[noreturn]]`/`[[deprecated]]` 用户声明经伞头在 C++14 档可用（测试 3：全局作用域 `[[deprecated]]` 声明不引用、`[[noreturn]]` 函数抛出后不返回）；公开 `[[noreturn]]` 消费点重抛/包装链（测试 4）实测 `throw_with_nested` 在 `catch` 内构造 `nested_exception` 捕获 `current_exception()`，外层 `rethrow_nested()` 重抛原异常且不返回；`[[carries_dependency]]` 无公开消费、宿主差异登记 B（#23）。**无 P0**。
- **对齐**：`alignas`/`alignof`/`max_align_t` 经伞头可用（测试 1）；`aligned_storage` 1/4/64/256 桶与 `aligned_union` 尺寸/对齐/`alignment_value` ODR 使用经伞头正确（测试 2；协作 type_traits P0 修复前 `-O0` 两编译器链接失败，修复后通过）；x86-64 与 i386 探针均通过；over-aligned 容器节点/对象由各容器/allocator 模块负责（container 报告 7 项 B 登记）；C++14 无 over-aligned `new` 属语言边界（g++ `-Werror=aligned-new` 报警），库 allocator 以手工对齐分配路径处理。**无 P0**。
- **TLS**：无公开 TLS API（C，#24）；用户 `thread_local` 标量/过对齐/非平凡析构对象按线程隔离（测试 5：主线程 7 不被工作线程 11 污染、析构计数）；内部 TLS 载体经 `notify_all_at_thread_exit` 唤醒等待方（测试 6）。**无 P0**。
- **伞头/version**：`cxx14.hpp` 仅 20 include + F7 注释（无公开声明；20 个头序未改）；F7 注释原列举的公开宏子集不全（未列 `CXX14_VERSION*`/`CXX14_COMPILER_*` 等），本轮改写为指向契约 §1 #7/§7 B-8 的完整白名单口径（B-9 ⑥）；`version.hpp` 仍 1.1.7，bump 待办与硬编码断言位置（`tests/unit/cxx14/umbrella_macro_test.cpp:122`、`tests/regression/cxx14/hunt_r1_c9_01_test.cpp:73`，现为 `EXPECT_EQ(7, CXX14_VERSION_PATCH)`）已写入契约 §0。**无 P0**。

## 3. P0 判定与修复

- 本模块（umbrella-version）**P0 = 0，库修复 0 行**。
- 关联 P0（协作 `type_traits`，task-201 已修，本任务只读验收）：`cxx14::aligned_union<Len, T1..T8>::alignment_value` 为 `static const size_t` 成员而缺类外定义；C++14 档 `&AUnion::alignment_value` / 绑定引用时 `-O0` 两编译器均报 `undefined reference to cxx14::aligned_union<...>::alignment_value`。按 GCC 6.4 `type_traits:2105-2106` 补类外定义（`template <size_t _Len, class... _Types> const size_t aligned_union<_Len, _Types...>::alignment_value;`），修复后本任务测试 2（`&UmbrellaUnion256::alignment_value`）与 i386 探针在 `-O0`/`-O2`、g++/clang++ 均通过。

## 4. 测试变更

### 4.1 新增 `tests/cxx14/cxx14/umbrella_cxx14_align_attr_tls_test.cpp`（429 行 / 6 TEST）

- 仅经 `<cxx14/cxx14.hpp>` 公开头；C++14 严格档；`namespace {}` 辅助；无标准/平台/编译器/标准宏条件编译；`std::thread` 可用（tests/CMakeLists.txt 自动 `cxx14_link_threads`）。审计口径注释写明 P0=0、`[[carries_dependency]]` 不作正向断言（B）。
- 6 个 TEST：
  1. `StandardAlignasAlignofAndMaxAlignThroughUmbrella`：`alignas(64)`/`alignas(256)` 局部/成员对象与 `aligned_storage<64,64>`/`aligned_storage<256,256>` 的 `alignof`/`sizeof`/地址模对齐；`max_align_t` 对齐 ≥ `long double`/`double`/`void*`；`alignof` 与 `cxx14::alignment_of` 对拍。
  2. `AlignedStorageAndAlignedUnionBucketsThroughUmbrella`：1/4/64/256 桶 `sizeof`/`alignof` 与 placement new 构造；`aligned_union<16, U256, int>` 的 `sizeof`/`alignof`/`alignment_value` ODR 取址；`static_assert` 2 处（`max_align_t`、`aligned_storage<64,64>`）。
  3. `UserNoreturnAndDeprecatedAttributesAcceptedThroughUmbrella`：全局作用域 `[[deprecated]]` 函数/类型声明（不引用，`-Werror` 下仅验证关键字被接受）；`[[noreturn]]` 函数抛出后经 catch 继续（不返回）。
  4. `PublicNoreturnConsumersNeverReturn`：`throw_with_nested`（`catch(...)` 内包装）→ `nested_exception::rethrow_nested()` 重抛原异常且不返回；`rethrow_exception` 抛出后不返回。
  5. `ThreadLocalKeywordIsolatesPerThreadState`：`thread_local` 标量/`alignas(64)` 过对齐对象/非平凡析构对象（`std::atomic<int>` 析构计数）跨线程隔离与工作线程退出析构。
  6. `InternalTlsCarrierServesNotifyAllAtThreadExit`：`notify_all_at_thread_exit` + `std::mutex`/`std::condition_variable` + `std::thread` 线程退出回调唤醒等待方（内部 TLS 载体公开消费路径）。
- 结果：g++/clang++ × `-O2`/`-O0` 均 **6/6 PASS**、0 warning；`ctest` 目标 `cxx14_test_cxx14_cxx14_umbrella_cxx14_align_attr_tls_test` PASS。
- 关键语义核查：`nested_exception()` 默认构造 `_M_ptr(current_exception())`，在 `catch` 之外 `throw_with_nested` 时 `current_exception()` 为 null，`rethrow_nested()` 按标准/`libstdc++` 15 实测调 `terminate`（GCC 6.4 同形）；测试采用 `catch(...)` 内包装的标准惯用法，未把实现定义行为写成断言。

### 4.2 新增 1 条 C++14 负向用例（`tests/negative/cxx14/`，`NEG-STD: c++14`）

- `neg_cxx14_aligned_storage_alias_not_provided.cpp`（18 行）：`using umbrella_neg_aligned_storage_alias = cxx14::aligned_storage_t<64, 64>; // NEG-LINE: ...`（邻近行 `aligned_union_t<16, int>`）；`NEG-EXPECT: does not name a template type|no template named|is not a member|no member named|has not been declared`。锁定 C 类 §1 #25（C++14 `_t` 别名不提供）。
- 结果：`run_negative_tests.py --repo . --cxx {g++,clang++} --module cxx14 --gate` 均 **14/14 PASS**（含新用例）。

### 4.3 既有测试重跑（未改动，仅回归证据）

- `tests/cxx14/cxx14/` 其余 2 TU（constexpr、override_final）与 `tests/unit/cxx14/` 21 主 TU、`tests/regression/cxx14/` 3 TU 经独立 Ninja 构建并 `ctest`：**27/27 PASS**（`100% tests passed, 0 tests failed out of 27`）。
- `tests/negative/cxx14/` 既有 13 条未改，随 14 条合集全 PASS。

### 4.4 探针与原始输出（`/tmp/cxx14-118b-1-umb/`、`/tmp/cxx14-118b-1/`，不入库）

- `probe_i386_umbrella.cpp`：`{g++,clang++} × {-m64,-m32}` 均 `compile rc=0`、`PROBE-I386-UMBRELLA-OK`、`run rc=0`。
- 严格档编译：4 组 `compile rc=0 warnings=0`；运行 `[ PASSED ] 6 tests.`。
- 宏残留：`== g++ c++98: added=3963 residue_lib=512`、`== clang++ c++98: added=3938 residue_lib=513`。

## 5. B 类边界与 C 类（登记，不改）

- **B-1（契约 #23）**：全库无 `[[deprecated]]` 公开消费点（无弃用 API）、无 `[[carries_dependency]]` 公开消费点；库内 `[[noreturn]]` 消费点全部经 `CXX14_NORETURN`（C++14 档 `[[noreturn]]`，C++98/11 档 `__attribute__((noreturn))`）；`detail/platform/abi/itanium.hpp:111` 的 `__cxa_throw` 声明用 GNU `__attribute__((__noreturn__))`（ABI 头内部，非公开 API）。
- **B-2（#23/§7 B-9）**：`[[carries_dependency]]` 用户可用性随宿主：g++ 15.2 `-Werror` 报 `'carries_dependency' attribute ignored [-Werror=attributes]`，clang++ 22.1 接受；不作正向断言。`[[deprecated]]` 声明放全局作用域且不引用（匿名命名空间内会触发 `-Wunused-function` 被 `-Werror` 拒绝；引用会按标准触发 `-Wdeprecated-declarations`）。
- **B-3（#23/§7 B-9）**：C++14 无 over-aligned `new`：g++ `-Werror` 拒绝 `new cxx14::aligned_storage<256,256>::type`（`-Werror=aligned-new=`，提示 `use '-faligned-new' to enable C++17 over-aligned new support`）；`alignas(512)` 局部对象与 placement new 到 alignas 缓冲可用；库 allocator 以手工对齐分配路径处理 over-aligned 元素（见 memory/container 报告）。
- **C-1（契约 #24）**：`cxx14::thread_local`/TLS 公开 API 不提供；内部 TLS 载体仅 `detail/platform/os/*`，唯一公开消费路径 `notify_all_at_thread_exit`。
- **C-2（契约 #25）**：C++14 `_t` 别名 `aligned_storage_t`/`aligned_union_t` 不提供（与 type_traits C07/C08 同口径）；负向 `neg_cxx14_aligned_storage_alias_not_provided.cpp` 锁定。
- 上述边界均不写成 A 类正向断言，不新增宏/公开设施。

## 6. P1/P2 与文档交接

- **P1 = 0**：无 C++98 可近似未做项；`[[noreturn]]`/对齐/TLS 在 C++98 档由平台属性层提供/不适用，已由 1.1.5–1.1.7 结论覆盖，不重开。
- **P2 完成**：①`cxx14.hpp` F7 注释改写（+4/−2；52→54 行；无 include/宏/声明变化）；②契约 `docs/test-contract/cxx14.md` +24/−9（182→197 行）：§0 伞头 54 行、负向 14、自有目录 12 TU/50 TEST（cxx14 3/13、cstdint 5/19、cstddef 4/18）、全量 116 `*_test.cpp`（12:57 快照）、计数 25 行（A 13/B 3/C 6/D 3）、1.1.8 版本 bump 待办 4 条；§1 新增 #22–#25（#22 A、#23 B、#24 C、#25 C）；§2 矩阵、§4 负向 14 条、§7 追加 B-9、§8 清单同步；③新增 C++14 正向 TU（6 TEST / 429 行 / 5 个 `CONTRACT:` 标记：#22 ×4、#23 ×1）与负向 1 条；④本报告。
- **交接 lead**：版本 bump（`version.hpp` `PATCH 7→8`、`"1.1.8"`、注释 `10108`；两处硬编码断言 `umbrella_macro_test.cpp:122`、`hunt_r1_c9_01_test.cpp:73` 的 `7→8`；API 快照 `tools/api_surface.py --repo . --surface all` 重生成）；`docs/API分析/17-type_traits.md` 的 is_final/9 TU 口径漂移由 lead 统一核对（本任务未越界修改）；`tests/cxx14/umbrella/`、`tests/negative/umbrella/` 的 writeScope 名与仓库实际约定目录（`tests/cxx14/cxx14/`、`tests/negative/cxx14/`）不一致，已在本报告说明。

## 7. 验证与证据（真实执行，2026-12-22）

| 验证项 | 命令 | 结果 |
|---|---|---|
| 新 TU 严格档（两编译器 × 两优化档） | `for c in g++ clang++; do for O in O2 O0; do $c -std=c++14 -$O -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Ithird_party/googletest/include tests/cxx14/cxx14/umbrella_cxx14_align_attr_tls_test.cpp /tmp/cxx14-118b-1/gt/libgtest.$c.a /tmp/cxx14-118b-1/gt/libgtest_main.$c.a -o /tmp/cxx14-118b-1-umb/umbrella_${c}_${O}; ...; done; done` | 4/4 `compile rc=0 warnings=0`，各 `[ PASSED ] 6 tests.` |
| i386/宿主 ABI 探针 | `{g++,clang++} -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread {-m64,-m32} -Iinclude /tmp/cxx14-118b-1-umb/probe_i386_umbrella.cpp` | 4/4 `compile rc=0` + `PROBE-I386-UMBRELLA-OK` + `run rc=0` |
| 负向 cxx14（两编译器） | `python3 tools/run_negative_tests.py --repo . --cxx {g++,clang++} --module cxx14 --gate` | `14 项，FAIL 0 项` × 2 |
| 契约引用覆盖 | `python3 tools/check_contract_refs.py --repo . --module cxx14` | 契约文件 1；A/B 接口契约行 16；B 边界行 0；契约标记 129（32 文件）；5 项全 PASS |
| 铁面纯净度 | `python3 tools/test_purity.py --repo . --module cxx14 --gate` | 16 项，FAIL 0 |
| 测试包含粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（1380 条 cxx14 include / 21 头；0 细粒度/detail include） |
| 许可证头 | `python3 tools/check_license_headers.py --repo .` | `total=1085 derived=68 self=1017 bad=0` |
| 分层守卫 | `python3 tools/layer_guard.py --repo .` | PASS（161 头，违规 0，悬空 0） |
| 平台守卫 | `python3 tools/platform_guard.py --repo .` | 10 项，FAIL 0 |
| 独立构建 + ctest | `cmake -S . -B /tmp/cxx14-118b-1/build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCXX14_BUILD_TESTS=ON`；`ninja` 27 目标；`ctest --test-dir /tmp/cxx14-118b-1/build -R 'cxx14_test_(unit_cxx14|cxx14_cxx14|regression_cxx14)'` | 27/27 PASS（`100% tests passed, 0 tests failed out of 27`；含新目标 `cxx14_test_cxx14_cxx14_umbrella_cxx14_align_attr_tls_test`） |
| 宏残留复测 | `python3 /tmp/cxx14-118b-1-umb/measure.py include c++98 {g++,clang++}` | g++ 512 / clang++ 513（与 1.1.7 相同） |
| 空白/补丁检查 | `git diff --check -- include/cxx14/cxx14.hpp docs/test-contract/cxx14.md` | rc=0 |

## 8. 跨模块风险与遗留

- **type_traits P0（已修，task-201）**：`aligned_union::alignment_value` 类外定义已补（`include/cxx14/type_traits/type_traits.hpp`，5709→5719 行）；本任务测试 2 经伞头 ODR 使用验证 `-O0`/`-O2` 双编译器通过，报告见 `docs/验证/1.1.8/type_traits.md`。
- **版本 bump 待 lead**：`version.hpp` 仍 1.1.7；两处硬编码 `EXPECT_EQ(7, CXX14_VERSION_PATCH)` 未改（属 unit/regression 写域，由 lead 统一 bump）；`docs/API分析/api-surface/target/version.md` 与 `cxx14.hpp` 行号新快照待重生成。
- **API 文档口径**：`docs/API分析/17-type_traits.md` 已由 lead 核对修正（23 个 `_t` 别名、`is_null_pointer`、`is_final` 均 C 类；`tests/cxx14/` 16 TU/55 TEST）；本任务未改 `docs/API分析/**`。
- **writeScope 目录名**：`tests/cxx14/umbrella`、`tests/negative/umbrella` 不存在；实际落盘 `tests/cxx14/cxx14/`、`tests/negative/cxx14/`（既有伞头 1.1.7 文件所在），建议后续计划书统一写为 `tests/cxx14/cxx14/`、`tests/negative/cxx14/`。
- **其它 worker 并发**：cstddef/cstdint 1.1.8 已新增自有 TU 与报告并交付契约增量（未改 `cxx14.md`）；`cxx14.md` 1.1.8 计数按本机实测汇总（自有目录 12 TU/50 TEST），最终以 lead 集成实测为准。
- 全量 ctest（C++ 447 项 + infra 13 = 460 项）、覆盖率、三机验证未在本任务执行（见 §9）。

## 9. 未执行声明与结论

- **未执行**：MSVC 实机；GCC 6.4 实机（仅源码对照）；三机（x86_64/i386/ARM）实机验证（仅本机 `-m64`/`-m32` 探针）；全量 `ctest`（C++ 447 项 + infra 13 = 460 项）与 `tools/coverage_report.py --gate`（lead 集成时统一跑）；`tools/api_surface.py` 快照重生成（lead 收口）；版本 bump（lead）；`[[noreturn]]` 动态未定义行为验证（仅以 catch 后不返回的语义测试）。
- **结论**：umbrella-version 1.1.8 三族（标准属性/对齐/TLS）经伞头公开面**无 P0/P1**；契约 #22–#25、§7 B-9、负向 13→14、F7 注释与测试计数已同步；C++14 正向 6 TEST 与负向 1 条在 g++/clang++ 严格档 `-O2`/`-O0` 及 i386 探针全部 PASS；宏残留维持 512/513；仅余 lead 收口的版本 bump/API 快照与 API 文档口径事项。
