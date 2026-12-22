# 1.1.8 模块审查报告索引（已发布）

- 版本 / 属性族：**1.1.8**（tag `1.1.8`；`include/cxx14/version.hpp` = `1.1.8` / `10108`）/ 标准属性（`[[noreturn]]` / `[[deprecated]]` / `[[carries_dependency]]`）/ 对齐（`alignas` / `alignof` / `aligned_storage` / `aligned_union` / `max_align_t` / over-aligned）/ TLS（`thread_local` 与内部 TLS 载体）
- 基线 / 分支：`ver118/integration`，基线提交 `069fe61a`（1.1.7 发布点 `main`）；工作树 `/home/wpx/桌面/tmp/cxx14-111-base`
- 报告覆盖：**20/20**（本目录全部模块报告已落盘；`functional.md` 已补齐）。本索引在 20/20 齐备、本机全量实测与三机严格验证完成后由 lead 冻结。
- 索引冻结：2026-12-22（task-212 起草，lead 收口冻结）

> 本索引仅作导航与汇总，不改写各模块报告结论；各模块细节、行号、命令、模块内自测数字以其报告原文为准。各报告“未执行/限制”列为作者交付时自述；lead 收口后已统一执行本机全量、负向/门禁三机严格验证，最终口径以 §2 与 `docs/验证/1.1.8-three-machine.md` 为准。

## 1. 报告索引

| 模块 | 报告 | P0（结论） | 结论摘要 | 模块交付时未执行 / 限制（自述） |
|---|---|---|---|---|
|---|---|---|---|---|
| algorithm | [algorithm.md](algorithm.md) | 1（已修） | `__get_temporary_buffer` 对 over-aligned 元素用 `::operator new` 导致未按 `alignof(_Tp)` 对齐（UB）→ 改走 `detail::container::__aligned_alloc/__aligned_free`，`__return_temporary_buffer` 对称归还 + 空指针守卫；P1=0，P2=2；B/C/D 计数不变（A90/B3/C8/D1，102 行）；新增 C++14 TU（7 TEST）+ 2 条负向；三族无适用公开属性/TLS 消费点 | 三机、全量 ctest、integration/regression、coverage gate、GCC 6.4 实机、ASan、MSVC 未跑 |
| atomic | [atomic.md](atomic.md) | 0 | 库 0 改动；P1=0，P2=2；新增 B9–B11（TLS 载体、属性零消费、`_S_alignment`/over-aligned/`operator new` 对齐）；C/D 8+4 不变；新增 C++14 TU（6 TEST）+ 2 条负向；`-m32` 探针 SAME | MSVC/多机、全量 ctest、GCC 6.4 实机、coverage gate 未跑；MSVC x86 8 字节 load 复测未执行 |
| bitset | [bitset.md](bitset.md) | 0 | 库 0 改动；P1=0，P2=2；新增 B1–B3（对齐/布局、属性零消费、TLS 载体）；C/D=0；新增 C++14 TU（5 TEST）+ 3 条负向；布局/对齐与 GCC 6.4 同构（`bitset<0>`/`reference`/`hash` 为 B 边界，不与宿主 std 对拍）；1.1.6/1.1.7 结论不回退 | 三机、全量 ctest、GCC 6.4 实机、coverage gate 未跑；`platform_guard` 唯一 FAIL 属 `error/exception.hpp`（非本模块） |
| chrono | [chrono.md](chrono.md) | 0 | 库 0 改动；P1=0，P2=3；新增 B #57–#60（属性零消费、TLS 载体、布局/对齐、空类型无状态）；C/D 9+1 不变；新增 C++14 TU（5 TEST）+ 3 条负向；`-m32` 5/5、TSan 5/5；1.1.6 constexpr 与 1.1.7 virtual/final 结论保持 | 三机、全量 ctest、GCC 6.4 实机、coverage gate、ASan 等未跑 |
| concurrency | [concurrency.md](concurrency.md) | 2（已修） | ① `__throw_future_error` 缺 `[[noreturn]]`；② `_Result` 手写 union 改 `detail::aligned_buffer<_Res>`，`_M_reset` 经 `_Task_state_reset` 保留 allocator（覆盖 allocator-aware over-aligned 路径）；P1=0，P2 为测试/契约/报告；B 4、C 3（无公开 TLS API、`[[deprecated]]`/`[[carries_dependency]]` 0 消费）；新增 C++14 TU（9 TEST）+ 1 条负向；1.1.6 B#31 / 1.1.7 override/final 不回退；task-206 重建覆盖率基线（106 条例外，gate PASS：行 2183/2183、分支 267/267） | 全量 ctest、三机、ASan/UBSan、`-fno-exceptions`、跨平台 coverage 未跑 |
| container | [container.md](container.md) | 0 | 库 0 改动；P1=0，P2=2；B +7（sequences #130–#134 新增 5、associative #40–#41 新增 2；总行 129→134 / 39→41）；新增 C++14 TU（11 TEST）+ 4 条负向；1.1.7 EBO 修复不回退 | 三机/MSVC、GCC 6.4 实机、全仓 ctest、`-m32` 完整 TU、coverage、UBSan/ASan 未跑 |
| cstddef | [cstddef.md](cstddef.md) | 0（结构性） | 库 0 改动；三族无适用/消费点；P1=0，P2=2；新增 B-10–B-12（契约 cxx14.md §7：属性零消费、对齐/over-aligned/编译器边界、TLS 无公开 API/载体）；C 3 不变；新增 C++14 TU（5 TEST）+ 2 条负向；`-m32` 5/5；1.1.6/1.1.7 结论保持 | 三机、GCC 6.4、coverage、全量 ctest 未跑（见报告） |
| cstdint | [cstdint.md](cstdint.md) | 0（结构性） | 库 0 改动；三族无适用/消费点；P1=0，P2=2；沿用族级 B-10–B-12（契约 cxx14.md §7）并补 cstdint 证据；新增 C++14 TU（5 TEST）+ 3 条负向；`-m32` 19/19；1.1.6/1.1.7 结论保持 | 三机、GCC 6.4、coverage、全量 ctest 未跑 |
| error | [error.md](error.md) | 0 | 库 0 改动；P1=0，P2=4；`[[noreturn]]` 12 处真实消费且经 T0 映射正确；over-aligned 异常对象为 ABI 边界；TLS 不属公开面；B 6、C 4；新增 C++14 TU（5 TEST）+ 3 条负向；1.1.5/1.1.6/1.1.7 结论保持 | 三机/六机与 Windows/MSVC、GCC 6.4 实机、全仓 ctest、coverage、ASan/UBSan、i386 全套未跑 |
| functional | [functional.md](functional.md) | 2（已修） | ① `-fno-exceptions` 下空调用异常路径裸 `throw` 硬错 → 新增内部 `cxx14::__throw_bad_function_call()`（`CXX14_NORETURN`，异常档 `throw`、`-fno-exceptions` 档 `abort`），9 档 `operator()` 改调；② over-aligned 可调用体/`bind` 结果经 `new`/`delete` 堆存储未按 `alignof(_Functor)` 对齐 → 复用 `detail::container::__aligned_alloc/__aligned_free`，按 `CXX14_ALIGNOF(_Functor) > CXX14_ALIGNOF(long double)` 分派并异常安全配对；P1=0，P2=4；B/C/D 计数不变（A38/B16/C2/D2，58 行）；新增 C++14 TU（7 TEST）+ 2 条负向；1.1.6/1.1.7 结论保持 | 三机/全量由 lead 统一执行；详见报告 |
| iterator | [iterator.md](iterator.md) | 0 | 库 0 改动；P1=0，P2=2；B/C/D 不变（A34/B3/C2/D1，40 行）；新增 C++14 TU（7 TEST）+ 2 条负向；1.1.6 `back_insert_iterator` 修复与 1.1.7 结论不回退 | 三机、全量 ctest、coverage、GCC 6.4、ASan、MSVC 未跑 |
| memory | [memory.md](memory.md) | 0（结构性） | 库 0 改动；P1=0，P2=3；契约 45 行（A33/B10/C1/D1）；B +3（B-1.1.8-1 属性零消费、B-1.1.8-2 TLS 无公开 API/载体、B-1.1.8-3 `aligned_storage` >256 桶跨模块）；新增 C++14 TU（6 TEST）+ 4 条负向；1.1.5/1.1.6/1.1.7 结论保持 | GCC 6.4、三机/MSVC、coverage、全仓 ctest、mutation、`-fno-exceptions` throw 路径、32 位完整 gtest 未跑 |
| move | [move.md](move.md) | 0 | 库 0 功能改动（lead 收口仅注释更正）；P1=0，P2=4；B 4、C 3；新增 C++14 TU（5 TEST）+ 2 条负向；1.1.6 constexpr 与 1.1.7 多态结论保持 | 三机/六机/MSVC、GCC 6.4、全仓 ctest、coverage/ASan/UBSan/valgrind 未跑 |
| smart_ptr | [smart_ptr.md](smart_ptr.md) | 2（已修） | 均在 `shared_ptr_base.hpp`（+36/−3）：① `__throw_bad_weak_ptr` 缺 `CXX14_NORETURN` 且 `-fno-exceptions` 硬错；② `_M_init_ptr`/`_M_init_deleter` 的 try/catch 未被 `CXX14_COMPILER_HAS_EXCEPTIONS` 守卫致 `-fno-exceptions` 硬错；P1=0；B 4、C/D 0；契约 47 行（A8/B39/C0/D0）；新增 C++14 TU（6 TEST）+ 4 条负向；`ctest -R smart_ptr` 25/25、purity 16/16、contract 5/5 | 三机/MSVC、GCC 6.4、coverage 等（见报告 §未执行） |
| tuple | [tuple.md](tuple.md) | 0 | 库 0 改动；P1=0，P2=2；B +4（K10 cv 空元素、K11 over-aligned/`operator new`、K12 属性零消费、K13 TLS 载体）；C1/D2 不变；新增 C++14 TU（5 TEST）+ 2 条负向；1.1.6 constexpr 结论保持 | 三机、GCC 6.4、全量 ctest 等（见报告 §残余风险） |
| type_traits | [type_traits.md](type_traits.md) | 1（已修） | BUG-TT-016：`aligned_union::alignment_value` 缺类外定义，`-O0` odr-use 链接失败 → `type_traits.hpp` +10 行；P1=0，P2=2；B +3（#22 对齐桶 256 上限/默认对齐 `long double` 口径/0 元 `aligned_union` 拒绝、#23 属性零消费、#24 TLS 无 API/载体）；契约 123→125 行（A53/B38/C28/D6）；新增 C++14 TU（8 TEST）+ 5 条负向；`is_final` 维持 C 类不提供 | MSVC/GCC 6.4/GCC 4.4/5.4 实机、三机/六机、全库构建、C++11 单独构建未跑 |
| typeindex | [typeindex.md](typeindex.md) | 0（结构性） | 库 0 改动；P1=0，P2=2；B 3→6（B4 TLS 载体、B5 属性零消费、B6 对齐/over-aligned）；C2/D2 不变；新增 C++14 TU（5 TEST）+ 2 条负向；1.1.6/1.1.7 结论保持 | 三机、全量 ctest、coverage、GCC 6.4、MSVC 未跑 |
| umbrella-version | [umbrella-version.md](umbrella-version.md) | 0 | 本模块 P0=0，P1=0，P2=4；`cxx14.hpp` 仅 F7 宏纪律注释 1 处（+4/−2，52→54 行，无语义/包含顺序变化）；`version.hpp`/`detail/platform/**` 未改；B 3（#23、§7 B-9 两处归并）+ C 2（#24 TLS 公开 API 不提供、#25 C++14 `_t` 别名不提供）；宏残留 512（g++）/513（clang++）与 1.1.7 相同；契约 `cxx14.md` #22–#25、§7 B-9、负向清单与 §0 计数同步；新增 C++14 TU（6 TEST）+ 1 条负向；协作验收 `type_traits` `aligned_union::alignment_value` ODR 使用（`-O0`/`-O2` 6/6） | MSVC 实机、GCC 6.4 实机、三机实机（仅本机 `-m64`/`-m32` 探针）、全量 ctest 与 coverage gate（lead 集成统一跑）、`api_surface.py` 快照重生成、版本 bump 未执行；`[[noreturn]]` 动态 UB 仅以“catch 后不返回”语义测试 |
| utility | [utility.md](utility.md) | 0（结构性） | 库 0 改动；P1=0，P2=2；B +3（B1 属性零消费、B2 `pair` 自然对齐 + C++14 over-aligned 堆分配、B3 TLS 公开 API 缺口+K1）；原 A19/B20/C1/D1 41 行不变；新增 C++14 TU（5 TEST）+ 2 条负向；1.1.7 P0=0 等结论不回退 | GCC 6.4、MSVC/其它平台矩阵、`-m32`、全量三机 ctest、coverage、ASan/UBSan 未跑 |
| variadic | [variadic.md](variadic.md) | 0（结构性） | 库 0 改动；P1=0，P2=2；B +3（B1 属性零消费、B2 元载体自然对齐 + `construct` 目标对齐/over-aligned、B3 TLS 载体缺口 + 0 元默认构造约束）；原 A10/B22/C2/D0 34 行不变；新增 C++14 TU（5 TEST）+ 2 条负向；1.1.5/1.1.6/1.1.7 结论不回退 | GCC 6.4、MSVC/矩阵、`-m32`、全量三机 ctest、coverage、ASan/UBSan 未跑 |


## 2. 汇总与验证（lead 冻结）

- **P0**：**5 个模块 8 项，全部已修**——functional 2、concurrency 2、smart_ptr 2、algorithm 1、type_traits 1；其余 15 模块 P0=0；P1=0。P0 归属与修复见各模块报告。
- **本机全量**（Ubuntu 26.04，g++ 15.2 / clang++ 22.1，`build-1.1.8-lead`）：**935/935 targets**；ctest **460** = C++ 447（unit 273 + integration 17 + regression 41 + cxx14 116）+ infra 13；**459 通过 + 1 skipped `api_inventory_guard`**、0 failed。负向 **408/408**（g++ 与 clang++ 均 408；304 C++98 + 104 C++14）。
- **三机严格验证**：8/8 配置、**3344** 项次全部通过（`docs/验证/1.1.8-three-machine.md`）：`centos6` GCC/Clang 各 **331**（自动裁 116 个 C++14 TU）；`win11` MSYS2 GCC/Clang、MSVC x64/x86 各 **447**；`macos` AppleClang/Homebrew GCC 14 各 **447**。
- **覆盖率**：仅 concurrency 完成 `coverage_report.py --module concurrency --gate`（106 条例外；行 2183/2183、分支 267/267 PASS）；独立 `-DCXX14_ENABLE_COVERAGE=ON` 配置（预期 448 项）与全仓/跨平台覆盖率本轮未执行。
- **门禁**：本机统一复跑 `check_license_headers`、`check_contract_refs`、`test_purity`、`check_test_includes`、`check_layout`、`check_layer`、`platform_guard`、`api_surface` 等通过（`api_inventory_guard` 在 lead 本机 skipped）；`git diff --check` 通过；`api_surface.py` 快照已按 1.1.8 重生成。具体日志见交接文档与三机报告。
- **三机预验证问题（最终源码已修复，测试可移植性，非库 P0）**：
  1. **AppleClang TLS 基址对齐**：`iterator_cxx14_align_tls_test` 原断言 TLS 基址 `% alignof(PinnedTls)==0` 在 Apple 失败（TLS 基址 48 mod 64，仅 16 字节对齐）；移除基址绝对对齐断言，保留逐元素地址保持/隔离，Apple 7/7、本地重测通过（`iterator.md` §8.8）。同现象也见 `algorithm_cxx14_align_tls_test` 的 over-aligned `thread_local` 数组（基址 48 mod 64）；该用例改用普通对齐 `TlsItem` 做线程隔离，over-aligned 临时缓冲对齐仍由其余 6 个用例锁定（`algorithm.md` §8）；在未对齐 TLS 基址构造 over-aligned 对象属平台边界，非算法缺陷。
  2. **macOS `int_fast16_t` 宽度**：Apple 上 `int_fast16_t` 为 `short`，`cstdint_cxx14_align_attr_tls_test` 原固定 `>=4` 断言失败；测试改为按宿主同型/契约值（`long` 不弱于 `int` 等标准约束）验证，库不改；`cstdint.md` 记录 B4。
  3. **Homebrew GCC 14 线程 TLS 槽位复用**：`tuple_cxx14_attr_align_tls_test` 两个线程顺序结束时 OS 复用 TLS/栈槽位，原断言偶发误报；改为加 `<atomic>` 就绪计数屏障使两线程同时存活后再快照地址，值独立、地址互异、对齐与主线程不串扰断言全部保留；`a265ed8b` 后本地/Apple/Homebrew/win 全部 447/447（`tuple.md` §8）；最终 `ecd39469` 复跑仍全绿。
  4. **MSVC 构建/测试适配（第一轮）**：1.1.8 新增 69 处测试类型 `struct alignas(N)` 触发 MSVC `C4324`，按 R16 改为成员级 `alignas`；3 处 `std::aligned_storage` 扩展对齐（MSVC STL 默认静态断言拒绝）改为 `alignas` 缓冲等价验证（`93538236`）；`e9eb578b` 补齐 `C2718`/`C2719` 并改 `vector::resize(size_type, const value_type&)` 对齐 GCC 6.4 C++14 口径；另修正 bundle 无 `HEAD` 导致的 MSVC 归档提取失败。
  5. **MSVC 宿主实现差异（第二轮，`343d08f6`）**：MSVC x64 首轮 ctest 5 项失败均来自测试以 GCC/Clang 宿主行为作断言——bitset 对拍 MSVC `std::bitset` 布局（N=65 对齐 8/16 vs GCC 6.4 `unsigned long` 口径 4/12）、cstddef/cstdint 断言 TLS 动态构造绝对次数（MSVC 每线程可构造 2 次：隔离探针 `start=2`/子线程 `4`，测试实见 3/3/5）、tuple 断言 `sizeof(tuple<Empty,Empty>)>1`（MSVC 1，地址仍互异）与对拍 MSVC `std::tuple` EBO（4 vs 8）。修订只动 4 个测试与 4 份报告：bitset 删宿主 std 布局对拍、只锁 GCC 6.4 公式；cstddef/cstdint 改相对计数/子线程独立断言；tuple 删 `sizeof>1` 与 std EBO 尺寸对拍、保留地址互异与本库 EBO。库/CMake/C++98 测试无变化；MSVC x64/x86 复跑 447/447，详见三机报告 §3.1 #7。随后 `atomic_cxx14_attrs_align_tls_test` 的 `std::atomic_flag` 与宿主对拍失败（MSVC std 4/4 vs 本库 GCC 6.4 基线 1/1），改为只断言本库 1/1（`ecd39469`）。
  6. **AppleClang `algorithm` over-aligned TLS 数组 + MSVC `atomic_flag`**：Apple TLS 基址 48 mod 64，原算法 TLS 用例在未对齐基址构造 over-aligned 对象属 UB；改用普通对齐 `TlsItem` 做线程隔离（`91d2f524`）；MSVC `std::atomic_flag` 为 4/4，本库按 GCC 6.4 为 1/1，测试改为只锁本库 1/1（`ecd39469`）。均测试/文档调整，库未改。
  7. **MSVC x86 栈对齐 + Homebrew GCC 14 bitset TLS 槽位复用（`7efd3b55`）**：MSVC x86 栈局部 `aligned_storage<24,8>` 地址 4 mod 8，cstddef 对齐用例改 `static` 存储（`cstddef.md`）；Homebrew GCC 14 顺序线程复用 TLS 槽位使 bitset 地址互异断言偶发失败，加 `<atomic>` 就绪屏障使两线程同时存活（`bitset.md`）。均测试可移植性修订，库未改；MSVC x86 447/447、macOS 两编译器连续 30 次通过。
- **结论**：1.1.8 的 P0 已全部修复并回归；本机、负向、门禁、三机 8 配置全部通过；未伪造未执行项（coverage 独立配置/GCC 6.4 实机等见 §3）。

> **口径说明**：上表「模块报告」列的“未跑/未验证”是各 worker 在模块审核时点的未执行声明；lead 集成冻结后已统一完成三机 8 配置、MSVC x64/x86、全量 ctest 与最终源码复跑，最终结果以本节、`docs/验证/1.1.8-three-machine.md` 与 `CHANGELOG.md` 为准。

## 3. 边界与未执行

1. **coverage 独立配置**：本轮仅 concurrency 覆盖率门禁通过；其余模块/全仓/跨平台 coverage 未执行，`coverage_report.py` 全仓预期 448 项未实测。
2. **GCC 6.4**：仅以仓库内 `third_party/gcc-6.4/` 源码/标准为唯一统一参考基准（用户口径），未在 GCC 6.4 实机编译运行；`GCC 6.4` 条目均指源码对照。
3. **历史报告边界**：`docs/验证/1.1.1`–`1.1.7` 保留为历史快照，不回改其计数/行号；`九机验证报告.md` 仍为 1.1.0 快照（按计划仅 1.2.0 更新）；1.1.6 起三机 8 配置为发布口径。
4. **`is_final` 与 C++14 `_t` 别名**：`is_final`（type_traits）维持 C 类不提供；C++14 `aligned_storage_t`/`aligned_union_t` 维持 C 类不提供（umbrella-version 契约 #25）；不新增公开 TLS API（契约 #24）。
5. **后续版本**：1.1.9–1.1.12、1.2.0 按计划后续推进；1.1.8 不提前实现其属性族。
6. **其它**：ASan/UBSan/valgrind 全量、`-fno-exceptions` 全量、MSVC/ARM 之外平台、`-m32` 全量测试等按各报告“未执行”边界保留，不伪造。

## 4. 数据来源与复核注记

- 本索引逐行取自 `docs/验证/1.1.8/` 20 份报告；P0 汇总（8 项/5 模块）、测试/负向/三机数字由 lead 在本机 `build-1.1.8-lead` 与三机 8 配置实测冻结；`functional.md` 已落盘并纳入。
- 版本发布提交与 tag 精确值见 `git rev-parse '1.1.8^{}'`；`include/cxx14/version.hpp` 是版本号单一事实源。
- **P0 对比**：1.1.7 为 5 模块 6 项（concurrency 2、container 1、error 1、smart_ptr 1、tuple 1）；1.1.8 属性族不同，P0 构成不可直接比较。
- **测试对比**：1.1.7 C++ 427（unit 273 + integration 17 + regression 41 + cxx14 96）+ 13 infra = 440，负向 357（304 C++98 + 53 C++14）；1.1.8 C++ 447（cxx14 116）+ 13 infra = 460，负向 408（304 C++98 + 104 C++14）。
- **复核记录**：task-212 初稿 19/20 后由 lead 在 functional 落盘、版本 bump、本机全量与三机验证完成后冻结；`task-209` 独立复核、`task-211` 对账结论已回收；`functional.md` 的 P0 2 项由 lead 复核并纳入本索引。
