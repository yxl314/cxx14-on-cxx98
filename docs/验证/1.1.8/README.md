# 1.1.8 模块审查报告索引（草稿）

- 版本 / 属性族：**1.1.8（未发布，开发中；tag 未打）** / 标准属性（`[[noreturn]]` / `[[deprecated]]` / `[[carries_dependency]]`）/ 对齐（`alignas` / `alignof` / `aligned_storage` / `aligned_union` / `max_align_t` / over-aligned）/ TLS（`thread_local` 与内部 TLS 载体）
- 基线 / 分支：`ver118/integration`，基线提交 `069fe61a`（1.1.7 发布点 `main`）；工作树 `/home/wpx/桌面/tmp/cxx14-111-base`（含 lead 与各 worker 未提交改动；未 commit / 未切分支 / 未 push）
- 版本号：`include/cxx14/version.hpp` 当前仍为 `1.1.7` / `10107`（**1.1.8 bump 尚未执行，由 lead 收口时统一更新**）
- 索引生成：2026-12-22（task-212 起草；**草稿状态：19/20 报告已落盘**，`functional` 待落盘占位；`umbrella-version.md` 于 2026-12-22 12:56 落盘、晚于建单时“18/20”口径，已按落盘内容纳入本表）
- 报告覆盖：**19/20**（本目录；`functional.md` 待落盘）。**所有汇总计数标“待冻结”**，以 lead 在 20/20 后的全量实测为准。

> 本索引为**草稿**（task-212），仅作导航与汇总，不改写各模块报告结论；P0/P1/B/C/D/P2 计数、测试/负向/契约行数、验证命令与数字均以对应模块报告为准。`functional` 行为占位，不预填任何结论（不得以 1.1.7 报告代替 1.1.8 结论）；汇总计数待 20/20 报告齐备且 lead 完成本机全量实测后冻结。通用未执行声明见 §2，遗留与待 lead 事项见 §3，数据来源与复核注记见 §4。

## 1. 报告索引

| 模块 | 报告 | P0（结论） | 结论摘要 | 未执行 / 限制（摘要） |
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
| functional | [functional.md](functional.md)（待落盘） | **待落盘** | **报告未落盘，占位不预填结论**（task-195 进行中；1.1.7 结论不得当作 1.1.8 结论） | 待落盘 |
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

> 表内各模块的 P0 数、测试/负向/契约计数为各报告自述（据报告原文；待 task-211 对账与 lead 冻结）；**全仓汇总计数（P0 汇总、测试总数、负向总数、契约总行数等）待 20/20 后冻结**，本稿不写未实测汇总数字。

## 2. 通用未执行声明（汇总）

- **本机全量（lead 集成时统一执行，尚未执行/待冻结）**：1.1.8 全量 `cmake` 构建 targets 数、`ctest` 全量项数与通过数须在 20/20 报告齐备、版本 bump 后由 lead 实测冻结；本稿不写未实测汇总数字。各模块目前仅自跑本模块相关 ctest 目标（结果见各报告）。
- **负向**：各模块自跑本模块 C++14 负向（g++/clang++ 严格档，`NEG-STD: c++14`）；全仓 `python3 tools/run_negative_tests.py --repo . --cxx g++/clang++` 全量汇总待 lead 统一执行与冻结（1.1.7 历史为 357 条，不用于 1.1.8 口径）。
- **门禁**：各模块在本模块/相关范围跑过 `check_contract_refs`、`test_purity`、`check_test_includes`、`check_license_headers` 等；全仓统一复跑（`check_license_headers`、`check_contract_refs`、`test_purity`、`check_test_includes`、`check_layer`、`check_layout`、`platform_guard`、`api_guard`、`git diff --check` 等）待 lead 集成时执行并冻结；1.1.7 门禁数字仅作历史对照。
- **三机严格验证（centos6 GCC 4.4.7 / Clang 3.4.2、win11 MSYS2 GCC/Clang / MSVC x64 / x86、macos AppleClang / Homebrew GCC 14）**：1.1.8 尚未执行，由 lead 在打 tag 前统一执行；本稿不预填配置数/项次（1.1.7 为 8/8 配置、3224 项次，仅历史对照）；`docs/验证/1.1.8-three-machine.md` 待生成。
- **GCC 6.4**：仅以仓库内 `third_party/gcc-6.4/` 源码/标准为唯一统一参考基准（用户口径），未在实机编译运行；本机工具链为 g++ 15.2.0 / clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64，以各报告自述为准）。
- **coverage 门禁**：本机 `-DCXX14_ENABLE_COVERAGE=ON` 仅在 concurrency 模块完成重建与 PASS（task-206：106 条例外、行 2183/2183、分支 267/267；Linux x86_64 + g++ + lcov）；其余模块多数未执行 `--module <mod> --gate`（以各报告“未执行”为准），全仓/跨平台覆盖率待 lead 统一；例外文件与 1.0.8 历史基线的边界见 `concurrency.md` §7 附记。
- **历史报告边界**：`docs/验证/1.1.1`–`1.1.7` 报告保留为历史快照，不回改其当时计数/行号；1.1.6/1.1.7 既有结论由各模块回归保持，不重开已收口历史项（如 concurrency B#31 的 `mutex`/`once_flag` 非字面类型边界）；`九机验证报告.md` 仍为 1.1.0 快照（1.2.0 更新）。
- **其它未执行**：MSVC/macOS/Windows/ARM 实机、ASan/UBSan/valgrind、`-fno-exceptions` 全量、`-m32` 全量测试、集成/回归全量套件等，以各报告 §未执行 为准；不伪造实机结果。

## 3. 遗留与待 lead 处理

1. **`functional` 报告（待落盘）**：`task-195`（owner `w118b-5`）进行中；`docs/验证/1.1.8/functional.md` 落盘后由 lead 更新本表该行（当前占位“待落盘”）并核对 20/20。`umbrella-version.md` 已于 2026-12-22 12:56 落盘，本稿已纳入（覆盖 19/20）。
2. **计数冻结（待 20/20 + lead 全量实测）**：本 README 所有汇总计数（P0 总项/模块数、测试总数、负向总数、契约总行数、全量 ctest、门禁数字等）均标“待冻结”；各报告内计数以其自述为准，待 task-211 对账 + lead 全量实测后冻结；本稿不写入未实测汇总数字。
3. **API 快照与 API 分析**：`tools/api_surface.py --repo . --surface all` 重生成（version.md 1.1.8、target/reference 差异）待 lead 收口时执行；`docs/API分析/api-surface/` 与 `17-type_traits.md` 等随发布提交。`task-207`（API 分析 20 模块过时口径清理，owner `w118b-3`）并行进行中。
4. **根文档**：README / CHANGELOG / 路线图 / 审查范围 / 1.1.8 计划书 / 交接文档按发布口径更新；`docs/1.1.8计划书.md` 当前仍标“进行中”，待收口更新。
5. **版本 bump / 发布**：`include/cxx14/version.hpp` 当前仍为 1.1.7/10107，须由 lead 在收口时 bump 到 1.1.8/10108（含三元组、版本字符串、`CXX14_VERSION` 及契约/测试口径）；bump 后须重新 `cmake -S . -B ...` 再跑全量 ctest（避免包版本缓存陈旧，参考 1.1.7 经验），之后打 annotated tag、合并 `main`、推送。
6. **三机验证**：lead 在打 tag 前统一执行三机严格验证并生成三机报告（`docs/验证/1.1.8-three-machine.md` 待建）；本机/负向/门禁全量证据由 lead 汇总。
7. **独立复核/对账回收**：`task-209`（源码/P0 修复/跨平台独立复核，owner `w118b-4`）与 `task-211`（契约/报告计数对账，owner `w118b-2`）结论待 lead 回收处理；`umbrella-version.md` 中“全量 ctest（449 项）”为未实测数字，已按 task-211/lead 对账修正为“C++ 447 项 + infra 13 = 460 项”（本索引不采用 449）。
8. **清理**：`/tmp` 下 worker 临时构建/探针目录（如 `/tmp/w118b-7`、`/tmp/cxx14-118b-*` 等）、共享工作区未提交改动与草稿占位，待 lead 收口后清理/处理。

## 4. 数据来源与复核注记

- **本稿来源**：§1 表逐行取自 `docs/验证/1.1.8/` 已落盘 19 份报告的头部“结论”行、§0 摘要与 §9 未执行声明；未改写各模块报告结论；各模块细节、行号、命令与数字均以其报告原文为准。`functional` 行为占位，未据 1.1.7 或其它模块推断。
- **P0 汇总（待冻结）**：待 20/20（含 `functional`）后由 lead 汇总冻结。当前 19 份已落盘报告的**非冻结**观察（仅据报告结论行，未含 `functional`，不得作为冻结计数）：4 个模块有 P0（algorithm 1 项、concurrency 2 项、smart_ptr 2 项、type_traits 1 项），其余已落盘模块 P0=0。1.1.7 历史对照：5 个模块 6 项 P0（concurrency 2、container 1、error 1、smart_ptr 1、tuple 1），15 个模块 P0=0；两版属性族不同，P0 构成不可直接比较。
- **测试/负向/契约汇总（待冻结）**：本稿不填全仓测试总数、负向总数与契约总行数；待 20/20 后以 lead 全量实测与 task-211 对账为准。1.1.7 历史对照：C++ 集 427（unit 273 + integration 17 + regression 41 + cxx14 96）+ 13 infra = 440，负向 357（C++98 304 + C++14 53）；仅历史，不用于 1.1.8 口径。
- **与 1.1.7 的对比说明**：`docs/验证/1.1.7/README.md` 在 20/20 齐备、本机全量 440/440、三机 8/8 配置 3224 项次后冻结；本稿为 1.1.8 草稿，属性族从“virtual / override / final / 访问控制 / 异常规范”变为“标准属性 / 对齐 / TLS”，模块覆盖同为 20 个（`umbrella-version` 本轮增加平台层宏残留/属性映射审计）；两版 P0 数与测试规模不可直接相减比较。1.1.8 新增事项：concurrency 覆盖率例外基线重建（task-206，106 条，gate PASS），为 1.1.8 首个完成可选 coverage gate 的模块。
- **复核记录**：task-212 仅写 `docs/验证/1.1.8/README.md`，未 commit / 未切分支 / 未改其它文件；19 份报告 mtime 见目录（11:49–12:56），其中 `umbrella-version.md` 12:56:51 落盘晚于建单；`functional.md` 截至本稿完成时未落盘。若后续 `functional` 或其它报告更新，以 lead 冻结版为准。
