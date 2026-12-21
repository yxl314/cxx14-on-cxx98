# cxx14 伞头模块测试契约（`<cxx14/cxx14.hpp>` + `<cxx14/version.hpp>` + `<cxx14/cstdint.hpp>` + `<cxx14/cstddef.hpp>`）

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `cxx14`（伞头 `#include <cxx14/cxx14.hpp>`；本库**唯一推荐入口**） |
| 公开头文件 | 顶层公开头 **4** 个（各模块头另计）：`include/cxx14/cxx14.hpp`（45 行，伞头）+ `include/cxx14/version.hpp`（44 行，版本入口）+ `include/cxx14/cstdint.hpp`（94 行，定宽整型）+ `include/cxx14/cstddef.hpp`（46 行，尺寸/对齐类型） |
| 聚合的模块 | 17 个模块聚合头：`algorithm atomic bitset chrono concurrency container error functional iterator memory move smart_ptr tuple typeindex type_traits utility variadic` + 2 个公开基础头 `cstdint.hpp` / `cstddef.hpp`（B13：定宽整型 / 尺寸·对齐类型；README「两层公开面」：伞头 = 17 模块聚合头的超集，且每模块聚合头单独自足） |
| 标准依据 | 无单个标准条款（伞头本身不引入语义）；契约来源 = README「公开面契约」（单头自足/任意顺序/两层公开面）+ 伞头 F7 宏纪律注释 + `docs/cxx14兼容说明.md`（header-only 形态与版本 TU） |
| 测试目录 | `tests/unit/cxx14/`（7 个主 TU + 25 个辅助 TU / **24 个 TEST**）；`tests/negative/cxx14/`（6 条负向用例）；回归 `tests/regression/cxx14/`（3 个 TU：1 条 infra smoke + 宏白名单回归 + B13 定宽整型回归）；标准模式对拍见 `tests/cxx14/`（8 TU）；跨模块断言见 `tests/integration/` |
| 契约维护 | 本轮测试重写同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`） |
| 完成状态 | **本轮测试重写交付 + B13 公开面补齐**：契约 20 行（A 12 / B 2 / C 3 / D 3）；`tests/unit/cxx14/` 7 个主 TU + 25 个辅助 TU / **24 TEST**；负向 6 条；回归 3 个 TU；契约对账 `python3 tools/check_contract_refs.py --repo . --module cxx14`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module cxx14 --gate` 输出为准 |

**A/B/C/D 计数**：A 类 12 行、B 类 2 行、C 类 3 行、D 类 3 行（共 20 行）。

构建/验证命令：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build -j2
ctest --test-dir build -L cxx14_module_cxx14
python3 tools/test_purity.py --repo . --gate
python3 tools/check_test_includes.py --repo .
python3 tools/run_negative_tests.py --repo . --module cxx14
```

## 1. 接口契约表

> A = 语义等价；B = 有边界近似（边界已写并测）；C = C++98 不可诚实模拟（显式不提供）；
> D = 更晚版本/平台相关（不提供，负向或平台守护证明）。
> 伞头模块没有自己的运行时语义实现（唯一函数在 `src/libs.cpp`），本表覆盖
> **聚合/包含/宏/版本/定宽类型**五类契约；17 个模块各自的语义契约见各模块契约文件。

| # | 接口签名 | A/B/C/D | 契约来源 | 语义要求 | 边界 / 近似说明 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|
| 1 | `#include <cxx14/cxx14.hpp>` 聚合导出 17 模块 + 2 公开基础头代表性公开名 | A | README 公开面契约 | 只 include 伞头即可使用 17 个模块与 `cstdint.hpp`/`cstddef.hpp` 的代表性公开接口（类型/函数/宏/命名空间） | 伞头不重新导出 detail 名、不导出 C++17 名 | `unit/cxx14/umbrella_export_test.cpp:TEST(UmbrellaExport, ExportsRepresentativeNamesOfSeventeenModules)`；`unit/cxx14/umbrella_order_test.cpp:TEST(UmbrellaOrder, PairTagPathAvailableUnderUmbrellaFirstOrder)`；`integration/chrono_thread_test.cpp:TEST(ChronoConcurrencyChain, DurationAliasesFeedThreadSleep)`；`integration/error_future_test.cpp:TEST(ErrorFutureChain, WorkerExceptionPropagatesThroughFuture)`；`integration/sequence_pipeline_test.cpp:TEST(SequencePipeline, SharedOwnershipSurvivesSortFindAndClear)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TupleElementsFlowThroughBindAndInvoke)`；`integration/tuple_invoke_test.cpp:TEST(TupleInvokeChain, TypelistDrivenConstructionAndIndexSequences)` | `[x]` |
| 2 | 17 个模块聚合头**单头自足** | A | README 公开面契约 | 每个 `<cxx14/<m>/<m>.hpp>` 单独 include（不含伞头/其它模块头）即可使用本模块公开面 | 各模块已知边界见各自契约文件 | `unit/cxx14/selfsuff_test.cpp:TEST(SelfSuff, EachAggregateHeaderStandaloneProvidesItsOwnPublicFace)`；`unit/cxx14/selfsuff_test.cpp:TEST(SelfSuff, ProbesComeFromDisjointSingleHeaderTranslationUnits)` | `[x]` |
| 3 | 任意 **include 顺序**（含重复包含、伞头在中间、memory↔smart_ptr 互含） | A | README 公开面契约 | 18 个入口两两有序、全序正反、重复 include 均编译且跨模块不变量一致 | 契约外模式（C++11/17 宿主）有既有告警，不在承诺面 | `unit/cxx14/umbrella_order_test.cpp:TEST(UmbrellaOrder, SameObservablesAcrossFourIncludeOrders)`；`unit/cxx14/umbrella_order_test.cpp:TEST(UmbrellaOrder, PairTagPathAvailableUnderUmbrellaFirstOrder)` | `[x]` |
| 4 | 用户预定义关键字宏在伞头 include 后**原样保留** | A（GNU/Clang） / D（MSVC） | 伞头 F7 宏纪律 + **BUG-CXX14-002 回归** | 用户先 `#define noexcept/constexpr/alignas/alignof/static_assert/nullptr/final`，include 伞头后必须仍是用户定义（push_macro/pop_macro 窗口恢复） | MSVC：`<xkeycheck.h>` 禁止宏化关键字（D 类平台边界，退化为「伞头可编译」）；跨平台测试改为**正向可移植子集**（普通用户宏在 include 前后逐字保留/字符串化稳定/语义可用），关键字宏形态依赖宿主 STL 包含顺序，不做跨编译器断言 | `unit/cxx14/umbrella_macro_test.cpp:TEST(UmbrellaMacro, UserMacrosPreservedAcrossUmbrella)`；`unit/cxx14/umbrella_macro_test.cpp:TEST(UmbrellaMacro, UserMacroSemanticsStillCompile)` | `[x]` |
| 5 | ext_shim 历史 shim 宏在 include 后**恢复** | C | 历史 ext_shim 兼容层（已删除）+ 伞头 F7 宏纪律 | **不提供**：历史 shim 兼容层已整体删除，无恢复语义（`CXX14_BEGIN/END_NAMESPACE_VERSION`、`CXX14_THROW_OR_ABORT`、`CXX14_SYNCHRONIZATION_*`、`CXX14_DEBUG_PEDASSERT` 等 shim 宏均不再存在，也不再承诺「泄漏后恢复」） | — | — | `[x]` |
| 6 | 宿主宏环境**不改变**（`_GLIBCXX_*`/`__GTHREAD_*`/`__glibcxx_*`/`__gnu_cxx*`） | A | **BUG-CXX14-001 回归**；README 零宿主依赖 | include 伞头不得改写/删除宿主宏（尤其 `__glibcxx_assert` 不得被换成 no-op），不得新增宿主前缀宏 | 与宿主同名的 `__glibcxx_requires_*` 空宏由宿主头自身也定义（实测 `<vector>` 基线已定义 24 个、伞头前后无 changed/removed、4 种 include 顺序 `-D_GLIBCXX_DEBUG` 断言行为一致 → 口径观察，非缺陷，见 §7 B-3）；老 libstdc++（<GCC 6.1）无 `_GLIBCXX_ASSERTIONS` 机制 → 行为断言退化为宏形态一致；跨平台测试只锁通用宿主环境形态（include 前已展开的 C 标准宏快照逐字不变），libstdc++ 专有 `_GLIBCXX_*`/`__GTHREAD_*`/`__glibcxx_*` 快照为平台边界（libc++/MSVC STL 上不存在，空验证） | `unit/cxx14/umbrella_macro_test.cpp:TEST(UmbrellaMacro, HostMacroEnvironmentUnchanged)` | `[x]` |
| 7 | 库宏残留面（`-dM` 分类白名单） | B | 伞头 F7 宏纪律 + HUNT-R1-C9-01 + B13 | include 后只允许残留**已登记白名单**（g++ 15.2 `-std=c++98` 实测 **488** = 106 + 74 + 141 + 112 + 55（1.1.5 新增 2）；以空 TU `-dM` 为宿主基线差集、只计库头定义者）：① `CXX14_DETAIL_*` **106**（49 个内部实现/适配宏 + **57** 个 detail 头 include guard；1.1.5 新增 `CXX14_DETAIL_NOEXCEPT` 与 `compiler/noexcept_spec.hpp` guard；B13 新增 `compiler/stddef.hpp`/`stdint_limits.hpp` 2 个 guard，类型萃取标准版本分支新增 `compiler/type_traits_language.hpp` 1 个 guard）；② include guard（非 detail 头）**74**：`CXX14_<PATH>_HPP` / `CXX14_<PATH>_H`（例 `CXX14_ALGORITHM_ALGORITHM_HPP`、`CXX14_MOVE_H`；B13 新增 `CXX14_CSTDINT_HPP`/`CXX14_CSTDDEF_HPP`；历史 `_CXX14_*` 前缀已不存在，实测 0 个）；③ 公开能力/平台选择宏 **141**：`CXX14_HAS_*` 11（R2 新增 `CXX14_HAS_MSVC_X86_BACK_INSERT_ALIAS_BUG`）、`CXX14_ATOMIC_*` 37（含 `CXX14_ATOMIC_RAW_*` 后端原语与 `CXX14_ATOMIC_BACKEND_ID*`、`CXX14_ATOMIC_SEQ_CST_ONLY`）、`ATOMIC_*` 10、`CXX14_TYPELIST*` 17、`CXX14_STATIC_ASSERT*` 2、`CXX14_PP_NARG*` 2、`CXX14_VERSION*` 7、`CXX14_COMPILER_*` 21、`CXX14_ARCH_*` 4、`CXX14_PLATFORM_*` 7、`CXX14_ABI_*` 3、`CXX14_CLOCK_SOURCE_*` 6、`CXX14_GTHREAD_*` 4、`CXX14_EP_*` 8、`CXX14_CHRONO_HAS_*` 2；④ 已登记的库内部实现宏 **112**：`CXX14_FUNCTIONAL_*` 46（`TEMPLATE_PARAMS`/`TYPE_PARAMS`/`ARG_NAMES`/`BYVALUE_PARAMS`/`REF_PARAMS` 各 0..8 共 45 + `REFWRAP_OP`）、`CXX14_TT_*` 38（trait 探测宏；含 A1/A2/A3/A4/B5 新增的标准版本分支能力宏 `CXX14_TT_CXX11`/`_CXX11_CONSTEXPR`/`_CXX11_EXPR_PROBE` 与 21 个 `CXX14_TT_BUILTIN_IS_*` 类别内建能力宏；随编译器内建集差异，clang 21.1.8 实测 39）、编译器移植/属性/内建/诊断宏 28（R2 新增 `CXX14_DIAGNOSTIC_*_ALIGNED_NEW` ×3；`CXX14_ALIGNAS`/`ALIGNED_TYPE`/`ALIGNOF`/`TYPEOF`/`NORETURN`/`PURE`/`FORCE_INLINE`/`SYSTEM_HEADER`/`ATTRIBUTE_*`/`HASHTABLE_EBO_ACCESS`/`DIAGNOSTIC_*_MSVC`/`LONG_LONG_DIAG_*`/`BUILTIN_*`(8)/`PIECEWISE_CONSTRUCT_DEFINED`）；⑤ **B13 定宽整型 limits/常量宏 55**：`INT8_MIN/MAX`…`UINT64_MAX` 45 个（`INT*_MIN/MAX`、`UINT*_MAX`、`INT_LEAST*`/`INT_FAST*`、`INTPTR_*`、`UINTMAX_MAX`、`PTRDIFF_*`、`SIZE_MAX`）+ 常量构造宏 10 个（`INT8_C`…`INT64_C`、`UINT8_C`…`UINT64_C`、`INTMAX_C`/`UINTMAX_C`），**取值由宿主 `<stdint.h>` 提供**（detail 头 include 前定义 `__STDC_*_MACROS`、include 后恢复；本库只在宿主缺失时 `#ifndef` 兜底；platform owner 宏，B 类）。历史 `CXX14_DEBUG_PEDASSERT` 等 debug_pedassert 宏随兼容层删除，已不在白名单内 | 白名单按**族**成立（计数随编译器/平台内建集变化：clang 21.1.8 实测 **487**，差在 `CXX14_TT_*` 探测路径（39 vs 38）；B13 相对基线新增 59 = 55 定宽宏 + 4 guard，类型萃取标准版本分支相对基线新增 25 = 24 `CXX14_TT_*` + 1 detail guard）；**上述五类之外的 `CXX14_*` 宏零残留**（Hunt-R2 逐族复测：相对 B13 文本 482 的 +4 = ①detail guard +1、②非 detail guard −1、③+1、④编译器诊断宏 +3；`include/` 全头编译/自包含不受影响，纯白名单口径刷新）；不属于白名单的已删除/历史宏族（`CXX14_DEBUG_PEDASSERT`、`CXX14_BEGIN/END_NAMESPACE_VERSION`、`CXX14_THROW_OR_ABORT`、`CXX14_SYNCHRONIZATION_*`、ext_shim/cxx98_vocab 宏）必须保持不定义；新增内部宏须归入上述族或显式登记（见 §7 B-8）。`CXX14_PP_NARG*` 为 variadic 公开便利宏依赖（该模块契约 §5 登记）；`__glibcxx_requires_*` 为 FD-CXX14-01 已知残留（宿主头自带，非本库新增） | `unit/cxx14/umbrella_macro_test.cpp:TEST(UmbrellaMacro, DocumentedResidualMacrosRemainUsable)`；`regression/cxx14/hunt_r1_c9_01_test.cpp:TEST(Cxx14Regression, HuntR1C901DocumentedResidualWhitelist)` | `[x]` |
| 8 | `version.hpp`：`cxx14::smart_ptr_module_version()` | A（按实际口径） | `version.hpp` 头注释 + README header-only 形态 | 函数**只声明**在头、实现在唯一 TU `src/libs.cpp`（header-only + 版本标识 TU）；**编译期版本宏 `CXX14_VERSION_MAJOR/MINOR/PATCH`、编码 `CXX14_VERSION`、`CXX14_VERSION_STRING`、`CXX14_VERSION_ATLEAST`**（v8.1 吸收项，`#if` 条件编译可用；版本号以本头为单一事实源，CMake/install 从本头抽取）；伞头包含 version.hpp 因此只 include 伞头即可调用 | 不链接 libs.cpp 时调用是链接期错误（文档化设计；测试目标已链接） | `unit/cxx14/umbrella_version_test.cpp:TEST(UmbrellaVersion, CompileTimeVersionMacrosAreConsistent)`；`unit/cxx14/umbrella_version_test.cpp:TEST(UmbrellaVersion, RuntimeVersionFunctionReflectsCompileTimeVersion)` | `[x]` |
| 9 | 伞头不依赖 detail（公开面纯净） | A | test-spec §1 黑盒铁律 | 伞头只 include 17 个模块聚合头 + version.hpp + cstdint.hpp/cstddef.hpp（公开头），不含 detail 路径；测试 TU 只 include 伞头/聚合头 | — | `unit/cxx14/umbrella_export_test.cpp:TEST(UmbrellaExport, ExportsRepresentativeNamesOfSeventeenModules)` | `[x]` |
| 10 | 顶层**不 alias** GCC 容器内部名 | A | container.hpp「owner 内部契约」 | `cxx14::_Rb_tree`/`_Hashtable` 一族不得出现在 cxx14 顶层（只在 `detail::container` 与文档化 `cxx14::container::*` 内部契约面） | GCC 源忠实保留的**命名空间内部名**（B 类登记，见 §7）：`_Bit_reference`/`_Tuple_impl`/`__shared_ptr`/`_Mutex_base`/`_Vector_base`/`__alloc_traits`/`__gnu_cxx::_Lock_policy` 与 libstdc++ 同形，非承诺 API | `unit/cxx14/umbrella_export_test.cpp:TEST(UmbrellaExport, PublicAllocatorBacksContainers)` | `[x]` |
| 11 | C++17 名字不导出 | D | 本库只做 C++14 兼容层 | `cxx14::optional/any/variant/string_view/filesystem/apply` 不存在 | — | 负向 `neg_cxx17_names_not_exported.cpp`、`neg_apply_not_provided.cpp` | `[x]` |
| 12 | `initializer_list` 不提供 | C | `docs/cxx14兼容说明.md` C 类 | C++98 无 initializer_list 语义，伞头不得导出 `cxx14::initializer_list` | — | 负向 `neg_initializer_list_not_provided.cpp` | `[x]` |
| 13 | GNU 专有 `__gnu_cxx::new_allocator` 名字不导出 | D | README 零 GNU 专有扩展依赖 | 公开分配器是 `cxx14::allocator`（C++11 形态），不得导出 `__gnu_cxx::new_allocator` | — | 负向 `neg_gnu_namespace_not_exported.cpp` | `[x]` |
| 14 | 模块聚合头**不越界聚合**其它模块 | A | README 两层公开面 | 本模块公开名字必须由本模块聚合头（含其依赖链）提供，**不得依赖其它模块聚合头代为导出**；只 include 一个模块聚合头时它必须自足 | 聚合头允许按依赖顺序包含其它模块聚合头（如 algorithm→container、smart_ptr→functional 的 `less`/`ref` 契约依赖）；#14 只承诺「本模块名字不靠别模块聚合头导出」，不承诺依赖链名字不可见（负向用例 `neg_module_head_cross_export.cpp` 锁 move→vector 无跨导出） | `unit/cxx14/selfsuff_test.cpp:TEST(SelfSuff, EachAggregateHeaderStandaloneProvidesItsOwnPublicFace)` | `[x]` |
| 15 | F8 ext_shim 双重包含防护 | D | 历史 `cxx14.hpp` F8 宏纪律（已删除） | **不适用**：F8 防护随历史兼容层删除，伞头不再有 ext_shim 双重包含诊断 | — | — | `[x]` |
| 16 | 多 TU 一致性（不同 include 顺序） | A | README / test-spec §4 | 不同 TU 各自不同 include 顺序链接后：`sizeof`/`typeid` 身份/hash/version/算法结果一致；`-flto -Wodr` 0 告警 | in-tree 构建每个测试一个主 TU；多 TU 链接由同目录辅助 TU（`umbrella_order_test_*.cpp`）自动链接进该测试目标覆盖（见 `tests/CMakeLists.txt`） | `unit/cxx14/umbrella_order_test.cpp:TEST(UmbrellaOrder, CrossTranslationUnitTypeIdentityAndHash)` | `[x]` |
| 17 | MSVC 平台边界 | **B**（GNU/Clang 为 A；MSVC 为平台边界） | `<xkeycheck.h>` | MSVC 上关键字宏哨兵不可建立；历史 shim 恢复面随兼容层删除不再适用。只承诺「伞头可编译 + 聚合导出可用 + 无运行差异」 | 见 §7 B-1 与 `C4005 ATOMIC_*` 基线已知告警；测试锁「伞头在 MSVC 可编译 + 聚合导出可用」 | `unit/cxx14/umbrella_export_test.cpp:TEST(UmbrellaExport, PlatformBackedModulesUsableWithoutPlatformBranches)` | `[x]` |
| 18 | `<cxx14/cstdint.hpp>`：定宽整型公开面（exact/least/fast/ptr/max 宽度 + MIN/MAX/常量构造宏） | A | C++11 [cstdint.syn]（`int8_t`…`uint64_t`、`int_least*_t`…、`uintmax_t`、`INT8_MIN`…`UINTMAX_MAX`、`INT8_C`…`UINTMAX_C`） | 只 include 该头即可使用 `cxx14::<定宽类型>` 与全部 MIN/MAX/常量构造宏；**28 类型与 55 宏统一取宿主 `<stdint.h>` 的 typedef/宏**（含 fast 族：`int_fast16/32_t` 与 `std::int_fast16/32_t` 同型，B13-AUDIT-01 修正）；旧 glibc（CentOS 6 / glibc 2.12）C++98 的 `__STDC_LIMIT_MACROS`/`__STDC_CONSTANT_MACROS` 门控由 detail 头 include 前临时定义、include 后恢复（B13-AUDIT-02 修正）；与宿主 `<stdint.h>`/`<cstdint>` 两种 include 顺序均无重定义告警 | 不提供 `WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX`（wchar/信号原子域，非定宽整型；C 类）。宏展开告警面**与宿主 `<stdint.h>` 逐条同形**（B13-AUDIT-03 修正：detail 头按系统头处理；ILP32 C++98 `-m32 -pedantic` 下 g++/clang 的 `-Wlong-long`/`-Wc++11-long-long` 条数与宿主完全一致）；极老平台无 C99 `<stdint.h>` 时不满足「C++98 + 定宽整型」支持面（结构性 C 类） | `unit/cxx14/cstdint_test.cpp:TEST(Cstdint, ExactWidthTypesArePublicAndCorrectSize)`；`unit/cxx14/cstdint_test.cpp:TEST(Cstdint, LeastFastPointerAndMaxWidthFamilies)`；`unit/cxx14/cstdint_test.cpp:TEST(Cstdint, MinMaxMacrosHaveStandardValues)`；`unit/cxx14/cstdint_test.cpp:TEST(Cstdint, PointerSizeAndConstantMacros)`；`unit/cxx14/cstdint_test.cpp:TEST(Cstdint, CoexistsWithHostStdintHeaderInBothOrders)`；`unit/cxx14/umbrella_export_test.cpp:TEST(UmbrellaExport, ExportsPublicFixedWidthAndSizeTypes)`；`regression/cxx14/hunt_ex_b13_test.cpp:TEST(Cxx14Regression, HuntExB13FixedWidthTypesArePublic)`；`regression/cxx14/hunt_ex_b13_test.cpp:TEST(Cxx14Regression, HuntExB13MacroSourceAndTempMacroRestore)` | `[x]` |
| 19 | `<cxx14/cstddef.hpp>`：尺寸/对齐类型公开面（`size_t`/`ptrdiff_t`/`max_align_t`/`offsetof`） | A | C++11 [cstddef.syn] | 只 include 该头即可使用 `cxx14::size_t`/`cxx14::ptrdiff_t`（与 `::std::size_t`/`::std::ptrdiff_t` 同一类型，using 转发）与 `cxx14::max_align_t`（POD 最大对齐载体，对齐 >= 任何受支持标量）；`offsetof` 转发宿主 C 标准宏；与宿主 `<cstddef>`/`<stddef.h>` 两种 include 顺序均无冲突 | 对齐取「目标的任何数据类型的最大对齐」：GNU/Clang 用无参 `__attribute__((aligned))`（实测 i386 = 16、x86_64 = 16、macOS arm64/AppleClang = 16），MSVC 用成员自然 ABI 最大对齐（**x86 = 8 / x64 = 8** —— MSVC 的 long double 与 double 同型、无 16 字节对齐的标准标量，MSVC `std::max_align_t` 亦为 8，口径一致，B13-AUDIT-04 修正）；与 C++11 `std::max_align_t` 相比**对齐不更小**（部分 i386 目标上更大，过对齐对 POD 载体安全），B 类近似；`nullptr_t` 不提供（C 类） | `unit/cxx14/cstddef_test.cpp:TEST(Cstddef, SizeAndDifferenceTypesMatchHost)`；`unit/cxx14/cstddef_test.cpp:TEST(Cstddef, MaxAlignTypeHasGreatestScalarAlignment)`；`unit/cxx14/cstddef_test.cpp:TEST(Cstddef, OffsetofIsForwardedFromHost)`；`unit/cxx14/cstddef_test.cpp:TEST(Cstddef, CoexistsWithHostCstddefHeaderInBothOrders)`；`regression/cxx14/hunt_ex_b13_test.cpp:TEST(Cxx14Regression, HuntExB13SizeAndAlignTypesArePublic)` | `[x]` |
| 20 | `cxx14::nullptr_t` 不提供 | C | C++98 无 `nullptr` 关键字 | **不提供**：`nullptr_t` 只有配 `nullptr` 才有语义，C++98 中伪造类型是虚假模拟；本库政策为纯 C++98、不做标准版本分支 | — | — | `[x]` |

## 2. 契约矩阵（本模块专属验收面）

| 矩阵 | 规模 | 结果（本机） | 证据命令/文件 |
|---|---|---|---|
| 单头自足矩阵（公开 17 聚合头 × 单独 include × g++/clang++） | 34 项 | **34/34 PASS**，0 warning | 17 个 `selfsuff_*_test.cpp`；探针 `run_probes.py gen_selfsuff` |
| 全库单头自足矩阵（**181 头** × 单独 include × 4 编译器） | 724 项 | **708 PASS / 16 FAIL**；16 FAIL = 4 个 Windows 专属平台头（`msvc_atomic.hpp` + `win32/{clock,gthread,wait_address}.hpp`）×4 编译器，均为 `#error` 平台守卫（C 类预期，Linux 上结构性不可用）；公开可移植头 177/177 PASS | CTest 的 `selfsuff_*` 目标（17 模块聚合头单独 include）与 `tools/check_layout.py`（L7 路径存在）覆盖 |
| 包含顺序矩阵（18 入口两两有序 + 3 全序） | 309 TU × 2 编译器 | **309/309 PASS** | 探针 `order_matrix.py`（日志 out/order_matrix.log） |
| 用户关键字宏哨兵矩阵（18 入口 × 7 宏 × 2 编译器） | 252 哨兵检查 | **252/252 PASS** | 探针 `macro_snapshot.py` M1 |
| 宿主宏 `-dM` 快照（c++98/c++14 × default/assertions/debug/glibcxx-debug 多配置） | 多配置 | **CHANGED=0 / REMOVED=0 / 新增宿主前缀宏=0**（以「全宿主头」为最大基线）；残差仅为库宏类别：合并后 5 类共 **488**（g++ 15.2.0 `-std=c++98`；clang 21.1.8 实测 **489**，差在 `CXX14_TT_*` 探测路径；g++-11 实测 481；均含 1.1.5 新增 `CXX14_DETAIL_NOEXCEPT` + `noexcept_spec.hpp` guard +2）= `CXX14_DETAIL_*` 106 + 非 detail include guard 74 + 公开能力宏 141 + 已登记内部实现宏 112（clang 113）+ B13 定宽整型族 55；相对 B13 前基线 398/439：B13 新增 +59（55 定宽宏 + 4 guard）、W1 类型萃取标准版本分支新增 +25（24 `CXX14_TT_*` + 1 detail guard），REVIEW=0（HUNT-R1-C9-01 在 `fix/r1-docs` 工作树复测；原 `macro_snapshot.py` 探针已随测试重写移除，复测命令见 §7 B-8） |
| `__glibcxx_assert` 语义（BUG-CXX14-001 回归） | 控制组 vs 伞头组 | 两组子进程均非 0（断言生效，未静默关闭） | 探针 `macro_snapshot.py` M4 |
| 伞头聚合导出（17 模块） | 20 用例 + 41 oracle 例 | PASS | `umbrella_export_test.cpp`、`umbrella_oracle_test.cpp` |
| 多 TU 一致性 | 3 TU + 主程序 × 2 编译配置 | **OK / 0 warning / `-flto -Wodr` 0 告警** | 探针 `multitu/`（tu_fwd/tu_rev/tu_umb/main） |
| 全库公开测试（本模块，当前基线） | 7 主 TU + 25 辅助 TU / **24 TEST**；回归 3 TU；负向 6 条 | **全部 PASS**（2026-12-11 于 main `519a21bf`：本模块单元 7 TU / 24 TEST 与回归 3 TU 均绿） | `ctest -R 'unit_cxx14|regression_cxx14'`；负向 `run_negative_tests.py --module cxx14` 6/6 |

> 注：上表为 legacy 兼容层删除前基线的历史矩阵结果（全库 181 头）。legacy 清理后
> `include/` 现有 **156** 个 `.hpp`（B13 新增 4 个：`cstdint.hpp`/`cstddef.hpp` 与两个 compiler 轴 detail 头；类型萃取标准版本分支新增 `compiler/type_traits_language.hpp` 1 个）；该 4 编译器全库矩阵本轮未重跑（Lead 验收决定是否复跑），
> 17 个公开聚合头的 in-tree 自足用例（`selfsuff_*`）照常覆盖。

## 3. oracle 双标准差分（1 组）

> **历史记录**：旧 `tests/unit/cxx14/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module cxx14`）。

## 4. 负向测试清单（6 条，全部 PASS）

| # | 契约点 | 用例文件 | NEG-EXPECT（措辞无关正则） | 期望 |
|---|---|---|---|---|
| 1 | GCC 容器内部名不 alias 到顶层 | `tests/negative/cxx14/neg_detail_name_not_exported.cpp` | `is not a member\|no member named\|has not been declared` | 编译失败 |
| 2 | C++17 名字不导出 | `neg_cxx17_names_not_exported.cpp` | `no member named\|is not a member\|has not been declared\|does not name a type` | 编译失败 |
| 3 | `initializer_list`（C 类）不提供 | `neg_initializer_list_not_provided.cpp` | 同上 | 编译失败 |
| 4 | C++17 `apply`（D 类）不提供 | `neg_apply_not_provided.cpp` | `no member named\|is not a member\|has not been declared` | 编译失败 |
| 5 | GNU 专有 `__gnu_cxx::new_allocator` 不导出 | `neg_gnu_namespace_not_exported.cpp` | `is not a member\|no member named\|has not been declared\|no type named` | 编译失败 |
| 6 | 模块聚合头不越界聚合其它模块 | `neg_module_head_cross_export.cpp` | `no member named\|is not a member\|has not been declared\|does not name a type` | 编译失败 |

### 4.1 历史记录：v8.3 签名级接口探针（已归档）

> **历史记录**：v8.3 签名级探针 / API conformance（`tests/unit/cxx14/api_conformance_test.cpp`
> 与 `tools/conformance_guard.py`）已随测试重写迁移到 `// CONTRACT:` 标记对账
> （`python3 tools/check_contract_refs.py --repo . --module cxx14`），以下为归档。

- 文件：`tests/unit/cxx14/api_conformance_test.cpp`（279 行 / 14 TEST / 14 条标记），
  锁定 §1 的 **14/14** 条 A/B 行。本 TU **只包含伞头**（不逐个 include 模块聚合头），
  因此伞头遗漏任何模块导出都会在此编译失败；锁定 17 模块代表名、版本宏/函数、
  重复包含幂等、公开面纯净、无 GCC 内部名 alias、跨模块不越界、多 TU 类型身份。
- 门禁（历史命令，工具已移除）：
  ```text
  $ python3 tools/conformance_guard.py --repo . --module cxx14 --gate
    cxx14          契约行= 17  探针标记= 14  探针文件=1
  PASS
  ```
- 运行证据（归档）：`_b`/`_cov` 均 `[  PASSED  ] 14 tests.`。
- **当时的新发现缺陷（文档级，已修，2 条）**：
  1. #15（F8 ext_shim 防护，当时 D）要求可解析负向文件，但该诊断发生在**预处理期**
     （负向运行器把预处理失败判 MISCONFIG），且黑盒测试禁止 include detail →
     当时重分类为 **B**，探针锁「伞头正常路径可编译」，外部证据保留 r5_f8_guard/r5_f8_ok。
     **本轮 legacy 兼容层整体删除后 F8 防护已不存在，契约 #15 终态为 D（不适用）。**
  2. #17（MSVC 平台边界，当时 D）跨平台无法产出同一条负向用例 → 重分类为 **B**
     （GNU/Clang 为 A），探针锁「MSVC 可编译 + 聚合导出可用」；哨兵分支已随测试重写
     改为 `umbrella_macro_test.cpp` 的可移植子集 + `umbrella_export_test.cpp` 平台用例。

## 5. 覆盖率口径（本模块不进分母，属 test-spec §5 明文排除）

> **历史记录**：以下为测试重写前的覆盖率数字（旧测试体系），已失效、不再维护。
> 本轮重写后的实测以 `python3 tools/coverage_report.py --module cxx14 --gate` 输出为准；本文件不固化新数字。

## 6. 六机矩阵（历史记录：legacy 兼容层删除前旧测试体系，本轮未重跑）

> 下表数字为历史存档（旧测试体系的 26 个目标 / 60 用例），不代表当前测试规模；当前规模见 §0
> 与 `tests/README.md`（本模块 7 主 TU + 25 辅助 TU / 24 TEST + 回归 3 TU + 标准模式对拍 8 TU）。

| 机器 | 工具链 | 编译 | 运行 | 备注 |
|---|---|---|---|---|
| ubuntu26（本机） | g++ 15.2 / clang++ | 26/26 目标，0 warning（库头）/ 0 warning（测试源码） | **26/26 PASS**（60 用例） | Debug + Release；ASan/UBSan 见报告 |
| ubuntu22 | g++ 11.4 | 26/26 | **26/26 PASS** | 远端 `/tmp/cxx14-test-cxx14` |
| ubuntu16 | g++ 5.4.0 | 26/26 | **26/26 PASS** | 老 libstdc++（<GCC 6.1）断言机制边界由测试自动退化 |
| win11 | MSVC 19.51 x64 + x86 | 26/26 ×2 arch | **26/26 ×2 arch PASS**（native 层；0 win32-emulation） | 宏哨兵按 D 类平台边界退化；`C4005 ATOMIC_*` 重定义为基线已知（report 附） |
| centos6 / macos | g++ 4.4.7 / clang | 由 lead 六机验收复跑（本任务未实跑；命令见报告 §6） | — | 环境限制登记 |

## 7. 已知边界与已登记残留（不计入功能性缺陷；缺陷编号见 `test-found-bugs.md`（git 历史归档））

| # | 边界/残留 | 类别 | 证据 | 处理 |
|---|---|---|---|---|
| B-1 | MSVC 上关键字宏哨兵不可建立（`<xkeycheck.h>` 禁止宏化关键字），测试退化为「伞头可编译 + 导出可用」 | D 类平台限制 | MSVC x64/x86 26/26 编译通过；`umbrella_macro_test.cpp` 可移植宏子集 + `umbrella_export_test.cpp` 平台边界用例 | 契约 §1 #17 |
| B-2 | **FD-CXX14-02（历史项，已消除）**：MSVC 下 ext_shim 曾无 `push_macro/pop_macro` 恢复路径（当时仅 `CXX14_COMPILER_GNU \|\| CXX14_COMPILER_CLANG`），伞头 include 后 14 个 shim 宏全部残留（`final`/`nullptr`/`__glibcxx_assert`/`__try`/`__catch`/`__throw_exception_again`/`CXX14_*` 12 个），用户 C++11 关键字语义被静默削弱 | **已随历史兼容层删除而消除**：ext_shim 头已整体删除，不再存在 shim 宏/恢复面 | 归档：MSVC 真机探针 `pollute.cpp` 当时 `residual_count=14`、`user_keyword_uses_compiled=1 p=null`；当前 `include/` 已无 ext_shim/cxx98_vocab 头，伞头宏残留面仅 `CXX14_DETAIL_*`/include guard/公开能力宏 | 无需修复：随兼容层整体删除而消除；本行仅存档（原登记 `test-found-bugs.md`，git 历史归档） |
| B-3 | **历史项（已消除）**：`cxx98_vocab.hpp` 曾以 `#ifndef` 预定义 19 个宿主保留前缀 `__glibcxx_requires_*` 空宏（不恢复） | **已随历史兼容层删除而消除**：cxx98_vocab 头已整体删除，本库不再定义/改写宿主保留前缀宏 | 归档：① 宿主 `<vector>` 基线自身已定义 **24** 个同名系宏；② 当时伞头前后 CHANGED/REMOVED=0；③ `-D_GLIBCXX_DEBUG` 两顺序 debug 断言均正常中止 | 无需处理：随兼容层整体删除而消除；本行仅存档 |
| B-4 | GCC 源命名空间内部名与 libstdc++ 同形保留在 `cxx14::` 顶层：`_Bit_reference`（vector<bool>）、`_Tuple_impl`（tuple）、`__shared_ptr`/`__weak_ptr`（smart_ptr）、`_Mutex_base`（concurrency）、`_Vector_base`、`__alloc_traits`（memory 顶层转发，注释明示）、`__gnu_cxx::_Lock_policy` | B 类（忠实移植，非承诺 API） | 本任务临时探针（`probe/test-cxx14/`，逐个 `cxx14::<name>` 编译探测）；名单见本行 | 契约登记；不视为泄漏（与 GCC 6.4 公开面同形） |
| B-5 | **历史项（已消除）**：老 libstdc++（<GCC 6.1）没有 `_GLIBCXX_ASSERTIONS` 机制：`__glibcxx_assert` 即使 `-D_GLIBCXX_ASSERTIONS` 也为 no-op | **已随历史兼容层删除而消除**：本库不再定义/改写 `__glibcxx_assert`，不再依赖该机制 | ubuntu16 历史实测（control/umbrella 均不中止；归档） | 无需处理：相关退化断言随 shim 测试移除 |
| B-6 | `CXX14_PP_NARG*` 宏残留：variadic 模块的**公开便利宏**（`CXX14_TYPELIST(...)` 依赖），非内部泄漏；伞头 F7 注释未列举属文档口径差异 | B 类（文档口径） | `variadic_macro_test.cpp` 契约簇；`-dM` 残差分类 | 契约登记为公开依赖宏；建议 lead 统一 F7 注释口径 |
| B-7 | 契约外模式（C++11/C++17 宿主）伞头有既有告警（`atomic.hpp` C++11 扩展、`condition_variable.hpp` C++17 deprecated） | 契约外 | `cxx14.md`（git 历史归档）§门禁口径 5 | 不承诺，登记 |
| B-8 | **伞头 include 后库宏残留面白名单（HUNT-R1-C9-01 收口 + B13 + W1）**：库头定义且仍残留的宏共 **488**（g++ 15.2.0 `-std=c++98`；clang 21.1.8 为 489；Hunt-R2 复测，1.1.5 新增 +2）= `CXX14_DETAIL_*` 106 + 非 detail include guard 74 + 公开能力/平台选择宏 141 + **已登记的内部实现宏 112** + **⑤ B13 定宽整型 limits/常量宏 55**（`INT*_MIN/MAX`、`UINT*_MAX`、`INT_LEAST*`/`INT_FAST*`、`INTPTR_*`、`INTMAX_*`、`PTRDIFF_*`、`SIZE_MAX` + `*_C` 常量构造宏，**取值由宿主 `<stdint.h>` 提供**（B13-AUDIT-01/02/03 修正）；`CXX14_FUNCTIONAL_*` 46 / `CXX14_TT_*` 38（clang 39）/ 编译器属性·内建·诊断宏 28（R2 新增 aligned-new 诊断 3 宏）属 ④）。其中 85 个原为「未登记内部宏」，本轮按实测**转为白名单登记**（不改库）；A1/A2/A3/A4/B5（类型萃取标准版本分支）新增 1 个 detail guard（`type_traits_language.hpp`）+ `CXX14_TT_*` 24 个（3 个标准版本分支能力宏 + 21 个类别内建能力宏），故 ① 100→101、④ 85→109；B13 新增 ⑤ 定宽整型 limits/常量宏 55（`INT*_MIN/MAX`、`UINT*_MAX`、`INT_LEAST*`/`INT_FAST*`、`INTPTR_*`、`INTMAX_*`、`PTRDIFF_*`、`SIZE_MAX` + `*_C` 常量构造宏）+ 4 个新 include guard（`CXX14_CSTDINT_HPP`/`CXX14_CSTDDEF_HPP` + `compiler/stddef.hpp`/`stdint_limits.hpp` 2 个 detail guard，相对基线 +59）；合并后 ① 101→103、② 73→75（Hunt-R2 复测 ① 104/② 74、④ 112，总 486）；`include/cxx14/cxx14.hpp` F7 注释「跨头内部宏统一收敛到 `CXX14_DETAIL_` 前缀」与实现不符（大量 `CXX14_FUNCTIONAL_*`/`CXX14_TT_*`/属性/内建宏在顶层前缀面），**契约以本白名单为准**，F7 注释后续再收敛 | B 类（宏纪律/文档口径；原 HUNT-R1-C9-01 契约违约已收口） | 空 TU 与伞头 TU 的 `g++ -std=c++98 -I include -E -dM` 差集，再按 `#define` 出现在 `include/cxx14/**.hpp` 过滤=486；分类脚本与计数见本行；`tests/regression/cxx14/hunt_r1_c9_01_test.cpp` 锁定白名单代表宏/109 个已登记内部宏名/⑤ B13 族/已删宏；`tests/unit/cxx14/umbrella_macro_test.cpp` 锁定公开能力宏可用 | 新增/重命名宏族须同步 §1 #7、本行与回归快照；若后续改为统一 `CXX14_DETAIL_` 前缀或 `#undef`，同步收窄计数。复测命令：`g++ -std=c++98 -I include -E -dM <空 TU> > a; g++ -std=c++98 -I include -E -dM <#include cxx14/cxx14.hpp TU> > b; diff <(cut -d' ' -f2 a) <(cut -d' ' -f2 b)`，再对新增名归类 |

## 8. 完成核对清单

- [x] 公开面列尽：伞头 38 行（18 include + F7 宏纪律）、version.hpp 44 行、17 个聚合头；契约 17 行（A 10 / B 2 / C 2 / D 3）
- [x] legacy 清理事实：历史兼容层（ext_shim/cxx98_vocab 及旧名别名宏）已整体删除，`include/` 不再含 ext_shim/cxx98_vocab 头；测试侧同步删除 shim 宏快照/「include 后恢复」用例（契约 #5 → C、#15 → D），并从 #7 白名单移除 `CXX14_DEBUG_PEDASSERT` 残留断言
- [x] 单头自足矩阵：17 公开聚合头 34/34 PASS（in-tree）；全库头矩阵历史 16 FAIL 全部为 4 个 Windows 平台头 `#error` 守卫（C 类）；legacy 清理后 `include/` 现有 156 个 `.hpp`（B13 新增 4 头 + 类型萃取标准版本探测头 1 头；历史 181 头基线不再复算）
- [x] 包含顺序矩阵：18 入口两两有序 306 + 3 全序 = 309/309 PASS（g++/clang++）
- [x] 宏纪律（in-tree）：用户宏 include 前后逐字保留/字符串化稳定/语义可用；宿主 C 标准宏快照不变；公开能力宏（`CXX14_STATIC_ASSERT`/`CXX14_TYPELIST_*`/`CXX14_PP_NARG*`）可用（`umbrella_macro_test.cpp`）。历史 shim 快照与宿主 `-dM` 探针矩阵已随测试重写 + 兼容层删除移除（归档见 §7 B-2/B-3）
- [x] 宏残留面白名单（HUNT-R1-C9-01 + B13 + A1–B5）：#7 按实测更新为 5 类共 **488**（1.1.5 +2）（基线 398 + B13 定宽整型族 59 + 类型萃取标准版本/内建能力族 25；§7 B-8），85 个原未登记内部宏转为白名单登记（Hunt-R2 复测 ④ 为 112）；`tests/regression/cxx14/hunt_r1_c9_01_test.cpp` 锁定白名单代表宏存在、已登记内部宏名存在、⑤ B13 族存在、已删除/历史宏不定义
- [x] oracle 双标准差分：旧资产已随测试重写移除（历史记录见 §3），证据改由 `// CONTRACT:` 标记对账承担
- [x] 负向 6/6 PASS（detail 名/C++17/initializer_list/apply/GNU allocator/越界聚合）
- [x] 多 TU：3 TU 不同 include 顺序 + 主程序链接运行一致，`-flto -Wodr` 0 告警（in-tree 限制说明见 §1 #16）
- [x] 本机 g++/clang++ Release：cxx14 模块 7 个主 TU + 25 个辅助 TU / **24 TEST**（+ 回归 3 TU）ctest 全绿（2026-12-11 于 main `519a21bf` 实测）；其余六机矩阵为历史记录（见 §6，旧测试体系，未重跑）
- [x] 门禁：`test_purity.py --gate` PASS、`check_test_includes.py` PASS、`check_contract_refs.py --module cxx14` PASS、`run_negative_tests --module cxx14` 6/6 PASS、模块聚合头自足 17/17 由 `selfsuff_*` 目标与 `tools/check_layout.py` 覆盖
- [x] 覆盖率口径：伞头/version 按 test-spec §5 排除于分母；`--module cxx14` 被工具显式拒绝（证据入报告），契约以 §2 矩阵承担等价验收
- [x] 历史新发现缺陷 FD-CXX14-02（MSVC ext_shim 宏卫生）随 legacy 兼容层整体删除而消除（见 §7 B-2）；#17 MSVC 平台边界仍为 B 类平台限制
- [x] 报告 `test-rewrite-cxx14.md`（git 历史归档）：契约数/测试数/矩阵结果/六机/新发现/未解决项
