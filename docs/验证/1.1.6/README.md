# 1.1.6 模块审查报告索引

- 版本 / 属性族：**1.1.6（收尾中，未发布）** / `constexpr` / `auto` / 返回类型
- 基线 / 分支：`main` = `2874aec4`（1.1.5 已发布）；集成分支 `ver116/integration`（工作树 `/home/wpx/桌面/tmp/cxx14-111-base`）
- 版本号：`include/cxx14/version.hpp` 仍为 `1.1.5` / `10105`（开发中口径；release 冻结时 bump 至 1.1.6）
- 索引生成：2026-12-21（`task-139`）；当前状态刷新：2026-12-21（`task-154`、`task-158`）；汇总口径以各模块报告为准，release 前由 lead 复核
- 报告覆盖：**20/20** 模块已齐（本目录）

> 本索引仅作导航与汇总，不改写各报告结论；P0/P1/B/P2 计数、验证命令与数字均以对应报告为准。若报告在索引生成后更新，以报告为准并请 lead 同步本表（concurrency B#31、smart_ptr 契约与宏残留口径已按 2026-12-21 回执刷新）。通用未执行声明见 §2，遗留与待 lead 事项见 §3。

## 1. 报告索引

| 模块 | 报告 | P0（结论） | 结论摘要 | 未执行 / 限制（摘要） |
|---|---|---|---|---|
| algorithm | [algorithm.md](algorithm.md) | 1（已修） | 极值 6 族（`min`/`max`/`min_element`/`max_element`/`minmax_element`/`minmax`，含 `[,comp]` 两形态）的 C++14 `constexpr` 恢复（`algorithm.hpp` 10 处）；`min`/`max` 四载在 container 写域（X-1，已由 worker-7 修复） | 全量 build/ctest、多平台/多标准矩阵、coverage 门禁、GCC 6.4 实机 |
| atomic | [atomic.md](atomic.md) | 1（已修） | A-ATOMIC-1.1.6-001：公开 atomic 特化的 `constexpr` 值构造整体缺失，已修复并测试锁定；P1-B 新增 B-1（C++11 档 `CXX14_DETAIL_CONSTEXPR` 为空） | 全量 ctest/build、coverage/fake_green/probe_std_deps、MSVC/多机、GCC 6.4 实机、C++11 运行态（仅 `-fsyntax-only`） |
| bitset | [bitset.md](bitset.md) | 1（已修） | A-BITSET-1.1.6-001：GCC 6.4 的 C++14 `constexpr` 站点 32 处被整体剥除，已修复并由编译期/运行期测试锁定；P1-B 新增 B#56（C++11 档边界） | 全量 build、MSVC/32 位、GCC 6.4 实机 |
| chrono | [chrono.md](chrono.md) | 1 类（2 个公开头同源，已修） | 宏窗口 `#define constexpr` 在全部语言模式静默清空 `constexpr`，C++14 公开 API 无法常量求值 → 自指宏 + `CXX14_DETAIL_CONSTEXPR` 恢复（`chrono.hpp`/`ratio.hpp`）；B3 登记 C++11 档边界 | 全量构建/ctest、GCC 6.4/MSVC/32 位/五机、C++11 constexpr 对拍、`-O0` 全矩阵/`-O3` |
| concurrency | [concurrency.md](concurrency.md) | 2（均已修；B#31 已解决） | `task-119` 恢复 28 处 C++14 `constexpr`（锁标签 6、`cv_status` 2、`future_errc` 2、`launch` 16、`future_status` 2）并给 `launch::_enum` 增 `_all_bits = -1`；`task-130` 按 lead 裁决落地 `mutex()`/`once_flag()` 的 C++14 `constexpr`（三 OS `gthread.hpp` 静态初始化宏 + `concurrency_backend` `mutex_init_value`/`cond_init_value` + `mutex.hpp` `#if CXX14_TT_CXX14` 分支 + 平凡析构），B#31 收口为已解决（保留 3 项边界）；`mutex.hpp` 1541 行/公开头合计 8140 行，新 TU 642 行/5 TEST/149 `static_assert`，`tests/cxx14/concurrency/` 3 TU/24 TEST | Windows 实机矩阵/三机（POSIX 与 SINGLE 后端已实测；Win32 仅静态编译推理）；lead 全量 build/ctest 见 §2 |
| container | [container.md](container.md) | 3（已修） | A-CONTAINER-1.1.6-001/002/003：`array` 的 C++14 `constexpr` 面整体缺失、`get` 三个重载缺 `noexcept`（1.1.5 补遗）、`cxx14::min`/`max` 四载缺 `constexpr`，均已修复并测试锁定；P1-B 无新增（新增 `get(array&&)` tag 载体 constexpr 边界登记） | 全量 ctest/build、coverage/fake_green/probe_std_deps、MSVC/多机、GCC 6.4 实机 |
| cstddef | [cstddef.md](cstddef.md) | 0（结构性 N/A） | 公开面无 `constexpr`/`auto`/返回类型声明对象；P1-B = 4 项登记、P2 = 5 | 全量 ctest/build、MSVC/32 位/ARM/五机、GCC 6.4 实机；`max_align_t` MSVC 分支未触发 |
| cstdint | [cstdint.md](cstdint.md) | 0（结构性 N/A） | 公开面无 `constexpr`/`auto`/返回类型声明对象；P1-B = 4 项登记、P2 = 5（B4 跨主机 limits 宏类型口径 + 契约计数已由 task-124 同步） | 全量 ctest/build、MSVC/32 位/五机、GCC 6.4 实机、旧 glibc/GCC 兜底路径；`tests/negative/` 无 cstdint 目录未运行 |
| error | [error.md](error.md) | 1（已修） | `error_category()` 默认构造缺 `constexpr`（`system_error.hpp:258`）已恢复；`auto`/`decltype(auto)`/尾置返回/返回类型 0 偏离；P1-B 新增 B-1（C++98/11 档宏为空） | 全量 ctest/build、MSVC/五机、GCC 6.4 实机、`tests/integration/error_*` 未单独运行 |
| functional | [functional.md](functional.md) | 1 类（已修） | 28 个标准函数对象 `operator()` 的 `constexpr` 被静默去掉（9 透明 + 19 非透明；`function_objects.hpp` 10 处 + 跨写域 `detail/container/functional.hpp` 20 处，均已修复并通过常量求值探针）；P1-B 新增 3 条 + 既有 7 条 | 全量 build/ctest、负向用例（未改未重跑）、coverage 门禁、GCC 6.4 实机/三机；unit/regression 仅 g++ C++98 重跑 |
| iterator | [iterator.md](iterator.md) | 9（已落实） | 8 处公开接口缺 `constexpr`（数组 `begin/end/cbegin/cend`、泛型 `cbegin/cend`、`istream_iterator()`、`istreambuf_iterator()`）+ `istream_iterator` 手写拷贝构造改为编译器隐式生成（平凡拷贝）；P1 = 0、B = 4、P2 = 1（API 快照过期） | 完整 build-1.1.6/ctest、GCC 6.4 实机、MSVC 实机 |
| memory | [memory.md](memory.md) | 2（已修） | ① `allocator_arg_t` 显式默认构造与 `allocator_arg` 常量对象；② `pointer_safety` 构造与 `operator _enum()` 常量求值链，均已补 `CXX14_DETAIL_CONSTEXPR`；MSVC 私有 `static auto _S_test` 探针审计结论非 P0 不修改；B = 6 | 全量 cmake/ctest、MSVC/三机、coverage 门禁 |
| move | [move.md](move.md) | 1 类（11 处声明，已修） | `move` ①⑤⑥⑦⑧、`move_if_noexcept` 拷贝回退分支、`fwd`/`forward` 裸左值入口恢复 `constexpr`；`move_if_noexcept` 拆为按 `nothrow_move` 分派的 `enable_if` 重载；B = 2（tag/rvalue 载体、抛异常分支） | 全量 cmake 配置/build/ctest、GCC 6.4 实机、MSVC/Windows |
| smart_ptr | [smart_ptr.md](smart_ptr.md) | 3 组（16 处 constexpr + 3 形态 `unique_ptr(nullptr_t)`，已修） | P0-1 `default_delete` 默认构造（2 站）；P0-2 `unique_ptr(nullptr_t)` 构造族（主模板/数组/数组 2 参）；P0-3 其余 12 站声明级 `constexpr` 对齐（4 头 +81/−17）；P2 契约同步债已关闭（`docs/test-contract/smart_ptr.md` 由 `task-137` 同步；报告由 `task-145` 更新、CONTRACT 13 处；陈旧测试名由 `task-151` 落契约；`api-comparison/smart_ptr.md` U 组已同步 U1–U18） | Windows/MSVC 实机、`-m32`/x86、coverage/api_guard/gate_skip 等全仓门禁（lead 全量 build/ctest 见 §2） |
| tuple | [tuple.md](tuple.md) | 292 处 / 1 文件（已修） | `tuple.hpp` 291 处补标 + 1 处 `make_tuple` 转发 helper 的 constexpr `get`；`make_tuple` 0–8 元转发重写；`ignore` 2 处按 LWG 2773 补标；P1 = 0、P2 = 3、B = 7 组 | 完整 build-1.1.6/ctest、`tests/regression/tuple`/integration tuple 相关 TU、GCC 6.4 实机与 MSVC |
| type_traits | [type_traits.md](type_traits.md) | 1 类（已修） | `integral_constant<T, v>::value` 在 C++11+ 档补 `constexpr`（修复非整型字面 NTTP 与常量求值）；auto/尾置返回公开 API 0 处涉及（N/A）；B-3 按 lead 裁决补 `noexcept`（C++11+ 档）；B-6 记录 GCC 14 非 const 引用 NTTP 实现边界（新 TU 改用 `const` 引用 NTTP） | 全库既有测试全量重跑（lead `build-1.1.6`）、GCC 6.4 实机、1.1.6 其它模块 integration、新 TU C++11 构建、C++98 全量单测；MSVC/三机由 lead 验证 |
| typeindex | [typeindex.md](typeindex.md) | 0 | 无 constexpr 漏标/多标，无 `auto`/尾置返回类型偏离；P1-B 无新增（沿用 B1/B2/B3）；P2：新增 C++14 对拍 TU、契约同步、报告 | 全量 ctest/build、MSVC/五机、GCC 6.4 实机 |
| umbrella-version | [umbrella-version.md](umbrella-version.md) | 0（P1 = 0） | 伞头/版本头/平台层无 constexpr/auto/返回类型缺陷，无需修改 include；`auto` 公开面 0 处；1.1.5 chrono P2-2 的宏窗口根因确认位于 chrono/ratio/concurrency 头（由对应 worker 修复） | 全量 build-1.1.6/ctest、跨平台六机矩阵、`tests/cxx14` 全量目录未重编 |
| utility | [utility.md](utility.md) | 0 | 审计确认 42 处 C++14 常量表达式属性遗漏（`pair.hpp` 19 + `utility.hpp` 23），已全部补齐；无 P0 缺陷；P2：`docs/test-contract/utility.md` 旧行数等文档债（未改，登记） | 完整 build-1.1.6/ctest、GCC 6.4 实机 |
| variadic | [variadic.md](variadic.md) | 0 | 两个公开头 0 处 `constexpr`/`auto`/`decltype`/尾置返回；常量成员均可在 C++14 常量表达式求值且声明类型与 std 同形；`apply`/`in_place` 0–8 元返回类型精确为 `T*`；P1-B 无新增（复核既有 2 项） | 全量 ctest/build、MSVC/五机、GCC 6.4 实机 |

## 2. 通用未执行声明（汇总）

- **全量 `build-1.1.6`**（cmake 配置/构建/ctest）：各 worker 均未运行（避免并发争用共享构建目录）；各报告仅给出独立临时路径的轻量真实编译/测试/探针结果。**lead 已在 `build-1.1.6-lead` 实跑全量构建与 ctest：847/847 targets、ctest 416/416（1 skipped `api_inventory_guard`，2026-12-21 15:06）；各报告“全量 build/ctest 未运行”指 worker 各自未跑，最终以 lead 全量结果为准。**
- **三机严格验证**（`centos6` GCC 4.4.7 / Clang 3.4.2、`win11` MSYS2 GCC / Clang / MSVC x64 / x86、`macos` AppleClang / Homebrew GCC；8 配置）：预验证已发现并修复 5 项跨平台测试/实现问题（cstdint B4、functional P2-7、smart_ptr B-1、MSVC x64 back_insert 别名缺陷、macOS GCC 14 type_traits 非 const 引用 NTTP B-6），最终三机验证进行中；`docs/验证/1.1.6-three-machine.md` 待最终执行后生成。
- **GCC 6.4**：各报告仅作仓库内 `third_party/gcc-6.4/` 源码对照，未在实机编译运行（本机 g++ 15.2.0 / clang++ 22.1.2）。
- **MSVC / Windows / 32 位 / ARM / 五机矩阵**、**coverage 门禁**、`fake_green_guard` / `probe_std_deps` 等全仓门禁：多数模块未跑，已由各报告 §6/§7 逐项声明。
- **1.1.5 历史五机数据**未在本轮复测。

## 3. 遗留与待 lead 处理

1. **concurrency B#31（已解决/关闭）**：`task-130`（worker-4）在 1.1.6 内落地（三 OS `gthread.hpp` 静态初始化宏 + `concurrency_backend` `mutex_init_value`/`cond_init_value` + `mutex.hpp` `#if CXX14_TT_CXX14` 分支 + 平凡析构）；`concurrency.md` 已更新（mutex 1541 行/合计 8140；新 TU 642 行/5 TEST/149 `static_assert`；cxx14 3 TU/24 TEST）；B#31 清零，保留 3 项边界（锁标签 `noexcept`、C++11 档、Win32 实机）。POSIX/SINGLE 已实测，Win32 仅静态编译推理；Windows 实机矩阵留 lead 三机复测。
2. **smart_ptr 契约同步（已关闭）**：`docs/test-contract/smart_ptr.md` 已由 `task-137` 同步（15:09）；报告 `smart_ptr.md` 已由 `task-145` 更新（15:20，CONTRACT 13 处、U 组对照 U1–U18）；陈旧测试名由 `task-151` 落契约并已 `completed`（`reset_throwing_deleter_terminates`、`move_assign_throwing_deleter_copy_terminates`，契约 15:27:57 已更新）；`docs/API分析/api-comparison/smart_ptr.md` 已同步 U1–U18。
3. **API 快照**：`docs/API分析/api-surface/target/*.md`（21 个）、`target.csv`、`summary.md` target 段停留在 1.0.1 快照（提交 `33b9b9d0`）；`task-146` 审计复核：target 重抽 4639 行 vs 快照 4376（+263），`target/version.md` 仍 `1.0.1`；release 冻结后由 worker-8 以 `python3 tools/api_surface.py --repo . --surface all` 重生成。历史 `classification-*.md` 旧计数为历史快照；API md 渲染不含 `constexpr` 列（未决，是否扩展渲染待 lead 定）。
4. **根文档发布状态与测试计数**：`README.md`/`CHANGELOG.md` 的发布口径、测试计数由 lead 在 release 冻结后按最终全量实测更新。预验证实测：macOS AppleClang **403/403**、centos6 GCC **327/327**、win11 MSVC x64 修复后**403/403 PASS**（172.34s；此前 402/403，唯一失败为 `copy_move_fill_test` 的 MSVC x64 别名代码生成缺陷，已扩展 back_insert 规避）；`docs/验证/1.1.6/iterator.md` 已记录该规避说明。计数口径：`ctest -N` 共 403 = 269 单元 + 17 集成 + 41 回归 + 76 C++14；+13 infra = 416；coverage 独立配置 417；旧机 327（403−76）。lead 本地全量 `build-1.1.6-lead` 已实跑 847/847 targets、ctest 416/416（1 skipped `api_inventory_guard`，2026-12-21 15:06）。
5. **版本 bump、三机验证、tag `1.1.6`**：三机严格验证（`centos6`/`win11`/`macos` 8 配置）预验证/进行中，`docs/验证/1.1.6-three-machine.md` 待最终执行后生成；版本 bump、tag 待 release 冻结（`include/cxx14/version.hpp` 当前仍 1.1.5 / 10105）。
6. **`is_final` / 负向测试 / `override` 等议题**：归 **1.1.7** 统一处理（lead 2026-12-21 裁决）。
7. **历史/文档债**：`docs/验证/1.1.5/tuple.md` 行号引用随 1.1.6 行号偏移陈旧（tuple 报告已登记）；`tools/README.md:98` 仍称 `api_surface.py` 为“1.0.2 的离线公开面抽取工具”（可选更新）。

## 4. 数据来源与复核注记

- P0 汇总：**14 个模块有 P0**（algorithm、atomic、bitset、chrono、concurrency、container、error、functional、iterator、memory、move、smart_ptr、tuple、type_traits；concurrency 2 项均已修，B#31 已解决），**6 个模块 P0 = 0**（cstddef、cstdint、typeindex、umbrella-version、utility、variadic）；计数单位不同（项/类/处/组），不可直接相加。
- 测试总数 403 来自 `task-131` 在 `/tmp` 独立 `cmake` 配置后的 `ctest -N`；lead 本地全量 `build-1.1.6-lead` 已实跑 847/847 targets、ctest 416/416（1 skipped `api_inventory_guard`，2026-12-21 15:06），与 403+13 infra 口径一致。
- 宏残留口径：C++98 伞头 include 后库宏残留实测 g++ 15.2.0 **508** / clang++ 22.1.2 **509**（相对 HEAD 基线 502/503 新增 6 宏；`CXX14_DETAIL_CONSTEXPR`、`constexpr_spec.hpp` guard、`CXX14_TT_CXX14`、`CXX14_TT_CXX11_NOEXCEPT`、`CXX14_GTHREAD_MUTEX_INIT`、`CXX14_GTHREAD_COND_INIT`）；契约 `#7`/B-8 已由 `task-132` 同步，`umbrella-version.md` 已由 `task-142` 刷新；集成冻结后由 lead 复测。
- 本索引由 `task-139` 汇总自各报告结论行与验证/未执行段；若报告更新，以报告为准。
