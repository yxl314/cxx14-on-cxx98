## 2.0.0（2026-12-28）

> 状态：**2.0.0 定稿（七机满版严格验证全通关）**。四机篇修复链 v1→v13（`docs/四机验证报告-2.0.0.md`），七机增补篇 v14→v33（`docs/七机验证报告-2.0.0.md`，新增 u16/w7/c7 机与 `gates/runtests` 驱动器满版复核）。`include/cxx14/version.hpp` = `2.0.0` / `20000`。计划书 `docs/2.0.0任务计划书.md`。

纯 C++98 收敛版本：删除全库一切非 C++98 语言模式编译分支，测试口径收窄为**运行时效果一致性对拍**（唯一对 std 负责的行为面），放弃编译期属性面（constexpr / noexcept / `=delete` / override / final / alignas）对拍。

### 破坏性变更

- **库只承诺 `-std=c++98` 编译面**：语言模式宏层整体退役——`__cplusplus` / `_MSVC_LANG` 探测、`constexpr_spec` / `noexcept_spec` 声明修饰宏、`CXX14_TT_CXX11` / `CXX14_TT_CXX14` 标准档位宏全部删除；保留的编译器能力探测宏改名 `CXX14_DETAIL_*`（能力语义，与标准档位无关）。`-std=c++14` 下的编译不再属承诺面：`integral_constant<int*, &g>` 类非整型 NTTP、range-access 返回值引用、variadic `allocator::construct`、异型双参 `exchange`、`unique_ptr` 的 `nullptr_t` 构造等形态**按设计收缩**；C++98 近似形态全部保留（27 调用形态 × 1.1.12/当前双树 × `-std=c++98` 矩阵两列全同，零 C++98 面回归，另加 2604 个 trait 值折叠前后逐项一致）。
- **`tests/cxx14/` 收窄**（159→142 TU，−30074/+1159）：按内容判据删 17 个纯属性对拍 TU + 孤儿 helper 头；`static_assert` 全清；6 个疑似回归红实证为测试写法贴 C++11 层，已改写为 C++98 面。文件名不改名（约 30 个 `*_constexpr_*` / `*_noexcept_*` 等保留），语义以 `tests/cxx14/README.md` §0 为准。
- **`tests/negative/` 收窄**（473→446，0 FAIL）：删 27 条 C++11/14 属性面用例（noexcept 规范 / 超对齐触发 / final / alignas 直用 / cref 右值 / 花括号-explicit 糖 / allocator_arg_t 平凡性）；43 条改写为纯 C++98 载体（负数组 tripwire、私有声明封闭拷贝/构造、`__alignof__`、`__typeof__`）；修 2 条假绿（期望措辞命中文件名 token）。
- **门禁收缩**（31 文件 −13075）：删 API 声明形态工具族（`api_inventory` / `api_diff` / `api_surface` / `api_surface_lib`）与契约门禁 `check_contract_refs.py`；`docs/test-contract/` 与 `// CONTRACT:` 标记退役；`api_guard.py`（平台 API 归属核对，与语言档位无关）保留；ctest infra 注册 11 项。

### 关键改动

- **type_traits**：探针层折叠纯 C++98（−845 行）；`CXX14_TT_*` 宏全库清零；删 `type_traits_language.hpp`（语言档探测）与折叠不可达死 helper 11 个。
- **技巧块清除**：thread / chrono / ratio 的 `push_macro("constexpr"/"noexcept")` + `#define noexcept throw()` 全局宏污染技巧删除，noexcept 规范直写 `throw()`。
- **死代码删除**：`_Ref_manager`、`__invoke_mem{fun,obj}_{ref,deref}`、`__hash_code_base_access`、`__pointer_rebind`、`__uses_alloc1`、`__is_derived_Tp` + `__rm_cv`、`mutex_init_value` / `cond_init_value`，以及随之零引用的 `CXX14_GTHREAD_MUTEX_INIT` / `CXX14_GTHREAD_COND_INIT`（posix / win32 / single 三平台）。
- **构建**：tests 源文件 GLOB 加 `CONFIGURE_DEPENDS`（CMake ≥ 3.12；增删用例不再需要手动重跑 configure）。
- **工具修复**：负向 selftest 假编译器补 `cxx98_default.cpp` 分支（D4 遗留 2 个基线红）。
- **conformance**：50 case 零改动全绿；`umbrella-version/version.cpp` 元数据同步 `output=2.0.0 20000`；口径句改「运行时效果一致性对拍」。
- **全库版本入口正名**：新增 `cxx14::cxx14_module_version()`（返回 `"cxx14 <版本> (pure C++98, ported from GCC 6.4 libstdc++)"`，不再以单一模块名代表整库）；1.x 历史名 `smart_ptr_module_version()` 保留为恒转发（单测锁输出一致）。CMake 内部目标 `cxx14_smart_ptr`→`cxx14`（安装名 `libcxx14.a/.lib`；对外 `find_package` 的 `cxx14::cxx14`、17 个 `cxx14::<module>` 与 `cxx14::smart_ptr` 兼容别名全部不变），安装包消费门禁与全部测试同步。

### 验证（本机 g++ 15.2 / CMake 4.2.3）

- 全量构建 FAILED=0；ctest **493/493**（含 `cxx14_conformance` 50 case）；负向门禁 **446 项 0 FAIL**（selftest 8/8）；门禁 pytest **749 passed**；许可头 1315 文件 bad=0；红线 grep（`__cplusplus` / `_MSVC_LANG` / `CXX14_TT_` / `= delete` 于 include/src）全零；公开头 `-std=c++98 -pedantic-errors -Wall -Wextra -Werror` 烟测全绿。
- **未执行**：三机复验；老编译器（GCC 4.x/5.x、MSVC、clang）负向诊断措辞矩阵与 `__alignof__`/`__typeof__` 载体回扫 → P5。

### P5 四机验证修复批次（2026-12-28）

四机首轮数据（win11 MSVC 锚点 501/504、macarm 锚点 build 红、centos6 负向 30 红 + 32 位矩阵 2 红、本机全绿）triage 后的落盘修复：

- **库缺陷 ×3**：① `platform/abi/itanium.hpp` 删除零引用的 `__cxa_throw` 死声明——与 libc++ `<cxxabi.h>` 的 `[[__noreturn__]]` 首声明规则冲突，clang 21+/23 在 macarm 实测 build 红；② `platform/compiler/stdint.hpp` 增补 C99 极限/常量宏**兜底块**——用户 TU 的第三方链（gtest）先以无 `__STDC_LIMIT_MACROS` 拉入系统 `<stdint.h>` 时，include guard 挡住带宏二次包含致 `INT*/UINT*_MAX` 族与 `*_C` 族全部缺失（centos6 gcc 4.4.7 `-m32` 实测 `cstdint_const/conv_test` 编译红）；兜底值表按 C99 常数 + least/fast/intptr/intmax 走**真实 stdint typedef** 口径（不用 `__*_TYPE__` 预定义：gcc 4.4.7 无此族、clang x86-64 的 `__INT_FAST16_TYPE__` 与 glibc 分歧），并以 `(UT)(-1)` 取模式规避整型提升；③ `platform/compiler/stddef.hpp` 的 `max_align_t` 去裸 `__attribute__((aligned))`——其取值不可控（clang 3.4 `-m32` 给 16，超 i386 分配器 8 字节保证，centos6 实测运行期地址断言红），对齐改由成员自然导出与 glibc 口径一致。
- **负向门禁机制**：runner 新增 `// NEG-REQ:` 编译器能力指令（正向/反向探测，缓存复用；不满足判 `UNSUPPORTED`＝C 类客观未验证，不计 FAIL）；selftest 11/11。centos6 GCC 4.4.7 30 条 + macarm clang 23 24 条诊断措辞候选扩展与 `NEG-ALLOW-LINE` 行号关联（同源守护不放松；候选正则须带闭引号通配，如 `expected .;. before`）。`error/neg_error_type_info_hash_code` 的 mac「编译通过」定性为 libc++ `hash_code()` 扩展——反向 `NEG-REQ: host-type-info-lacks-hash-code` 收口。
- **测试跨编译器化**：`unique_ptr_test` 两个 throwing-deleter death test 改**双通道**（terminate 路径 51/55 与异常逃逸路径 53/57 语义等价，坏路径 52/54/56/58，静默成功 exit(0) 必红）——MSVC C++98 模式无隐式 noexcept，win11 实测原 terminate 断言红；`move_cxx14_type_member_attrs_test` 的 tag 构造计数断言从 `EXPECT_EQ(1,…)` 放宽为 `EXPECT_GE(…,1)`（返回值 NRVO 省略次数是实现定义行为，win11 `/Od` 实测 2、`/O2` 实测 1，语义锚点为所有权断言）。
- **告警与门禁工程**：win11 `/W4` C4101×6 以 `(void)` 消音；`CXX14_GATE_CXX` cache 变量允许 MSVC 主树把 `negative_tests`/`std_deps_guard` 切到 GCC 风格编译器（win11 用 LLVM clang MSVC-target 驱动）；`negative_tests` TIMEOUT 900→2400、`cxx14_conformance` 600→1800（macarm 实测超时守卫）。
- **验证脚本**（非被测物）：`matrix_unix.sh` 32 位档补 `-DCMAKE_C_FLAGS="$M"`（C ABI 探测编译 x86-64 产物配 `-m32` 链接必红，本机/mac/centos6 三机同现同修）。

### P5 修复后本机复验

- 负向门禁 **g++ 446/0 且 clang++ 446/0**（双措辞族矩阵）；selftest 11/11；兜底宏强制触发探针（`#undef` 全部系统宏后重建）g++/clang × 64/32 **四组合编译+运行全过**；centos6 真机以 gcc 4.4.7/clang 3.4 复编 `cstdint_const/conv_test` `-m32` **PASS**、max_align 运行期探针四组合 **PASS**。

### P5 七机增补修复批次（v14→v33，2026-12-29 ~ 12-31）

w7（Win7）/ c7（CentOS7）/ u16（Ubuntu16.04，gcc5.4+clang3.8+py3.5）三机加入 + `gates/runtests` 驱动器对 w11/u26 满版复核。库本体自 v22 后零新红；v23→v33 全部红项定性为测试资产/门禁/驱动器/环境面。全表见 `docs/七机验证报告-2.0.0.md` §1，此处按主线精简：

- **w7 errc 三墙（v17 `f8f9940d` / v18 `50b529d5` 库；v19 `bf738203` / v20 `5d62d9f9` 测）**：errc 枚举 errno 宏统一 `#ifdef` 守卫×63（老 mingw 宿主缺 24 网络宏）；守卫化补漏尾逗号坑；映射表期望值改与守卫集同源推导（缺宏宿主恒红根修，宏存在主机逐位零漂移）。
- **runtests 驱动器入库（v21 `be8a5ecb`；`--san` 通道 `ccb4aa2b`）**：十模块+142 单测；旗标单一来源、产物预检、-j 核预算、case 级混跑 2.89x、pre-hook 同 shell 链、`.rt-state.json` 防混版；asan/ubsan 双注入；cmake<3.8 并行分流（u16 cmake3.5.1 一手）。
- **老编译器能力线批（v22 `3b730235` / v23 `542d55ac` / v24 `fe630999` 测+门）**：typeindex const hash `={}`×4（clang3.8 C++14 默认初始化实现缺口）；alignas/对齐断言一律改宿主**有效值**自洽；gcc5.4 extern-template 发射与 libstdc++5 `_Mem_fn` 歧义按铁面**无条件移除**——能力线差异不用编译器分档守卫；purity R2 豁免严格定形。
- **w11 驱动/门禁弧（v25 `e8c3818a` / v26 `725cbfbe` / v29 `cbafa356`）**：PMD 复杂度五处拆解达标不走例外；clang 族同族钉 C（v29 补 `.exe` 后缀跟随，win 专属虫）；clang×MSVC-ABI CRT 三件套内置；INIT `/W4` 归一（D9025，附 `778027c7`）。驱动四枚 win 专属雷全部 w11 真机照出并销案。
- **u16 矩阵批（v27 `30eed60a` / v28 `65cf8b61` / v30 `22dee733` / v31 `91a76e57` / v32 `2a525c56` / v33 `5f609e61` 测+门）**：alignas/max_size 宿主有效值；conformance runner py3.5 底线两坑（f-string×13、`subprocess` 3.6/3.7 关键字）与 **`-pthread` 缺失双红同根**（thread_atomic 链接败 + future std 参考臂 glibc 合并前弱引用运行期自炸，abort 原文在案；用例零改动）；NEG-REQ `cvrep-default-true` 前提探测（负向 chrono A→C 闭环）；gcc i386 align-double 成员上下文布局有效值（#444 与其剥洋葱三续点，v33 修到 `expect_union_one/two` helper 本体）；**const 默认初始化同族十一点全清**（v22/v27/v30 逐点剥洋葱后，v31 以 `-fsyntax-only` 全量语法扫一次定边界——方法论判例）；**断线案**（`CXX14_STD_ATOMIC_LIBRARY` 能力探测早已触发且 cfg 自证，tests 消费侧从未接线——clang≤3.8×libstdc++5 的 `__atomic_is_lock_free` 引用由此裸奔，一行接线根修）。
- **不占版本位**：`7b0d8e31`（license_audit 硬编码 /tmp → 系统 temp）；`3fa2da33`（license_audit Windows 分隔符×嵌套伞头双坑根修 + v29 面溯源复算 A1=68/A2=0/A3=0/B=91 与 1.1.0 老账逐项一致）。维护工具不在验证面。

### 七机终验总盘（2026-12-31 关单口径）

c6 / c7 / mac / u26 / w11 **ALL GREEN**；w7 全案闭合（可验证面全绿 + 单变量取证 SKIP）；u16 **ALL GREEN（SKIP 立案 #359：clang3.8×i386 8 字节 `__atomic` lowering 崩于 libatomic 帧，纯 std 最小复现直证，非库红）**。七机合计矩阵 100+ 格、库用例 2 万+ 例次、负向 446×双载体多轮 FAIL 0、asan/ubsan 终面全绿。

## 1.1.12（2026-12-25）

> 状态：**已发布（2026-12-25）**。`include/cxx14/version.hpp` = `1.1.12` / `10112`；发布源码提交 `f3d11942`；20/20 模块报告归档 `docs/验证/1.1.12/`；三机（`centos6` / `win11` / `macos`）八配置全部通过、3760 项次全过（`docs/验证/1.1.12-three-machine.md`）；本机 ctest `523/523`、conformance 50/50、负向 `473/473`（g++/clang++）。

std ↔ cxx14 对照版本：新增 `tests/conformance/` 统一矩阵，同一 case 源文件分别用 C++14 std oracle 与 C++98 + cxx14 目标编译/运行，对拍 ACCEPT/REJECT、运行结果与诊断类别；case 内禁止 `#if` 两套实现。覆盖全部 20 个模块 **50 个 case**（both 48、target-only 2、reject 3）。

### 关键结果

- **`tests/conformance/`**：`conformance_shim.hpp`（唯一 `CONFORMANCE_STD` 切换点）、`runner/run_conformance.py`（两侧编译/运行/对拍/Markdown 报告；reject 诊断类别只记录、不硬失败；MSVC `/std:c++14` 特化）、`cases/<module>/*.cpp`、`CMakeLists.txt`（`CXX14_ENABLE_CONFORMANCE`，仅 `CXX14_STD14_ENABLED` 注册 `cxx14_conformance`，timeout 600）。
- **矩阵**：both 48、target-only 2（`variadic/typelist_size`、`umbrella-version/version`）、reject 3（`container/reject_emplace_args`、`utility/reject_pair_convert`、`smart_ptr/reject_unique_copy`）；覆盖 algorithm/atomic/bitset/chrono/concurrency/container/cstddef/cstdint/error/functional/iterator/memory/move/smart_ptr/tuple/type_traits/typeindex/umbrella-version/utility/variadic。
- **MSVC conformance**：runner 的 MSVC 分支加 `/nologo /utf-8`，避免中文代码页 936 下源文件 UTF-8 注释触发 C4819→C2220；win11 MSVC x64/x86 各 **510/510**（conformance 202.92 s / 205.87 s）。
- **迁移策略**：既有 `tests/cxx14/**` 159 个 C++14 对拍 TU 保留（覆盖更细）；`tests/unit` 292、`tests/regression` 41、`tests/integration` 17、`tests/negative` 473 条保留；conformance reject 只做独立对拍，不替代负向套件。见 `tests/conformance/MIGRATION.md`。
- **资格**：现代机（本机/win11/macos）全量；centos6 无 C++14 oracle，按设计不注册 conformance（记录 SKIP，不伪造 PASS）。MSVC 无 C++98 模式，两侧均 `/std:c++14`，cxx14 侧仍走 `CONFORMANCE_STD=0` 的库头/命名空间。
- **版本/测试**：`version.hpp` 1.1.12 / 10112、`umbrella_version_attrs_test.cpp` 断言同步；本机 CMake 重构（`CXX14_ENABLE_CONFORMANCE`）；库/正测/负向/CMake 其余无改动。
- **未执行/说明**：`九机验证报告.md` 保持 1.1.0 快照不更新（仅 1.2.0）；1.1.0–1.1.11 历史轮次未复跑（库/测试/CMake 除 conformance 注册外无改动）；1.1.11 登记的 R 类释放条目属 1.1.13+ 实现面，不写成 conformance case 伪装覆盖。

## 1.1.11（2026-12-24）

> 状态：**已发布（2026-12-24）**。`include/cxx14/version.hpp` = `1.1.11` / `10111`；发布源码提交 `5b1327ae`（三机验证所用源码；验证后仅回填文档/发布记录，不改源码/测试；合并提交与 annotated tag `1.1.11` 精确值见 `git rev-parse '1.1.11^{}'`）；20/20 模块报告归档 `docs/验证/1.1.11/`；三机（`centos6` / `win11` / `macos`）八配置 **8 配置、3754 项次全部通过**（`docs/验证/1.1.11-three-machine.md`）；本机 `cxx14-1111-final` **1096/1096 targets、ctest 522/522 通过（+1 skipped `api_inventory_guard`，44.22 s）**、负向 **473/473（g++）/473/473（clang++）**。

负向测试修订版本：把 `tests/negative/` 从“实现假设的固化”修订为“C++14 属性的反例证据”，全部 20 模块逐条按 N1/N2/N3 分类；本轮**不改库源码、正测、CMake**，只动负向测试、契约、报告与版本号。计划书 `docs/1.1.11计划书.md`、专章 `接口属性审查范围.md` §8、索引 `docs/验证/1.1.11/README.md`。

### 关键结果

- **负向计数**：527 → **473**（删 56 / 增 2，净 -54）；分类 **N1 340 / N2 133 / N3 0**，N3 清零。保留项全部补 C++14 条款/GCC 6.4 锚点/真实诊断或替代写法；删除项均为 N3（锁公开面收缩政策/实现细节/旧分类）。
- **20/20 模块完成**（container 55→53、smart_ptr 38→34、concurrency 34→27、type_traits 58→56、algorithm 21→16、iterator 17→14、functional 34→28、error 28→24、chrono 30→29、tuple 30→30、atomic 27→25、bitset 14→8、cstddef 10→9、cstdint 12→12、memory 25→24、move 24→23、typeindex 12→10、utility 26→24、variadic 14→10、umbrella-version 18→17）；共享 `tests/negative/cxx14/` 池 30→28。
- **跨模块**：`functional_hash.hpp` 补 C++98 被 `T&&` 阻断的编译门（`__hash_enabled`），恢复 C++98 单头自足；`whole-program` 负向与 `cxx14` 共享池由 umbrella-version 串行合并契约 `cxx14.md`（314→357 行，A/B 行不变）。
- **N3 释放/边界**：`atomic` 2 条公开面收缩负向删除（`CXX14_ATOMIC_FLAG_DATA_TYPE`、`atomic_pointer_ops`）；`error` 删 4 条（`uncaught_exception`/`unexpected`/`set_unexpected` 与 `cxx14::string` 公开面）；`umbrella-version` 删 `version_function_not_noexcept`（未 `noexcept` 为当前实现形状，释放为 1.1.12 P0 候选，正测仍锁 `!noexcept` 需 1.1.12 同步）；`cstddef`/`utility`/`typeindex` 等按报告清单。
- **验证**：本机 1096/1096 targets、ctest 522/522（+1 skipped，44.22 s）、负向 473/473×2；门禁 license 1266/0、test_includes、layer、platform、layout、`git diff --check` 全过。
- **未执行/说明**：`九机验证报告.md` 保持 1.1.0 快照不更新（仅 1.2.0）；1.1.0–1.1.10 历史轮次未复跑（库/正测/CMake 零改动）。

## 1.1.10（2026-12-24）

> 状态：已发布（2026-12-24）。`include/cxx14/version.hpp` = `1.1.10` / `10110`；发布源码提交 `cc508d85`（三机验证所用源码提交；验证后仅回填文档/发布记录，不改源码/测试；合并提交与 annotated tag `1.1.10` 精确值见 `git rev-parse '1.1.10^{}'`）；20/20 模块报告归档 `docs/验证/1.1.10/`；三机（`centos6` / `win11` / `macos`）八配置 **8/8 配置通过、3754 项次全过**（`docs/验证/1.1.10-three-machine.md`）；本机 `cxx14-1110-final` **1096/1096 targets、ctest 523/523（全部通过，55.39 s）**、负向 **527/527（g++）/527/527（clang++）**。

接口属性审查第十轮：**类型 / 成员 / 模板属性**，覆盖全部 20 个模块；工作树 `cxx14-111-base`、分支 `ver1110/integration`，基线 `b591ff97`（1.1.9 发布）。

### P0 修复与关键语义

- **共享前置与跨模块**：新增 `include/cxx14/detail/container/adaptor_ctor_pass.hpp`（空类 `__adaptor_ctor_pass` 默认实参载体；guard `CXX14_CONTAINER_ADAPTOR_CTOR_PASS_HPP`；库宏残留 1.1.9 512/513 → **513/514**，B-8 非 detail guard 60→61）；`cxx14::less` 透明 `<void>` 特化 9 个由 `detail/container/functional.hpp` 统一到 `cxx14` 顶层，`functional/function_objects.hpp` 不再重复定义，使 `<cxx14/container/map.hpp>` 单头可用（container / functional 协作 P0）；`version.hpp` 统一 bump 至 `1.1.10` / `10110`，硬编码断言同步（umbrella/regression 测试）。
- **container（4 项）**：`map`/`multimap::value_compare` 补 `first_argument_type`/`second_argument_type`/`result_type` 三别名（GCC 6.4 `bits/stl_map.h:143-155`）；`vector<int>::iterator` 恢复字面类型口径（`__normal_iterator` 成员保持字面/平凡）；9 个透明 `<void>` 特化单头可达（见共享前置）；适配器 allocator 扩展构造的 `{}` 空花括号旁路修复（`__adaptor_ctor_pass` 类类型默认实参，queue 3 / stack 3 / priority_queue 4 处）。
- **functional（3 项）**：`function<R(Args...)>`、`reference_wrapper<T>`、`mem_fn(pmf)` 补 GCC 6.4/C++14 成员 typedef；`function_objects.hpp` 移除重复的 `<void>` 透明特化（协作者 container）；`hash` 主模板/`__hash_enabled` 与 1.1.9 结论保持。
- **tuple（2 项）**：`detail::__tuple_ctor_pass` 空类默认构造公开导致 C++14 `{}` 被尾部默认实参吸收（`tuple<int>(1,{})` 等）→ 载体约束修复；`tuple` 主模板默认构造补 `_TC2` 式约束（`tuple<NoDef>`/`tuple<int&>` 假阳、`tuple<ExplDef> t={}` 非显式）。
- **concurrency（2 项）**：锁标签（`defer_lock_t`/`try_to_lock_t`/`adopt_lock_t`）默认构造平凡性对齐；`mutex`/`once_flag` 等 C++14 档拷贝封印改 `= delete`（`CXX14_DETAIL_CONCURRENCY_COPY_SEAL`）。
- **atomic（1 项）**：`atomic<T>` 等 17 型公开原子类型拷贝构造/赋值 C++14 档改三连 `= delete`（`CXX14_DETAIL_ATOMIC_COPY_SEAL`）；`is_trivially_copyable<atomic<T>>` 由 false→true（GCC 6.4 口径）；C++98 私有未定义保持。
- **error（1 项）**：补 `make_error_code(errc)` / `make_error_condition(errc)` 重载（GCC 6.4 `system_error:131/196/212/270`）；修 `error_condition = errc{}` 及相对比较硬错；`system_error.hpp` 723→750（+27）。
- **iterator（1 项）**：成员-only range 8 访问器对成员返回 `void` 的 `sizeof((_expr,0))` 探针硬错 → C++11+ 改尾置 `decltype` 返回类型（C++98 保留既有）；保持 1.1.7/1.1.8 结论。
- **move（1 项）**：`exchange` 由仅 `const T&` 入口改为 `template<typename T, typename U = T> T exchange(T&, U&&)` 泛型转发；`__tag_ctor_pass` 与 C++14 花括号修复保持。
- **smart_ptr（1 项）**：`default_delete` 主模板与数组特化默认构造 C++11+ 改 `= default`（GCC 6.4 `unique_ptr.h:75-78`），保持 trivial/POD/字面类型口径。
- **memory（1 项）**：`allocator_arg_t` 默认构造 C++11+ 显式 `= default`（`uses_allocator.hpp:169-178`），`is_trivially_default_constructible` 对齐 GCC 6.4。
- **type_traits（1 项）**：BUG-TT-018：GCC 5+ `-std=c++11/14` 档 0 元平凡构造内建误归保守近似 → 两处 `#if` 补 `|| CXX14_TT_CXX11`，3 夹具假阴性消除；`is_final` B-3 与 1.1.7 结论保持。
- **utility（1 项）**：BUG-UTILITY-009：`pair()` 默认构造 C++11+ 无约束 → GCC 6.4 式隐式/显式双约束，修正 `pair<...>` 默认构造与 `is_default_constructible` 口径。
- **其余模块（P0=0，8 模块）**：algorithm（`_Temporary_buffer`、`__lg` 模板回退、`__move_value`/proxy 路径、`min`/`max` constexpr 复核；新增 C++14 类型/成员/模板测试与 4 负向）、bitset（`_Base_bitset<0>::_M_getword` noexcept 漂移延续 1.1.5 P2-1；`_M_do_sanitize`/`_Sanitize_val` 等内部差异登记 B-19；公开类型/成员/模板属性全对齐；新增 C++14/unit 测试与 4 负向）、chrono、cstddef、cstdint、typeindex、umbrella-version、variadic 各自报告登记 P1/B/C；`chrono`、`cstddef`、`cstdint`、`umbrella-version` 等新增类型/成员/模板属性与 2-TU 测试。

### 测试与跨平台适配

- 新增/更新 `tests/cxx14/**` 20 模块测试与负向：C++ 测试集 **509 项**（292 unit + 17 integration + 41 regression + 159 C++14 标准模式；1.1.9 为 477，+32）；负向 **527 条**（`neg_*.cpp` 515 + utility 12 条非 neg 前缀名；`NEG-STD: c++14` 215、`NEG-STD: c++98` 1、无标记 311；1.1.9 为 459，+68）。
- 2-TU/3-TU 链接与 ODR 测试扩展（各模块 `<stem>_test.cpp` + `<stem>_test_*.cpp` 自动链接）；公共测试不依赖 `__is_aggregate` 内建（探针仅本机使用；非聚合由负向锁定）。
- 本轮开发期修复：`tests/cxx14/error/error_cxx14_link_odr_test.cpp` 移除 AppleClang/libc++ 不存在的 `std::system_error` 默认构造对拍（`cxx14::system_error` 侧行为断言保留）；`error/system_error.hpp` 与 `move/move.hpp` 的 `*_ctor_pass` 拷贝构造改 public（AppleClang C++98 `-Wbind-to-temporary-copy`）；`tests/cxx14/bitset/bitset_cxx14_type_member_template_test.cpp` 移除对 libstdc++ 扩展 `std::bitset::_Find_first/_Find_next` 的宿主对拍（AppleClang/libc++ 无该成员；`cxx14::bitset` 扩展语义由 unit `FindFirst/FindNext` 与 cxx14 成员断言锁定）；`functional_hash` 的 MSVC C4624 窗口保持；负向 `neg_cxx14_shared_ptr_unique_ptr_brace.cpp` 等沿用。
- 最终三机可移植性修复（`ebea6440` + `cffcc80c` + `cc508d85`，在 `c501ae61` 之后；仅测试，库语义不变）：① macOS AppleClang/libc++、win11 MinGW 与 MSVC 暴露的宿主对拍假设——`bitset`/`concurrency`/`functional`/`memory`/`typeindex`/`utility` 6 个 C++14 测试去除宿主 `std::` 实现细节 oracle（`std::mutex`/`timed_mutex` 平凡性、`reference_wrapper` 成员 typedef、`std::_Placeholder`、`std::allocator` traits、`hash<type_index>::operator()` 签名、`std::pair` nothrow 默认构造、`std::bitset::reference` 平凡性），改为固定 GCC 6.4 期望/标准语义（`cc508d85`：`memory_cxx14_type_attrs_test` T2 运行时 `EXPECT_EQ` 也从宿主 `std::allocator` 对拍改为固定 GCC 6.4 断言，Apple libc++ 的 `std::allocator<int>` 为 trivial/literal 而 cxx14 按 GCC 6.4 为 false）；② centos6 GCC 4.4.7/Clang 3.4.2 的 C++98 unit 精确 trait 断言（`algorithm`/`bitset`/`umbrella-version`/`utility`）因老编译器仅有 `__is_pod`/`__has_trivial_constructor` 近似而假阴性，改为旧编译器可观察行为断言，精确矩阵保留在 C++14 测试（`_Base_bitset<0/1/2>` standard_layout 补入 C++14 测试）；③ `variadic` unit `unit_target8` 形参改为与 `tl8` 逐元一致，避免 MSVC `/W4` 在 `construct::in_place` 内对 `const float&`/`const double&`→`int` 报 C4244/C2220；④ `cc508d85`：`bitset_cxx14_type_member_template_test` 的 `to_ulong` 对拍限定 `N <= sizeof(unsigned long)*8`（LLP64 win11 的 `unsigned long` 为 32 位，N=33+ 高位放不下时按标准抛 overflow_error；完整 64 位值仍由 `to_ullong` 对拍）；⑤ final8（`cc508d85`）：MSVC x64/x86 运行期 4 处平台假设修正——`container` 的 `sizeof(list) < sizeof(std::list)` 放宽为 `<=`（MSVC `std::list` 16B 与本库同尺寸）、`utility` 的 `pair<int,int>` trivially_copyable 运行期断言改为固定 GCC 6.4 `false`、`atomic` 的 8B `aligned_storage` 与 `cstddef` 的 16B `max_align_t` 栈对象改静态存储（MSVC x86 栈帧仅 4B 对齐）；x64/x86 复测各 **509/509**。
- 契约：20 模块契约同步（§0 计数、A/B/C/D 行、负向清单、B-16/B-17/B-18/B-19 等）；`docs/test-contract/cxx14.md` 251→**314 行**（A14/B3/C6/D3=26 行；**173 标记/41 文件**）；API 快照重生成（rows=**4644**；`target/version.md` = `1.1.10`）。
- 本轮 8 个 worker 分工与贡献：**w118b-1**（container、cstddef、cstdint）、**w118b-2**（smart_ptr、tuple、memory）、**w118b-3**（concurrency、typeindex）、**w118b-4**（type_traits、chrono、utility）、**w118b-5**（algorithm、bitset、umbrella-version，版本 bump 与发布文档收口）、**w118b-6**（iterator、atomic）、**w118b-7**（functional、variadic，T1 文档专章/计划/README）、**w118b-8**（error、move）；lead 负责跨模块 P0（container/functional 的 `<void>` 特化、adaptor/tuple/error 载体等）、发布与三机收口。各模块 P0/P1/P2 与 B/C/D 边界以 `docs/验证/1.1.10/<module>.md` 为准。

### 验证

| 范围 | 结果 |
|---|---|
| 本机 Ubuntu 26.04（GCC 15.2 / Clang 22.1，严格档） | 1096/1096 targets；ctest **523/523**（全部通过，55.39 s）；负向 g++ **527/527** / clang++ **527/527** |
| `centos6`（GCC 4.4.7 / Clang 3.4.2） | 各 **350/350**（旧编译器裁 159 个 C++14 TU） |
| `win11`（MSYS2 GCC/Clang、MSVC x64/x86） | 各 **509/509** |
| `macos`（AppleClang、Homebrew GCC 14） | 各 **509/509** |
| 三机合计 | **8/8 配置、3754 项次全部通过、0 failed、0 skipped** |

- 未执行：九机（64 位/五机 32 位）完整矩阵、Sanitizer 与三机覆盖率（按路线图留给 1.2.0）；`coverage` 独立配置本轮未跑（1.1.10 不新增覆盖基线，见交接文档）；`九机验证报告.md` 保持 1.1.0 快照。
- 文档：`README.md`、`CHANGELOG.md`、`docs/接口属性版本路线图.md`、`docs/1.1.10计划书.md`、`交接文档.md`、`docs/验证/README.md`、`docs/验证/1.1.10-three-machine.md`、`docs/验证/1.1.10/README.md`（T1）、API 快照同步；`1.1.11`（负向测试修订）进行中（`docs/1.1.11计划书.md`），`1.1.12`（std ↔ cxx14 对照）计划。

## 1.1.9（2026-12-23）

> 状态：已发布（2026-12-23）。`include/cxx14/version.hpp` = `1.1.9` / `10109`；发布源码提交为 `cc587924`（在主体 `6cee3cf4` 之上的最终测试可移植性修复链 `7636517d` → `14b6a36c` → `85849fd7` → `cc587924`；合并提交由 annotated tag `1.1.9` 指向，精确值见 `git rev-parse '1.1.9^{}'`）；20/20 模块报告归档 `docs/验证/1.1.9/`；三机（`centos6` / `win11` / `macos`）八配置 **3544 项次全部通过**（`docs/验证/1.1.9-three-machine.md`）；本机 `build-1.1.9-final` **1026/1026 targets、ctest 491/491（全部通过，50.86 s）**、负向 **459/459**（g++/clang++ 各 459）。

接口属性审查第九轮：**声明与链接 / ODR**，覆盖全部 20 个模块；工作树 `cxx14-111-base`、分支 `ver119/integration`，基线 `1df01f22`（1.1.8 发布）。

### P0 修复与关键语义

- **共享前置 T0/T1**：`cxx14::placeholders::_1.._29` 由内部链接常量对象改为 `extern const` 声明 + `src/libs.cpp` 29 个唯一强定义（标准 [func.bind.place] / GCC 6.4 `functional:687-696`），2-TU 地址一致测试锁定；`cxx14::less` 主模板统一到 `detail/container/functional.hpp` 的 `cxx14` 顶层，`functional/function_objects.hpp` 仅保留 `less<void>` 特化，map/multimap/set/multiset/priority_queue 默认比较器改 `cxx14::less`（GCC 6.4 `bits/stl_function.h:381-405` 口径）；`tests/cxx14/` 由 116 TU 增至 **136 TU**；负向 408 增至 **459 条**（304 C++98 + 155 C++14）；`src/libs.cpp` 经 `functional/functional.hpp` 聚合头包含（布局 L6）。
- **functional（5 项）**：`hash<T>` 禁用主模板泄漏 `result_type`/`argument_type`；`hash<const int>` 等 cv 限定整型误入启用面；禁用 `hash<T>` 声明面偏离 GCC 6.4 `__hash_enum<T,false>`（可默认构造/拷贝/析构）；单独包含 `<cxx14/functional/result_of.hpp>` 不暴露 `cxx14::result_of`；缺 GCC 6.4 `functional:483/486` 的 deleted 右值重载（C++11+ `cref(42)` 绑定临时量）；C++98 下 `functional_hash` 的 `T&&` 由 `#if CXX14_TT_CXX11` 保护。
- **smart_ptr（3 项）**：`hash<unique_ptr<T,D>>` 补 `__hash_base` 继承（`argument_type`/`result_type`）；`shared_ptr::owner_before` 删除自带转发器、恢复继承 `__shared_ptr` 两重载（GCC 6.4 `shared_ptr_base.h:1447/1452`）；`unique_ptr`→`shared_ptr`/`__shared_ptr` 接管构造按 `_Convertible<typename unique_ptr<_Tp1,_Del>::pointer>` 约束（LWG 2399；修前 `is_constructible` 误报 true 且错误类型为硬错）。
- **memory（2 项）**：C++14 档 `allocator<T>`/`new_allocator<T>` 补变参 `construct` + 模板 `destroy`；`allocator_traits::construct` C++14 档恢复值类别转发（move-only 右值与自定义变参分配器钩子不再被 `const&` 错位）；C++98 档原逻辑保留。
- **utility（3 项）**：`piecewise_construct_t` 默认构造 C++11+ 改 `explicit ... = default`（平凡性对齐 GCC 6.4 `stl_pair.h:76`）；`pair` 拷贝构造 C++11+ 改 `constexpr pair(const pair&) = default`；`pair` 拷贝赋值不可赋值回退形参改 `const detail::__pair_unusable&`，使 `pair<const K,V>` 同型赋值被隐式删除的拷贝赋值拒绝、`is_assignable` 与 std 一致。
- **concurrency（2 项）**：`future_errc`/`launch`/`future_status`/`cv_status` 四个枚举模拟载体默认实参使 `future_errc()`/`launch()` 值初始化为 1（GCC 6.4 `enum class` 为 0）→ 修正零值默认构造；`detail::concurrency::execute_native_thread_routine` 由 `static` 改 `inline`（被 `inline` 的 `thread::_M_start_thread` 取地址，修复 [basic.def.odr]/6 违规）。
- **container（1 项 + 跨模块）**：适配器 allocator 扩展构造的 SFINAE 旁路参数 `::type * = 0` 会吸收多余 `0`/`nullptr`/指针实参（`queue(alloc, 0)`、`stack(alloc, 0)`、`priority_queue(cmp, seq, alloc, 0)` 等 10 形态误接受）→ 新增空类 `detail::container::__adaptor_ctor_pass` 默认实参（queue 3 / stack 3 / priority_queue 4 处）；`priority_queue` 补 `__pq_swap_compare_adl/__pq_swap_compare` 分派并接入 `swap`；`cxx14::less` 统一为跨模块协作项（见 T0/T1）。
- **error（1 项）**：`error_code`/`error_condition` 的枚举模板构造用 `enable_if<...>::type * = 0` 默认实参表达约束，C++14 下吸收多参/花括号实参（`error_condition(errc::x, 0)`、`error_condition(errc::x, {})`、`error_code(user_errc::x, 0)` 静默通过）→ 改私有无数据成员空类 `detail::error::__error_ctor_pass` 类类型默认实参（`system_error.hpp:302-335`）。
- **move（1 项）**：`tag` 转换构造（派生到基类）的 SFINAE 约束在 C++14 下吸收多余实参（`tag<Base> t(tag<Derived>(d), 0/{} /nullptr)` 静默通过）→ 改空类 `move_detail::__tag_ctor_pass` 类类型默认实参（`move.hpp:119-125`、`:480-487`）。
- **iterator（1 项）**：`reverse_iterator`/`ostream_iterator` 用户提供拷贝构造 + 隐式拷贝赋值在 GCC>=9/Clang 触发 `-Wdeprecated-copy`（消费方 `-Werror` 失败）→ C++11+ 显式默认化同型拷贝赋值（`iterator.hpp:657-660`、`:1605-1608`），保持平凡/noexcept/逐成员语义。
- **atomic（1 项）**：`using namespace detail::atomic_builtin_shim;` 位于 `namespace cxx14` 顶层且仅受 `!CXX14_HAS_ATOMIC_BUILTINS` 门控，回退配置下把 17 个内部 shim 名泄漏为 `cxx14::NAME` → using-directive 移入 `namespace detail` 内（`atomic.hpp:1047`），负向 #21 锁定。
- **umbrella-version（1 项）**：`select/exception_ops.hpp` 声明 11 个非 `inline` `exception_ptr_abi_*`，而 `inline` 定义只在 `abi/eh.hpp` 选入后端后可见 → 跨 TU inline 声明不一致 IFNDR、纯平台 TU odr-use 报 `undefined reference`；按 B 方案分发/特化归位 `abi/eh.hpp`，`exception_ops.hpp` 仅保留 `template<platform_id P> struct exception_ptr_ops;` 前置声明；Win32 `gthread.hpp`/`wait_address.hpp` 6 处 `static inline`→`inline`（未实机，B-15）。
- **其余模块**：algorithm / bitset / chrono / cstddef / cstdint / tuple / type_traits / typeindex / variadic 审查完成，P0=0 或按报告登记 B/C 边界；`type_traits` BUG-TT-017 补 4 条 detail 探针 `value` 类外定义（2-TU odr-use 修复前 LINKFAIL，登记 B39）；`variadic` 修 `tuple_size<null_type>::value` const& odr-use 测试（`+value`）。

### 测试与跨平台适配

- 新增/更新 `tests/cxx14/**` 20 个模块测试与负向用例（C++14 **136 TU**、负向 **459 条**；新增 2-TU 链接/ODR 测试覆盖全部模块）；1.1.6/1.1.7/1.1.8 的 constexpr/auto、override/final、属性/对齐/TLS 回归保持全绿。
- 测试可移植性：C++98 档 `functional_hash` 的 `T&&` 保护（w118b-7）；`src/libs.cpp` 改经 `functional/functional.hpp` 聚合头包含以满足 L6（lead）；`utility`/`move`/`error`/`container` 等负向/2-TU 用例按 C++14 `NEG-STD` 分档；本机全量构建 1026 targets、ctest 491、负向 459/459。
- 1.1.9 模块报告逐模块记录 P0/P1/P2、B/C 边界、2-TU 与负向证据；`docs/test-contract/*.md` 同步（`cxx14.md` 251 行、147 标记/37 文件；`utility.md` A/B 39 行、标记 187/20 文件；`memory.md` 47 行；`container` 45/136 行等）。
- API 快照重生成：`docs/API分析/api-surface/` 更新至 1.1.9（rows=4636；`target/version.md` = `1.1.9`）；`api_inventory_guard` 与 `api_guard` 本机均通过（`docs/API分析/api-inventory-report.md` 同步刷新）。
- 发布前复核修复（`7636517d`，在主体 `6cee3cf4` 之后）：F1 `tuple::piecewise_construct_t` C++11+ 默认构造改 `= default`（先包含 tuple 时平凡性与 `utility`/std 一致）；F2 `container` 契约/报告如实登记 `{}` 9/10 形态的既有边界（不改库）；F3 `__sp_unique_ptr_tag` 默认构造私有、拷贝构造公开并友元 `shared_ptr`/`__shared_ptr`，拒绝 `shared_ptr<T> sp(move(u), {})`；`functional_hash` 用 `__hash_enabled` 规避 GCC 4.4.7 `-Wparentheses`；`error` C++14 测试移除 AppleClang/libc++ 不存在的 `std::system_error` 默认构造对拍；`adapters_ctor_constraints_test` 正测改实际构造（GCC 4.4.7 `is_constructible` 对 explicit 构造的既有假阴性），负测不变；新增 `neg_cxx14_shared_ptr_unique_ptr_brace.cpp`（负向 459 条）。
- 最终三机可移植性修复（`14b6a36c` → `85849fd7` → `cc587924`，在 `7636517d` 之后）：`functional_hash` 的 `hash` 主模板加 MSVC C4624 诊断窗口（R18 库头既有窗口先例）；10 个 cxx14 linkage 测试的 `__in`/`__out` 改名避开 Windows SAL 宏；`bitset` `to_string` 重载取址改共享 inline 包装函数指针（MSVC C2440）；`algorithm` 4 处指针差窄化 `static_cast<int>`（MSVC C4244）；`iterator`/`smart_ptr` 2-TU 用例 `operator==`/`operator<` 取址去掉显式模板实参（MSVC 实例化 `queue<...>` 硬错）；`error` 测试 message 文本固定 GCC 6.4/`strerror` 口径（MSVC 宿主表小写）；`typeindex`/`error`/`umbrella` 老编译器测试可移植性（枚举值、`hash` 值初始化、删除不可达 `return -2`）；`error_linkage_odr_test`/`error_cxx14_link_odr_test` 将 `rethrow_exception` 后的 `FAIL()` 改为标志 + `catch (...)`（MSVC x86 `/O2` C4702，noreturn 后不可达代码）；`functional_cxx14_decl_link_test` 的 `size_t(1)<<40` 改为 `size_t(1LL<<40)`（MSVC x86 C4293，32 位移位越界）；`src/libs.cpp` 聚合头包含（L6 布局）。库语义不变，测试/契约/报告同步。

### 验证

| 范围 | 结果 |
|---|---|
| 本机 Ubuntu 26.04（GCC 15.2 / Clang 22.1，严格档） | 1026/1026 targets；ctest **491/491**（全部通过，50.86 s）；负向 g++/clang++ 各 **459/459** |
| `centos6`（GCC 4.4.7 / Clang 3.4.2） | 各 **341/341**（旧编译器裁 136 个 C++14 TU） |
| `win11`（MSYS2 GCC/Clang、MSVC x64/x86） | 各 **477/477** |
| `macos`（AppleClang、Homebrew GCC 14） | 各 **477/477** |
| 三机合计 | **8/8 配置、3544 项次全部通过、0 failed、0 skipped** |

- 未执行：coverage 独立配置、GCC 6.4 实机、`九机验证报告.md` 更新（保留 1.1.0 快照，按计划仅 1.2.0 更新）；MSVC/Apple/老编译器之外的宿主未实机。
- 文档：`README.md`、本 CHANGELOG、`docs/接口属性版本路线图.md`、`接口属性审查范围.md`、`docs/1.1.9计划书.md`、`交接文档.md`、`docs/验证/1.1.9/README.md`、`docs/验证/1.1.9-three-machine.md` 按 1.1.9 发布口径更新。

## 1.1.8（2026-12-22）

> 状态：已发布（2026-12-22）。`include/cxx14/version.hpp` = `1.1.8` / `10108`；发布源码提交为 `93819743`（主体）+ `75254aa6` / `bd83d30c` / `a265ed8b` / `93538236` / `e9eb578b` / `343d08f6` / `91d2f524` / `ecd39469` / `7efd3b55`（修复；最终代码/测试提交 `7efd3b55`；合并提交由 annotated tag `1.1.8` 指向，精确值见 `git rev-parse '1.1.8^{}'`）；20/20 模块报告归档 `docs/验证/1.1.8/`；三机（`centos6` / `win11` / `macos`）八配置 **3344 项次全部通过**（`docs/验证/1.1.8-three-machine.md`）；本机 `build-1.1.8-lead` **935/935 targets、ctest 460/460（1 skipped `api_inventory_guard`）**。

接口属性审查第八轮：**标准属性 / 对齐 / TLS**，覆盖全部 20 个模块；工作树 `cxx14-111-base`、分支 `ver118/integration`，基线 `069fe61a`（1.1.7 发布）。

### P0 修复与关键语义

- **共享前置 T0/T1**：`detail/platform/compiler/attributes.hpp` 在 C++14 标准模式优先展开标准拼写（`CXX14_ALIGNAS`→`alignas`、`CXX14_ALIGNOF*`→`alignof`、`CXX14_NORETURN`→`[[noreturn]]`），C++98/C++11 保留平台扩展；`tests/cxx14/` 由 96 TU 增至 **116 TU**；负向 357 增至 **408 条**（304 C++98 + 104 C++14）；`CXX14_DETAIL_CONSTEXPR` 等 1.1.6 口径不回退。
- **functional（2 项）**：`function::operator()` 空调用异常路径在 `-fno-exceptions` 下编译硬错 → 新增 `cxx14::__throw_bad_function_call()`（`CXX14_NORETURN`；异常档 throw、无异常档 abort），9 档 `operator()` 改调；over-aligned 可调用体/`bind` 结果堆存储未按 `alignof` 对齐 → 复用 `__aligned_alloc/__aligned_free` 分派并配对释放。
- **concurrency（2 项）**：`__throw_future_error` 补 `CXX14_NORETURN`；`_Result<_Res>` 结果存储由手写 union 改 `aligned_buffer<_Res>`（修复 i386 仅 4 字节对齐），`packaged_task::reset()` 经 `_Task_state_reset` 保留原分配器（GCC 6.4 `future:1437-1460` 口径）；`condition_variable` 异常锚点/契约同步。
- **smart_ptr（2 项）**：`__throw_bad_weak_ptr` 补 `CXX14_NORETURN` 并加 `-fno-exceptions` 降级；`_M_init_ptr`/`_M_init_deleter` 的 try/catch 按 `CXX14_COMPILER_HAS_EXCEPTIONS` 守卫。
- **algorithm（1 项）**：`__get_temporary_buffer`/`__return_temporary_buffer` 对 over-aligned 元素改走对齐分配/释放，基础对齐仍走 `::operator new/delete`，分配失败折半与 OOM 回退语义不变。
- **type_traits（1 项）**：`aligned_union<...>::alignment_value` 缺类外定义，`-O0` odr-use 链接失败 → 按 GCC 6.4 补类外定义（+10 行）。
- **其余模块**：container / iterator / memory / tuple / error / chrono / atomic / bitset / cstddef / cstdint / move / typeindex / utility / variadic / umbrella-version 审查完成，P0=0 或按报告登记 B/C 边界；报告逐模块列明。

### 测试与跨平台适配

- 新增/更新 `tests/cxx14/**` 20 个模块测试与负向用例（C++14 116 TU、负向 408 条，详见各模块报告）；1.1.6/1.1.7 的 `constexpr`/`auto`/返回类型与 `override`/`final` 回归保持全绿。
- Apple 平台测试适配（仅测试，无库 P0）：`iterator_cxx14_align_tls_test.cpp` 的 TLS 基址绝对对齐断言改为平台边界内验证（库侧 `__cxx14_thread_local` 对齐载体不变；Apple 实测 16 字节，`bd83d30c`）；`cstdint` fast 族对齐断言按宿主同型（Apple `int_fast16_t=short`，不弱于 `int_least16_t` 口径，`75254aa6`）；`tuple_cxx14_attr_align_tls_test.cpp` 的线程 TLS 地址断言加 `<atomic>` 就绪屏障（Homebrew GCC 14 复用线程槽位导致误报，`a265ed8b`）；契约/报告同步。
- 跨平台测试收口（后续提交，均测试/文档，非库 P0）：`93538236` 把 1.1.8 新增测试的 69 处 `struct alignas(N)` 改为成员级 `alignas`（规避 MSVC `C4324`）、3 处扩展 `std::aligned_storage` 改等价 `alignas` 缓冲；`e9eb578b` 修 MSVC `C2718`/`C2719` 并把 `vector::resize(size_type, const value_type&)` 对齐 GCC 6.4 C++14 口径；`343d08f6` 处理 MSVC 宿主实现差异（bitset 不再对拍 MSVC 布局、cstddef/cstdint TLS 计数改相对断言、tuple 不再对拍 MSVC EBO 尺寸）；`91d2f524` 将 algorithm TLS 隔离用例改用普通对齐 `TlsItem`（Apple TLS 基址 48 mod 64）；`ecd39469` 将 `atomic_flag` 尺寸按 GCC 6.4 基线 1/1 断言（MSVC 宿主 `std::atomic_flag` 为 4/4）；`7efd3b55` 修正 MSVC x86 栈对齐假设（cstddef 对齐用例改静态存储）与 Homebrew GCC 14 bitset TLS 槽位复用（加 `<atomic>` 就绪屏障）。
- MSVC：沿用 1.1.7 的跨运行库/异常边界修复（`<chrono>` 显式包含、`future_errc` 数值锁 GCC 6.4、C4238/C4702 测试适配等）；三机八配置含 MSVC x64/x86。
- API 快照重生成：`docs/API分析/api-surface/` 覆盖 1.1.8 头文件/宏/属性变化；门禁 `api_inventory_guard` 按需跳过（缺 clang-query 资产）。

### 验证

| 范围 | 结果 |
|---|---|
| 本机 Ubuntu 26.04（GCC 15.2 / Clang 22.1，严格档） | 935/935 targets；ctest **460/460**（1 skipped `api_inventory_guard`，37.70 s）；负向 g++/clang++ 各 **408/408** |
| `centos6`（GCC 4.4.7 / Clang 3.4.2） | 各 **331/331**（旧编译器裁 116 个 C++14 项；`ecd39469` 源码干净构建，`d5d3287a...` 归档；C++14 测试未注册，与最终源码仅差 `7efd3b55` 两处 C++14 测试） |
| `win11`（MSYS2 GCC/Clang、MSVC x64/x86） | 各 **447/447**（`7efd3b55` 测试源码增量重建，最终日志 `build-118-*-final-ctest.log`） |
| `macos`（AppleClang、Homebrew GCC 14） | 各 **447/447**（`7efd3b55` 测试源码增量重建；Apple 4.53 s / GCC14 6.25 s） |
| 三机合计 | **8/8 配置、3344 项次全部通过、0 failed、0 skipped** |

- 未执行：coverage 独立配置（预期 448）、GCC 6.4 实机、`九机验证报告.md` 更新（保留 1.1.0 快照，按计划仅 1.2.0 更新）。
- 文档：`README.md`、本 CHANGELOG、`docs/接口属性版本路线图.md`、`接口属性审查范围.md`、`docs/1.1.8计划书.md`、`交接文档.md`、`docs/验证/1.1.8/README.md`、`docs/验证/1.1.8-three-machine.md` 按 1.1.8 发布口径更新。

## 1.1.7（2026-12-22）

> 状态：已发布（2026-12-22）。`include/cxx14/version.hpp` = `1.1.7` / `10107`；发布源码提交为 `ver117/integration` 的发布提交（合并提交由 annotated tag `1.1.7` 指向，精确值见 `git rev-parse '1.1.7^{}'`）；20/20 模块报告归档 `docs/验证/1.1.7/`；三机（`centos6` / `win11` / `macos`）八配置 **3224 项次全部通过**（`docs/验证/1.1.7-three-machine.md`）；本机 `build-1.1.7-lead` **895/895 targets、ctest 440/440（1 skipped `api_inventory_guard`）**。

接口属性审查第七轮：**`virtual` / `override` / `final`**，覆盖全部 20 个模块，工作树 `cxx14-111-base`、分支 `ver117/integration`，基线 `e282d19b`。

### P0 修复与关键语义

- **共享前置 T0/T1**：新增 `include/cxx14/detail/platform/compiler/override_spec.hpp`（`CXX14_DETAIL_OVERRIDE` / `_FINAL` / `_IS_FINAL`；C++14 展开 `override`/`final` 并支持 `__is_final` 探测，C++98/C++11 展开为空；`platform.hpp` 聚合）；负向测试运行器支持 `NEG-STD: c++14` 与 C++98 分开统计；`tests/cxx14/` 由 76 TU 增至 **96 TU（96 个 ctest 项）**；负向 357 条（304 C++98 + 53 C++14）。
- **concurrency**：41 处 C++14 `override` 补齐；11 处内部多态类补 `final`；`-Wsuggest-override` 110 → 0；C++98/C++11 兼容保持；B#31（`mutex`/`once_flag` 静态初始化 constexpr）沿用 1.1.6 收口口径。
- **container**：`unordered_map`/`unordered_set` 哈希节点 `final` EBO 修复；`container_sequences` 负向/正测试同步；跨平台 final 测试的 std 对拍侧改用 std 容器（libc++ `priority_queue`/`iterator_traits` 兼容）。
- **error**：`throw_with_nested` 对 `final` 类型（含 `error_category`）的异常类型处理；新增/更新负向与 C++14 测试。
- **smart_ptr**：`allocate_shared` 对 `final` allocator 的支持修复；`shared_ptr`/`unique_ptr` 相关 override/final 测试；契约 U4/U7/U8 陈旧 TEST 名与锚点修正。
- **tuple**：空元素 EBO 的 `final` 边界修复（`__empty_not_final` 场景）；`make_tuple`/`ignore` 等 1.1.6 constexpr 语义不回退。
- **functional**：P0=0；`bad_function_call::what()` 补 `CXX14_DETAIL_OVERRIDE`（A 级属性对齐，非 P0）；1.1.6 `constexpr` 语义保持。
- **其余模块**：algorithm / atomic / bitset / chrono / cstddef / cstdint / iterator / memory / move / type_traits / typeindex / umbrella-version / utility / variadic 审查完成，P0=0 或按报告登记 B 边界；报告逐模块列明。

### 测试与跨平台适配

- 新增/更新 `tests/cxx14/**` 20 个模块测试与负向用例（详见各模块报告）；1.1.6 的 `constexpr`/`auto`/返回类型回归保持全绿。
- MSVC 跨平台适配：`concurrency_cxx14_override_final_test.cpp` 的 `typeid(cxx14::future_error(...))` 改为先构造命名对象（消除 MSVC C4238；仅测试，语义不变）；`error_cxx14_override_final_test.cpp` 删除 5 个 try/catch 全覆盖探针末尾不可达 `return`（含 `throw_derived_payload_probe`；消除 MSVC C4702/C2220；724→719 行，语义/断言/TEST 数不变）；`container_cxx14_final_test.cpp` 的 std 对拍适配器改用 std 容器（libc++ 兼容）；`cstddef_constexpr_auto_cxx14_test.cpp` 的绝对地址对齐断言改为相对 base 偏移（MSVC x86 栈帧仅 4 字节对齐；仅测试，语义/断言强度不变）。
- 文档回刷：A1–A8（container 契约 129 行、iterator 负向 `NEG-STD: c++14` 独立行、umbrella/tuple 报告现状、cxx14 契约 96 TU/403 TEST、atomic §0 行数、type_traits `override_spec.hpp:38-42`、cstdint/utility/typeindex/iterator 计数）全部修正；`tests/cxx14/` 口径统一为「96 TU（96 个 ctest 项）」。
- API 快照重生成：`docs/API分析/api-surface/` 更新（1.1.6 → 1.1.7，新增 `CXX14_DETAIL_OVERRIDE`/`_FINAL`/`_IS_FINAL` 等）；`api_surface_guard` 通过。

### 验证

| 范围 | 结果 |
|---|---|
| 本机 Ubuntu 26.04（GCC 15.2 / Clang 22.1，严格档） | 895/895 targets；ctest **440/440**（1 skipped `api_inventory_guard`）；负向 g++/clang++ 各 **357/357** |
| `centos6`（GCC 4.4.7 / Clang 3.4.2） | 各 **331/331**（旧编译器裁 96 个 C++14 项） |
| `win11`（MSYS2 GCC/Clang、MSVC x64/x86） | 各 **427/427** |
| `macos`（AppleClang、Homebrew GCC 14） | 各 **427/427** |
| 三机合计 | **8/8 配置、3224 项次全部通过、0 failed、0 skipped** |

- 未执行：coverage 独立配置（预期 441）、GCC 6.4 实机、`九机验证报告.md` 更新（保留 1.1.0 快照，按计划仅 1.2.0 更新）。
- 文档：`README.md`、本 CHANGELOG、`docs/接口属性版本路线图.md`、`接口属性审查范围.md`、`docs/1.1.7计划书.md`、`交接文档.md`、`docs/验证/1.1.7/README.md`、`docs/验证/1.1.7-three-machine.md` 按 1.1.7 发布口径更新。

## 1.1.6（2026-12-21）

> 状态：已发布（2026-12-21）。发布源码提交 `5c568d4c`（在 `61cfd8c6` 之上修复 MSVC x86 atomic 8 字节 load 的只读对象访问违例）；`include/cxx14/version.hpp` = `1.1.6` / `10106`；tag `1.1.6`（annotated）指向 `main` 发布合并提交。三机八配置 **3072 项次全部通过**（`centos6` 二配置各 327，现代六配置各 403）；本机全量 `build-1.1.6-lead` **847/847 targets、ctest 416/416（1 skipped `api_inventory_guard`）**。

接口属性审查第六轮：**`constexpr` / `auto` / 返回类型**，覆盖全部 20 个模块；集成于 `ver116/integration`。20 模块报告已齐（`docs/验证/1.1.6/`，索引 `docs/验证/1.1.6/README.md`）；计划与审查范围见 `docs/1.1.6计划书.md`、`接口属性审查范围.md`。

### P0 修复

- 跨模块 `constexpr` 基建：新增 `include/cxx14/detail/platform/compiler/constexpr_spec.hpp`（`CXX14_DETAIL_CONSTEXPR`：C++14 及以上标准模式与 MSVC `/std:c++14` 展开为 `constexpr`，C++98/C++11 为空，由 `CXX14_TT_CXX14` 驱动）；各模块 P0 均按该宏落地，C++98/C++11 档边界登记为 B 类。
- `algorithm`：极值 6 族（`min`/`max`/`min_element`/`max_element`/`minmax_element`/`minmax`，含 `[,comp]` 两形态）的 C++14 `constexpr` 被静默清空，已恢复（`algorithm.hpp` 10 处）；`min`/`max` 四载位于 container 写域，由 worker-7 同步修复（X-1）。
- `atomic`：公开 atomic 特化的 `constexpr` 值构造整体缺失（A-ATOMIC-1.1.6-001），已修复并测试锁定；P1-B 新增 B-1（C++11 档宏为空）。
- `bitset`：GCC 6.4 的 C++14 `constexpr` 站点 32 处被整体剥除（A-BITSET-1.1.6-001），已修复并由编译期/运行期测试锁定；B #56。
- `chrono`：宏窗口 `#define constexpr` 在全部语言模式静默清空 `constexpr`，C++14 公开 API 无法常量求值（`chrono.hpp`/`ratio.hpp` 同源，2 头）→ 自指宏 + `CXX14_DETAIL_CONSTEXPR` 恢复；B3 登记 C++11 档边界。
- `concurrency`：恢复 28 处 C++14 `constexpr`（锁标签 6、`cv_status` 2、`future_errc` 2、`launch` 16、`future_status` 2）并给 `launch::_enum` 增 `_all_bits = -1`；**`mutex()`/`once_flag()` 的 C++14 `constexpr`（平台依赖，B #31）已由 `task-130`（worker-4）在 1.1.6 内收口**：三 OS `gthread.hpp` 静态初始化宏 + `concurrency_backend` `mutex_init_value`/`cond_init_value` + `mutex.hpp` `#if CXX14_TT_CXX14` 分支 + 平凡析构；POSIX 与 SINGLE 后端已实测，Win32 路径经 win11 MSVC x64/x86 真机 ctest 验证（5/5）；保留 2 项边界（锁标签 `noexcept`、C++11 档），详见 `docs/验证/1.1.6/concurrency.md`。
- `container`：`array` 的 C++14 `constexpr` 面整体缺失（A-CONTAINER-1.1.6-001）、`get` 三个重载缺 `noexcept`（1.1.5 补遗，A-CONTAINER-1.1.6-002）、`cxx14::min`/`max` 四载缺 `constexpr`（A-CONTAINER-1.1.6-003），均已修复并测试锁定。
- `error`：`error_category()` 默认构造缺 `constexpr`（`system_error.hpp:258`）已恢复；`auto`/`decltype(auto)`/尾置返回/返回类型 0 偏离。
- `functional`：28 个标准函数对象 `operator()` 的 `constexpr` 被静默去掉（9 透明 + 19 非透明；`function_objects.hpp` 10 处 + 跨写域 `detail/container/functional.hpp` 20 处，均已修复并通过常量求值探针）。
- `iterator`：8 处公开接口缺 `constexpr`（数组 `begin/end/cbegin/cend`、泛型 `cbegin/cend`、`istream_iterator()`、`istreambuf_iterator()`），另 `istream_iterator` 手写拷贝构造按 N4140 24.6.1.1/5 应为平凡拷贝构造，已删除手写构造改由编译器隐式生成（共 P0 = 9 项）。
- `memory`：① `allocator_arg_t` 显式默认构造与 `allocator_arg` 常量对象；② `pointer_safety` 构造与 `operator _enum()`（含默认/值初始化/枚举构造/`static_cast<int>`/`==`/`!=` 常量求值链）；补 `CXX14_DETAIL_CONSTEXPR` 后两类型 `is_literal_type` 与 std 对拍 0→1；MSVC 私有 `static auto _S_test` 探针审计结论非 P0、不修改。
- `move`：`move` ①⑤⑥⑦⑧、`move_if_noexcept` 拷贝回退分支、`fwd`/`forward` 裸左值入口共 11 处声明恢复 `constexpr`；`move_if_noexcept` 由单一 conditional 模板拆为按 `move_traits<T>::nothrow_move` 互斥的 `enable_if` 双载（仅拷贝回退分支标 `constexpr`）。
- `smart_ptr`：P0-1 `default_delete` 默认构造缺 `constexpr`（2 站，可常量求值）；P0-2 `unique_ptr(nullptr_t)` 构造族在 C++14 模式缺失/声明不对齐（主模板、数组、数组 2 参；已补齐并收窄到 `std::nullptr_t`）；P0-3 其余 12 站声明级 `constexpr` 对齐（`unique_ptr()`×2、`shared_ptr()`、`shared_ptr(nullptr_t)`、`weak_ptr()`、`enable_shared_from_this()` + 内部 6 站）；`auto`/尾置返回公开面 0 处。
- `tuple`：`tuple.hpp` 291 处既有声明补标 + 1 处 `make_tuple` 转发 helper 的 constexpr `get`（合计 292 处/1 文件）；`make_tuple` 0–8 元转发重写；`ignore` 2 处按 LWG 2773 补标。
- `type_traits`：`integral_constant<T, v>::value` 在 C++11+ 档补 `constexpr`（修复非整型字面非类型模板实参及 `value` 参与常量表达式的场景）；B-3 按 lead 裁决补 `noexcept`（C++11+ 档）；auto/尾置返回公开 API 0 处涉及。
- 其余模块 `cstddef`/`cstdint`/`typeindex`/`umbrella-version`/`utility`/`variadic` P0 = 0，审计结论见各模块报告（`utility` 另补齐 42 处 C++14 常量表达式属性遗漏：`pair.hpp` 19 + `utility.hpp` 23，无 P0；`umbrella-version` 确认 1.1.5 chrono 宏窗口根因位于 chrono/ratio/concurrency 头，由对应 worker 修复）。

### 跨平台严格验证修复

- `cstdint` C++14 类型对拍（B4）：MSVC LLP64 上 `INT*_MAX` 宏类型与 `int64_t`/`uint64_t` 不一致；测试改用内部 `int64_t`/`uint64_t` 别名（`long long`/`unsigned long long`），按 GCC 6.4 参考语义登记实现定义边界，不改库 API。
- `functional`/`smart_ptr`/`type_traits` 对拍校准：MSVC `has_is_transparent`、`unique_ptr` 可转换性断言、macOS GCC 14 非 const 引用 NTTP 按 GCC 6.4 参考语义与边界登记调整测试；未改公开接口。
- `iterator`：MSVC x64 `back_insert_iterator` 别名赋值丢值（期望 7 实得 6），`back_insert_iterator::operator*` 改为别名安全写法（仍返回代理引用，行为不变）。
- `atomic`（`5c568d4c`）：MSVC x86 8 字节 `load` 的 `_InterlockedCompareExchange64` 会写只读 `constexpr` 对象；改用 `__iso_volatile_load64` + `_ReadWriteBarrier()`，x64 分支不变；全量重建 x86 后 **403/403**。
- GCC 6.4 统一参考基准（用户 m08568）：`chrono::high_resolution_clock::is_steady`、`future_errc` 枚举值、`launch` 位运算、`pointer_safety` 可选设施统一锁 `third_party/gcc-6.4/`；`launch::operator^` 对拍笔误 `3→2` 已修正。

### 测试、报告与门禁

- 20/20 模块报告齐全（`docs/验证/1.1.6/`，索引 `docs/验证/1.1.6/README.md`）；各模块按 P0 补正/负向测试并新增 C++14 标准模式对拍 TU（`tests/cxx14/` 由 55 增至 76 个 TU，+21 个新文件；工作树实测，已随 lead 全量 `build-1.1.6-lead` 复核）；测试/负向用例的执行与新增明细见各模块报告 §6/§7。
- 测试计数（独立 `/tmp` 配置 `ctest -N` 实测；lead 本地全量 `build-1.1.6-lead` 已实跑 847/847 targets、ctest 416/416、1 skipped `api_inventory_guard`，2026-12-21 15:06，与本计数口径一致）：**403** = 单元 269 + 集成 17 + 回归 41 + C++14 标准模式 76；旧编译器（CentOS 6）按语言能力裁减 76 个 C++14 TU，**实测 327**（二配置各 327/327）；`+13 infra = 416`；coverage 独立配置 417（本轮未跑）。
- 契约：`docs/test-contract/` 各模块已按 1.1.6 同步（task-124；`smart_ptr.md` 由 task-137 复核同步）；`check_contract_refs.py` 各模块对账结果见各报告/回执。
- 门禁：各模块独立执行 `gates/test_cross_platform/test_purity.py --gate`（R1–R16）、`check_contract_refs.py`、负向用例、includes/license/layout/platform 等，结果见各模块报告 §6；收尾与发布冻结 repo-wide 门禁复核记录：`test_purity.py --repo . --gate` 16/16 PASS、`check_contract_refs.py --repo .` 23 项 FAIL 0、`check_license_headers.py --repo .` total=935/derived=68/self=867/bad=0、`check_layout.py` 通过（160 头）、`platform_guard.py` 10 项 FAIL 0（2026-12-21 发布冻结复核）；coverage 门禁（417 配置）本轮未执行。

### 验证

- 本机全量构建/ctest（lead `build-1.1.6-lead`，2026-12-21 15:06）：**847/847 targets、ctest 416/416（1 skipped `api_inventory_guard`）**；测试计数口径 403 = 269 单元 + 17 集成 + 41 回归 + 76 C++14，+13 infra = 416。
- 三机严格验证（`centos6` GCC 4.4.7 / Clang 3.4.2、`win11` MSYS2 GCC / Clang / MSVC x64 / x86、`macos` AppleClang / Homebrew GCC；O2 + 全量 ctest）：**8/8 配置通过，合计 3072 项次全部通过、0 failed、0 skipped**；`centos6` 二配置各 327/327，现代六配置各 403/403；源码提交 `5c568d4c`。详见 `docs/验证/1.1.6-three-machine.md`。
- 各模块独立轻量验证（红→绿探针、C++14 对拍 TU、unit/regression/negative、purity/契约/负向门禁）：已由各 worker 在本机真实执行并记录于 `docs/验证/1.1.6/<module>.md`（g++ 15.2.0 / clang++ 22.1.2，Ubuntu 26.04.1 LTS x86_64）；**不替代**全量构建/三机验证。
- 未执行项：GCC 6.4 实机（仅源码对照）、coverage 门禁（417 配置）、Win32 并发后端逐路径独立审计、macOS 15/pad 历史五机、ARM 实机等（逐项见各模块报告 §6/§7 与 `docs/验证/1.1.6-three-machine.md` §4）。
- 版本 bump / API 快照：`include/cxx14/version.hpp` 已 bump 至 `1.1.6` / `10106`；`docs/API分析/api-surface/**` 已按 1.1.6 源码重生成（reference 3973 行 / target 4639 行）；tag `1.1.6` 在发布合并提交上打 annotated tag。

## 1.1.5（2026-12-21）

接口属性审查第五轮：**`noexcept` / `throw()` / 动态异常规范**，覆盖全部 20 个模块；同步完成旧编译器（GCC 4.4.7 / Clang 3.4.2）兼容修复、异常规范统一映射与铁面测试（严格、无平台/编译器分支）整改。

### P0 修复

- 跨模块异常规范映射：新增 `include/cxx14/detail/platform/compiler/noexcept_spec.hpp`，库内统一以 `CXX14_DETAIL_NOEXCEPT` 声明无条件不抛（C++11/14 标准模式与 MSVC `/std:c++14` 展开为 `noexcept`，纯 C++98 为 `throw()`；55 头 1665 处替换）；下列各模块 P0 均按该宏落地。
- `atomic`：`CXX14_ATOMIC_BASE<T*>` volatile `compare_exchange_weak` 修正委派目标（改 `compare_exchange_strong`）；`msvc_atomic.hpp` 指针原子 ops 改用安全 `void*` 转换，支持 `atomic<const T*>` 等 cv 限定指针（MSVC x64/x86 严格档暴露的 C2440；GCC/Clang 路径不变）。
- `bitset`：`bitset()` / `bitset(uint64)` 等 4 类无条件不抛接口补齐。
- `container`：`array`、`vector`/`vector<bool>`、`deque`、`list`、`forward_list`、有序/无序关联容器与 `allocated_ptr` 共 7 类 / 243 处补齐；`deque::shrink_to_fit` 异常吞吐修正；`_Hashtable` 补 tag 移动构造（O(1) 窃取）；`vector<bool>::get_allocator` 补 `noexcept`（铁面矩阵 G5 发现的库缺陷；C++14 [vector.bool]）。
- `concurrency`：`condition_variable_any` 内部 `_Unlock` 析构改条件异常规范，避免重取用户锁抛异常时 terminate；`future_errc`/`launch`/`future_status`/`cv_status` 枚举载体与位运算异常规范补齐。
- `functional`：`function`/`_Bind`/`_Mem_fn`/`reference_wrapper`/`function_hash` 等 6 类 / 100 处补齐；`detail/container/string_hash.hpp` 的 `hash<string>`/`hash<wstring>::operator()` 补规范（关闭 1.1.4 X-2）。
- `iterator`：`istreambuf_iterator`/`ostreambuf_iterator` 构造与数组 range 访问补齐。
- `memory`：`align`、`pointer_traits<T*>::pointer_to`、`get_pointer_safety`、`allocator_traits::max_size` 与 `pointer_safety` 载体转换补齐。
- `move`：`move`/`move_if_noexcept`/`fwd`/`forward` 18 处与 `tag` 载体构造 3 处共 21 处补齐（关闭 1.1.4 X-1）。
- `smart_ptr`：`default_delete`、`unique_ptr` 主模板/数组、`shared_ptr`/`weak_ptr`、`enable_shared_from_this` 与内部计数/控制块 6 类补齐；`shared_ptr`/`weak_ptr` 异型转换构造补 C++14 可转换性约束（`shared_ptr<Derived>`→`shared_ptr<Base>` 等；赋值按 [util.smartptr.shared.assign] 保持不约束，与 GCC 6.4 参照一致）；`unique_ptr::reset` 改「取旧指针并清空→删除→写入新指针」，避免 MSVC 在 `throw()` 边界先展开调用方栈导致删除器二次调用。
- `tuple`：5 类 / 67 处补；`piecewise_construct_t` 默认构造补规范（对齐 utility）。
- `type_traits`：GCC 5–12 C++11+ 档补齐 `is_nothrow_*` 表达式探针；引用目标 `is_trivially_constructible` 按标准绑定/转换判定（铁面矩阵 C 组 P0）；`is_convertible` 访问风险同型判定修正（同型/派生私有基不再误报）；旧编译器 `is_assignable`/`has_tag_*` 访问安全回退。
- `typeindex`：构造/六比较/`hash_code`/`name`/`hash` 共 10 处补齐，并修复 3 项派生 nothrow trait 误判。
- `utility`：`utility.hpp` 22 处（`piecewise_construct_t()`、`__pair_get`、右值辅助与公开 `get`）补齐。
- `error`：`system_error::what()` 显式覆写对齐 `noexcept`（隔离宿主 `runtime_error` 继承差异；标准强制项恢复严格 std 对拍）。
- 其余模块（`algorithm`/`chrono`/`cstddef`/`cstdint`/`error` 其余项/`umbrella-version`/`variadic`）P0=0，审计结论见各模块报告。

### 构建参数公平化与跨平台严格档收尾

- **测试目标零基线旗标**：删除 `cmake/cxx14_cmake_compat.cmake` 的 `cxx14_apply_test_baseline()` 及 `tests/CMakeLists.txt` 中的调用。测试目标不再获得 MSVC `/wd4290`、GNU<4.6 `-fno-strict-aliasing`、Clang `-Wno-c++11-long-long` / `-Wno-deprecated-copy-with-user-provided-copy` 等按编译器/版本差异的基线旗标；`/W4 /WX`、`-Wall -Wextra -Werror -pedantic-errors` 下测试源码自行零告警。
- **MSVC 严格档**：`functional::bind` 的 18 个 `_Bind`/`_Bind_result` 显式拷贝构造；`tuple` 的 `_Tuple_impl`/`tuple`/`tuple<>` 默认拷贝构造、`__tuple_hybrid_first_ok` 的 `__pair_param` cv 处理与 `pair_traits` cv 匹配；`typelist` 委派公开 `add_const`/`add_volatile`/`add_cv`（函数类型保持原样）；`noexcept_spec.hpp` 改按 `CXX14_TT_CXX11` 选择 `noexcept`/`throw()`；`bitset`、`iterator`、`cstdint`/`typeindex`/`utility` 与 `const_volatile`/`transform_cv_ref` 等测试的窄化/距离/整型显式转换；`probe_std_deps.py` 的 MSVC 证据编译命令补 `/utf-8`。
- **Clang 22 负向诊断兼容**：`tests/negative/**` 14 处 `NEG-EXPECT` 增补标准诊断措辞备选（未改 `NEG-LINE` 与断言意图），Clang 22.1 下负向 301 项全通过。
- **门禁 R16**：`gates/test_cross_platform/test_purity.py` 新增 R16（构建层 compat helper/测试目标禁止编译器/版本基线旗标，含合成树自检），规则 R1–R16；`--selftest` 45/45、`pytest gates/common/tests` 1322 passed；`gates/license_and_legal/license_audit.py`/`check_license_headers.py`/`test_purity.py` 的复杂度与行宽问题一并收尾（`tools_audit_guard` 全绿）。

### 旧编译器兼容与铁面测试整合

- 旧编译器兼容（GCC 4.4.7 / Clang 3.4.2）：`type_traits_probe.hpp` 排除旧 Clang 直接初始化表达式探针；`pair`/`tuple` 直接初始化探针限定类目标与非同型源；`_Bind` tag 构造判别改用 `has_tag_ctor`；`reference_wrapper` 移除私有 const 构造并改由 `shared_ptr_base` 显式构造引用删除器载体；`stdint_limits` 旧 glibc 回退；`callable_store`/`tuple` 适配；旧 Clang 启用直接初始化表达式探针。
- 测试严格性：删除全部测试侧能力闸门宏（原 `CXX14_TEST_TT_TRAIT_EXACT` / `CXX14_EXPECT_TRAIT_*` / `CXX14_STD14_VALUE_EQ_IF` / `CXX14_TEST_TT_*` 等）与机器/编译器条件改写；C++98 测试只断言跨平台稳定的 C++98 语义值（const 默认初始化改 `= T()`、匿名 enum 改具名、long long 断言迁 C++14 测试、旧 libstdc++ 差异不写入 C++98 断言）。
- 精确断言与 std 对拍：精确类类型 trait 矩阵与 std 对拍统一迁入 `tests/cxx14/`（**55 个 TU**，C++14 标准模式运行）；标准强制项（`system_error::what()` 的 noexcept、异常文本、`unique_ptr`/`shared_ptr` 行为等）恢复严格 std 对拍/直接断言；C++14 标准未规定项（如 `exception_ptr` swap 族、部分宿主继承/扩展语义）以 GCC 6.4 参照值统一直接断言并在 `docs/test-contract/` 登记，不按宿主漂移分支；`is_assignable` 等旧编译器「假阳性优先」近似属库侧 B 类边界，不由测试侧按能力宏跳过。
- 门禁：`gates/test_cross_platform/test_purity.py` 重写为 R1–R16（`--gate` / `--selftest`），扫描 `tests/` 全树（含 support/helper 头、`tests/CMakeLists.txt`、profile、README）与 `include/`，禁止平台/编译器宏、条件/弱化/空断言、宏藏断言、提前返回、C++98 TU 的 `std::` oracle 等；R16 审构建层测试目标无编译器/版本基线旗标；反作弊自检 45/45、`pytest gates/common/tests` 1322 passed；`gates/test_cross_platform/test_purity.py --gate` 全仓 R1–R16 零违规。
- 验证（2026-12-21，分支 `ver115/build-fair` 最终工作树）：Ubuntu 26 GCC 15.2 / Clang 22.1 **395/395**（382 C++ + 13 infra；`api_inventory_guard` 按设计 skipped）；Windows 11 MSVC x64/x86 各 **382/382**、MSYS2 GCC 16.2 **382/382**、MSYS2 Clang 23.1 **382/382**；CentOS 6 GCC 4.4.7 / Clang 3.4.2 各 **327/327**（旧编译器裁减 55 个 C++14 TU，327 + 55 = 382）。三机八配置合计 **2972 项次全部通过、0 failed**；macOS / pad 本轮未重跑，历史快照见 `docs/验证/1.1.5-five-machine.md`；20 模块报告见 `docs/验证/1.1.5/`。

# 变更记录

## 1.1.4（2026-12-18）

接口属性审查第四轮：**explicit / safe-bool / 隐式转换 / move-only**，覆盖全部 20 个模块。

### P0 修复

- `container`：`vector`/`vector<bool>` size+alloc 构造补 explicit；fill 构造去误标 explicit；`priority_queue(comp,seq)` 补 explicit。
- `concurrency`：`launch` 补齐枚举实参位运算重载（`~`/`^`/`&`/`|`）。
- `smart_ptr`：补 `weak_ptr`/`shared_ptr` 右值 tag 跨类型转换入口。
- `algorithm`：`generate`/`generate_n` 支持 move-only 生成器 tag 调用点。
- `functional`：`function::operator bool` 改 safe-bool；`_Bind`/`_Mem_fn` 构造 explicit；`reference_wrapper` 包装转换补齐。
- `atomic`：合并双 cv 转换运算符，修复 Clang C++98 `switch (atomic<T>)`。
- `memory`：`allocator_traits<allocator<void>>::max_size` 回退改为合法 ill-formed 行为。
- `move`：`tag<T>` 补派生→基类/cv 隐式转换构造。
- `tuple`：补齐条件 explicit、引用元素绑定与列表初始化。
- `variadic`：放宽 construct 左值族绑定门禁，支持派生/cv/用户转换。
- `utility`：`pair` 构造补默认实参防越权（与 tuple 同模式）。
- `type_traits`：修复旧编译器 move-only/explicit/值类别判定与 GCC10–12 分派缺口。

### 测试与验证

- 20 个模块补齐 explicit/safe-bool/隐式转换/move-only 测试与报告（`docs/验证/1.1.4/`）。
- 全量 ctest **308/308 PASS**。
- 三机统一口径：Ubuntu GCC / macOS AppleClang / Windows MSVC。

## 1.1.3（2026-12-18）

接口属性审查第三轮：**特殊成员 / `=delete` / `=default` / 访问控制**，覆盖全部 20 个模块。

### P0 修复

- `container`：`vector<bool>::reference` 恢复平凡拷贝；`allocator` 恢复平凡拷贝赋值。
- `concurrency`：`future` 禁止非 const 左值拷贝（真正 move-only）；future 状态构造与 `once_flag` 内部状态收紧为 private。
- `type_traits`：修复 `is_trivially_destructible` 与可析构性矛盾、老编译器回退档访问硬错误、trivial/nothrow 未蕴含可行判定。
- `smart_ptr`：`_Sp_locker`/`_Sp_counted_ptr` 拷贝声明移入 private，消除“公开可调用、链接期失败”。
- `functional`：`reference_wrapper` 恢复平凡拷贝；`_Bind`/`_Bind_result` 数据成员私有化；拷贝赋值封印。
- `chrono`：修复构造函数默认实参越权（`seconds(1,0)` 等多参调用非法可编译）。
- `atomic`：公开实现基类 `CXX14_ATOMIC_BASE` 补拷贝三连封印。
- `bitset`：`bitset::reference` 构造收紧为 private，外部不能直接构造。
- `memory`：`pointer_safety::_M_e` 私有化，禁止外部改写载体状态。
- `tuple`：修复构造默认实参越权与拷贝赋值参与约束（const/引用/不可赋值元素）。

### 测试与验证

- 20 个模块补齐特殊成员/访问控制测试与验证报告（`docs/验证/1.1.3/`）。
- 全量 ctest **307/307 PASS**。
- 三机统一口径：Ubuntu GCC / macOS AppleClang / Windows MSVC。

## 1.1.2（2026-12-18）

接口属性审查第二轮：**ref 限定（`&` / `&&`）与左右值调用边界**，覆盖全部 20 个模块。

### P0 修复

- `container`：补 `get<I>(tag<array<T,N>>)` 右值数组取元素载体，保持 array 聚合性。
- `concurrency`：`future` 禁止从 const 左值/const 右值转移，改用 `_Future_ref` 载体承担 C++98 return-by-value。
- `type_traits`：修复 abominable 函数类型的左右值探针硬错误（老编译器回退档不再非法实例化）。
- `iterator`：`move_iterator` 保留数组/函数引用，修复解引用硬错误与 `reverse_iterator` 组合。
- `functional`：`_Bind`/`_Bind_result`/`reference_wrapper::operator()` 补 `const&` 实参族，支持 C++14 右值实参调用。
- `utility`：`get<I>`/`get<T>` 右值引用元素按引用折叠返回原引用，补齐按类型右值 get。
- `move`：修复函数引用/数组引用 `tag` 的构造二义与指针转换扩展告警。
- `atomic`：为 12 个 integral 特化补 `volatile` 拷贝赋值封印，拒绝 C++14 禁止的 const 源赋值。
- `tuple`：修复函数引用元素的 tag 移动构造/转换构造/pair→tuple 构造。
- `memory`：`pointer_traits` 的 cv void 指针不再在实例化阶段形成 `void&` 硬错误。
- `variadic`：`construct` 值元素补非 const 左值实参族，恢复左值性转发。

### 测试与验证

- 20 个模块补齐 ref/左右值边界测试与验证报告（`docs/验证/1.1.2/`）。
- 全量 ctest **287/287 PASS**（新增 20 个测试 TU）。
- 三机严格验证：Ubuntu26 GCC/Clang、Windows11 MSYS2 GCC、macOS AppleClang 均全绿。

## 1.1.1（2026-12-18）

接口属性审查第一轮：**const / volatile / mutable**，覆盖全部 20 个模块。

### P0 修复

- `algorithm::minmax` 返回值改为 `pair<const T&, const T&>`，恢复 const/引用语义并支持不可拷贝对象。
- `atomic` 补齐 C++14 `volatile` / `const volatile` 原子操作族（整型、指针、bool、atomic_flag、自由函数），修复原本把 C++14 接口误判为 C++20 移除的问题。
- `concurrency::future(const future&)` 不再通过 `const_cast` 写 const 源；改为 `mutable` 状态 + const 清理路径，消除 UB。
- `functional::bind` 的 const `operator()` 不再 `const_cast` 转发到非 const 路径；修复 162 个 const 重载的调用语义。
- `iterator::move_iterator` 保留 const/volatile 类引用，修复 `const_iterator`/`const T*` 解引用硬错误。

### 测试与验证

- 20 个模块新增 const/volatile/mutable 专项测试与验证报告（`docs/验证/1.1.1/`）。
- 全量 ctest 267/267 PASS（新增 19 个测试 TU）。
- 其余模块 P0=0；P1 边界（noexcept/constexpr/ref/trivial 等）已登记，留待后续属性族版本。

## 1.1.0（2026-12-17）

1.1.0 是 **1.0.0 之后的里程碑版本**：完成 API 查缺补漏，并把验证范围扩展到 9 台机器、64/32 位、MSVC、Sanitizer 与完整门禁。

### API 查缺补漏（1.0.3–1.0.8）

- **1.0.3**：以 GCC 6.4 C++14 公开面为基线完成全量差量与 A/B/C/D 分类，剔除本库多余公开面，独立复核通过。
- **1.0.4**：实现全部 A 类 102 行（C++98 转发 65 + C++14 delta 37），补测试/契约。
- **1.0.5**：处置全部 B 类 1580 行（upgrade-A 10、keep-B 1570）。
- **1.0.6**：输出逐模块 A/B/C/D API 对照表（`docs/API分析/api-comparison/`）。
- **1.0.7**：复审全部 A 类接口，修复 7 类 bug，14 行 A→B。
- **1.0.8**：B 类边界收口，修复 5 类 B bug，3 行 B→A；最终口径 **A1471/B1581/C297/D652=4001**。

### 算法修复

- 为 `vector<bool>` 代理迭代器增加值临时堆排序分派，规避 MSVC 19.51 x86 `/O2`、`/Ox` 下的代理排序错误与堆损坏；普通排序路径不变。

### 验证范围（相比 1.0 显著扩大）

- **9 台机器**：CentOS 6.10/7.9、Kylin V10、macOS 15.8.3/27.2.1、Ubuntu 16.04.7/24.04.5/26.04.1、Windows 11。
- **120 个严格档配置、29,224 项次全部 PASS**：64 位 76 配置/18,564 项，32 位 44 配置/10,660 项；Windows 覆盖 MSYS2 GCC/Clang 与 MSVC，64/32 位同等验证。
- **Sanitizer**：Ubuntu 26.04.1 的 Clang O2 UBSan/ASan/TSan 各 244/244 PASS，0 sanitizer 报告。
- **门禁与覆盖率**：Ubuntu 26.04.1 INFRA + coverage_gate **261/261 PASS**；C++ 公开面 line/branch **100%**（line 14566/14566、branch 2617/2617）。
- 文档快照：根 README、LICENSE、COPYING3、COPYING.RUNTIME、CHANGELOG 与 `example/` 的 README、移植报告、reports 统一为 1.1.0 快照。


## 1.0.8（2026-12-15）

B 类边界收口与 1.0.7/1.0.8 合并三机验证。

- B 1584 行全部处置：core 831 keep/16 fix、runtime 510 keep/3 fix/3 upgrade-A、meta 205 keep/16 fix。
- 修复 5 类 B bug：allocator 拷贝赋值、future 拷贝赋值封印、promise tag throw()、invoke 弱结果 void、i386 抽象类对齐。
- 口径 **A1471/B1581/C297/D652=4001**；A 类 1468 + 1.0.8 upgrade 3。
- tools pytest 1309/100%；本地 ctest/覆盖率/API/契约/平台/层/安装门禁全 PASS。
- 1.0.7/1.0.8 合并三机验证（ubuntu26/win11/macarm）；最新统一验证结果见根目录 `九机验证报告.md`。

## 1.0.7（2026-12-15）

A 类接口复审与 bug 修复。

- 复审 A 1482 行：core 697/4/0、runtime 419/6/14、meta 338/4/0。
- 修复 get<T>(pair)、concurrency 拷贝赋值封印、logical_* 默认实参、hash 主模板可调用面等 7 类 bug。
- 14 行 A→B：future 拷贝构造/赋值、tag 移动、future swap 扩展、duration 零初始化。
- 口径 A1468/B1584/C297/D652=4001；C++98 inherited 只转发。

## 1.0.6（2026-12-15）

逐模块 API 对照表版本。

- 新增 `docs/API分析/api-comparison/` 逐模块 A/B/C/D 对照表（17 个公开模块 + 伞头/特殊模块）。
- 对照表数字保持 1.0.5 发布口径；不改变库实现。
- 为 1.0.7 A 类复审、1.0.8 B 类收口提供逐模块基线。

## 1.0.5（2026-12-15）

B 类边界处理版本：1.0.3 分类的 1580 行 B 全部处置；复用 1.0.4 三机验证基线。

- B 行处置：upgrade-A **10**、keep-B **1570**；A/B/C/D = **1482/1570/297/652 = 4001**。
  - upgrade-A：algorithm `min/max` 两值 4、memory `default_delete` 1、bitset hash 4、error `is_error_condition_enum<errc>` 1。
- 补边界/负向用例；契约逐模块追加 1.0.5 B 处置节；无近似冒充 A。
- tools pytest **1309 passed**、tools 覆盖率 100%；本地 INFRA+coverage 254+1 全 PASS。
- **1.0.4/1.0.5 合并三机验证**（ubuntu26/win11/macarm）；全部 PASS 后 tag 1.0.5。

## 1.0.4（2026-12-15）

A 类接口补全：实现 1.0.3 分类出的全部 A（102 行），并补测试/契约/门禁。

- **A 实现 102** = C++98 inherited/forwarding **65**（error std 异常层级 `using` 转发）+ C++14 delta **37**：
  - container allocator-extended/uses_allocator **23**；
  - concurrency promise/packaged_task allocator-aware + uses_allocator **12**；
  - functional `std::bit_not<T>` **2**。
- **测试**：tools pytest **1309**；tools 行/分支覆盖率 **100%**（7894/2938）；负向新增 allocator/bit_not/error 等用例。
- **本地门禁**：`-DCXX14_ENABLE_INFRA_TESTS=ON -DCXX14_ENABLE_COVERAGE=ON` ctest **255/255 PASS**
  （含 coverage_gate 17 模块 100%、api_inventory_guard）。
- **验证**：1.0.4 与 1.0.5 采用合并三机验证（ubuntu26/win11/macarm）；结果见 1.0.5 验证记录。
- C++98 已有设施只转发不重实现；不改变 C++98 基线语义。

## 1.0.3（2026-12-15）

API 公开面对齐版本：以 GCC 6.4 C++14 参考面审计并剔除本库多余公开面，完成 A/B/C/D 深度分类与独立复核。

- **公开面差量**：`gates/header_invocation/api_surface_diff.py`；reference 3973 / target 4376 行；diff 4001 行
  （reference_only 1330、target_only 1733、signature_mismatch 876、kind_mismatch 55、module_mismatch 7）。
- **多余公开面剔除**：41 项动作执行 39 项（`functional_contract` 2 项留 1.0.4）；target
  4376 → **4337 行**；target-only 613 → **574 行**；新增公开名 0；无剩余可执行删除项。
- **A/B/C/D 分类**：**A 1472 / B 1580 / C 297 / D 652 = 4001**；A 实现 102 项
  （container 23 / error 65 / concurrency 12 / `std::bit_not` 2），无动作 1370。
- **独立复核**：首轮 FAIL（bit_not 虚假已提供、detail 错标、12 行 C 应为 D），修正后复审 **PASS**；
  A/B 中 C++17+ 超标准设施 **0 行**；摘要明细 F5 已对齐。
- **验证**：默认 ctest **237/237**；负向 **260/260**；tools pytest **1264 passed**；
  tools 行/分支覆盖率 **100%**（7515 statements / 2802 branches）；tools_audit 0 例外；
  API inventory / contract / purity / layer / platform / layout / includes 门禁全 PASS。
- **边界**：`target.csv`/`reference.csv`/`diff/`/`classification/` 为 1.0.3 审计基线冻结件；
  1.0.4 实现 A 后重跑差量刷新。C++14 标准但按 C++17 移除政策不提供的设施登记为 D，不视为标准缺口。

## 1.0.2（2026-12-15）

工具链补丁版：新增 API 公开面抽取与 tools 质量收口；库公开 API/ABI、C++98 语义与实现不变。

- **API 公开面抽取**：新增 `gates/header_invocation/api_surface.py` + `api_surface_lib`，从 vendored GCC 6.4
  与 `cxx14` 公开头抽取类/结构体/枚举/别名/函数/重载/模板/`enable_if` 约束/虚函数/宏，
  生成 `docs/API分析/api-surface/reference.csv`（3973 行）与 `target.csv`（4376 行）
  及分模块 Markdown、summary。
- **测试**：新增 `gates/common/tests` pytest 套件，单元 + 集成共 **1226** 个用例；`gates/`
  生产代码行/分支覆盖率 **100%**（7131 statements / 2702 branches）。
- **工具质量**：`tools_audit --gate` PMD-lite 0 违规、CPD 0 重复块、**例外 0 条**；
  测试代码自身经 `--profile tests` 同阈值审计并注册 CTest `tools_tests_audit_guard`。
- **底层与暴露边界**：外部进程执行统一收敛到 `gate.proc`（生产工具不再直接 import
  subprocess）；`gate`/`api_surface_lib` 通过 `__all__` 与暴露边界测试锁定最小导出。
- **门禁**：INFRA 门禁组 250 项；tools 审计、api_guard、api_inventory、layer/platform、
  contract、probe、install 等门禁回归通过。
- **九机验证**：新增 aarch64 Kylin V10 补测（GCC 5.4 × O0/O1/O2/O3，4 配置
  948 次测试全通过）；九机报告合计 88 配置 / 15,972 次测试全 PASS。

## 1.0.1（2026-12-15）

补丁版本：ARM64 平台补测与修复、八机严格档验收、API/门禁收口。

- **测试规模**：默认 `ctest` 237 项（单元 170、集成 17、回归 41、C++14 标准模式 9）；
  INFRA 门禁组 249 项（含 API 清单门禁）；负向用例 248 项。
- **验收矩阵**：macarm（macOS arm64/AppleClang 21）+ pad（aarch64）+ Windows 11 +
  CentOS 6/7 + Ubuntu 16.04/26.04 + macOS 15 共 **八机**，严格档 **84 配置 /
  15,024 次测试执行全部通过**，0 告警/错误。
- **修复**：ARM64 深度测试发现并修复 `type_traits` 引用折叠
  （`is_copy_constructible<int&&>` 假阳性、`is_copy_assignable<int&&>` 假阴性）；
  pad aarch64 严格档 PAD-001/002/003（dangling-reference、iterator declval、
  `__is_*` 关键字降级回退）。
- **动态检查**：ASan/UBSan/TSan（ubuntu26 clang/gcc）全绿；macarm ASan+UBSan
  **234/234 PASS**；UBSan/valgrind 在 pad 覆盖。
- **门禁**：默认 237/237、INFRA 249/249、覆盖率 17 模块 line/branch 100%、
  API 清单门禁（GCC 6.4 严格 C++14）PASS。
- **已知边界**：macOS arm64 的 `cxx14::max_align_t` 对齐 16（libc++ 为 8），
  属已登记 B 类过对齐；Windows ARM64/32 位 ARM 未验证。

## 1.0.0（2026-12-14）

首个正式版本：用纯 C++98 实现 C++14 标准库的一个可用子集。

- **公开面**：17 个模块（算法、原子、位集、时间、并发、容器、错误处理、
  函数对象、迭代器、内存、移动语义、智能指针、元组、类型索引、类型萃取、
  工具、可变参数）加总入口头与公开基础头，共 156 个头文件；接口与
  GCC 6.4 libstdc++ 的 C++14 实现对齐，不依赖 `<bits/*>`、`_GLIBCXX_*`、
  `__gnu_cxx::*` 等内部实现。
- **使用方式**：header-only，另有一个可选编译单元 `src/libs.cpp` 提供运行时
  版本串；支持 `find_package(cxx14)` 安装导出，也可直接 `add_subdirectory` 集成。
- **测试规模**：默认 `ctest` 237 项（单元 161、集成 17、回归 42、C++14 标准模式
  测试 9）；INFRA 门禁组 248 项；负向用例 248 项。
- **验收矩阵**：Windows 11（GCC/Clang/MSVC）、Ubuntu 26.04、Ubuntu 16.04、
  macOS 15（Intel）、CentOS 6.10、CentOS 7 共六台机器，覆盖 GCC/Clang/MSVC ×
  Debug/O1/O2/O3 × 64/32 位，统一使用 `-std=c++98 -pedantic-errors
  -Wall -Wextra -Werror`（MSVC 为 `/std:c++14 /W4 /WX`）严格档；另通过
  AddressSanitizer、UndefinedBehaviorSanitizer 等消毒器验证，全部通过。
- **质量门禁**：布局、测试纯净度、契约引用、覆盖率、平台隔离、分层、安装导出、
  负向用例等门禁全部通过，17 个公开模块行/分支覆盖率均为 100%。门禁要求
  Python 3.11 以上并只在现代机器运行，老机器只跑构建与测试。

### 版本编号说明

本仓库历史提交已重写为线性历史，开发里程碑按 `0.0.0`–`0.9.13` 重新编号，
`1.0.0` 为正式发布版本。历史文档与移植报告中出现的 `v7.x`/`v8.x` 是重写前的
旧编号记录，仅作历史存档。

### 已知边界

- 不支持 C++11 及以后的语言特性；类型萃取等少数模块在允许的平台上会利用
  编译器内建能力，但对外语义与 C++14 标准一致。
- 聚合初始化、部分异常规范与 `std::max_align_t` 等行为受编译器/宿主实现约束，
  已在契约文档中按平台登记，不视为缺陷。
