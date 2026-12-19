# 1.1.5 typeindex 模块异常规范审计与修复报告

> 任务：task-58（1.1.5 / typeindex 异常规范审计、P0 修复、测试与报告）。
> 分支 `ver115/typeindex`，基线 `84acc17ae`，worktree `/home/honor/桌面/tmp/cxx14-115-worktrees/typeindex`。
> 探针与日志目录：`/home/honor/桌面/tmp/cxx14-115-probes/typeindex/`（不随提交入库）。

## 0. 结论概览

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.5 / **noexcept、throw、异常规范**（异常规范族） |
| 模块 | `typeindex`：公开头 `include/cxx14/typeindex/typeindex.hpp`（130 行；`cxx14::type_index`、`cxx14::hash<type_index>`）；依赖宿主 `<typeinfo>`/`<cstddef>`、`cxx14/container`（`_Hash_impl`）、`cxx14/type_traits` |
| worktree / 分支 / 基线 | `/home/honor/桌面/tmp/cxx14-115-worktrees/typeindex` / `ver115/typeindex` / `84acc17ae` |
| 参考 | vendored GCC 6.4 `<typeindex>`（`third_party/gcc-6.4/include/c++/6/typeindex:54-103`）、宿主 `g++ 13.3.0 -std=c++14` 的 `std::type_index` / `std::hash<std::type_index>` / `std::type_info`（libstdc++ 13）、C++14 [type.index]/[type.index.hash]/[type.info]；C++98 档 `g++ 13.3.0`、`clang++ 18.1.3` |
| 结论 | **P0 = 1（已修）**：10 处无条件 `noexcept` 缺失（构造、六比较、`hash_code()`、`name()`、`hash<type_index>::operator()`）→ C++98 `throw()`，并同步修复 3 项派生 nothrow trait 误判。修后 C++14 对拍 26/26 一致（修前 13 DIFF）。**P1/B = 4（登记不改；3 项继承 + 1 项新跨模块）**；**P2 = 4（全部已补/已同步）**。无遗留 P0。 |
| 源码改动 | `include/cxx14/typeindex/typeindex.hpp`：10 处 `throw()` + 头部注释；未改共享 `detail/**`、未改 `version.hpp`/`cxx14.hpp`/`CMakeLists.txt` |
| 测试 | 新增 `tests/cxx14/typeindex/typeindex_cxx14_spec_test.cpp`（281 行，3 TEST / 26 `static_assert` / 9 个 `throw()` 成员函数指针；GLOB 自动注册为 CTest #328）；既有 5 个 unit gtest TU（37 TEST）+ 2 辅助 TU 不变；负向 4 条不变 |
| 文档同步 | `docs/test-contract/typeindex.md`（13 行异常保证列 + 头/计数/§1 异常说明/§7 清理）、3 个 unit 注释、`tests/cxx14/README.md` |
| 验证结果 | typeindex ctest 6/6 PASS（含 C++14 对拍 3/3）；selfsuff 1/1 PASS；`test_purity` 8/8；`check_contract_refs` 5/5；`check_test_includes` PASS（1050/21）；license 853 / bad=0；`fake_green_guard` 328/328；负向 4/4（g++、clang++）；单头严格编译 g++/clang++ × C++98/C++14 全 0 告警；旧头对照负向编译 2/2 失败 |
| 未验证项 | MSVC/旧 GCC/旧 Clang 本机不可验；模块独立 coverage 未跑（`CXX14_ENABLE_COVERAGE=OFF`）；全量 `cxx14_std14` 仅本模块 1/14 已构建（未作全量声明） |
| 提交 | 单提交于 `ver115/typeindex`，`fix(1.1.5/typeindex): 将 10 处无条件 noexcept 映射为 C++98 throw() 并补齐异常规范对拍`（hash 见回报）；`complete task-58` |

## 1. 审计口径与 P 级定义

- **范围**：`include/cxx14/typeindex/**`（仅 `typeindex.hpp`）、`tests/unit/typeindex/**`、`tests/cxx14/typeindex/**`、`tests/negative/typeindex/**`、`docs/test-contract/typeindex.md`；跨模块只报告不改（共享 `include/cxx14/detail/**` 归各 owner）。
- **判定三轨**（沿用 1.1.4/1.1.5 口径）：
  1. **声明层**：C++14 标准/参考头中该成员是否 `noexcept`/是否可抛，与 `cxx14` 头中实际异常规范（C++98 `throw()` 或缺省）逐项对拍；
  2. **trait 层**：`noexcept(expr)`、`is_nothrow_constructible/assignable/...`、成员函数指针类型（带/不带 `throw()`）在 C++14 标准模式与宿主 `std` 对拍；
  3. **行为层**：函数体是否存在可抛操作（分配、虚调用、用户回调、宿主 `type_info` 委托、哈希）——`throw()` 只允许出现在确实不抛的函数上。
- **A/B/C/D**：A = C++14 语义等价；B = 有边界近似（写明并测试）；C = 标准要求但 C++98 不可诚实模拟（不提供，负向证明）；D = C++11/14 后废弃/非标准扩展（不提供，负向证明）。
- **P 级定义**（`接口属性审查范围.md` §3.3）：
  - **P0**：错误规范造成可观察语义错误或 `terminate` 风险：`throw()` 体内存在可抛操作；条件 `noexcept` 被写成无条件 `throw()`；C++14 无条件 `noexcept` 缺失导致 `noexcept(expr)`/`is_nothrow_*` 误判；trait 声称 nothrow 而实际可抛；关键路径规范错致合法用法编译失败/terminate。
  - **P1/B**：条件 `noexcept` 无法在 C++98 表达、旧编译器近似、宿主/ABI 边界、动态异常规范差异、`noexcept` 运算符缺失等——**登记不改**，不得写成 A。
  - **P2**：测试/契约/文档缺口与对拍补充（可做则做）。
  - **红线**：不把 B 伪装成 A；不因"无 throw() 声明"而假 `delete`；不为无异常面添加 `noexcept`/`throw(T)`；不越界改共享 detail/平台层。
- **环境**：Ubuntu 24.04.5 LTS aarch64；`g++ 13.3.0`、`clang++ 18.1.3`（使用 libstdc++ 13 宿主头）；CMake + Ninja；本机仅 x86_64 之外无 MSVC/旧 GCC。`g++ -std=c++98` 为 C++98 档主对拍，`-std=c++14` 为 C++14 标准模式对拍（`tests/cxx14` 规则：仅公开聚合头、无 `#if`、无编译器宏）。
- **type_index 的异常规范面**：标准 [type.index] 20.13.2 的构造、六比较、`hash_code()`、`name()` 全部 `noexcept`；[type.index.hash] 20.13.6 的 `hash<type_index>::operator()` 亦 `noexcept`。`type_index` 内部仅 `const std::type_info* _M_target`，无用户声明拷贝/移动/析构（隐式特殊成员不抛）。本模块无自由函数、无 `throw(T...)` 动态规范、无用户可见分配。

## 2. C++14 规范清单与对照矩阵

### 2.1 逐行对照（对应契约 23 行）

| 契约 | 接口 / 表达式 | C++14 标准 | GCC 6.4 参考 | 1.1.4 状态 | 1.1.5 状态 | 等级 |
|---|---|---|---|---|---|---|
| A1 | `type_index(const std::type_info&)` | `noexcept` | `:54` `noexcept` | 无规范（`noexcept==0`） | **`throw()`**（`:62`） | A（P0-1） |
| A2 | 拷贝构造（隐式） | `noexcept` | 隐式 | 隐式（不抛） | 隐式（不抛；`:66-` 无用户声明） | A |
| A3 | 拷贝赋值（隐式） | `noexcept` | 隐式 | 隐式（不抛） | 隐式（不抛） | A |
| A4 | `operator==` | `noexcept` | `:58` | 无规范 | **`throw()`**（`:66`） | A（P0-1） |
| A5 | `operator!=` | `noexcept` | `:62` | 无规范 | **`throw()`**（`:70`） | A（P0-1） |
| A6 | `operator<` | `noexcept` | `:66` | 无规范 | **`throw()`**（`:74`） | A（P0-1） |
| A7 | `operator<=` | `noexcept` | `:70` | 无规范 | **`throw()`**（`:78`） | A（P0-1） |
| A8 | `operator>` | `noexcept` | `:74` | 无规范 | **`throw()`**（`:82`） | A（P0-1） |
| A9 | `operator>=` | `noexcept` | `:78` | 无规范 | **`throw()`**（`:86`） | A（P0-1） |
| A10 | `hash_code() const` | `noexcept` | `:82` | 无规范 | **`throw()`**（`:90`） | A（P0-1） |
| A11 | `name() const` | `noexcept` | `:86` | 无规范 | **`throw()`**（`:107`） | A（P0-1） |
| A12 | `hash<type_index>::operator() const` | `noexcept` | `:103` | 无规范 | **`throw()`**（`:124`） | A（P0-1） |
| A13 | 有序容器键（set/map/multiset） | 容器保证 | 容器保证 | 不变 | 不变 | A |
| A14 | 无序容器键（unordered_set/map） | 容器保证 | 容器保证 | 不变 | 不变 | A |
| A15 | `unordered_*<type_index>` swap | 容器保证 | 容器保证 | 不变 | 不变 | A |
| A16 | 宿主 `std::type_info` 互操作（构造/name/==/</before） | 宿主 `type_info` 成员 C++11+ 均 `noexcept` | 同 | 委托，无规范 | 委托（宿主 `noexcept` 委托；见 B-3） | A |
| B1 | 内部链接/函数局部类跨 TU 身份 | 实现定义 | 宿主 ABI | 登记 | 登记（不改） | B |
| B2 | `hash_code()` 数值 | 不跨实现承诺 | 宿主值不同 | 登记 | 登记（不改） | B |
| B3 | `-fno-rtti` 边界 | 依赖 RTTI | GCC/Clang 拒绝、MSVC 允许 | 登记 | 登记（不改） | B |
| C1 | `type_info::before()` 成员 | 不可移植/非标准面 | — | 不提供，负向 | 不变 | C |
| C2 | `operator<<` | 非标准 | — | 不提供，负向 | 不变 | C |
| D1 | `raw_name()` | 非标准/已废弃 | — | 不提供，负向 | 不变 | D |
| D2 | 默认构造 `type_index()` | 标准无 | — | 不提供，负向 | 不变 | D |

> 参考行号：GCC 6.4 `third_party/gcc-6.4/include/c++/6/typeindex`（`hash<type_index>::operator()` 在 `:103`）；宿主 `g++ 13.3.0` `/usr/include/c++/13/typeindex` 同为 `noexcept`（并额外有 C++20 `<=>`）。宿主 `std::type_info` 的 `name()/before()/==/!=/hash_code()` 在 C++11+ 头中为 `noexcept`。

### 2.2 特殊成员 / 类型 trait 补充对照

| 观察项 | 1.1.4 状态 | 1.1.5 状态 | 说明 |
|---|---|---|---|
| `is_nothrow_default_constructible<type_index>` | `false`/`false` | 不变 | 无默认构造（D2） |
| `is_nothrow_copy_constructible` / `move_constructible` | `true`/`true` | 不变 | 隐式拷贝；`type_index&&` 绑拷贝（见 B-2 边界） |
| `is_nothrow_copy_assignable` / `move_assignable` | `true`/`true` | 不变 | 隐式赋值 |
| `is_nothrow_destructible` | `true` | 不变 | 隐式析构 |
| `is_nothrow_default_constructible<hash>` / copy / move / dtor | `true`×4 | 不变 | 空函子 |
| `is_nothrow_constructible<type_index, const type_info&>` | `false`/std `true` | **`true`/`true`** | P0 派生修正 |
| `is_nothrow_constructible<type_index, type_info&>` | `false`/std `true` | **`true`/`true`** | P0 派生修正 |
| `is_nothrow_assignable<type_index&, const type_info&>` | `false`/std `true` | **`true`/`true`** | P0 派生修正（隐式转换构造 + 赋值） |

### 2.3 修后规范摘要

- 10 处无条件 `noexcept` → C++98 `throw()`：`type_index(const type_info&)`、六个比较、`hash_code() const`、`name() const`、`hash<type_index>::operator() const`（`include/cxx14/typeindex/typeindex.hpp:62,66,70,74,78,82,86,90,107,124`）。
- A2/A3 保持隐式（不加用户声明，以维持 C++98 平凡可拷贝与 C++14 隐式 `noexcept`）；A13–A15 由标准容器提供，不改。
- C++98 档 `throw()` 等价"不抛"；C++14/17/20 标准模式 `throw()` 仍合法且等价 `noexcept(true)`（已实测 `-Wdeprecated` 0 告警，见 §3.2）。
- 无 `throw(T...)`、无 `noexcept(expr)` 条件规范（C++98 不可表达，且本模块无条件可抛面）、无新增 `= delete`/默认构造。

## 3. 对拍与探针证据

> 全部日志位于 `/home/honor/桌面/tmp/cxx14-115-probes/typeindex/`；探针源码亦在该目录（`oracle_probe.cpp`、`cxx98_trait_probe.cpp`、`cxx98_strict_tu.cpp`、`member_ptr_spec_pos.cpp`、`noexcept_static_assert.cpp`、`old_include/cxx14/typeindex/typeindex.hpp` 旧头 overlay）。

### 3.1 C++14 标准模式 oracle（`oracle_probe.cpp`，26 checks）

修前 `g++` / `clang++` 均 `checks=26 fails=13`（`oracle_probe_before_{g++,clang++}.log`），差异全为 type_index 异常规范缺失：

```
DIFF  type_index(const type_info&)                         ours=0 std=1
DIFF  type_index::operator==                               ours=0 std=1
DIFF  type_index::operator!=                               ours=0 std=1
DIFF  type_index::operator<                                ours=0 std=1
DIFF  type_index::operator<=                               ours=0 std=1
DIFF  type_index::operator>                                ours=0 std=1
DIFF  type_index::operator>=                               ours=0 std=1
DIFF  type_index::hash_code()                              ours=0 std=1
DIFF  type_index::name()                                   ours=0 std=1
DIFF  hash<type_index>::operator()                         ours=0 std=1
DIFF  T: is_nothrow_constructible<TI, const type_info&>    ours=0 std=1
DIFF  T: is_nothrow_constructible<TI, type_info&>          ours=0 std=1
DIFF  T: is_nothrow_assignable<TI&, const type_info&>      ours=0 std=1
```

修后两编译器均 `checks=26 fails=0`（`oracle_probe_after_{g++,clang++}.log`）。26 项组成：10 个 `noexcept(expr)` + 3 个派生 nothrow trait + 13 个既有特殊成员/hash 函子 trait 与 3 个运行期语义值检查（修前后值检查全一致，修复不改行为）。其它 13 项 trait 修前即与 `std` 一致（未受影响）。

### 3.2 C++98 档与严格编译

- **C++98 trait 探针**（`cxx98_trait_probe.cpp`，`-std=c++98`，借助 GCC/Clang `__is_nothrow_*`/`CXX14_TT_NOTHROW_*` 观测）：
  - 旧头：`ntc<TI,const type_info&>=0 ntc<TI,type_info&>=0 nta<TI&,const type_info&>=0 nc=1 nm=1`
  - 新头：`ntc<TI,const type_info&>=1 ntc<TI,type_info&>=1 nta<TI&,const type_info&>=1 nc=1 nm=1`
  - 两编译器一致（`cxx98_trait_probe_{old_,}{g++,clang++}.log`）；说明 C++98 档下 `CXX14_TT_NOTHROW_*` 可观测修正。旧编译器无 builtin 时 fallback 保守假（B-1），故 C++98 unit 不断言这些值。
- **C++98 严格 TU**（`cxx98_strict_tu.cpp`：构造 `type_index`、比较、`hash_code()`、`name()`、`hash` 调用；`typeid(int)`/`typeid(double)` 动态取 `lo/hi`）：新头两编译器 `rc=0` 且运行 `rc=0`；旧头同样可编译（旧头无 `throw()`），行为值检查一致。附带发现：宿主 `type_info::before` 顺序不按声明顺序（`typeid(int)` 与 `typeid(double)` 方向依宿主 ABI）——探针改为按 `a<c` 动态择 `lo/hi`，印证 A6/B 边界只可委托不可硬编码；不构成本模块缺陷。
- **单头严格编译**：`g++`/`clang++` × `-std=c++98`/`-std=c++14`，`-Wall -Wextra -Werror -pedantic -I include -fsyntax-only include/cxx14/typeindex/typeindex.hpp` → 4/4 `rc=0`（`standalone_strict_compile.log`）；C++14 模式 0 告警（`throw()` 未被 `-Wdeprecated` 警告；另测 `-std=c++14|c++17|c++20 -Wdeprecated` 含 `throw()` 声明 0 告警）。

### 3.3 正/负向编译探针（声明可观察性）

| 探针 | 新头（两编译器） | 旧头 overlay（两编译器） | 日志 |
|---|---|---|---|
| `noexcept_static_assert.cpp`（10 个 `static_assert(noexcept(...)==true)` + 3 trait） | `rc=0` | g++ `rc=1`：`static assertion failed: ctor`；clang `rc=1`：`static assertion failed due to requirement 'noexcept(cxx14::type_index(::std::declval()))': ctor` | `noexcept_static_assert_old_{g++,clang++}.log` |
| `member_ptr_spec_pos.cpp`（9 个 `throw()` 成员函数指针绑定并调用；不含构造，取构造地址非法） | `rc=0` 且运行 `rc=0` | clang `rc=74`：`target exception specification is not superset of source`；g++ `rc=0`（GCC 容忍窄化绑定，**不作负向证据**） | `member_ptr_spec_old_{g++,clang++}.log` |
| 新 C++14 测试 vs 旧头 overlay | `rc=0` 3/3 PASS | g++ `rc=1`（首错 `typeindex_cxx14_spec_test.cpp:104: static assertion failed: is_nothrow_assignable... (0 == 1)`）；clang `rc=1`（`typeindex_cxx14_spec_test.cpp:260: target exception specification is not superset of source`，20 errors） | `cxx14_typeindex_spec_old_{g++,clang++}.log` |

> 负向对照使用 `-I old_include -I include`（`old_include/cxx14/typeindex/typeindex.hpp` 由 `git show HEAD:include/cxx14/typeindex/typeindex.hpp` 生成），只覆盖 `typeindex.hpp`，其余头/测试不变；旧头 = 修前 `84acc17ae` 状态。

### 3.4 入库 C++14 对拍/回归测试

- 文件：`tests/cxx14/typeindex/typeindex_cxx14_spec_test.cpp`（281 行；`static_assert(CXX14_TEST_STD_LEVEL >= 201402L)` 守卫；只 include `<cxx14/typeindex/typeindex.hpp>` 与 `<cxx14/type_traits/type_traits.hpp>` 公开聚合头 + 宿主 `<typeindex>/<typeinfo>/<type_traits>/<cstddef>/<utility>` + gtest；无 `#if`/无编译器宏/无 main/无 `GTEST_SKIP`）。
- **3 个 TEST**（`TEST(TypeIndexCxx14Spec, ...)`）：
  1. `TenNoexceptExpressionsMatchStd`：10 个 `noexcept(表达式)` 与 `std` 对拍 + 运行期语义（相等/序/name/hash 关系；序只按宿主 `before` 对拍，不硬编码方向）。
  2. `DerivedNothrowTraitsMatchStd`：3 个派生 trait（`is_nothrow_constructible<TI, const type_info&>`、`<TI, type_info&>`、`is_nothrow_assignable<TI&, const type_info&>`）及 12 个特殊成员/hash 函子 trait 对拍。
  3. `ThrowSpecMemberPointersBindAndCall`：9 个带 `throw()` 成员函数指针绑定 + 调用对拍（直接锁定声明函数类型；若 10 处声明缺 `throw()`，clang 直接编译失败，g++ 至少 `noexcept` static_assert 失败）。
- 共 **26 个 `static_assert`**（10 + 3 + 12 + 1 标准模式守卫）与 9 个成员函数指针；`throw()` 在 C++14 模式合法且等价 `noexcept(true)`。
- 注册：GLOB `tests/cxx14/*/*_test.cpp` → `cxx14_test_cxx14_typeindex_typeindex_cxx14_spec_test`（CTest #328，标签 `cxx14_public;cxx14_std14;cxx14_module_typeindex`；编译含 `-std=c++14 -DCXX14_TEST_STD_LEVEL=__cplusplus -DCXX14_TEST_TT_A3_EXACT=1 -DCXX14_TEST_TT_A4_MOVE_EXACT=1 -DCXX14_TEST_TT_A4_NOTHROW_EXACT=1`；旧编译器由 `CXX14_ENABLE_CXX14_TESTS=AUTO` 自动不注册）。
- 运行：手工 g++/clang++ 均 3/3 PASS（`cxx14_typeindex_spec_{g++,clang++}.log`）；ctest 含于 6/6 PASS（`ctest_typeindex.log`）。
- 选择 C++14 模式而非 C++98 unit 的理由：`noexcept(expr)` 与 nothrow trait 精确可观察性仅 C++14 模式成立；C++98 档对旧编译器只有近似 fallback（B-1），在 unit 中断言会固化近似值。既有 unit 的隐式特殊成员 `is_nothrow_*` 断言保留并仍通过（5 个 unit TU / 37 TEST，其中 12 项 trait 断言在 `special_member_access_test.cpp`）。

### 3.5 负向套件

- `tests/negative/typeindex/` 4 条（`neg_default_constructor_not_provided.cpp`、`neg_before_member_not_provided.cpp`、`neg_raw_name_not_provided.cpp`、`neg_operator_stream_not_provided.cpp`）未改：本轮修复只改声明异常规范，不改变任何表达式/名字的合法接受面，无新增应拒绝构造；旧头 overlay 编译失败充当"修复前状态"的负向对照。
- 运行：`run_negative_tests.py --repo . --module typeindex --cxx g++|clang++ --jobs 2` → 各 **4/4 PASS**（`negative_{g++,clang++}.log`）。

## 4. P0 判定与修复

### 4.1 问题（P0-1）

C++14 中 `type_index` 的构造、六比较、`hash_code()`、`name()` 与 `hash<type_index>::operator()` 共 **10 个成员均为无条件 `noexcept`**，而 1.1.4 头文件中这 10 处**没有任何异常规范**（无 `throw()`）。可观察后果：

- C++14 标准模式下：`noexcept(cxx14::type_index(...))`、`noexcept(a == b)` 等 10 个表达式为 `false`（`std` 为 `true`）；派生 `is_nothrow_constructible<type_index, const type_info&>`、`<type_index, type_info&>`、`is_nothrow_assignable<type_index&, const type_info&>` 为 `false`（`std` 为 `true`）。
- 1.1.4 报告已登记为 **P1-1（继承 1.1.3 noexcept 族，留待 noexcept/属性专轮）**；1.1.5 即该轮，按 1.1.5 口径"无条件 noexcept 缺失导致 `noexcept`/trait 误判"升级为 **P0 必修**。
- 其余 A 类例外（容器键、宿主互操作）运行行为正确，不构成本次 P0。

### 4.2 根因

1.1.3 按纯 C++98 形态实现 `type_index` 时去掉了 `noexcept`，但未按"无条件 `noexcept` 映射 C++98 `throw()`"的规则补规范；契约异常保证列只写"不抛"（行为描述），未表达为可观察规范；旧编译器/单元测试（C++98 模式）未覆盖 `noexcept(expr)`。

### 4.3 修法

- `include/cxx14/typeindex/typeindex.hpp`：10 处函数声明加 `throw()`（C++98 等价"不抛"；C++14/17/20 下 `throw()` 仍合法且等价 `noexcept(true)`；不引入宏、不改变函数类型以外的任何内容）：
  - `:62 type_index(const ::std::type_info& __rhs) throw()`
  - `:66/:70/:74/:78/:82/:86` 六个比较 `... const throw()`
  - `:90 hash_code() const throw()`
  - `:107 name() const throw()`
  - `:124 hash<type_index>::operator()(const type_index& __ti) const throw()`
- 函数体非抛核查（`throw()` 安全性）：
  - 构造：仅 `_M_target(&__rhs)` 指针存储，不抛；
  - `==`/`!=`：委托宿主 `type_info::operator==/!=`（宿主 C++11+ 声明 `noexcept`；GCC6.4/宿主 13 实现不抛）；
  - `<`/`<=`/`>`/`>=`：委托宿主 `type_info::before`（宿主 C++11+ `noexcept`；实现为指针/`strcmp`，不抛）；
  - `hash_code()`：`name()` 取宿主字符串 + 长度循环 + `_Hash_impl::hash(__n, __len)`（`detail/container/functional_hash.hpp:100-120`，纯指针算术/字节 FNV-1a；不分配、不虚调用、无用户代码；**其自身缺 `throw()` 声明属跨模块 B-4，见 §5/§8，当前实现不抛**）；
  - `name()`：直接返回宿主 `type_info::name()`；
  - `hash::operator()`：调用 `hash_code()`（已 `throw()`）。
- 未改：A2/A3 隐式特殊成员（不添加用户声明以保持平凡/隐式 `noexcept`）；A13–A15 容器行为；负向面；共享 `detail/**`。
- 契约与文档同步（P2）：`docs/test-contract/typeindex.md` 13 行异常保证列改为 `` `throw()`（C++14 `noexcept`） ``（A2/A3 为"不抛（隐式；C++14 noexcept）"），头行数 102→130、测试计数更正为"5 个 gtest TU + 2 辅助 TU / 37 TEST + tests/cxx14 1 TU / 3 TEST"，§1 异常说明改写（原"除 `name()` 外"事实错误、"不声明异常规范"已过时），§7 清理历史过期数字/不存在测试项；3 个 unit 注释（`explicit_implicit_test.cpp:33-35`、`special_member_access_test.cpp:30-35`、`typeindex_const_test.cpp:22-23`）；`tests/cxx14/README.md` 同步 typeindex（及 functional/bitset/move 既有用例）说明。
- 回归锁：新增 `tests/cxx14/typeindex/typeindex_cxx14_spec_test.cpp`（§3.4）；旧头对照负向 + `noexcept` 编译探针（§3.3）。

### 4.4 影响面与验收

- 影响：`noexcept(expr)` 10 处由 `false`→`true`；3 项派生 nothrow trait 由 `false`→`true`；成员函数指针类型带 `throw()` 可绑定（罕见）；运行值/算法/布局/ABI 未变（`_M_target` 唯一成员，无新增成员）；C++98 行为未变（`throw()` 声明不改变调用约定/值语义）。
- 验收：oracle 26 项修前 13 DIFF → 修后 0；C++14 测试 3/3 PASS；ctest typeindex 6/6 PASS；旧头对照负向编译失败；单头严格编译 0 告警；既有 unit 37 TEST、selfsuff 1/1、负向 4/4、全部门禁 PASS。
- 无副作用：未触发新析构/移动/ABI 变化；`ver115/typeindex` 仅本模块文件。

## 5. P1/B 登记（登记不改）

| 编号 | 边界/限制 | 证据/说明 | 处置 |
|---|---|---|---|
| B-1（继承） | C++98 档无法拼写 `noexcept`；旧编译器无 `__is_nothrow_*` builtin 时 `CXX14_TT_NOTHROW_*` fallback 保守为 `false`（`is_nothrow_constructible` 非拷贝形态、`is_nothrow_assignable` 等），不可精确观测 | 本机 g++13/clang18 有 builtin，C++98 探针 `1/1/1`；旧编译器 fallback 归 `type_traits` 模块口径（B 类），非 typeindex 可修 | 登记 B，不改；C++98 unit 不断言这些 trait 值，精确回归放 C++14 模式 |
| B-2（继承） | `cxx14::move` 对无 tag 构造的平凡可拷贝类（`type_index`）只能退化拷贝：`cxx14::move(x)` 返回 `T&`，`type_index&&` 形式在 cxx14 不接受而 `std` 接受（1.1.4 已登记 B-①） | 1.1.4 §5 B-①，58 项表达式 53 对齐/5 差异全此边界 | 非异常规范族，本轮不重复修 |
| B-3（继承） | 宿主 ABI/实现边界：`type_info::before` 顺序依宿主（本机不按声明序）；`hash_code()` 数值不跨实现（cxx14 FNV-1a vs 宿主）；`-fno-rtti` GCC/Clang 拒绝而 MSVC `/GR-` 允许静态 `typeid`（历史专用 TU 已随 1.1.4 重写移除；本机不做 `-fno-rtti` 声明） | 现有 unit/探针只对拍关系不硬编码；`cxx98_strict_tu.cpp` 动态择 `lo/hi` 验证 | 登记 B（契约 B1–B3），不改 |
| B-4（新，跨模块） | `hash_code()` 依赖的 `_Hash_impl::hash(const void*, size_t, size_t)`、`_Hash_impl::hash(const _Tp&)`、`_hash_bytes`（`include/cxx14/detail/container/functional_hash.hpp:100-126`）自身**未声明 `throw()`/`noexcept`**；`type_index::hash_code() throw()` 的安全性当前依赖其实现纯算术（无分配/无虚调用/无用户代码） | 静态审查 `functional_hash.hpp:100-126`；运行探针 `hash_code()` 正常且未抛；`throw()` 声明已按 C++14 标准语义自查函数体 | **不越界改**（共享 detail 归 functional）；1.1.5 报告建议 functional 审计时补 `throw()` 或确认；当前实现不抛，typeindex 自身 `throw()` 成立，不构成 typeindex P0 |

## 6. P2 与测试/文档补充

| 编号 | 缺口 | 本模块处理 | 状态 |
|---|---|---|---|
| P2-1 | 契约 `typeindex.md` 异常说明事实错误（"除 `name()` 外"）、异常保证列只写"不抛"、头行数 102 过期、测试计数"1 主 TU/15 TEST"过期、§7 含已移除测试与历史数字 | 13 行异常列同步 `` `throw()`（C++14 `noexcept`） ``；头 130；计数 5 gtest TU+2 辅助/37 TEST + tests/cxx14 1 TU/3 TEST；§1 改写；§7 校正/标历史 | 已做 |
| P2-2 | 3 处 unit 注释仍称"hash_code/name 与 hash::operator() 缺 noexcept（C++14 std 均 noexcept）"及"P1 登记" | 同步为"10 处已写 `throw()`；精确 no-throw 断言在 `tests/cxx14/typeindex/`" | 已做 |
| P2-3 | `tests/cxx14/README.md` 称"当前只有 type_traits 模式"且用例清单缺 functional/bitset/move/typeindex | 更新说明与用例表（含本模块行与"如何新增"） | 已做（共享文件，合并注意） |
| P2-4 | 缺 `noexcept`/nothrow trait 对拍测试（1.1.4 的 58 项表达式测试全在 C++98 模式且只测值/接受性） | 新增 `tests/cxx14/typeindex/typeindex_cxx14_spec_test.cpp`（3 TEST、26 static_assert、9 成员指针）；作为 P0 回归锁 | 已做 |

未做项（说明理由）：
- **模块独立覆盖率**：构建 `CXX14_ENABLE_COVERAGE=OFF`（模块按需构建，不跑全树 coverage）；引用 1.1.4 全树 100% 基线，**建议 lead 合并后运行全树 `coverage_report.py --gate`/ctest 复验**。
- **`tests/regression/typeindex/` 新增回归 TU**：本 P0 是声明规范缺失而非运行期缺陷；`tests/cxx14/typeindex/...` 编译期 `static_assert` + 成员指针绑定即回归锁，旧头 overlay 编译失败即负向回归对照，故不双写。
- **`tests/negative/typeindex/` 新增**：修复不引入新拒绝面（合法/非法表达式集合不变），无需新负向；既有 4 条 PASS。
- **全量 `cxx14_std14`**：仅构建并运行本模块 1/14 TU（其余 Not Run），不作全量声明；合并后由 lead `ctest -L cxx14_std14` 全量验证。
- **MSVC/旧 GCC/Clang**：本机无环境，未验证；`throw()` 为既有代码广泛使用的 C++98 惯用写法（与同版本头一致），建议五机严格复验确认 MSVC 0 告警。

## 7. 验证命令与结果

环境：`Ubuntu 24.04.5 LTS` aarch64，`g++ 13.3.0`、`clang++ 18.1.3`；worktree 根 `/home/honor/桌面/tmp/cxx14-115-worktrees/typeindex`；`P=/home/honor/桌面/tmp/cxx14-115-probes/typeindex`；`B=/home/honor/桌面/tmp/cxx14-115-builds/typeindex`。

```bash
# 1) 配置（后台）
cmake -S . -B $B -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON \
  -DCXX14_ENABLE_API_GUARD=OFF -DCXX14_ENABLE_COVERAGE=OFF \
  -DCXX14_ENABLE_CXX14_TESTS=AUTO -DCXX14_ENABLE_INFRA_TESTS=OFF -DCXX14_ENABLE_INSTALL=ON
# → rc=0；14 cxx14 TU；A3=1 A4_move=1 A4_nothrow=1；单元 256 TU / 集成 17 / 回归 41（cmake_configure.log）

# 2) 构建 typeindex + selfsuff 目标（-j2）
ninja -C $B -j2 cxx14_test_unit_typeindex_typeindex_test \
  cxx14_test_unit_typeindex_explicit_implicit_test \
  cxx14_test_unit_typeindex_special_member_access_test \
  cxx14_test_unit_typeindex_typeindex_const_test \
  cxx14_test_unit_typeindex_typeindex_value_category_test \
  cxx14_test_cxx14_typeindex_typeindex_cxx14_spec_test
ninja -C $B -j2 cxx14_test_unit_cxx14_selfsuff_test
# → 0 告警；日志 ninja_typeindex_targets.log / ninja_selfsuff.log

# 3) ctest
ctest --test-dir $B -R typeindex --output-on-failure -j2
# → 6/6 PASS（5 个 unit/typeindex + cxx14_typeindex_...spec_test；ctest_typeindex.log；标签 cxx14_module_typeindex / cxx14_public / cxx14_std14）
ctest --test-dir $B -R selfsuff --output-on-failure
# → 1/1 PASS（ctest_selfsuff.log）

# 4) 门禁
python3 tools/test_purity.py --repo . --module typeindex --gate
# → 8/8 PASS（R1–R8 违规 0；gtest TU 6 + 辅助 2 + 负向 4 共 12 cpp；C++14 目录 1）
python3 tools/check_contract_refs.py --repo . --module typeindex
# → 5/5 PASS（1 文件；A/B 行 16；B 行 3；标记 69 / 5 文件）
python3 tools/check_test_includes.py --repo .
# → PASS（1050 cxx14 include / 允许 21 头 / 0 细粒度）
python3 tools/check_license_headers.py --repo .
# → total=853 derived=68 self=785 bad=0
python3 tools/fake_green_guard.py --repo . --build-dir $B
# → PASS（预期登记 328 / 实际 328 / violations=0）
python3 tools/run_negative_tests.py --repo . --module typeindex --cxx g++ --jobs 2
python3 tools/run_negative_tests.py --repo . --module typeindex --cxx clang++ --jobs 2
# → 各 4/4 PASS（negative_{g++,clang++}.log）
# 门禁汇总日志：gates.log

# 5) 单头严格编译（C++98/C++14 × g++/clang++）
for std in c++98 c++14; do for c in g++ clang++; do
  $c -std=$std -Wall -Wextra -Werror -pedantic -I include -fsyntax-only include/cxx14/typeindex/typeindex.hpp
done; done
# → 4/4 rc=0（standalone_strict_compile.log）

# 6) 手工 C++14 对拍测试（两编译器，0 告警）
for c in g++ clang++; do
  $c -std=c++14 -Wall -Wextra -Werror -pedantic -DCXX14_TEST_STD_LEVEL=__cplusplus \
    -I include -isystem third_party/googletest/include -isystem third_party/googletest \
    tests/cxx14/typeindex/typeindex_cxx14_spec_test.cpp \
    /home/honor/桌面/tmp/cxx14-115-builds/functional/tests/libcxx14_gtest.a \
    /home/honor/桌面/tmp/cxx14-115-builds/functional/tests/libcxx14_gtest_main.a \
    -pthread -o $P/cxx14_typeindex_spec_$c
  $P/cxx14_typeindex_spec_$c
done
# → 各 3/3 PASS（cxx14_typeindex_spec_{g++,clang++}.log）

# 7) oracle / 探针（g++/clang++ -std=c++14）
$c -std=c++14 -I include $P/oracle_probe.cpp -o $P/oracle_probe_$c && $P/oracle_probe_$c
# → 修后 checks=26 fails=0；修前（旧头 overlay）checks=26 fails=13
# 旧头对照：$c -std=c++14 -I $P/old_include -I include <probe>.cpp → rc=1（负向）
```

探针与日志清单（`$P`）：`oracle_probe_before_{g++,clang++}.log`、`oracle_probe_after_{g++,clang++}.log`、`cxx98_trait_probe_{old_,}{g++,clang++}.log`、`cxx98_strict_tu_*`、`member_ptr_spec_old_{g++,clang++}.log`、`noexcept_static_assert_old_{g++,clang++}.log`、`cxx14_typeindex_spec_{g++,clang++}.log`、`cxx14_typeindex_spec_old_{g++,clang++}.log`、`ctest_typeindex.log`、`ctest_selfsuff.log`、`ctest_cxx14_std14.log`、`gates.log`、`negative_{g++,clang++}.log`、`cmake_configure.log`、`ninja_typeindex_targets.log`、`ninja_selfsuff.log`、`fake_green_guard.log`、`standalone_strict_compile.log`、`old_include/cxx14/typeindex/typeindex.hpp`。

## 8. 跨模块 / 风险 / 合并注意

- **functional（共享 detail）**：B-4 `_Hash_impl::hash` / `_hash_bytes` 无 `throw()`/`noexcept` 声明；typeindex 的 `hash_code() throw()` 依赖其实现不抛（当前纯算术）。未改 `detail/container/functional_hash.hpp`；建议 functional 1.1.5 审计时补规范或确认；若 functional 后续把 `_Hash_impl` 改为可抛（如分配/异常路径），需同步本模块 P0 复核。
- **type_traits**：B-1 旧编译器 nothrow trait fallback 口径；本模块 `throw()` 与 C++14 对拍不受影响；C++14 测试通过 `CXX14_TEST_STD_LEVEL`/`CXX14_TEST_TT_*` 复用其能力检测。
- **共享文档**：`tests/cxx14/README.md` 为本轮唯一共享文件改动（首段、code block、用例清单加 functional/bitset/move/typeindex、如何新增 1 项）；若其他模块 agent 同时改此文件，合并时需并集，避免覆盖。
- **模块私有文件**：`include/cxx14/typeindex/typeindex.hpp`、`docs/test-contract/typeindex.md`、3 个 unit 注释、新测试目录 `tests/cxx14/typeindex/`、报告；无跨模块源码依赖变动。
- **风险**：
  1. MSVC/旧 GCC/Clang 未本机验证（`throw()` 映射在 C++98 与 C++14+ 均合法；MSVC 对空 `throw()` 按 `__declspec(nothrow)` 处理，与既有 `mutex.hpp`/`system_error.hpp` 等大量 `throw()` 头一致；建议五机严格复验）。
  2. `-Wdeprecated` 在 C++14/17/20 对 `throw()` 无告警（已实测），但未来标准模式/编译器若收紧，可按项目宏策略调整（当前库无 `noexcept` 宏，保持字面 `throw()` 与全库一致）。
  3. 模块独立 coverage 未跑、全量 cxx14_std14 未全构建；合并后需全量复验。
  4. `hash<type_index>` 数值仍为 FNV-1a（B2），本轮未改（非异常规范面）。
- **后续建议**：lead 合并后执行全树 `ctest`（含 `-L cxx14_std14`）、`coverage_report.py --gate`、五机严格编译（重点 MSVC `throw()` 0 告警）；将 B-4 转给 functional。

## 9. 变更文件清单

| 文件 | 变更 |
|---|---|
| `include/cxx14/typeindex/typeindex.hpp` | 10 处声明加 `throw()`（`:62,66,70,74,78,82,86,90,107,124`）+ 头注释（130 行；diff 14+/12-） |
| `tests/cxx14/typeindex/typeindex_cxx14_spec_test.cpp` | **新增**（281 行；3 TEST / 26 static_assert / 9 `throw()` 成员函数指针；C++14 标准模式对拍与 P0 回归锁；GLOB 自动注册 CTest #328） |
| `docs/test-contract/typeindex.md` | 头行数 102→130；测试计数 1 主 TU/15 TEST → 5 gtest TU+2 辅助/37 TEST + tests/cxx14 1 TU/3 TEST；§1 异常说明重写；A1–A12、A16 共 13 行异常保证列同步；§7 完成清单校正 |
| `tests/unit/typeindex/explicit_implicit_test.cpp` | 注释同步（不再称 P1 登记/缺 noexcept） |
| `tests/unit/typeindex/special_member_access_test.cpp` | 注释同步（hash_code/name/hash::operator() 已写 `throw()`；精确断言见 tests/cxx14） |
| `tests/unit/typeindex/typeindex_const_test.cpp` | 注释同步（noexcept 属性差异已在本轮收口） |
| `tests/cxx14/README.md` | 首段/code block/用例清单（functional、bitset、move、typeindex）与"如何新增"同步 |
| `docs/验证/1.1.5/typeindex.md` | **新增**（本报告） |

未改动：`version.hpp`、`cxx14.hpp`、`CMakeLists.txt`（含 `tests/CMakeLists.txt`）、`include/cxx14/detail/**`、`file-format` 等其它模块、`docs/9机/**`、`九机验证报告.md`、主仓文件。

## 10. 铁面测试整改（1.1.5 G6，2026-12-19）

按 `docs/铁面测试规范.md`：C++98 测试禁能力/档位/平台宏与 std oracle；类类型精确 trait 断言迁 `tests/cxx14/` 严格对拍。

- `tests/unit/typeindex/special_member_access_test.cpp`：删 `support/cxx14_trait_exact.hpp` include 与 2 条 `CXX14_TT_EXACT_OR` 的 `std::type_info` 不可拷贝/不可默认构造断言（迁入 `tests/cxx14/type_traits/type_traits_cxx14_class_matrix_test.cpp`，`STRICT_VALUE_EQ(is_copy_constructible/default_constructible, std::type_info)` 与 std 严格对拍）；注释同步，保留公开可移植的访问控制/派生/名字回归断言。
- `tests/cxx14/typeindex/typeindex_cxx14_spec_test.cpp`：`static_assert(CXX14_TEST_STD_LEVEL >= 201402L)` 改为纯 C++14 语言设施自检（`constexpr sum_to_six()` 循环体为 C++14 新增，不依赖任何配置宏）。
- `tests/negative/typeindex`、`include/cxx14/typeindex/**` 未改（异常规范面维持 §1–§9）。
- 验证：typeindex 模块 6 项用例（unit 5 + cxx14 1）在 g++ 13.3.0 与 clang++ 18.1.3 的 G6 范围 94 目标 ctest 中全部通过；`test_purity --gate` PASS、`check_test_includes` PASS。
- 残留：§8 B 项不变（B-1 旧编译器 nothrow fallback；hash 值非异常面）；本轮无新增 B。
