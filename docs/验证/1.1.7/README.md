# 1.1.7 模块审查报告索引

- 版本 / 属性族：**1.1.7（已发布 2026-12-22；annotated tag `1.1.7`）** / `virtual` / `override` / `final` / 访问控制 / 异常规范
- 基线 / 分支：`main` 发布前 = `e282d19b`（1.1.6 已发布）；集成分支 `ver117/integration`（工作树 `/home/wpx/桌面/tmp/cxx14-111-base`）；1.1.7 发布提交/tag 以发布记录为准
- 版本号：`include/cxx14/version.hpp` = `1.1.7` / `10107`
- 索引生成：2026-12-22（lead；20 报告齐、本机全量 440/440、三机 8/8 配置 3224 项次、A1–A8 文档复核修正后）；汇总口径以各模块报告为准
- 报告覆盖：**20/20** 模块已齐（本目录）

> 本索引仅作导航与汇总，不改写各报告结论；P0/P1/B/P2 计数、验证命令与数字均以对应报告为准。worker 报告中的 19:30–19:38 计数快照保留于各报告；收尾冻结计数见 §2/§4。A1–A8 复核修正（container 129 行、atomic 52 行、type_traits 行号、tuple platform_guard/伞头闭环、cxx14 计数、A8 小口径）已由 lead 回刷。通用未执行声明见 §2，遗留与待 lead 事项见 §3。

## 1. 报告索引

| 模块 | 报告 | P0（结论） | 结论摘要 | 未执行 / 限制（摘要） |
|---|---|---|---|---|
| algorithm | [algorithm.md](algorithm.md) | 0 | 公开面全为自由函数模板，无多态/虚析构/override/final 站点；`include/cxx14/algorithm/**` 0 改动；新增 C++14 对拍 TU 与 2 条负向；P2=2 | 全量 ctest/build、GCC 6.4 实机、MSVC/多机、coverage |
| atomic | [atomic.md](atomic.md) | 0 | 公开 atomic 家族与兼容设施无多态面；库头 0 改动；新增 C++14/C++98 TU 与 5 条负向；契约行数按实测修正为 52 行（A32/B8/C8/D4；含兼容 5 行；不含兼容 47 行） | 全量 ctest/build、MSVC/多机、GCC 6.4 实机、`-m32`/TSan 历史矩阵未重跑 |
| bitset | [bitset.md](bitset.md) | 0 | 结构性 N/A：0 多态/虚函数/override/final 站点；库头 0 改动；新增 C++14 TU 与 2 条负向；P2=2 | 全量 ctest/build、MSVC/多机、GCC 6.4 实机 |
| chrono | [chrono.md](chrono.md) | 0 | 结构性 N/A：0 多态/虚函数/override/final 站点；库头 0 改动；新增 C++14 TU 与 2 条负向；P2=2 | 全量 ctest/build、MSVC/多机、GCC 6.4 实机 |
| concurrency | [concurrency.md](concurrency.md) | 2（均已修） | ① 41 个 `override` 站点缺 `CXX14_DETAIL_OVERRIDE`（future 31 + mutex 9 + thread 1）；② 11 个内部多态实现类缺 `CXX14_DETAIL_FINAL`；仅标注不改行为/布局/ABI；`-Wsuggest-override` 110→0；B#31 等历史边界保留 | 全量 ctest/build、三机（Win32 路径需真机）、GCC 6.4 实机 |
| container | [container.md](container.md) | 1（已修） | `unordered_*` 与空 `final` Hasher/KeyEqual/Allocator 组合从 final 基类派生硬错误（A-CONTAINER-1.1.7-001）；已修复并正/负向锁定；B 新增 5 条（顺序容器 final 分配器 EBO 与 GCC 6.4/宿主一致、不修）；契约 129 行（A104/B18/C7/D0） | 全量 ctest/build、GCC 6.4/多机、coverage |
| cstddef | [cstddef.md](cstddef.md) | 0 | 结构性 N/A：无多态/虚函数/override/final 站点；库头 0 改动；新增 C++14 TU 与 2 条负向；P2=2 | 全量 ctest/build、MSVC/多机、GCC 6.4 实机 |
| cstdint | [cstdint.md](cstdint.md) | 0 | 结构性 N/A：仅 28 别名 + 55 宏，无类/函数/虚面；库头 0 改动；新增 C++14 TU（449 行，120 处 static_assert 文本 = 119 可执行 + 1 注释）与 1 条负向 | 全量 ctest/build、MSVC/多机、GCC 6.4 实机 |
| error | [error.md](error.md) | 1（已修） | 用户 `final` 类（含 final 派生 `nested_exception`）调用 `throw_with_nested` 时库内 `_Nested_exception<_Tp>` 继承 final 类硬错误；`exception.hpp:499-518` 加 `CXX14_DETAIL_IS_FINAL(_Tp)` 不包装条件，final 原样 throw；红→绿证据见报告 | 全量 ctest/build、MSVC/多机、GCC 6.4 实机 |
| functional | [functional.md](functional.md) | 0 | 无 P0；`function.hpp:105-106` `what()` 补 `CXX14_DETAIL_OVERRIDE`（A 级属性对齐，非 P0）；`-Wsuggest-override` 伞头告警收敛；新增 C++14 TU/负向 | 全量 ctest/build、MSVC/多机、GCC 6.4 实机 |
| iterator | [iterator.md](iterator.md) | 0 | 公开适配器全为非多态值类型；库头 0 改动；新增 C++14 TU（974 行/4 TEST/100 SA/39 标记）与 4 条负向；访问控制与 GCC 6.4 一致；1.1.6 `back_insert_iterator` 修复不回退；`NEG-STD` 块注释缺陷已由 lead 修正并重跑 | 全量 ctest/build、MSVC/多机、GCC 6.4 实机 |
| memory | [memory.md](memory.md) | 0 | 无多态类/虚析构/虚覆盖/final 继承；库头 0 改动；新增 C++14 TU（339 行/5 TEST/48 SA）与 3 条负向；契约 260 行 | 全量 ctest/build、MSVC/多机、GCC 6.4 实机 |
| move | [move.md](move.md) | 0 | 结构性 N/A：0 多态/虚函数/override/final 站点；库头 0 改动；新增 C++14 TU（429 行/3 TEST/64 SA）与 3 条负向；契约 230 行 | 全量 ctest/build、MSVC/多机、GCC 6.4 实机 |
| smart_ptr | [smart_ptr.md](smart_ptr.md) | 1（已修） | 用户 `final` 分配器经 `allocate_shared` / `shared_ptr(ptr, deleter, alloc)` 触发 `_Sp_alloc_rebind` 继承 final 分配器硬错误；改成员组合转接；红→绿证据见报告 | 全量 ctest/build、MSVC/多机、GCC 6.4 实机 |
| tuple | [tuple.md](tuple.md) | 1（已修） | `__empty_not_final` 未识别 final 空元素，`_Head_base<Idx,T,true>` 直接继承 final 空类硬错误；`tuple.hpp:884` 加 `!CXX14_DETAIL_IS_FINAL(_Tp) &&`，final 空元素成员存储不 EBO；platform_guard 10/10、伞头 `-Wsuggest-override` 0 条收尾闭环 | 全量 ctest/build、MSVC/多机、GCC 6.4 实机 |
| type_traits | [type_traits.md](type_traits.md) | 0 | 无公开多态类/虚函数/override/用户派生/final 守卫；库头 0 改动；新增 C++14 TU（543→535 行/5 TEST/75 SA）与 2 条负向；`is_final` 维持 C 类不提供；`override_spec.hpp:38-42` 行号已回刷 | 全量 ctest/build、MSVC/多机、GCC 6.4 实机；GCC 14 非 const 引用 NTTP 边界见 1.1.6 B-6 |
| typeindex | [typeindex.md](typeindex.md) | 0 | 结构性 N/A：`type_index`/`hash<type_index>` 非多态、无基类/虚面；库头 0 改动；新增 C++14 TU（344 行/4 TEST/48 SA）与 2 条负向；补齐 3 文件许可头 | 全量 ctest/build、MSVC/多机、GCC 6.4 实机；`-fno-rtti` 仅探针 |
| umbrella-version | [umbrella-version.md](umbrella-version.md) | 0 | 伞头/版本头/平台层无多态/虚面/硬错误；T0/T1 由 lead 落地并只读复核；宏残留 512/513（相对 1.1.6 +4 宏）；`is_final` C 类不提供；T0 `platform_guard` 10/10、伞头 `-Wsuggest-override` 0 条 | 全量 ctest/build、GCC 6.4 实机、MSVC/多机 |
| utility | [utility.md](utility.md) | 0 | 无 `virtual`/`override`/`final`/用户声明析构/公开多态类；库头 0 改动；新增 C++14 TU（559 行/5 TEST/104 处 SA 文本 = 103 可执行 + 1 注释）与 6 条负向 | 全量 ctest/build、MSVC/多机、GCC 6.4 实机 |
| variadic | [variadic.md](variadic.md) | 0 | 无 `virtual`/`override`/`final`/用户声明析构/公开多态类；库头 0 改动；新增 C++14 TU（509 行/4 TEST/62 SA）与 4 条负向；T0 宏经聚合头可见但 0 使用 | 全量 ctest/build、MSVC/多机、GCC 6.4 实机 |

## 2. 通用未执行声明（汇总）

- **本机全量（lead，2026-12-22）**：`/home/wpx/桌面/tmp/build-1.1.7-lead`（`cmake -S . -B ... -G Ninja -DCMAKE_BUILD_TYPE=Release -DCXX14_ENABLE_INFRA_TESTS=ON`，g++ 15.2.0）：**895/895 targets**，`ctest -j3` **440/440 PASS**（1 skipped `api_inventory_guard`，36.29 s）。版本 bump 后须重新 `cmake -S . -B ...` 再 ctest（首轮缓存包版本 1.1.6 导致 `install_export_guard` 2 项 FAIL，reconfigure 后全绿）。
- **负向**：`python3 tools/run_negative_tests.py --repo . --cxx g++/clang++ --jobs 3` 各 **357/357 PASS**（`--list` 解析：C++98 304 + C++14 53；A2 修复后 C++14 负向 53 条）；cxx14 模块负向 13/13。
- **门禁**：`check_license_headers` total=1016 / derived=68 / self=948 / bad=0；`check_contract_refs` 23 FAIL 0；`test_purity` 16 FAIL 0；`check_test_includes` PASS；`check_layer` PASS（161 头/646 边）；`check_layout` PASS；`platform_guard` 10 FAIL 0；`api_guard` PASS；`git diff --check` rc=0（收尾复核）。
- **三机严格验证**（centos6 GCC 4.4.7 / Clang 3.4.2、win11 MSYS2 GCC/Clang / MSVC x64 / x86、macos AppleClang / Homebrew GCC 14；8 配置）：**8/8 配置通过，3224 项次全部通过、0 failed、0 skipped**；现代 427 项（273 unit + 17 integration + 41 regression + 96 cxx14）、centos6 裁 cxx14 后 331 项；报告见 [docs/验证/1.1.7-three-machine.md](../1.1.7-three-machine.md)。本机 +13 infra = 440。
- **GCC 6.4**：仅以仓库内 `third_party/gcc-6.4/` 源码/标准为唯一统一参考基准（用户 2026-12-21 口径），未在实机编译运行；本机 g++ 15.2.0 / clang++ 22.1.2。
- **coverage 门禁**（`-DCXX14_ENABLE_COVERAGE=ON`）本轮未执行；MSVC/32 位/ARM/历史五机矩阵由三机 8 配置与历史快照覆盖，不重跑九机；`九机验证报告.md` 仍为 1.1.0 快照（1.2.0 更新）。
- **1.1.6/1.1.5 历史报告**保留为历史快照，不回改其当时计数/行号。

## 3. 遗留与待 lead 处理

1. **A1–A8 文档/测试声明复核（已闭环）**：container 契约 129 行（A104/B18/C7/D0）；atomic 52 行（A32/B8/C8/D4，含兼容 5 行；不含兼容 47 行）；type_traits `override_spec.hpp:38-42`；tuple platform_guard 10/10、伞头 0 条；cxx14.md 计数 9 TU/34 TEST、96 TU（96 个 ctest 项）；A8 小口径（cstdint/utility/typeindex/iterator）；iterator A2 `NEG-STD` 行已修正并重跑 357/357（g++/clang++）。
2. **本索引**：`docs/验证/1.1.7/README.md` 已创建（本文件）；三机结果与发布记录在冻结时刷新。
3. **API 快照**：`tools/api_surface.py --repo . --surface all` 已重生成（reference 3973 行 / target 4639 行；`version.md` 1.1.7）；`docs/API分析/api-surface/target/*` 与 `17-type_traits.md` 随发布提交。
4. **根文档**：README/CHANGELOG/路线图/审查范围/1.1.6–1.1.7 计划书/交接文档按发布口径更新；历史 1.1.1–1.1.5 报告保留快照。
5. **版本/发布（已完成）**：`include/cxx14/version.hpp` = 1.1.7/10107；三机验证完成后提交、合并 `main`、annotated tag `1.1.7`、推送；tag 以 `git rev-parse '1.1.7^{}'` 为准。发布后清理为单 `main` 分支/单工作树；1.1.8 待启动。

## 4. 数据来源与复核注记

- P0 汇总：**5 个模块 6 项 P0**（concurrency 2：override 缺失 + 内部类 final 缺失；container 1：unordered final 空类型 EBO；error 1：throw_with_nested final；smart_ptr 1：allocate_shared final 分配器；tuple 1：final 空元素 EBO），**15 个模块 P0 = 0**；functional 的 1 处 `what()` override 为 A 级属性对齐，不计 P0。计数单位不同（项/类/处/组），不可直接相加。
- 测试总数：C++ 集 **427** = unit 273 + integration 17 + regression 41 + cxx14 96（96 TU）；本机 +13 infra = **440**（1 skipped `api_inventory_guard`）；负向 **357**（c++98 304 + c++14 53）；cxx14 模块自有目录 9 TU/34 TEST（cxx14 2/7、cstdint 4/14、cstddef 3/13）；cxx14 负向 13。centos6 裁 cxx14 后 331（273+17+41）；三机 8 配置合计 3224 项次（2×331 + 6×427）。
- 宏残留口径：C++98 伞头 include 后库宏残留 g++ 15.2.0 **512** / clang++ 22.1.2 **513**（相对 1.1.6 基线 508/509 +4：`CXX14_DETAIL_OVERRIDE`、`CXX14_DETAIL_FINAL`、`CXX14_DETAIL_IS_FINAL`、`CXX14_DETAIL_PLATFORM_COMPILER_OVERRIDE_SPEC_HPP`）；契约 `#7`/B-8 与 `umbrella-version.md` 已同步；`include/` 161 头。
- 本索引由 lead 汇总自各报告结论行与验证/未执行段；模块结论仍以各模块报告为准。
