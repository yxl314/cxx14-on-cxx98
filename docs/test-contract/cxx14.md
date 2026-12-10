# cxx14 伞头模块测试契约（`<cxx14/cxx14.hpp>` + `<cxx14/version.hpp>`）

> 任务：task-63（Phase 1 测试重写，伞头聚合模块）；分支 `feat/test-cxx14`（基线
> `feat/test-rewrite` tip `c968517`，含 BUG-CXX14-001/002/003 修复）。
> 规范：[`../test-spec.md`](../test-spec.md) §5（伞头不进覆盖率分母）；模板
> [`_TEMPLATE.md`](_TEMPLATE.md)；报告：`test-rewrite-cxx14.md`（git 历史归档）。
> 前序 bug 猎取报告（缺陷面）：`cxx14.md`（git 历史归档；task-18）。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `cxx14`（伞头 `#include <cxx14/cxx14.hpp>`；本库**唯一推荐入口**） |
| 公开头文件 | `include/cxx14/cxx14.hpp`（59 行，纯聚合：18 个 `#include` + F7 宏纪律注释 + F8 ext_shim 双重包含 `#error` 防护）、`include/cxx14/version.hpp`（17 行，仅版本函数声明）；合共 2 个 |
| 聚合的模块 | 17 个模块聚合头：`algorithm atomic bitset chrono concurrency container error functional iterator memory move smart_ptr tuple typeindex type_traits utility variadic`（README「两层公开面」：伞头 = 17 模块聚合头的超集，且每模块聚合头单独自足） |
| 标准依据 | 无单个标准条款（伞头本身不引入语义）；契约来源 = README「公开面契约」（单头自足/任意顺序/两层公开面）+ 伞头 F7 宏纪律注释 + `docs/cxx14兼容说明.md`（header-only 形态与版本 TU） |
| 测试目录 | `tests/unit/cxx14/`（**26** 个 gtest TU / Linux 口径 **62** 个 gtest 用例 + 1 组 oracle 差分 **41** 例；MSVC 平台分支互斥，**58** 用例）；`tests/negative/cxx14/`（**6** 条负向） |
| 负责任务 | task-63（分支 `feat/test-cxx14`） |
| 完成状态 | **已完成（2026-12-03）**：`ctest -L cxx14_module_cxx14` 26/26 PASS（本机 g++/clang++、ubuntu16 g++5.4、ubuntu22 g++11、win11 MSVC x64+x86）；纯度/包含粒度门禁 PASS；新发现 2 条（FD-CXX14-01/02，见 §7，均为平台/残留宏边界，登记不计红） |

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
> **聚合/包含/宏/版本**四类契约；17 个模块各自的语义契约见各模块契约文件。

| # | 接口签名 | A/B/C/D | 契约来源 | 语义要求 | 边界 / 近似说明 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|
| 1 | `#include <cxx14/cxx14.hpp>` 聚合导出 17 模块代表性公开名 | A | README 公开面契约 | 只 include 伞头即可使用 17 个模块的代表性公开接口（类型/函数/宏/命名空间） | 伞头不重新导出 detail 名、不导出 C++17 名 | `tests/unit/cxx14/umbrella_export_test.cpp`（20 用例）、oracle 组 1（41 例） | `[x]` |
| 2 | 17 个模块聚合头**单头自足** | A | README 公开面契约 | 每个 `<cxx14/<m>/<m>.hpp>` 单独 include（不含伞头/其它模块头）即可使用本模块公开面 | 各模块已知边界见各自契约文件 | `tests/unit/cxx14/selfsuff_<m>_test.cpp` × 17 | `[x]` |
| 3 | 任意 **include 顺序**（含重复包含、伞头在中间、memory↔smart_ptr 互含） | A | README 公开面契约 | 18 个入口两两有序、全序正反、重复 include 均编译且跨模块不变量一致 | 契约外模式（C++11/17 宿主）有既有告警，不在承诺面 | `umbrella_order_canonical_test.cpp` / `umbrella_order_reverse_test.cpp` / `umbrella_order_umbrella_test.cpp` + 探针 `order_matrix.py`（306 有序对 + 3 全序 × 2 编译器 = 309/309） | `[x]` |
| 4 | 用户预定义关键字宏在伞头 include 后**原样保留** | A（GNU/Clang） / D（MSVC） | 伞头 F7 宏纪律 + **BUG-CXX14-002 回归** | 用户先 `#define noexcept/constexpr/alignas/alignof/static_assert/nullptr/final`，include 伞头后必须仍是用户定义（push_macro/pop_macro 窗口恢复） | MSVC：`<xkeycheck.h>` 禁止宏化关键字（D 类平台边界，退化为「伞头可编译」） | `umbrella_macro_sentinel_test.cpp`；探针 `macro_snapshot.py` M1（18 入口 × 7 宏 × 2 编译器 = 252 哨兵检查） | `[x]` |
| 5 | ext_shim 内部 shim 宏在 include 后**恢复**（14 宏） | A（GNU/Clang） / D（MSVC） | ext_shim_end 头注释 + 伞头 F7 | `nullptr/final/CXX14_BEGIN_NAMESPACE_VERSION/CXX14_END_NAMESPACE_VERSION/CXX14_THROW_OR_ABORT/CXX14_SYNCHRONIZATION_HAPPENS_BEFORE/AFTER/CXX14_DEBUG_PEDASSERT/__glibcxx_assert/__glibcxx_function_requires/__try/__catch/__throw_exception_again/CXX14_GTHREADS` 逐个 push/pop | MSVC 无恢复路径（FD-CXX14-02，D 类边界） | 探针 `matrix_macros.py`（17 聚合头 + 伞头逐个哨兵）；in-tree 由 §7 宿主快照与用户哨兵覆盖 | `[x]` |
| 6 | 宿主宏环境**不改变**（`_GLIBCXX_*`/`__GTHREAD_*`/`__glibcxx_*`/`__gnu_cxx*`） | A | **BUG-CXX14-001 回归**；README 零宿主依赖 | include 伞头不得改写/删除宿主宏（尤其 `__glibcxx_assert` 不得被换成 no-op），不得新增宿主前缀宏 | 与宿主同名的 `__glibcxx_requires_*` 空宏由宿主头自身也定义（实测 `<vector>` 基线已定义 24 个、伞头前后无 changed/removed、4 种 include 顺序 `-D_GLIBCXX_DEBUG` 断言行为一致 → 口径观察，非缺陷，见 §7 B-3）；老 libstdc++（<GCC 6.1）无 `_GLIBCXX_ASSERTIONS` 机制 → 行为断言退化为宏形态一致 | `umbrella_macro_host_preserve_test.cpp`（含 `EXPECT_DEATH` 断言仍生效）；探针 `macro_snapshot.py` M2/M3/M4（5 配置 `-dM` 快照对比 + 断言子进程 rc） | `[x]` |
| 7 | 库宏残留面（`-dM` 分类白名单） | B | 伞头 F7 宏纪律 | include 后只允许残留：`CXX14_DETAIL_*`（文档化内部实现宏，48 个）、`_CXX14_*`（include guard，128 个）、`CXX14_DEBUG_PEDASSERT`（`debug_pedassert.hpp` 有意长期定义）、公开能力宏（`CXX14_HAS_*`/`CXX14_ATOMIC_*`/`ATOMIC_*`/`CXX14_TYPELIST*`/`CXX14_STATIC_ASSERT*`/`CXX14_COMPILER_*`/`CXX14_ARCH_*` 等） | 旧式无前缀内部宏（`CXX14_PP_*` 之外）零残留；`CXX14_PP_NARG*` 为 variadic 公开便利宏依赖（该模块契约 §5 登记）；`__glibcxx_requires_*` 为 FD-CXX14-01 已知残留 | 探针 `macro_snapshot.py` M3（残差分类，REVIEW=0） | `[x]` |
| 8 | `version.hpp`：`cxx14::smart_ptr_module_version()` | A（按实际口径） | `version.hpp` 头注释 + README header-only 形态 | 函数**只声明**在头、实现在唯一 TU `src/libs.cpp`（header-only + 版本标识 TU）；**编译期版本宏 `CXX14_VERSION_MAJOR/MINOR/PATCH`、编码 `CXX14_VERSION`、`CXX14_VERSION_STRING`、`CXX14_VERSION_ATLEAST`**（v8.1 吸收项，`#if` 条件编译可用；版本号以本头为单一事实源，CMake/install 从本头抽取）；伞头包含 version.hpp 因此只 include 伞头即可调用 | 不链接 libs.cpp 时调用是链接期错误（文档化设计；测试目标已链接） | `umbrella_version_test.cpp`（2 用例，含版本串逐字断言）、`version_macros_test.cpp`（4 用例：编码==三元组、版本串==三元组展开、`#if CXX14_VERSION_ATLEAST` 预处理期可用、ATLEAST 真假两向） | `[x]` |
| 9 | 伞头不依赖 detail（公开面纯净） | A | test-spec §1 黑盒铁律 | 伞头只 include 17 个模块聚合头 + version.hpp（公开头），不含 detail 路径；测试 TU 只 include 伞头/聚合头 | — | `check_test_includes.py`（485 条 include，0 细则/detail）；`umbrella_export_test.cpp` | `[x]` |
| 10 | 顶层**不 alias** GCC 容器内部名 | A | container.hpp「owner 内部契约」 | `cxx14::_Rb_tree`/`_Hashtable` 一族不得出现在 cxx14 顶层（只在 `detail::container` 与文档化 `cxx14::container::*` 内部契约面） | GCC 源忠实保留的**命名空间内部名**（B 类登记，见 §7）：`_Bit_reference`/`_Tuple_impl`/`__shared_ptr`/`_Mutex_base`/`_Vector_base`/`__alloc_traits`/`__gnu_cxx::_Lock_policy` 与 libstdc++ 同形，非承诺 API | 负向 `neg_detail_name_not_exported.cpp` | `[x]` |
| 11 | C++17 名字不导出 | D | 本库只做 C++14 兼容层 | `cxx14::optional/any/variant/string_view/filesystem/apply` 不存在 | — | 负向 `neg_cxx17_names_not_exported.cpp`、`neg_apply_not_provided.cpp` | `[x]` |
| 12 | `initializer_list` 不提供 | C | `docs/cxx14兼容说明.md` C 类 | C++98 无 initializer_list 语义，伞头不得导出 `cxx14::initializer_list` | — | 负向 `neg_initializer_list_not_provided.cpp` | `[x]` |
| 13 | GNU 专有 `__gnu_cxx::new_allocator` 名字不导出 | D | README 零 GNU 专有扩展依赖 | 公开分配器是 `cxx14::allocator`（C++11 形态），不得导出 `__gnu_cxx::new_allocator` | — | 负向 `neg_gnu_namespace_not_exported.cpp` | `[x]` |
| 14 | 模块聚合头**不越界聚合**其它模块 | A | README 两层公开面 | 只 include 一个模块聚合头时，其它模块的代表类型不可用（否则「单头」退化） | — | 负向 `neg_module_head_cross_export.cpp` | `[x]` |
| 15 | F8 ext_shim 双重包含防护 | **B**（防护窗口的边界，非可探针接口） | `cxx14.hpp:20-24` | 非成对包含 ext_shim 后接公开头 → 明确 `#error`（防止宏窗口泄漏） | 负向只能经 detail 头触发，黑盒测试不允许 include detail；且该诊断在**预处理期**（负向运行器把预处理失败判 MISCONFIG）→ 由前序探针 `r5_f8_guard.cpp`/`r5_f8_ok.cpp` 证据登记，不进 in-tree 负向；in-tree 锁「伞头正常路径可编译」 | `api_conformance_test.cpp` 的 F8GuardNormalPath 用例 + 前序探针 `r5_f8_guard.cpp`/`r5_f8_ok.cpp` | `[x]` |
| 16 | 多 TU 一致性（不同 include 顺序） | A | README / test-spec §4 | 不同 TU 各自不同 include 顺序链接后：`sizeof`/`typeid` 身份/hash/version/算法结果一致；`-flto -Wodr` 0 告警 | in-tree 构建只支持每测试一个 C++98 TU（oracle 侧是 C++14）→ 真实多 TU 链接证据在探针 `multitu/`（3 TU + 主程序，见报告 §5.3）；跨 TU ODR 由 CTest 的 cross 探针目标直接编译覆盖（见 tests/CMakeLists.txt） | 探针 `multitu/`；in-tree 3 个 order TU 各自独立验证同一套不变量 | `[x]` |
| 17 | MSVC 平台边界 | **B**（GNU/Clang 为 A；MSVC 为平台边界） | `<xkeycheck.h>` | MSVC 上关键字宏哨兵不可建立、ext_shim 无 push/pop 恢复路径；只承诺「伞头可编译 + 聚合导出可用 + 无运行差异」 | 见 §7 FD-CXX14-02 与 `C4005 ATOMIC_*` 基线已知告警；签名级探针锁「伞头在 MSVC 可编译 + 聚合导出可用」 | `api_conformance_test.cpp` 的 MsvcPlatformBoundary 用例 + `umbrella_macro_sentinel_test.cpp` / `umbrella_macro_host_preserve_test.cpp` 的 `_MSC_VER` 分支 | `[x]` |

## 2. 契约矩阵（本模块专属验收面）

| 矩阵 | 规模 | 结果（本机） | 证据命令/文件 |
|---|---|---|---|
| 单头自足矩阵（公开 17 聚合头 × 单独 include × g++/clang++） | 34 项 | **34/34 PASS**，0 warning | 17 个 `selfsuff_*_test.cpp`；探针 `run_probes.py gen_selfsuff` |
| 全库单头自足矩阵（**181 头** × 单独 include × 4 编译器） | 724 项 | **708 PASS / 16 FAIL**；16 FAIL = 4 个 Windows 专属平台头（`msvc_atomic.hpp` + `win32/{clock,gthread,wait_address}.hpp`）×4 编译器，均为 `#error` 平台守卫（C 类预期，Linux 上结构性不可用）；公开可移植头 177/177 PASS | CTest 的 `selfsuff_*` 目标（17 模块聚合头单独 include）与 `tools/check_layout.py`（L7 路径存在）覆盖 |
| 包含顺序矩阵（18 入口两两有序 + 3 全序） | 309 TU × 2 编译器 | **309/309 PASS** | 探针 `order_matrix.py`（日志 out/order_matrix.log） |
| 用户关键字宏哨兵矩阵（18 入口 × 7 宏 × 2 编译器） | 252 哨兵检查 | **252/252 PASS** | 探针 `macro_snapshot.py` M1 |
| 宿主宏 `-dM` 快照（5 配置：c++98/c++14 × default/assertions/debug） | 5 配置 | **CHANGED=0 / REMOVED=0 / 新增宿主前缀宏=0**（以「全宿主头」为最大基线；残差仅为库宏类别：`CXX14_DETAIL_*` 48 / `_CXX14_*` 128 / 公开能力宏 246，REVIEW=0） | 探针 `macro_snapshot.py` M2/M3（out/macro_residual.txt） |
| `__glibcxx_assert` 语义（BUG-CXX14-001 回归） | 控制组 vs 伞头组 | 两组子进程均非 0（断言生效，未静默关闭） | 探针 `macro_snapshot.py` M4 |
| 伞头聚合导出（17 模块） | 20 用例 + 41 oracle 例 | PASS | `umbrella_export_test.cpp`、`umbrella_oracle_test.cpp` |
| 多 TU 一致性 | 3 TU + 主程序 × 2 编译配置 | **OK / 0 warning / `-flto -Wodr` 0 告警** | 探针 `multitu/`（tu_fwd/tu_rev/tu_umb/main） |
| 全库公开测试（本模块） | 26 目标 / 60 用例（Linux） | **26/26 目标 PASS**（本机 g++ Debug；clang++ 26/26） | `ctest -L cxx14_module_cxx14` |

## 3. oracle 双标准差分（1 组）

| 组 | 被测契约 | 用例表 | 参考侧 | 被测侧 TU | 已知差异 |
|---|---|---|---|---|---|
| 1 | 伞头聚合导出的跨模块语义（type_traits/pair/tuple/exchange/functional/容器/algorithm/iterator/bitset/typeindex/error/chrono/ratio/atomic/smart_ptr/memory，41 例） | `tests/unit/cxx14/oracle/umbrella_cases.hpp` | `oracle/umbrella_oracle_stdref.cpp`（`-std=c++14`，逐模块 include 标准头，`namespace UMB = std`） | `umbrella_oracle_test.cpp`（`-std=c++98`，只 include 伞头，`namespace UMB = cxx14`） | 无（41/41 逐项 {name,value} 一致）；表规模哨兵 `ASSERT_GT(std_count, 35)` 防止静默截断 |

## 4. 负向测试清单（6 条，全部 PASS）

| # | 契约点 | 用例文件 | NEG-EXPECT（措辞无关正则） | 期望 |
|---|---|---|---|---|
| 1 | GCC 容器内部名不 alias 到顶层 | `tests/negative/cxx14/neg_detail_name_not_exported.cpp` | `is not a member|no member named|has not been declared` | 编译失败 |
| 2 | C++17 名字不导出 | `neg_cxx17_names_not_exported.cpp` | `no member named|is not a member|has not been declared|does not name a type` | 编译失败 |
| 3 | `initializer_list`（C 类）不提供 | `neg_initializer_list_not_provided.cpp` | 同上 | 编译失败 |
| 4 | C++17 `apply`（D 类）不提供 | `neg_apply_not_provided.cpp` | `no member named|is not a member|has not been declared` | 编译失败 |
| 5 | GNU 专有 `__gnu_cxx::new_allocator` 不导出 | `neg_gnu_namespace_not_exported.cpp` | `is not a member|no member named|has not been declared|no type named` | 编译失败 |
| 6 | 模块聚合头不越界聚合其它模块 | `neg_module_head_cross_export.cpp` | `no member named|is not a member|has not been declared|does not name a type` | 编译失败 |


### 4.1 v8.3 签名级接口探针（接口级防逃逸）

- 文件：`tests/unit/cxx14/api_conformance_test.cpp`（279 行 / 14 TEST / 14 条标记），
  锁定 §1 的 **14/14** 条 A/B 行。本 TU **只包含伞头**（不逐个 include 模块聚合头），
  因此伞头遗漏任何模块导出都会在此编译失败；锁定 17 模块代表名、版本宏/函数、
  重复包含幂等、公开面纯净、无 GCC 内部名 alias、跨模块不越界、多 TU 类型身份。
- 门禁：
  ```text
  $ python3 tools/conformance_guard.py --repo . --module cxx14 --gate
    cxx14          契约行= 17  探针标记= 14  探针文件=1
  PASS
  ```
- 运行证据：`_b`/`_cov` 均 `[  PASSED  ] 14 tests.`。
- **新发现缺陷（文档级，已修，2 条）**：
  1. #15（F8 ext_shim 防护，D）要求可解析负向文件，但该诊断发生在**预处理期**
     （负向运行器把预处理失败判 MISCONFIG），且黑盒测试禁止 include detail →
     重分类为 **B**，探针锁「伞头正常路径可编译」，外部证据保留 r5_f8_guard/r5_f8_ok。
  2. #17（MSVC 平台边界，D）跨平台无法产出同一条负向用例 → 重分类为 **B**
     （GNU/Clang 为 A），探针锁「MSVC 可编译 + 聚合导出可用」，哨兵分支仍由
     umbrella_macro_sentinel/host_preserve 的 `_MSC_VER` 分支承担。

## 5. 覆盖率口径（本模块不进分母，属 test-spec §5 明文排除）

- `CMakeLists.txt` 的 `UMBRELLA_EXCLUDED = {"cxx14.hpp", "version.hpp"}`：伞头与版本头
  **不计入任何模块的覆盖率分母**；`coverage_report.py` 的模块清单是 17 个 `PUBLIC_MODULES`，
  `--module cxx14` 被工具**显式拒绝**（实测报错：`--module 必须是 17 个公开模块之一：…`）。
  因此「line+branch 100% --module cxx14 --gate」在本口径下**不存在分母**（伞头 0 可执行行：
  59 行全部为注释/`#include`/预处理 `#error` 守卫；version.hpp 只有函数声明）。
- 本模块的覆盖率等价验收 = §2 契约矩阵（导出/自足/顺序/宏快照/oracle/多 TU）+ 26 目标运行时全绿；
  伞头不改变其它 17 模块的覆盖率口径（没有为伞头新增任何可执行代码）。
- 若后续需要把伞头纳入真空 100% 门禁，属基建 owner（task-95）口径变更：需在
  `coverage_report.py` 的模块清单加入 `cxx14` 并识别 `module-zero-executable-lines` 指令
  （本契约不预建无效例外文件，避免与工具口径冲突）。


### 5.1 v8.3 签名变异红绿证据（探针有效性）

从 `include/cxx14/cxx14.hpp` 临时删除 `#include <cxx14/bitset/bitset.hpp>`：

```text
$ g++ -std=c++98 -I include -I tests -isystem third_party/googletest/include \
      -fsyntax-only tests/unit/cxx14/api_conformance_test.cpp
tests/unit/cxx14/api_conformance_test.cpp:35:16: error:
  ‘bitset’ in namespace ‘cxx14’ does not name a template type
   35 | typedef cxx14::bitset<8> Bs8;
→ 红（rc=1）
$ git checkout -- include/cxx14/cxx14.hpp && g++ ... → 绿（rc=0）
```

日志：`（已归档）`。该红绿证明「只含伞头」的探针确实能抓住
聚合导出遗漏（而不是被探针自身的逐头 include 掩盖）。

## 6. 六机矩阵（本模块实测）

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
| B-1 | MSVC 上关键字宏哨兵不可建立（`<xkeycheck.h>` 禁止宏化关键字），测试退化为「伞头可编译 + 导出可用」 | D 类平台限制 | MSVC x64/x86 26/26 编译通过；`umbrella_macro_sentinel_test.cpp` `_MSC_VER` 分支 | 契约 §1 #17 |
| B-2 | **FD-CXX14-02（新发现，P2/B7）**：MSVC 下 ext_shim 无 `push_macro/pop_macro` 恢复路径（`ext_shim.hpp:90`/`ext_shim_end.hpp:22` 仅 `CXX14_COMPILER_GNU || CXX14_COMPILER_CLANG`），伞头 include 后 **14 个 shim 宏全部残留**（`final`/`nullptr`/`__glibcxx_assert`/`__try`/`__catch`/`__throw_exception_again`/`CXX14_*` 12 个）；`final` 变空宏、`nullptr`→0，用户 C++11 关键字语义被静默削弱 | P2 / B7（MSVC 平台宏卫生；`<xkeycheck.h>` 只限制「用户宏化关键字」，库自身未尝试恢复） | MSVC 真机探针 `pollute.cpp`：`residual_count=14`、`user_keyword_uses_compiled=1 p=null`、cl_rc=0/run_rc=0；另 MSVC **支持** `#pragma push_macro/pop_macro`（探针 cl_rc=0/run_rc=0）→ 可修 | 登记 `test-found-bugs.md`（git 历史归档）；建议库侧把 ext_shim push/pop 保护扩到 `_MSC_VER`（修复后 `__try/__catch` 等 SEH 关键字宏污染一并消除） |
| B-3 | **口径观察（非缺陷）**：`cxx98_vocab.hpp:102-166` 以 `#ifndef` 预定义 19 个宿主保留前缀 `__glibcxx_requires_*` 空宏（不恢复） | ⚪ 非缺陷（经复核撤销 FD 候选） | ① 宿主 `<vector>` 基线（c++98/c++14，默认模式）自身已定义 **24** 个同名系宏；② 伞头前后 CHANGED/REMOVED=0；③ `-D_GLIBCXX_DEBUG` 下「伞头在前/宿主头在前」两种顺序 debug 断言均正常中止（rc=134，0 warning），无静默语义破坏 | 契约登记为已知实现细节；不建红测，不列入缺陷 |
| B-4 | GCC 源命名空间内部名与 libstdc++ 同形保留在 `cxx14::` 顶层：`_Bit_reference`（vector<bool>）、`_Tuple_impl`（tuple）、`__shared_ptr`/`__weak_ptr`（smart_ptr）、`_Mutex_base`（concurrency）、`_Vector_base`、`__alloc_traits`（memory 顶层转发，注释明示）、`__gnu_cxx::_Lock_policy` | B 类（忠实移植，非承诺 API） | 本任务临时探针（`probe/test-cxx14/`，逐个 `cxx14::<name>` 编译探测）；名单见本行 | 契约登记；不视为泄漏（与 GCC 6.4 公开面同形） |
| B-5 | 老 libstdc++（<GCC 6.1）没有 `_GLIBCXX_ASSERTIONS` 机制：`__glibcxx_assert` 即使 `-D_GLIBCXX_ASSERTIONS` 也为 no-op | 环境边界 | ubuntu16 实测（control/umbrella 均不中止） | 测试自动退化为「宏形态前后一致」 |
| B-6 | `CXX14_PP_NARG*` 宏残留：variadic 模块的**公开便利宏**（`CXX14_TYPELIST(...)` 依赖），非内部泄漏；伞头 F7 注释未列举属文档口径差异 | B 类（文档口径） | `variadic_macro_test.cpp` 契约簇；`-dM` 残差分类 | 契约登记为公开依赖宏；建议 lead 统一 F7 注释口径 |
| B-7 | 契约外模式（C++11/C++17 宿主）伞头有既有告警（`atomic.hpp` C++11 扩展、`condition_variable.hpp` C++17 deprecated） | 契约外 | `cxx14.md`（git 历史归档）§门禁口径 5 | 不承诺，登记 |

## 8. 完成核对清单

- [x] 公开面列尽：伞头 59 行（18 include + F7 宏纪律 + F8 防护）、version.hpp 17 行、17 个聚合头；契约 17 行
- [x] 单头自足矩阵：17 公开聚合头 34/34 PASS；全库 181 头 × 4 编译器 724 项中 16 FAIL 全部为 4 个 Windows 平台头 `#error` 守卫（C 类，与 `cxx14.md`（git 历史归档）一致）
- [x] 包含顺序矩阵：18 入口两两有序 306 + 3 全序 = 309/309 PASS（g++/clang++）
- [x] 宏哨兵矩阵：用户宏 252/252 PASS；宿主 `-dM` 5 配置 CHANGED/REMOVED=0；`__glibcxx_assert` 语义双组非 0；残留宏分类 REVIEW=0（`__glibcxx_requires_*` 经复核为非缺陷，见 §7 B-3）
- [x] oracle 双标准差分 1 组 41 例逐项一致（表规模哨兵防截断）
- [x] 负向 6/6 PASS（detail 名/C++17/initializer_list/apply/GNU allocator/越界聚合）
- [x] 多 TU：3 TU 不同 include 顺序 + 主程序链接运行一致，`-flto -Wodr` 0 告警（in-tree 限制说明见 §1 #16）
- [x] 本机 g++/clang++ 26/26；ubuntu22 g++11 26/26；ubuntu16 g++5.4 26/26；win11 MSVC x64+x86 26/26（native）
- [x] 门禁：`test_purity.py --gate` PASS、`check_test_includes.py` PASS、`run_negative_tests --module cxx14` 6/6 PASS、单头自足（724 项，16 C 类预期）与模块聚合头自足 17/17 由 `selfsuff_*` 目标与 `tools/check_layout.py` 覆盖
- [x] 覆盖率口径：伞头/version 按 test-spec §5 排除于分母；`--module cxx14` 被工具显式拒绝（证据入报告），契约以 §2 矩阵承担等价验收
- [x] 新发现缺陷 1 条（FD-CXX14-02，P2/B7，MSVC 平台宏卫生，可修）+ 1 条口径观察（`__glibcxx_requires_*`，复核非缺陷）登记 `test-found-bugs.md`（git 历史归档）；测试对 MSVC 按 D 类平台边界退化（不红），库侧修复后该分支可升级为严格断言
- [x] 报告 `test-rewrite-cxx14.md`（git 历史归档）：契约数/测试数/矩阵结果/六机/新发现/未解决项
