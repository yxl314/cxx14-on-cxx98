# cstdint 模块 1.1.9 审查报告（声明 / 链接 / ODR）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.9（声明与链接 / ODR：`static`/`inline`/`friend`/`using`/默认实参/hidden friend/`extern`/`extern "C"`/`extern template`/显式实例化/匿名命名空间/静态数据成员类外定义/占位符外部链接/跨 TU 实体唯一性与类型身份） |
| 模块 | cstdint（公开头 `include/cxx14/cstdint.hpp` 100 行 + 类型/宏实现头 `include/cxx14/detail/platform/compiler/stdint.hpp` 98 行、`stdint_limits.hpp` 439 行；**库改动 0 行**：1.1.9 未发现 P0/P1 需改源码；新增 2-TU ODR 测试 2 组 4 TU / 7 TEST、`NEG-STD: c++14` 负向 3 条；契约增量以交接文本提交（`docs/test-contract/cxx14.md` 属 task-236/lead 写域，按既有协调未直接改）；新增本报告；共享平台头只读未改） |
| 任务 | `task-230`（1.1.9 模块队列；owner `w118b-4`） |
| 分支 / 基线提交 | `ver119/integration` @ `a1a2f52a`（起点；共享工作区 `/home/wpx/桌面/tmp/cxx14-111-base` 含 lead/T0/T1 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未 push / 未 ssh） |
| 审查日期 | 2026-12-23 |
| 结论 | **P0 = 0**（28 个类型别名 = `using detail::别名` → `detail` 内宿主 typedef 转发，不引入新实体；`nm -C` 仅用户符号 `user_anchor(long*, long)`；2-TU 链接/类型身份/宏值/尺寸跨 TU 一致（gtest 2-TU 4/4 + 3/3；外部探针 8/8、`-m32` C++14 2/2、`-flto -Wodr` 2/2）；无声明/链接/ODR 缺陷，**无库改动**）；**P1 = 0**（无源码修复项；残留边界登记 B-14）；**P2 = 3**（①新增 2-TU ODR 正向 2 组 4 TU / 7 TEST；②新增 `NEG-STD: c++14` 负向 3 条（别名非平行类型 / 别名不得在 `cxx14` 内重声明为异构类型 / `*_C` 宏不命名空间化）；③本报告 9 节 + cxx14 契约精确增量交接）；**B 类边界新增 1 项**：B-14（cstdint 1.1.9 声明/链接边界）；C/D 行不变（`WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` 仍不提供） |
| 测试 | 新增 `tests/cxx14/cstdint/cstdint_cxx14_odr_link_test.cpp`（351 行 / 4 TEST / 4 个 `// CONTRACT: cxx14:18` 标记）+ `cstdint_cxx14_odr_link_test_tu2.cpp`（409 行，辅助 TU）；新增 `tests/unit/cxx14/cstdint_odr_link_test.cpp`（305 行 / 3 TEST / 3 个 `// CONTRACT: cxx14:18` 标记）+ `cstdint_odr_link_test_tu2.cpp`（272 行，辅助 TU）；新增 `tests/negative/cstdint/neg_cstdint_alias_not_parallel_type.cpp`（44 行）、`neg_cstdint_alias_cannot_redeclare_as_other_type.cpp`（29 行）、`neg_cstdint_constant_macro_not_namespaced.cpp`（25 行）；`tests/cxx14/cstdint/` 6 主 TU + 1 辅助 TU / 23 TEST（原 5 TU / 19 TEST）；`tests/unit/cxx14/cstdint*` 6 主 TU + 3 辅助 TU / 24 TEST（原 5 主 + 2 辅 / 21 TEST）；`tests/negative/cstdint/` 4→7 条；`tests/regression/cxx14/` 未改；契约 `docs/test-contract/cxx14.md` 未改（增量见 §6） |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64；cmake 4.2.3）：2-TU 测试严格档 7/7 PASS（g++/clang++ × c++98/c++14 × `-O2`）；外部 2-TU 探针 x64 8/8 PASS（`-O0`/`-O2` × 两标准 × 两编译器）、`-m32` C++14 2/2 PASS、`g++ -flto -Wodr` 2/2 PASS 0 告警、`nm -C` 仅用户符号；负向 cstdint 7/7 PASS、cxx14 14/14 PASS（两编译器）；`check_contract_refs --module cxx14` 5 项 PASS（144 标记/36 文件，较 1.1.9 开工 137/34 为 +7/+2，即本任务 7 标记/2 文件）；`test_purity --module cxx14 --gate` 16 项 0 FAIL；`check_test_includes` PASS（1488 条/21 头/0 detail）；`check_license_headers` `bad=0`（total=1193，本报告落盘后复跑）；`platform_guard --gate` 10 项 FAIL 0；`layer_guard` PASS（162 头/0 违规）；`git diff --check` rc=0；独立 CMake 构建 + `ctest -R cstdint` **12/12 PASS**；全量 `test_purity --gate` 有 1 项 A 违规属 **variadic worker 未提交文件**（非本模块，见 §8 交接） |
| 文件清单 | 新增 `tests/cxx14/cstdint/cstdint_cxx14_odr_link_test.cpp`、`cstdint_cxx14_odr_link_test_tu2.cpp`、`tests/unit/cxx14/cstdint_odr_link_test.cpp`、`cstdint_odr_link_test_tu2.cpp`、`tests/negative/cstdint/neg_cstdint_alias_not_parallel_type.cpp`、`neg_cstdint_alias_cannot_redeclare_as_other_type.cpp`、`neg_cstdint_constant_macro_not_namespaced.cpp`、本报告；**未改** `include/cxx14/cstdint.hpp`、`include/cxx14/detail/platform/compiler/stdint.hpp`、`stdint_limits.hpp`（0 行改动）、`include/cxx14/detail/platform/**` 其它、`tests/CMakeLists.txt`、`tests/cxx14/README.md`、`tests/regression/cxx14/**`、其它模块写域、根文档、tools、version、`docs/test-contract/cxx14.md`（task-236 写域） |
| 独立构建/验证目录 | `/home/wpx/桌面/tmp/cxx14-119-build-w118b-4/`（`scratch/gtest_gcc|gtest_clang` 自建 gtest 1.8.1 静态库；`probes_cstdint/` 外部 2-TU 探针与符号/诊断日志；`build/` CMake 构建目录，cstdint 目标与 ctest 日志 `build.cstdint_build.log`/`build.cstdint_ctest.log`；未写 `/tmp`，同机命令经 `flock /home/wpx/桌面/tmp/cxx14-build.lock`、`-j2`） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 公开面为 2 个 include + 28 个 `using detail::别名`；`detail` 内 28 个 typedef 直接转发宿主 `::别名`；`stdint_limits.hpp` 只定义 55 个宿主同形宏（45 limits + 10 `*_C`）。不引入任何函数/变量/模板/静态数据成员/占位符/`extern template`/`inline` 变量/新类型实体；`nm -C` 仅 `T user_anchor(long*, long)`；2-TU 链接成功且别名类型身份、宏值、尺寸跨 TU 一致（gtest 2-TU 7/7；外部探针 8/8、`-m32` C++14 2/2、`-flto -Wodr` 2/2 0 告警）；无声明/链接/ODR 缺陷，**无库改动** |
| **P1 / P1-B** | **0** | 无 P0/P1 源码缺陷；C++98 无 `inline` 变量 / `extern template` / 显式实例化 / 别名模板等 1.1.9 审查面在本模块**无消费点**（见 §2.2 A3–A5），以 B-14 登记边界；不伪造可选设施 |
| **P2** | **3** | ①2-TU ODR 正向测试：C++14 1 组 2 TU / 4 TEST + C++98 单元 1 组 2 TU / 3 TEST（不同 include 顺序混链）；②负向 3 条 `NEG-STD: c++14`（别名同一性边界 2 条 + 宏命名空间化边界 1 条，锁 B-14）；③本报告 9 节 + `docs/test-contract/cxx14.md` 精确增量交接（§6） |
| **B 类边界** | 1 项新增（B-14） | cstdint 1.1.9 声明/链接边界：别名=宿主 typedef 的 `using` 转发（无新实体、`detail` 名不属公开承诺）；55 宏仅全局、不进入 `cxx14`；`*_C` 字面量类型与 fast 族宽度由宿主实现定义；C++98+i386 下宿主 64 位 `*_C` 宏含 `LL` 常量（严格档 long-long 诊断）；C++98 无 inline 变量/`extern template`/显式实例化/别名模板；MSVC/旧工具链/旧 glibc 兜底未实机（详 §5） |
| **C 类（明确不提供）** | 不变 | `WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` 不提供（1.1.8 既有 `cstdint.hpp:49-50`；本轮无新增 C 项） |
| **D 类** | 不变 | 本轮无新增 D 项 |

## 1. 范围、口径与基线

- **依据**：`接口属性审查范围.md` §6（1.1.9 专章：§6.1 审计内容、§6.2 P 级定义、§6.3 共享基建与 2-TU 约定、§6.4 队列与验证）；`docs/1.1.9计划书.md`；`docs/铁面测试规范.md` R1–R16；`tests/cxx14/README.md`；`docs/test-contract/cxx14.md` §1 #18（cstdint；与 cstddef #19、umbrella #20/#25 共享契约，无独立 `docs/test-contract/cstdint.md`）、§4、§7 B-10/B-11/B-12；`docs/验证/1.1.8/cstdint.md`（9 节格式基线、B-10/B-11/B-12 与 C 类口径）；`docs/验证/1.1.9/cstddef.md`（1.1.9 相邻模块格式与本任务写域协调记录）。
- **C++14 参照基准**：`third_party/gcc-6.4/` 为唯一实现定义基准；本模块对应事实：`third_party/gcc-6.4/include/c++/6/cstdint`（89 行）即 `#include <stdint.h>` + `#pragma GCC system_header` + C++11 起的 `namespace std { using ::intN_t; … }`（`std::intN_t` 为宿主 typedef 的 `using` 转发），`INT*_MIN/MAX`、`*_C` 等宏全部来自宿主 `stdint.h`。宿主 `std`（libstdc++ 15.2 / libc++ 22）仅作 C++14 标准强制可观察语义补充：`std::is_same<cxx14::X, std::X>`、`std::numeric_limits<std::X>::min()/max()`、`decltype(INT32_C(1))` 等。
- **写域**：`include/cxx14/cstdint.hpp`、`include/cxx14/detail/platform/compiler/stdint.hpp`、`stdint_limits.hpp`、`tests/unit/cstdint/**`、`tests/negative/cstdint/**`、`tests/unit/cxx14/**`、`tests/negative/cxx14/**`、`tests/cxx14/cstdint/**`、`docs/test-contract/cstdint.md`（不存在/不新建）、`docs/验证/1.1.9/cstdint.md`。按 lead 协调（m02896 同口径）：`docs/test-contract/cxx14.md` 归 task-236/lead，**未直接修改**，精确增量见 §6；负向放 `tests/negative/cstdint/` 并用 `neg_cstdint_*` 前缀。共享平台头 `include/cxx14/detail/platform/**` 其余只读未改；`tests/CMakeLists.txt` 未改（GLOB 自动注册）。
- **基线状态（开工时）**：分支 `ver119/integration` @ `a1a2f52a`；`include/cxx14/cstdint.hpp` 100 行、`stdint.hpp` 98 行、`stdint_limits.hpp` 439 行均为 1.1.8 冻结形态（本轮 0 改动）；cstdint 既有测试：`tests/unit/cxx14/cstdint*` 5 主 TU + 2 辅助 TU / 21 TEST（`cstdint_const_test` 5、`cstdint_conv_test` 7、`cstdint_ref_test` 3、`cstdint_special_members_test` 1、`cstdint_test` 5；辅助 `cstdint_test_host_first.cpp`、`cstdint_test_lib_first.cpp`），`tests/cxx14/cstdint/` 5 TU / 19 TEST（`cstdint_constexpr_auto_cxx14_test` 6、`cstdint_cxx14_align_attr_tls_test` 5、`cstdint_cxx14_exception_spec_test` 1、`cstdint_cxx14_virtual_final_test` 4、`cstdint_macro_cxx14_test` 3），`tests/negative/cstdint/` 4 条（`neg_cstdint_int32_t_not_polymorphic.cpp`、`neg_cstdint_int64_t_not_weaker_than_int32_t.cpp`、`neg_cstdint_intmax_t_not_overaligned.cpp`、`neg_cstdint_intptr_t_not_weaker_than_pointer.cpp`），`tests/regression/cxx14/` 3 TU / 7 TEST；`docs/验证/1.1.9/` 无 cstdint 报告。
- **基线门禁（开工前/对照）**：`check_contract_refs --module cxx14` → 5 项 PASS（137 标记/34 文件，cstddef 报告收尾口径）；`run_negative_tests --module cstdint` → 4/4 PASS、`--module cxx14` → 14/14 PASS（g++、clang++）；`test_purity --module cxx14 --gate` → 16/16 PASS。`check_contract_refs`/`test_purity` 的 `--module cstdint` 均报「未知模块」（工具未注册 cstdint 独立契约/模块，属客观工具口径；CMake 侧存在 `cxx14_module_cstdint` 标签），故本模块契约/纯净度以 `--module cxx14` 与全量 `--gate` 复核（见 §7）。
- **定级口径（§6.2）**：**P0** = 违反标准强制可观察语义、导致 ODR/链接失败、默认实参吸参/不一致、占位符内部链接、跨 TU 地址/类型不一致、静态成员缺类外定义导致 odr-use 失败等，须修复并补正向/2-TU/负向证据。**P1/B** = C++98 无法等价实现或仅实现定义差异（inline 变量、`extern template`、显式实例化不可用），登记 B 并写清边界，不得写成 A。**P2** = 补测试、契约、报告、文档。

## 2. 审计：声明 / 链接 / ODR

### 2.1 方法与原始证据（全部本机真实执行）

1. **源码逐行审阅**（`include/cxx14/cstdint.hpp:1-100`、`include/cxx14/detail/platform/compiler/stdint.hpp:1-98`、`include/cxx14/detail/platform/compiler/stdint_limits.hpp:1-439`）：
   - `cstdint.hpp:54-55` 仅 `#include <cxx14/detail/platform/compiler/stdint.hpp>` 与 `stdint_limits.hpp`；`namespace cxx14 { using detail::int8_t; … using detail::uintmax_t; }`（`:61-96`，28 条 `using` 转发）；无函数/变量/模板/类/静态数据成员/属性/TLS/匿名命名空间/`extern`/条件编译（仅 include guard `:7-8`）。
   - `stdint.hpp:37-55` 为旧 glibc C++98 的 `__STDC_LIMIT_MACROS`/`__STDC_CONSTANT_MACROS` 临时定义与恢复（仅当用户未定义；哨兵宏 `#undef` 无残留）；`:46` `#include <stdint.h>`；`namespace cxx14::detail { typedef ::int8_t int8_t; … typedef ::uintmax_t uintmax_t; }`（`:62-93`，28 个 typedef）。**typedef 不创建新实体**，链为 `cxx14::X` → `cxx14::detail::X` → 宿主 `::X` → 内建类型。
   - `stdint_limits.hpp`：`:38-40` GNU/Clang `#pragma GCC system_header`（宿主宏展开告警面与宿主 `<stdint.h>` 同形）；`:42` include `stdint.hpp`；`#define` 111 条（每宏 `#ifndef` 守卫；55 个标准宏 = 45 limits + 10 `*_C`，每个在兜底块 1 与兜底块 2 各有一条 `#define`）；兜底路径 1（编译器内建宏，`:50-244`，仅当宿主 `<stdint.h>` 未提供 limits 宏时生效；缺任一内建宏则整块跳过）、兜底路径 2（旧 GCC 4.4 + 旧 glibc 2.12 LP64，`:246-437`，含 `#include <limits.h>` `:260`）；**无函数/变量/模板/类/命名空间/`extern` 声明**，全文件只有 `#include` 与宏。
2. **符号表证据**（`nm -C`）：`probes_cstdint/sym_tu.cpp`（`#include <cxx14/cstdint.hpp>` + `int user_anchor(cxx14::int64_t*, cxx14::intptr_t)`）经 `g++` / `clang++ -std=c++14 -O0 -Iinclude -c` 编译后均仅输出 `0000000000000000 T user_anchor(long*, long)`——头文件不产生任何强/弱符号；`x86_64` 上 `int64_t`/`intptr_t` 即 `long`，无任何 `cxx14::detail` 修饰名（与 cstddef 的 `cxx14::detail::max_align_t` 新类型实体不同，cstdint 不引入新实体）；登记 B-14。
3. **外部 2-TU 探针矩阵**（`probes_cstdint/p_tu2.cpp`（host-first：`<stdint.h>` → `<cstddef>` → `<cxx14/cstdint.hpp>`）与 `p_main.cpp`（lib-first：`<cxx14/cstdint.hpp>` → `<stdint.h>` → `<stddef.h>`）；`-Iinclude`，严格档 `-Wall -Wextra -Werror -pedantic-errors -pthread`）：
   - **x64 8/8 PASS**：g++/clang++ × `-std=c++98`/`-std=c++14` × `-O0`/`-O2` → 全部 `compile=0 run=0`，`bad=0 sz_i64=8 sz_fast16=8 sz_least32=4 sz_intptr=8 off64=8`（x86_64 LP64：`int_fast16_t = long` 8 字节；`offsetof({char, int64_t}, v) = 8`）。
   - **`-m32` C++14 2/2 PASS**：g++/clang++ → `bad=0 sz_i64=8 sz_fast16=4 sz_least32=4 sz_intptr=4 off64=4`（i386 ILP32：`int_fast16_t = int` 4 字节；`intptr_t = int`；`offsetof` 4）。`-m32` 下 C++98 未跑：i386 宿主 `INT64_C`/`UINT64_C`/`INTMAX_C`/`UINTMAX_C` 展开含 `LL` 常量，在 `-pedantic-errors` 严格档触发 `-Wlong-long`（g++）/ `-Wc++11-long-long`（clang++）——宿主 C99 宏在 C++98 下的固有限制，非本库缺陷（既有 C++98 测试只验证 64 位宏「已定义」、不在表达式中使用，口径一致）；记入 B-14。
   - **`g++ -flto -Wodr` 2/2 PASS**：c++98、c++14 各 `compile=0 run=0`、`warnings=0`。
   - 探针覆盖：`cxx14::int32_t*`↔`::int32_t*` 跨 TU 双向传参（不同型则编译失败，C++98 合法）；9 个代表别名（int8/16/32/64、uint8、least16、fast16、intptr、uintmax）`same_type` 跨 TU 同一性；6 个 `*_C` 宏取值跨 TU 对拍（INT32_C/UINT32_C/INT64_C/UINT64_C/INTMAX_C/UINTMAX_C）；`sizeof`（int64/fast16/least32/intptr）跨 TU 与宿主一致；`INT32_MIN`/`UINT64_MAX` 常量语义；`offsetof` 布局事实。
4. **负向诊断实测**（3 条新增 `tests/negative/cstdint/`，`-std=c++14 -Iinclude -c ... -o /dev/null`）：
   - `neg_cstdint_alias_not_parallel_type.cpp`：g++ `error: static assertion failed: cxx14::int32_t must be the same type as host ::int32_t`（`:43:15`）；clang++ `error: static assertion failed due to requirement '!(anonymous namespace)::same_type<int, int>::value': …`（`:43:15`）。语义：本地 `!same_type<cxx14::int32_t, ::int32_t>` 恒假，锁「别名必须与宿主 typedef 同型（同一实体），不得做成平行强类型」。
   - `neg_cstdint_alias_cannot_redeclare_as_other_type.cpp`：g++ `error: 'typedef long int cxx14::int32_t' conflicts with a previous declaration`（`:27:14`）；clang++ `error: typedef redefinition with different types ('long' vs '::int32_t' (aka 'int'))`（`:27:14`）。语义：受支持 ABI 上 `int32_t=int`，`long` 恒异构；锁「`cxx14` 命名空间内已存在该类型声明（using 转发），不得重声明为异构类型」。
   - `neg_cstdint_constant_macro_not_namespaced.cpp`：g++ `error: expected unqualified-id before numeric constant`（`:25:35`）；clang++ `error: expected unqualified-id`（`:25:35`）。语义：`cxx14::INT32_C(1)` 宏预处理期展开后命名空间限定非法；若有人新增 `cxx14::INT32_C` 包装/对象式宏则本 TU 编译通过而暴露「把宿主宏伪装成库公开 API」的声明面越界（与 cstddef `offsetof` 负向同形）。
5. **2-TU ODR 正向测试**（§4）运行：C++98 unit 3/3、C++14 4/4（g++/clang++ 严格档，7/7 PASS）；CMake `ctest -R cstdint` **12/12 PASS**（既有 10 个 + 新增 2 个）。

### 2.2 逐项结论（按 §6.1 审计内容 A–D 判定）

| 项 | 结论 | 证据 |
|---|---|---|
| **A1 链接与 ODR / 跨 TU 实体唯一性** | 通过 | 28 别名 = `using` 转发 → typedef 链到宿主 `::X`（无新实体）；宏仅预处理期、无符号；`nm -C` 仅用户符号；2-TU 链接成功且跨 TU 类型身份/宏值/尺寸/偏移一致（外部探针 8/8、`-m32` C++14 2/2、`-flto -Wodr` 0 告警；gtest 2-TU 7/7）；`detail` 命名空间无静态成员/变量/函数/模板 |
| **A2 静态数据成员类外定义 / 内联函数/成员 / 占位符外部链接** | 不适用（无消费点） | `cstdint.hpp` 无静态数据成员、无函数/成员（`:61-96` 仅 `using`）；`stdint.hpp` 仅 typedef（`:62-93`）；`stdint_limits.hpp` 仅宏；无占位符（`functional/bind.hpp` 归 T0/task-215）；无类外定义缺口（与 type_traits BUG-TT-017、tuple BUG-TUPLE-010 的静态 `value`、1.1.8 BUG-TT-014 模式不同） |
| **A3 `using` 声明/别名** | 通过（A） | 28 个 `using detail::X;`（`cstdint.hpp:61-96`）为 C++98 合法 `using` 转发；`detail` 内 28 个 `typedef ::X X;`（`stdint.hpp:62-93`）指向宿主 `::X`；与宿主 `::X`/`std::X` 同型（负向锁平行类型/异构重声明；`CstdintCxx14OdrLink` 28 项 `std::is_same` 双侧成立）；无 `using` 类型别名模板（C++98 不可用，非本模块消费点） |
| **A4 默认实参 / 隐藏友元 / 重载 / `extern "C"` / `extern template` / 显式实例化** | 不适用（无消费点） | 头文件无函数声明（无默认实参/重载/`extern "C"`/hidden friend），无模板（无 `extern template`/显式实例化/`= delete`/`= default`）；C++98 无 `inline` 变量/`extern template`/显式实例化/别名模板适用面 → B-14 登记（不得写成 A 缺陷） |
| **A5 命名空间/可见性（公开 vs detail）** | 通过（B-14 边界） | 公开头仅导出 28 个类型别名（`cxx14::` 命名空间）；55 个宏为宿主全局宏，不进入 `cxx14`（负向 `neg_cstdint_constant_macro_not_namespaced.cpp` 锁）；`detail` typedef 名不属公开契约承诺，但因 typedef 链无新实体，`nm` 无 `cxx14::detail` 名；无内部名泄漏/越界导出；`WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` 不提供（C 类既有） |
| **A6 平台/工具链差异** | B-14 边界 | 类型/宏统一取宿主 `<stdint.h>`：LP64（x64）与 ILP32（i386）fast 族宽度/类型由宿主实现定义（实测 x64 `int_fast16_t=long` 8B、i386 `int_fast16_t=int` 4B），本库承诺「与宿主同型」而非固定宽度；MSVC/Win32/mingw、GCC 6.4、GCC 4.4–5.4、旧 glibc 2.12、macOS 未实机（`stdint_limits.hpp` 兜底块 `:50-244`/`:246-437` 与 `stdint.hpp:37-55` 旧 glibc 门控为静态审阅，未在对应环境运行；本机宿主 `<stdint.h>` 已提供全部 55 宏，兜底块未生效） |

### 2.3 与 GCC 6.4 / 宿主 std 对照

- GCC 6.4 `<cstdint>` 为 `#include <stdint.h>` + `namespace std { using ::intN_t; … }`，宏全取宿主 C 库；本库 `cxx14::X` 为 `using detail::X` → `detail` typedef → 宿主 `::X`，效果等价（同型、同一实体）；差异仅在转发链多一层 `detail` typedef 名（不产生新实体、无符号/修饰名变化）。
- 28 别名与宿主 `::X`/`std::X` 同型由 C++14 2-TU 测试（`std::is_same` 双侧、`std::numeric_limits` 极值对拍）与 C++98 单元 2-TU（`same_type` 模板、指针往返传参）双重锁定；fast 族跨平台差异用「与宿主同型」断言（`same_type<cxx14::int_fast16_t, ::int_fast16_t>`）而非硬编码宽度锁定（x64=8B、i386=4B 均通过）。
- `*_C` 宏字面量类型：C++14 测试只锁标准保证的 6 个「至少宽度」类型关系（`decltype(INT32_C(1))` 为 `int_least32_t` 等）；`INT8_C`/`INT16_C` 在 glibc 展开为 `int` 字面量（非 8/16 位类型，宿主实现定义），只锁值（`INT8_C(42) == 42`），与 1.1.8 既有口径一致（B-14）。
- C++14 标准模式（`tests/cxx14/`）使用 `std::is_same`/`std::numeric_limits`/`decltype`/`static_assert` oracle 属允许面（C++14 档）；C++98 单元测试（`tests/unit/cxx14/`）不做 std oracle（R10），仅用本地 `same_type`、宿主 typedef、宏值与布局事实。

## 3. P1 判定与修复

### 3.1 P0 判定 = 0

公开 API 的声明/链接/ODR 面未发现 P0 缺陷：无函数/变量/模板/静态成员/占位符；无重复强符号（`nm -C` 仅用户符号）；无默认实参/hidden friend/`extern`/`extern "C"`/`extern template`/显式实例化/匿名命名空间；无公开名泄漏；跨 TU 类型身份/宏值/尺寸一致（2-TU 探针 8/8、`-m32` C++14 2/2、`-flto -Wodr` 2/2；gtest 2-TU 7/7）；C++14 与 C++98 两标准模式、GCC 6.4 口径与宿主 std 对照无冲突。**无库源码改动**。

### 3.2 P1 = 0

本模块无 C++98 不可等价实现造成的 P1 源码缺陷：公开面仅 `using` 转发 + typedef 链 + 宿主同形宏，无静态数据成员/函数/模板/占位符需补类外定义（`cstdint` 无静态成员）。C++98 不支持的 1.1.9 设施（`inline` 变量、`extern template`、显式实例化、别名模板）在本模块**无消费点**，不构成缺陷；将其登记为 B-14 边界（§5），不伪造可选设施、不新增无消费点公开 API/宏/属性/TLS。

### 3.3 为何不新增公开 API / 不做源码改动

- 公开面与 C++11 [cstdint.syn] 对齐：28 个类型别名 + 55 个宏（45 limits + 10 常量构造）已齐备，全部取宿主同源；`WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` 按 C 类政策不提供（1.1.8 既定）。
- 若为「声明面」新增 `cxx14::INT32_C` 等包装函数/对象式宏，会违反「宏不命名空间化」边界并破坏 1:1 替换/与宿主宏混用一致性（负向 `neg_cstdint_constant_macro_not_namespaced.cpp` 锁死该方向）。
- 若把 `cxx14::intN_t` 改为平行强类型（struct/enum/独立 typedef 到异构类型），会破坏与宿主 `::intN_t`/`std::intN_t` 的同一实体承诺及互操作/重载/链接一致性（负向 `neg_cstdint_alias_not_parallel_type.cpp`、`neg_cstdint_alias_cannot_redeclare_as_other_type.cpp` 锁死）。
- 若改 `stdint_limits.hpp` 去掉 `LL` 宏拼写以规避 i386 C++98 long-long 诊断，会破坏「宏与宿主 `<stdint.h>` 同形/同值/同类型」的 B13-AUDIT-01/02 口径，且宿主宏优先（`#ifndef` 守卫）下副作用不可控；该限制记入 B-14，不改源码。

## 4. 测试变更

### 4.1 新增 2-TU ODR 测试（C++14 标准模式）

**`tests/cxx14/cstdint/cstdint_cxx14_odr_link_test.cpp`（351 行 / 4 TEST / 4 个 `// CONTRACT: cxx14:18` 标记）+ `cstdint_cxx14_odr_link_test_tu2.cpp`（409 行，辅助 TU）**：

- 主 TU 先 `#include <cxx14/cstdint.hpp>` 后 `#include <cstdint>`；辅助 TU 先 `<cstdint>` 后 `<cxx14/cstdint.hpp>`（跨 TU 不同 include 顺序混链，且不定义 `__STDC_*_MACROS`）。
- `CstdintCxx14OdrLink.AliasFamiliesMatchStdAndRoundTripAcrossTUs`：28 个 `std::is_same<cxx14::X, std::X>`（主/辅 TU 双侧）+ 12 个指针身份跨 TU 往返（int8/uint16/int32/uint64/least8/uleast32/fast16/ufast64/intptr/uintptr/intmax/uintmax）+ 值往返 12345。
- `CstdintCxx14OdrLink.ConstantConstructionMacrosAgreeAcrossTUs`：6 个 `decltype(*_C(1))` 字面量类型 `static_assert`（INT32_C→`int_least32_t`、INT64_C→`int_least64_t`、INTMAX_C→`intmax_t`、UINT32_C→`uint_least32_t`、UINT64_C→`uint_least64_t`、UINTMAX_C→`uintmax_t`）+ 8 个 `*_C` 值跨 TU 对拍 + 字面量值标准语义；`INT8_C`/`INT16_C` 只锁值（glibc 为 `int` 字面量，B-14）。
- `CstdintCxx14OdrLink.LimitMacrosAgreeWithStdLimitsAcrossTUs`：31 个 MIN/MAX 宏跨 TU 对拍 + 与 `std::numeric_limits<std::…>` 极值对拍（覆盖 fast16/32/64、least16/32、ptr/max/size/ptrdiff 等 B13-AUDIT-01 回归面）。
- `CstdintCxx14OdrLink.DifferentHostIncludeOrdersAgreeAcrossTUs`：不同 include 顺序下 28+6 证据、`sizeof`（fast16/least32/int64/intptr/intmax/uintmax）、`alignof`（int64/fast16）、宏值、`INT64_C`/`UINTMAX_C` 值、int32 指针往返一致。

### 4.2 新增 2-TU ODR 测试（C++98 单元）

**`tests/unit/cxx14/cstdint_odr_link_test.cpp`（305 行 / 3 TEST / 3 个 `// CONTRACT: cxx14:18` 标记）+ `cstdint_odr_link_test_tu2.cpp`（272 行，辅助 TU）**：

- 纯 C++98、纯公开头（`<cxx14/cstdint.hpp>` + `<stdint.h>` + `<cstddef>`），无 std oracle、无条件编译、无 detail 名；主 TU 库头在前（`gtest` → `cxx14/cstdint.hpp` → `cstddef` → `stdint.h`），辅助 TU 宿主头在前（空 `__STDC_LIMIT_MACROS`/`__STDC_CONSTANT_MACROS` 宏 → `<stdint.h>` → `<cxx14/cstdint.hpp>` → `<cstddef>`，兼容旧 glibc C++98 门控）。
- `CstdintOdrLink.AliasFamiliesMatchHostAndRoundTripAcrossTUs`：主/辅 TU 各 28 项 `same_type<cxx14::X, ::X>`（辅助 TU 用 0/1 求和 `== 28`，避免 clang++ `-Wconstant-logical-operand`）+ 12 指针身份往返 + 值往返。
- `CstdintOdrLink.WidthAndConstantMacrosAgreeAcrossTUs`：8/16/32 位安全集宏跨 TU 同值（`long`/`unsigned long` 归一）；标准补码极值（`INT8_MIN=-128`、`INT32_MAX=2147483647` 等）；least16/32 最小宽度语义；16 个 64 位/最大宽度/ptr/size/ptrdiff/`*_C` 宏「已定义」`EXPECT_STRNE` 检查（不在表达式使用 64 位 `*_C` 宏，避免 i386 C++98 `LL` 诊断，B-14）。
- `CstdintOdrLink.DifferentHostIncludeOrdersAgreeAcrossTUs`：两种 include 顺序跨 TU 混链一致（尺寸 fast16/least32/int64/intptr/intmax、对齐探针 `offsetof(align_probe_int64, v)`/`offsetof(align_probe_int_fast16, v)`——C++98 无 `alignof`，沿用既有 C++98 测试的 `offsetof` 对齐代理口径、宏值、int32 往返）。

### 4.3 新增负向（C++14 标准模式）

**`tests/negative/cstdint/`（+3 条，`NEG-STD: c++14`，只 include `<cxx14/cstdint.hpp>`，单 `NEG-EXPECT` + 单 `NEG-LINE`）**：

1. `neg_cstdint_alias_not_parallel_type.cpp`（44 行）：本地 `same_type` + `static_assert(!same_type<cxx14::int32_t, ::int32_t>::value, …)`；`NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>`；契约点 #18/B-14（别名必须与宿主同型，不得做成平行强类型；若实现改为平行类型则断言为真、TU 编译通过而暴露回归）。
2. `neg_cstdint_alias_cannot_redeclare_as_other_type.cpp`（29 行）：`namespace cxx14 { typedef long int32_t; }`；`NEG-EXPECT: conflicts with a previous declaration|typedef redefinition with different types|redefinition of`；契约点 #18/B-14（`cxx14::int32_t` 已在 `cxx14` 内声明为宿主 `int32_t` 转发；受支持 ABI 上 `long` 恒异构；若实现退化为「未在 `cxx14` 留声明」或可重定义载体，则 TU 编译通过而暴露声明面回归）。
3. `neg_cstdint_constant_macro_not_namespaced.cpp`（25 行）：`int bad_constant = cxx14::INT32_C(1);`；`NEG-EXPECT: expected unqualified-id`；契约点 #18/B-14（`*_C` 宏是宿主 C 宏、只进全局命名空间；若有人包装为 `cxx14::INT32_C` 则 TU 编译通过而暴露「宏伪装为库 API」越界；与 cstddef `neg_cstddef_offsetof_not_namespaced.cpp` 同形先例）。

### 4.4 计数变化

| 范围 | 1.1.8/开工基线 | 1.1.9 后（本任务快照） | 增量 |
|---|---|---|---|
| `tests/cxx14/cstdint/` | 5 主 TU / 19 TEST | **6 主 TU + 1 辅助 TU / 23 TEST** | +1 主 TU（odr_link）、+1 辅助 TU、+4 TEST |
| `tests/unit/cxx14/cstdint*` | 5 主 TU + 2 辅助 TU / 21 TEST | **6 主 TU + 3 辅助 TU / 24 TEST** | +1 主 TU、+1 辅助 TU、+3 TEST |
| cstdint 测试合计 | 10 主 TU + 2 辅助 TU / 40 TEST | **12 主 TU + 4 辅助 TU / 47 TEST** | +2 主 TU、+2 辅助 TU、+7 TEST |
| `tests/negative/cstdint/` | 4 条 | **7 条** | +3 条（均 `NEG-STD: c++14`） |
| `docs/test-contract/cxx14.md` 契约标记 | 137 个 / 34 文件（`docs/验证/1.1.9/cstddef.md` §7 收尾实测口径） | **144 个 / 36 文件**（`--module cxx14` 实测） | +7 标记（4+3 TEST × 1 主 TU）、+2 文件（本任务） |
| `tests/unit/cxx14/` 全量（共享目录） | 21 主 + 25 辅 / 106 TEST（1.1.8）；cstddef 后 22 主 + 26 辅 / 110 TEST | **23 主 + 27 辅 / 113 TEST**（实测） | cstdint +1 主、+1 辅、+3 TEST（其它 worker 并发增量不计入本行 delta 说明） |
| `tests/cxx14/` 全量主 TU（共享目录） | 1.1.8 快照 116 个 `*_test.cpp`；cstdint 目录 5/19 | 实测 133 个 `*_test.cpp`（含其它 worker 并发新增）；cstdint 目录 6 主 + 1 辅 / 23 TEST | cstdint +1 主 TU、+1 辅 TU、+4 TEST |
| `tests/negative/cxx14/`（cxx14 模块自身负向） | 14 条 | 14 条（未改） | 0 |
| `tests/regression/cxx14/` | 3 TU / 7 TEST | 3 TU / 7 TEST（未改） | 0 |

## 5. B 类边界登记（P1/B）

**新增 B-14（提案；`docs/test-contract/cxx14.md` §7 待 task-236/lead 落盘；编号在 cstddef 的 B-13 提案之后，若 task-236 已占用 B-14 请顺延并回填本报告引用）**：

> **B-14 | cstdint 1.1.9 声明/链接边界（别名实体同一性 / 宿主宏边界 / 宿主实现定义 / C++98 不可用设施）**：
> - `cxx14::intN_t` 等 28 个别名为 `using detail::X;`（`cstdint.hpp:61-96`）→ `detail` 内 `typedef ::X X;`（`stdint.hpp:62-93`）→ 宿主 `::X` typedef 链，**不引入新实体**（`nm -C` 仅用户符号 `user_anchor(long*, long)`，无 `cxx14::detail` 修饰名；与 cstddef 的 `cxx14::detail::max_align_t` 新结构体实体不同）；`detail` 名不属公开契约承诺。别名与宿主 `::X`/`std::X` 同一实体/同一类型（负向 `neg_cstdint_alias_not_parallel_type.cpp`、`neg_cstdint_alias_cannot_redeclare_as_other_type.cpp` 锁）。
> - 55 个宏（45 limits + 10 `*_C`）全部来自宿主 `<stdint.h>`/`stdint_limits.hpp` 兜底同形定义，仅进入全局命名空间、不进入 `cxx14`（负向 `neg_cstdint_constant_macro_not_namespaced.cpp` 锁）；本库不提供 `cxx14::INT32_C` 等包装/对象式宏；`WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` 不提供（C 类既有）。
> - 实现定义项（锁宿主/平台，非本库可改）：fast 族由宿主实现定义（x64 glibc `int_fast16_t=int_fast32_t=long` 8B；i386 `int` 4B；clang Linux 内建 fast 与 glibc fast 不同型的历史 B13-AUDIT-01 口径），本库承诺「与宿主 `::X`/`std::X` 同型」而非固定宽度；`*_C` 字面量类型由宿主实现定义（`INT32_C` glibc→`int`、`INT64_C` LP64→`long`/ILP32→`long long`；`INT8_C`/`INT16_C` glibc→`int` 字面量），本库只承诺「值与宿主宏同形 + 标准保证的最少宽度类型关系」；C++14 测试锁 6 个 `decltype(*_C(1))` 类型关系，`INT8_C`/`INT16_C` 只锁值。
> - C++98 + i386（ILP32）下宿主 `INT64_C`/`UINT64_C`/`INTMAX_C`/`UINTMAX_C` 展开含 `LL` 常量，在 `-pedantic-errors` 严格档触发 `-Wlong-long`/`-Wc++11-long-long`（宿主 C99 宏在 C++98 下的固有限制；既有及本轮 C++98 测试只验证 64 位宏「已定义」、不在表达式使用；`-m32` 外部探针只跑 C++14）；本库不改宿主宏拼写（保持与宿主同形/同值/同型）。
> - 公开面为「using 转发 + typedef 链 + 宿主同形宏」，无函数/变量/模板/静态数据成员/占位符/默认实参/隐藏友元/`extern "C"`/匿名命名空间/`extern template`/显式实例化；C++98 无 `inline` 变量、`extern template`、显式实例化、别名模板适用面（1.1.9 审查面在本模块无消费点，不得写成 A 缺陷）；1.1.9 无新增公开设施/宏/属性/TLS。
> - 2-TU 链接/ODR 以正向链接测试 + 跨 TU 类型身份/宏值/尺寸断言覆盖（`run_negative_tests` 只做 `-c` 编译，无法表达链接期负向，§6.3）。
> - 平台/工具链：本机 g++ 15.2.0 / clang++ 22.1.2 x64（+ `-m32` C++14 外部探针）实测；MSVC/Win32/mingw、GCC 6.4、GCC 4.4–5.4、旧 glibc 2.12（`stdint_limits.hpp` 兜底块 `:50-244`/`:246-437` 与 `stdint.hpp:37-55` 旧 glibc 门控）、macOS 未实机（兜底路径在本机未生效：宿主 `<stdint.h>` 已提供全部 55 宏，为静态审阅）。

**B-10/B-11/B-12（1.1.8 既有，维持不变）**：B-10 标准属性零消费点（本模块公开面无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 消费点，1.1.9 仍无）、B-11 对齐与 over-aligned/编译器边界（`max_align_t` 16/48 x64、16/32 i386；`intmax_t` 不过对齐；无 aligned new 承诺）、B-12 TLS 无公开 API/无内部载体。本轮 1.1.9 未新增属性/TLS/对齐消费点，B-10/B-12 口径不变；B-11 的定宽类型宽度/对齐事实由新增 2-TU 测试补充（x64 `sizeof(int_fast16_t)=8`、i386=4；`offsetof` 4/8；不改 B 条目语义）。

**B-14 替代/合并建议**：task-236/lead 可将本条并入 §7（新 B-14）并在 §1 #18 测试证据追加本报告 §4 的 7 个 TEST；若倾向不新增 B 行，则最小口径为在 §7 B-10 追加「cstdint 声明/链接/宏边界由 `cstdint_odr_link_test` 系列锁定」并在 #18 追加引用（由 task-236/lead 决定）。

## 6. P1/P2 与文档交接

- **P0=0、P1=0**：无源码修复；B-14 提案见 §5。
- **P2=3**：
  - ①新增 2-TU ODR 正向 2 组 4 TU / 7 TEST（§4.1、§4.2）。
  - ②新增负向 3 条（§4.3），`tests/negative/cstdint/` 4→7。
  - ③本报告 9 节 + 下述 `docs/test-contract/cxx14.md` 精确增量交接。
- **`docs/test-contract/cxx14.md` 精确增量（未直接修改；交 task-236/lead 落盘，须与 cstddef 报告 §6 的增量合并）**：
  1. **§0 模块概览「测试目录」行 / 完成状态行**：
     - `tests/unit/cxx14/`：cstddef 收尾口径 `22 个主 TU + 26 个辅助 TU / 110 个 TEST` → **`23 个主 TU + 27 个辅助 TU / 113 个 TEST`**（仅 cstdint 增量 +1 主 TU/3 TEST、+1 辅助 TU；若其它 worker 并行新增，请以集成后实测总数刷新，增量部分为 cstdint +1 主/+1 辅/+3 TEST）。
     - 标准模式对拍段：`cstdint 5 TU / 19 TEST` → **`cstdint 6 主 TU + 1 辅助 TU / 23 TEST`**；cstddef 后合计 `13 TU / 54 TEST` → **`14 TU / 58 TEST`**（cstdint +1 主 TU/+4 TEST；全量 `tests/cxx14/` 快照计数由 lead 集成实测刷新，本模块 +1 主 TU、+1 辅 TU）。
     - 负向：`tests/negative/cxx14/` 14 条**不变**；`tests/negative/cstdint/` 4→**7 条**（1.1.8 的 4 条 + 1.1.9 新增 3 条）。建议在 §0「测试目录」行/§4 备注登记「cstdint 负向目录 7 条（1.1.8 4 + 1.1.9 3）」；是否把 `tests/negative/cstdint/` 计入负向总数由 task-236/lead 定口径（`run_negative_tests --module cxx14` 仅跑 `tests/negative/cxx14/` 的 14 条，`--module cstdint` 跑 7 条）。
  2. **§1 #18「测试证据」列**：追加
     - `` `cxx14/cstdint/cstdint_cxx14_odr_link_test.cpp:TEST(CstdintCxx14OdrLink, AliasFamiliesMatchStdAndRoundTripAcrossTUs)` ``
     - `` `cxx14/cstdint/cstdint_cxx14_odr_link_test.cpp:TEST(CstdintCxx14OdrLink, ConstantConstructionMacrosAgreeAcrossTUs)` ``
     - `` `cxx14/cstdint/cstdint_cxx14_odr_link_test.cpp:TEST(CstdintCxx14OdrLink, LimitMacrosAgreeWithStdLimitsAcrossTUs)` ``
     - `` `cxx14/cstdint/cstdint_cxx14_odr_link_test.cpp:TEST(CstdintCxx14OdrLink, DifferentHostIncludeOrdersAgreeAcrossTUs)` ``
     - `` `unit/cxx14/cstdint_odr_link_test.cpp:TEST(CstdintOdrLink, AliasFamiliesMatchHostAndRoundTripAcrossTUs)` ``
     - `` `unit/cxx14/cstdint_odr_link_test.cpp:TEST(CstdintOdrLink, WidthAndConstantMacrosAgreeAcrossTUs)` ``
     - `` `unit/cxx14/cstdint_odr_link_test.cpp:TEST(CstdintOdrLink, DifferentHostIncludeOrdersAgreeAcrossTUs)` ``
     - 并在 #18「口径/边界」列或 §7 追加 B-14 引用（别名 `using` 转发同一实体、55 宏仅全局、`*_C` 字面量类型/fast 族宽度宿主实现定义、C++98+i386 64 位 `*_C` 宏 `LL` 限制、2-TU 跨 TU 类型身份/宏值/尺寸锁定）。
  3. **§4 负向测试清单**：14 条表不变；建议表后加一行说明「cstdint 负向（`tests/negative/cstdint/`，7 条：1.1.8 4 条 + 1.1.9 `neg_cstdint_alias_not_parallel_type.cpp`、`neg_cstdint_alias_cannot_redeclare_as_other_type.cpp`、`neg_cstdint_constant_macro_not_namespaced.cpp`，`NEG-EXPECT` 分别 `static assertion failed|…`、`conflicts with a previous declaration|typedef redefinition with different types|…`、`expected unqualified-id`，契约 #18/B-14）」——或按 task-236/lead 的 §4 口径处理。
  4. **§7 B 表**：新增 B-14 行（文本见 §5；若 task-236 已有 B-14 编号占用，请顺延并回填本报告 §5 引用）；§7 完成核对清单追加 `- [x] 负向 cstdint 7/7 PASS（两编译器）`。
  5. **§8 checklist**：追加 2-TU ODR 测试 / cstdint 负向 / `cxx14_module_cstdint` ctest 12/12 的核对项。
  6. **新增 §14（1.1.9 声明与链接）**：记录 cstdint 变更——库 0 改动；新增 2-TU ODR 2 组 4 TU/7 TEST、负向 3 条（`tests/negative/cstdint/` 4→7）、契约标记 137→144（+7 标记/+2 文件，`--module cxx14` 实测）、B-14；测试计数 unit cxx14 110→113（+3 TEST/+1 主 TU/+1 辅 TU）、`tests/cxx14/cstdint` 5 TU/19 TEST→6 主 TU+1 辅 TU/23 TEST、cstdint 合计 10 主+2 辅/40 TEST→12 主+4 辅/47 TEST；报告 `docs/验证/1.1.9/cstdint.md`。
- **未改**：`docs/验证/1.1.9/README.md` 索引（T1/lead 维护）、`docs/API分析/` 文档、根文档、`tests/CMakeLists.txt`。

## 7. 验证命令与结果（真实执行）

所有命令在 `/home/wpx/桌面/tmp/cxx14-111-base` 执行；g++ 15.2.0、clang++ 22.1.2、cmake 4.2.3；gtest 1.8.1 静态库自建（`/home/wpx/桌面/tmp/cxx14-119-build-w118b-4/scratch/gtest_gcc|gtest_clang`）。共享工作区同机命令经 `flock /home/wpx/桌面/tmp/cxx14-build.lock`、`-j2`。

1. **2-TU 测试严格档编译/运行**（`-O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -isystem third_party/googletest/include`；gtest 链接）：
   - `g++ -std=c++98 ... tests/unit/cxx14/cstdint_odr_link_test.cpp tests/unit/cxx14/cstdint_odr_link_test_tu2.cpp` → compile=0，**3/3 PASS**（`[  PASSED  ] 3 tests.`）；`clang++ -std=c++98` → compile=0，**3/3 PASS**。
   - `g++ -std=c++14 ... tests/cxx14/cstdint/cstdint_cxx14_odr_link_test.cpp tests/cxx14/cstdint/cstdint_cxx14_odr_link_test_tu2.cpp` → compile=0，**4/4 PASS**（`[  PASSED  ] 4 tests.`）；`clang++ -std=c++14` → compile=0，**4/4 PASS**。
   - `clang++ -std=c++98` 首次构建报 `-Werror,-Wconstant-logical-operand`（辅助 TU 的 `&&` 常量链），已改为 0/1 求和 `== 28` 后通过（记录于 §4.2）。
2. **外部 2-TU 探针矩阵**（`probes_cstdint/`）：`g++/clang++ × c++98/c++14 × -O0/-O2` **8/8** compile=0 run=0 `bad=0`（x64：`sz_i64=8 sz_fast16=8 sz_least32=4 sz_intptr=8 off64=8`）；`-m32` C++14 **2/2** `bad=0`（i386：`sz_fast16=4 sz_least32=4 sz_intptr=4 off64=4`）；`g++ -flto -Wodr` **2/2** compile=0 run=0 **0 告警**；`nm -C`（g++/clang++ `-std=c++14 -O0 -c`）均仅 `T user_anchor(long*, long)`；`-m32` C++98 未跑（宿主 64 位 `*_C` 宏 `LL` 常量 → `-pedantic-errors` 下 `-Wlong-long`/`-Wc++11-long-long`，见 §2.1/B-14）。
3. **负向**：
   - `python3 tools/run_negative_tests.py --repo . --module cstdint --cxx g++` → 7 项全部 PASS，`小结：7 项，FAIL 0 项`；`--cxx clang++` → 7/7 PASS。
   - `python3 tools/run_negative_tests.py --repo . --module cxx14 --cxx g++` → `小结：14 项，FAIL 0 项`；`--cxx clang++` → 14/14 PASS（未受影响）。
   - 单条诊断（`-std=c++14 -Iinclude -c ... -o /dev/null`，两编译器 rc=1）：见 §2.1 第 4 项（静态断言失败 / `conflicts with a previous declaration` 或 `typedef redefinition with different types` / `expected unqualified-id [before numeric constant]`）。
4. **契约对账**：
   - `python3 tools/check_contract_refs.py --repo . --module cstdint` → `ERROR: 未知模块 'cstdint'`（无独立 cstdint 契约文件；工具口径证据）。
   - `python3 tools/check_contract_refs.py --repo . --module cxx14` → `契约文件：1 个；A/B 接口契约行：16 条；B 边界行：0 条；契约标记：144 个（36 个文件）`；5 项 PASS，FAIL 0，rc=0（基线 137 标记/34 文件为 `docs/验证/1.1.9/cstddef.md` §7 收尾实测口径；+7/+2 即本任务新增的 4+3 个 `// CONTRACT: cxx14:18` 标记与 2 个主 TU；与两任务间其它 worker 无标记增量吻合）。
5. **纯净度**：
   - `python3 tools/test_purity.py --repo . --module cstdint --gate` → `ERROR: 未知模块 cstdint`（工具未注册该模块名；证据）。
   - `python3 tools/test_purity.py --repo . --module cxx14 --gate` → R1–R16 规则计数全 0，16 项 0 FAIL，rc=0。
   - `python3 tools/test_purity.py --repo . --gate`（全量）→ `16 项，FAIL 1 项`：唯一 A 违规为 `tests/cxx14/variadic/variadic_cxx14_link_odr_test.cpp:23` 与 `..._tu2.cpp:15` 细粒度 include `cxx14/variadic/variadic_cxx14_link_shared.hpp`（**variadic worker 未提交文件，非本模块写域**；见 §8 交接）。本模块 cstdint 文件在 `--module cxx14` 与全量报告均 0 违规。
6. **独立 CMake 构建与 ctest**（`/home/wpx/桌面/tmp/cxx14-119-build-w118b-4/build`，Unix Makefiles）：
   - `cmake -S . -B .../build`（经 flock）→ `RECONF_OK`（新 GLOB 目标注册：`cxx14_test_unit_cxx14_cstdint_odr_link_test` Test #126、`cxx14_test_cxx14_cstdint_cstdint_cxx14_odr_link_test` Test #386；cstdint 目标共 12 个）。
   - 构建 12 个 cstdint 目标（unit：const/conv/odr_link/ref/special_members/test；cxx14 目录：constexpr_auto/align_attr_tls/exception_spec/odr_link/virtual_final/macro）→ `BUILD_OK`（`-Werror` 严格档 0 告警；首轮因目标名笔误 `cxx14_virtual_final` 漏一个 `cstdint_` 前缀触发 `BUILD_FAIL`，改正后建完）。
   - `ctest --test-dir .../build -R cxx14_test_unit_cxx14_cstdint` → `100% tests passed, 0 tests failed out of 6`；`ctest --test-dir .../build -R cxx14_test_cxx14_cstdint` → `100% tests passed, 0 tests failed out of 6`；合计 **12/12 PASS**；标签 `cxx14_module_cstdint` 6/6。
   - 各二进制 TEST 数（与 §4.4 一致）：unit `cstdint_const_test` 5、`cstdint_conv_test` 7、`cstdint_odr_link_test` 3、`cstdint_ref_test` 3、`cstdint_special_members_test` 1、`cstdint_test` 5（合计 24）；cxx14 `cstdint_constexpr_auto_cxx14_test` 6、`cstdint_cxx14_align_attr_tls_test` 5、`cstdint_cxx14_exception_spec_test` 1、`cstdint_cxx14_odr_link_test` 4、`cstdint_cxx14_virtual_final_test` 4、`cstdint_macro_cxx14_test` 3（合计 23）。
7. **其它门禁**（同一工作区快照）：
   - `python3 tools/check_test_includes.py --repo .` → PASS（1488 条 cxx14 include，允许 21 头，0 条细粒度/detail，0 detail 测试目录）。
   - `python3 tools/check_license_headers.py --repo .` → `license headers: total=1193 derived=68 self=1125 bad=0`（本报告落盘后复跑；此前一轮 total=1191 为并发快照）。
   - `python3 tools/platform_guard.py --repo . --gate` → 10 项，FAIL 0。
   - `python3 tools/layer_guard.py --repo .` → PASS（头文件 162，违规 0，悬空 0）。
   - `git diff --check` → rc=0；`git status --short` 本任务相关仅显示新增的 7 个测试/负向文件 + 本报告（`include/cxx14/cstdint.hpp`、`detail/platform/compiler/stdint.hpp`、`stdint_limits.hpp` 无改动）。
8. **未执行声明**：MSVC/Win32/mingw、GCC 6.4、GCC 4.4–5.4、旧 glibc 2.12、macOS/AppleClang 实机（`stdint_limits.hpp` 兜底块与旧 glibc 门控仅静态审阅，本机未触发）；`-m32` 下 gtest 链接与 C++98 外部探针（`-m32` 仅 C++14 外部探针 2/2；C++98+i386 64 位 `*_C` 宏 `LL` 限制见 B-14）；TSan/UBSan；全量库构建与其它模块 ctest；覆盖率门禁（`coverage_report.py`）；仅验证 cstdint 与 cxx14 负向/契约/纯净度及本报告所列门禁；其它 worker 并发改动未纳入本报告验证快照。

## 8. 跨模块风险与遗留

- **`docs/test-contract/cxx14.md` 未同步**：cstdint 共享契约增量（§0 计数、#18 测试证据、§4 cstdint 负向说明、§7 B-14、§14）已在本报告 §6 与回报中给出精确文本，待 task-236/lead 落盘；在落盘前 cxx14 契约的 cstdint 计数仍为 1.1.8 口径（#18 未引用新测试、无 B-14），但 `check_contract_refs --module cxx14` 已通过（新 7 个标记指向既有 #18 A 行，无幽灵标记）。**与 cstddef 报告 §6 的增量合并**：cstddef +1 主/+1 辅/+4 TEST，cstdint +1 主/+1 辅/+3 TEST；cstddef 提议 B-13、cstdint 提议 B-14；负向目录 cstddef 3 条、cstdint 7 条。
- **`check_contract_refs`/`test_purity` 未注册 cstdint 模块**：两工具 `--module cstdint` 报「未知模块」；契约/纯净度改用 `--module cxx14` 与全量 `--gate` 复核通过。CMake 侧存在 `cxx14_module_cstdint` 标签（6 个 cxx14 目录测试）。若后续希望工具支持 cstdint 独立契约，需 lead/tools owner 变更（非本模块写域）。
- **`tests/negative/cstdint/` vs `tests/negative/cxx14/` 归属**：cstdint 的 7 条负向放在 `tests/negative/cstdint/`（1.1.8 既有目录 + 1.1.9 新增），`run_negative_tests --module cstdint` 7/7、`--module cxx14` 14/14 各自独立通过；若 task-236 统一把 cstdint 负向计入 cxx14 契约 §4 总数，需同步工具口径与目录归属，由 lead 决定。
- **全量 `test_purity --gate` 的 1 项 A 违规（跨模块，非本模块）**：`tests/cxx14/variadic/variadic_cxx14_link_odr_test.cpp:23`、`tests/cxx14/variadic/variadic_cxx14_link_odr_test_tu2.cpp:15` 细粒度 include `cxx14/variadic/variadic_cxx14_link_shared.hpp`（R1 违规，属 variadic worker 未提交文件；`git status` 显示 `?? tests/cxx14/variadic/*`）。按写域铁律未改动；`--module cxx14 --gate` 不覆盖该目录而 16/16 通过。请 lead 转交 variadic owner 修复（将共享内容内联或改为公开头/本地 helper）后复跑全量门禁。
- **C++98 + i386 宿主 64 位 `*_C` 宏 `LL` 限制**：i386 宿主 `<stdint.h>` 的 `INT64_C`/`UINT64_C`/`INTMAX_C`/`UINTMAX_C` 展开为 `LL` 常量，`-std=c++98 -pedantic-errors` 下 g++/clang++ 均报 long-long 诊断；既有 C++98 测试只验 64 位宏「已定义」而非在表达式使用，本轮沿用。若后续 1.1.9/1.1.10 有 i386 C++98 严格档使用 64 位常量宏的需求，需在测试口径或平台豁免层处理（非库缺陷，登记 B-14）。
- **`stdint_limits.hpp` 兜底路径未在本机触发**：本机宿主 `<stdint.h>` 已提供全部 55 宏，兜底路径 1（`:50-244`）与路径 2（`:246-437`）未生效；GCC 4.4/旧 glibc 2.12 实机未测（同 1.1.8 口径，登记 B-14）。若后续 CI 有旧平台，需在对应环境复跑 cstdint 2-TU/负向。
- **其它模块候选（只读观察，不在本模块写域，交对应 owner/lead）**：未在 cstdint 写域之外审计或修改；cstdint 与 cstddef/umbrella 共享 `docs/test-contract/cxx14.md` #18/#19/#20/#25 及负向目录口径，任务已与 cstddef 收尾衔接（cstddef 报告已存在）；无本模块遗留 P0/P1。

## 9. 结论

cstdint 模块在 1.1.9「声明 / 链接 / ODR」审查中：

- 公开 API 的声明修饰、可见性、链接属性与 ODR 面**未发现 P0 缺陷**：公开面仅 `using detail::X`（28 别名）+ typedef 链到宿主 `::X` + 55 个宿主同形宏；不引入函数/变量/模板/静态数据成员/占位符/新类型实体；头文件不产生强/弱符号（`nm -C` 仅用户符号）；2-TU 类型身份/宏值/尺寸/偏移跨 TU 一致（外部探针 8/8、`-m32` C++14 2/2、`-flto -Wodr` 2/2；gtest 2-TU 7/7）；C++14 与 C++98 两标准模式、GCC 6.4 口径与宿主 std 对照均无冲突；**库源码 0 改动**。
- **P1 = 0**：无源码修复项；C++98 不可用设施（`inline` 变量/`extern template`/显式实例化/别名模板）在本模块无消费点，按 B-14 登记边界，不伪造可选设施、不新增无消费点公开 API/宏/属性/TLS。
- 测试与文档同步（P2=3）：新增 C++14 2-TU ODR 测试 6 主 TU+1 辅 TU/23 TEST（原 5/19）、C++98 2-TU ODR 单元测试 6 主+3 辅/24 TEST（原 5 主+2 辅/21）、`NEG-STD: c++14` 负向 3 条（`tests/negative/cstdint/` 4→7）；cstdint 测试合计 10 主 TU + 2 辅 TU/40 TEST → 12 主 TU + 4 辅 TU/47 TEST（+2 主+2 辅+7 TEST）；契约标记 137/34 → 144/36（+7/+2，`--module cxx14` 实测）；`docs/test-contract/cxx14.md` 精确增量与 B-14 提案在本报告 §5/§6 交接（未直接改，task-236/lead 落盘）；本报告 9 节。
- 回归：`ctest -R cstdint` **12/12 PASS**（既有 10 + 新增 2）；负向 cstdint **7/7**、cxx14 **14/14** PASS（g++/clang++）；门禁 `test_purity --module cxx14 --gate` 16/16、`check_contract_refs --module cxx14` 5/5、`check_test_includes` PASS、`check_license_headers` bad=0、`platform_guard` 10 项 FAIL 0、`layer_guard` PASS、`git diff --check` rc=0；全量 `test_purity --gate` 唯一 A 违规属 variadic worker 未提交文件（§8 交接）；未 commit / 未切分支 / 未 push。
- 范围声明：本轮仅修改 cstdint 写域内文件（新增测试/负向/报告；库头 0 改动）；未改 `detail/platform/**` 其它、`tests/CMakeLists.txt`、其它模块、根文档、`docs/test-contract/cxx14.md`；跨模块与契约交接已在 §6/§8 登记并回报 lead。
