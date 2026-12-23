# utility 模块 1.1.9 审查报告（声明与链接 / 占位与 ODR）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.9（声明与链接：声明面 trait/`noexcept`/平凡性、C++11+ `= default` 恢复、deleted 声明/诊断、类外定义与 ODR、跨 TU 链接与地址、命名空间常量链接；1.1.8 属性/对齐/TLS 三族结论沿用不回退） |
| 模块 | utility（公开头 2 个：`include/cxx14/utility/utility.hpp` 330 行、`include/cxx14/utility/index_sequence.hpp` 201 行；`pair` 语义实体 `include/cxx14/detail/container/pair.hpp` 835 行；库实现头改动 2 文件：`utility.hpp` +11/−0、`pair.hpp` +25/−8） |
| 任务 | `task-234`（1.1.9 模块队列；worker w118b-7 完成） |
| 分支 / 基线提交 | `ver119/integration` @ `966ce70c`（起点；工作区含 lead 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未建 worktree） |
| 审查日期 | 2026-12-23 |
| 结论 | **P0 = 3（已修，均声明面/诊断对齐 GCC 6.4 与 C++14 标准）**；P1 = 0；P2 = 3（新增 2-TU 声明/链接测试、新增 3 条 C++14 负向并更新 `pair_const_assign.cpp`、同步契约与本报告）；**B 类边界新增 2 项**（B4 C++98 声明面载体、B5 `pair` tag 移动模型不回退）；1.1.5–1.1.8 结论不回退；负向 20→23；`tests/cxx14/utility/` 5 TU/21 TEST → 6 TU/27 TEST |
| 测试 | 新增 `tests/cxx14/utility/utility_cxx14_decl_link_test.cpp`（503 行 / 6 TEST / 12 条 `CONTRACT:` 标记）与 `utility_cxx14_decl_link_test_tu2.cpp`（128 行，2-TU 跨 TU 声明/夹具）；新增 3 条 `NEG-STD: c++14` 负向（`neg_cxx14_pair_copy_assign_deleted.cpp` 18 行、`neg_cxx14_pair_copy_ctor_deleted.cpp` 24 行、`neg_cxx14_pair_piecewise_default_ctor_explicit.cpp` 17 行）；更新 `tests/negative/utility/pair_const_assign.cpp`（NEG-EXPECT 覆盖隐式删除诊断）；既有 `tests/cxx14/utility/` 5 TU/21 TEST、`tests/unit/utility/` 12 TU/68 TEST 未改动并全量重跑通过 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64，Linux 7.0.0-31-generic）：新 2-TU 严格档 6/6 PASS ×2 编译器；`tests/cxx14/utility/` 6 TU/27 TEST PASS ×2；头文件自足 C++98/11/14 6/6 PASS；负向 23/23 PASS ×2；契约 5/5 PASS（A/B 39 条、B 边界 5 条、标记 187 个/20 文件）；纯度 16/16；独立 Ninja 构建 + `ctest -R utility` 22/22 PASS；includes 0 违规、license bad=0、`git diff --check` rc=0 |
| 文件清单 | 修改 `include/cxx14/utility/utility.hpp`、`include/cxx14/detail/container/pair.hpp`、`tests/negative/utility/pair_const_assign.cpp`、`docs/test-contract/utility.md`；新增 `tests/cxx14/utility/utility_cxx14_decl_link_test.cpp`、`utility_cxx14_decl_link_test_tu2.cpp`、3 条负向、本报告；**未改** `index_sequence.hpp`、其它公开头/平台头/CMake/tools/version |
| 独立构建/验证目录 | `/tmp/w118b7-9/`（探针与日志：`final_probe2.cpp`、`min_u.cpp`、`stdtrait.cpp`、`stdassign.cpp`、`neg_pwc.cpp`；独立 gtest 静态库；`build/` 为 Debug/Ninja 独立构建目录；未使用共享 `build-1.1.6-lead`） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **3** | ① P0-1 `piecewise_construct_t` 默认构造在 C++11+ 改为 `explicit ... = default`（此前用户提供 `{}` 致默认构造非平凡，`is_trivially_default_constructible/constructible` 与 C++14 [pair.piecewise] / GCC 6.4 `stl_pair.h:76` 不一致）；② P0-2 `pair` 拷贝构造在 C++11+ 改为 `constexpr pair(const pair&) = default`（此前条件形参载体致平凡/不抛拷贝不可观察，与 GCC 6.4 `stl_pair.h:288` 不一致）；③ P0-3 `pair` 拷贝赋值保持用户提供条件 `operator=`（对齐 GCC 6.4 `stl_pair.h:362-378` 与 `TCA/NCA=false`），不可赋值回退形参由 `pair&` 改为 `const detail::__pair_unusable&`，使 `pair<const K,V>` 同型赋值被隐式删除的拷贝赋值拒绝、`is_assignable` trait 与 std 一致 |
| **P1** | **0** | 无其它既有可观察声明/链接缺陷；`piecewise_construct` 内部链接、`integer_sequence::size`/`seq_at::value` 类外定义 ODR、`get`/`make_pair` 跨 TU 地址/类型均正确（0 改动）；1.1.5 B-1/B-2、K1/K2 保留不回退 |
| **P2** | **3** | ① 新增 2-TU 声明/链接测试（6 TEST / 12 `CONTRACT:` 标记）；② 新增 3 条 C++14 负向并更新 `pair_const_assign.cpp`；③ 同步契约 §0/§1.5/§3/§8/§14 与本报告；两编译器严格档、负向 runner、契约、纯度、独立构建/ctest 均真实通过（§7） |
| B 类 | 新增 2 | B4 C++98 档声明面边界（`piecewise_construct_t` 默认构造非平凡、`pair` 拷贝构造/赋值条件形参载体）；B5 `pair` 移动构造/赋值保持 1.1.5 B-2 tag 载体（native move-only 元素 `MC/MA` 本库=0 vs std=1）——登记于契约 §1.5 |
| C / D 类 | 不变 | C1 `piecewise_construct_t` 受限载体、D1 #40 `rel_ops` 不提供沿用；1.1.6/1.1.7/1.1.8 结论与计数不回退 |

## 1. 范围、口径与基线

- 按 `docs/1.1.9计划书.md` 与范围 §6：本任务审 utility 模块的「声明与链接」族——公开声明面（`= default`/`= delete`/`explicit`/`noexcept`/类型 trait 可观察性）、类外定义与 ODR、跨 TU 链接/地址、命名空间常量链接、占位符外部链接（本模块无 `_Placeholder` 消费）、静态成员定义；写域仅 `include/cxx14/utility/**`、`include/cxx14/detail/container/pair.hpp`（`pair` 语义实体按范围 §5 归 utility）、`tests/{cxx14,unit,negative}/utility/**`、`docs/test-contract/utility.md`、`docs/验证/1.1.9/utility.md`。
- 基准：C++14 参照唯一基准 `third_party/gcc-6.4/`（`include/c++/6/bits/stl_pair.h` 516 行、`include/c++/6/utility` 338 行，源码对照）；宿主 `std`（libstdc++）仅作标准强制/强制可观察语义补充；实现定义项与 trait 对拍锁 GCC 6.4 / x86_64 SysV。跨平台差异登记 B、不伪造实机。
- 基线提交 `966ce70c`（`ver119/integration`），审查日期 2026-12-23；不 commit/不切分支/不 push；只改写域；1.1.9 期间 container/其它 worker 并发修改共享头，本模块验证在最终稳定状态下执行。
- 铁面测试规范 R1–R16：新增 cxx14 测试只 include 公开聚合头/标准头/gtest；无平台/编译器/标准宏、无条件编译、无 `CXX14_DETAIL_*`/`cxx14::detail::`；负向恰 1 条 `NEG-EXPECT` + 1 处 `NEG-LINE`、`NEG-STD` 仅 `c++14`。
- 1.1.9 与 1.1.8 的关系：1.1.8 的「标准属性 / 对齐 / TLS」三族在 utility 为 P0=0（属性零消费、`pair` 自然对齐、无 TLS 公开 API/内部载体）；1.1.9 改动只涉及声明面与诊断，不改变 `pair` 布局/对齐（`static_assert`/p059 对拍）、不引入属性/TLS。

## 2. 审计：声明面、类外定义/ODR、跨 TU 与省略项

### 2.1 方法与原始证据（全部本机真实执行）

（1）**GCC 6.4 基准源码对照**（`third_party/gcc-6.4/include/c++/6/bits/stl_pair.h`）：

- `:76` `struct piecewise_construct_t { explicit piecewise_construct_t() = default; };`；`:79` `constexpr piecewise_construct_t piecewise_construct = piecewise_construct_t();`（C++14 档命名空间级 `constexpr` 常量 → 内部链接，每 TU 一份）。
- `:288` `constexpr pair(const pair&) = default;`；`:289` `constexpr pair(pair&&) = default;`。
- `:362-378` 拷贝赋值：两个用户提供条件 `operator=` 重载（可赋值元素走 `const pair&`；不可赋值走 `const __wrap_nonesuch&` 且 `= delete`）；`:181-182` `struct __wrap_nonesuch : std::__nonesuch { explicit __wrap_nonesuch(const __nonesuch&) = delete; };`。故 GCC 6.4 的 `pair` 拷贝赋值**不是** `= default`：`is_trivially_copy_assignable`/`is_nothrow_copy_assignable` 为 false。
- `:380-390` 移动赋值条件 `noexcept`；`:415-417`/`:476` swap 条件 `noexcept`（1.1.5 B-1 已登记）。
- `:396-407` 转换赋值等其它声明面已由 1.1.4/1.1.5 覆盖，本轮未改。

（2）**本库声明面审计**（修复前）：

- `utility.hpp:70-72`：`piecewise_construct_t` 默认构造由用户提供 `explicit ... {}`（C++11+ 亦同），非平凡默认构造；`piecewise_construct` 为 `static CXX14_DETAIL_CONSTEXPR const` 常量（内部链接，与 GCC 6.4 一致）。
- `pair.hpp:625-635`：拷贝构造为条件形参 `pair(conditional<..., const pair&, const __pair_unusable&>::type)` 载体（C++11+ 亦同），非平凡；`is_trivially_copy_constructible`/`is_nothrow_copy_constructible` 对平凡元素为 false（std=1）。
- `pair.hpp:690-700`：拷贝赋值为用户提供条件形参，但不可赋值回退形参为 `pair&`（非 `const __pair_unusable&`）→ `is_assignable<pair&, const pair&>`/`is_assignable<pair&, pair&>` 语义与 GCC 6.4 deleted 分支不一致（修复后对齐）。
- `pair.hpp:700+` 移动构造/移动赋值：`pair(const tag<pair<T1,T2>>&)`/`operator=(const tag<pair<T1,T2>>&)` 载体（1.1.5 B-2）；无 `pair(pair&&) = default`，按既有结论不回退。
- `index_sequence.hpp:145,149`：`integer_sequence::size` 为 `static const std::size_t` 成员并类外定义；`:189-197` `seq_at<_TL,_I>::value` 声明与类外定义；`index_sequence`/`index_sequence_for` 经惰性区间 `_Index_range` + typelist 编码（1.1.6 B#32 语义/载体不重开）。
- `utility.hpp:73-85`：`piecewise_construct` 为 `static constexpr const` 常量（内部链接）；`get`/`make_pair`/`swap`/`exchange` 为 `inline` 函数模板/重载（跨 TU 地址唯一，ODR 由 inline 语义保证）。
- `_Placeholder`/占位符：本模块公开头无 `_Placeholder` 声明/消费（`functional` 的 `bind` 占位符归 functional 1.1.9 任务），无外部链接缺口可登记。

（3）**trait 对拍探针**（`/tmp/w118b7-9/final_probe2.cpp`，g++/clang++ 严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude`，两编译器输出逐字节一致）：

| 类型 | 与 std 对拍结果（15 位：DC/CC/MC/CA/MA + TDC/TCC/TMC/TCA/TMA + NDC/NCC/NMC/NCA/NMA） |
|---|---|
| `pair<int,int>` | 修复后仅 `NMA` 差异（std=1 / cx=0，1.1.5 B-1）；`TCC/TMC/TCA/TMA`、`NCC/NMC/NCA` 一致 |
| `pair<const int,int>` | 15 位全同（`CC=1 MC=1 CA=0 MA=0`；`TCC=TMC=1`；`NCC=NMC=1`） |
| `pair<int&,int>` | 仅 `DC`（std=0 / cx=1，K1 家族：C++98 载体默认构造无 SFINAE 约束）与 `NMA`（B-1）差异；`TCC/TMC/NCC/NMC` 一致 |
| `pair<NonCopyable,int>` | 15 位全同（`CC=0 MC=0 CA=0 MA=0`；T/N 全 0） |
| `pair<NonAssignable,int>` | 15 位全同（`CC=1 MC=1 CA=0 MA=0`；T/N 全 0） |
| `pair<NativeMoveOnly,int>` | 仅 `MC`/`MA` 差异（std=1 / cx=0，1.1.5 B-2 → B5）；其余 13 位一致 |
| `pair<NoDefault,int>` | 仅 `DC` 差异（std=0 / cx=1，K1）；其余一致 |
| `piecewise_construct_t` | 15 位全同且全 1（`TDC=TCC=TCA=TMA=1`，`NDC=NCC=NCA=NMA=1`） |

修复前对照：`pair<int,int>`/`pair<const int,int>` 的 `TCC`/`NCC`=0（std=1）；`piecewise_construct_t` 的 `TDC/TCC`=0（std=1）；修复后矩阵如上行。

（4）**头文件自足 / C++98/11/14 路径**：`/tmp/w118b7-9/min_u.cpp`（仅 `#include <cxx14/utility/utility.hpp>`，实例化 `pair<int,int>`、`pair<const int,int>` 拷贝与 `get<0/1>`）：g++/clang++ × `{c++98,c++11,c++14}` 严格档 6/6 编译 PASS、运行 rc=0；C++98 档走 `#else` 分支保留 `explicit ... {}`/条件形参载体。

（5）**负向诊断对拍**：
- `pair<const int,int>` 同型赋值（C++14 档）：g++ `error: use of deleted function 'cxx14::pair<const int, int>& cxx14::pair<const int, int>::operator=(const cxx14::pair<const int, int>&)'`（依赖隐式声明的拷贝赋值被删除）；clang++ `error: object of type 'cxx14::pair<const int, int>' cannot be assigned because its copy assignment operator is implicitly deleted`。
- 含不可拷贝元素 `pair<NonCopyable,int>` 拷贝构造（C++14 档）：g++ `use of deleted function ... pair(const pair&)`（隐式删除）；clang++ `call to deleted constructor ...` / `implicitly-deleted copy constructor`。
- `piecewise_construct_t t = {};`：g++ `error: converting to 'cxx14::piecewise_construct_t' from initializer list would use explicit constructor 'constexpr cxx14::piecewise_construct_t::piecewise_construct_t()'`；clang++ `error: chosen constructor is explicit in copy-initialization`；与宿主 `std::piecewise_construct_t` 同型诊断。
- C++98 档 `pair_const_assign.cpp` 首个错误落在 `pair.hpp` 库头（`non-static const member ... cannot use default assignment operator` / `cannot define the implicit copy assignment operator`，非本模块新增，1.1.5/1.1.9 既有归属；由 `NEG-EXPECT` 统一覆盖）。

### 2.2 逐项结论

| 族 | 结论 | 证据 |
|---|---|---|
| `piecewise_construct_t` 声明面 | **P0-1（已修）**：C++11+ `= default` 平凡/隐式 constexpr/noexcept，对齐 [pair.piecewise] 与 GCC 6.4 `stl_pair.h:76`；C++98 保留用户提供构造（B4）；`piecewise_construct` 内部链接（与 GCC 6.4 一致） | 2.1(1)(2)(3)(5)；2-TU TEST 1/2；负向 #23 |
| `pair` 拷贝构造 | **P0-2（已修）**：C++11+ `= default`，平凡/不抛拷贝与 std 一致、不可拷贝元素隐式删除；C++98 条件形参载体（B4） | 2.1(1)(2)(3)(5)；2-TU TEST 1/4；负向 #22 |
| `pair` 拷贝赋值 | **P0-3（已修）**：保持用户提供条件 `operator=`（与 GCC 6.4 一致，TCA/NCA=false），回退形参 `const __pair_unusable&` 使 `is_assignable`/`pair<const K,V>` 诊断与 std 一致；不改为 `= default` | 2.1(1)(2)(3)(5)；2-TU TEST 4；负向 #21、`pair_const_assign.cpp` |
| `pair` 移动构造/赋值 | 未改：tag 载体（1.1.5 B-2）不回退；native move-only 元素 `MC/MA` 差异登记 B5 | 2.1(3)；2-TU TEST 5；契约 B5 |
| 类外定义/ODR | `integer_sequence::size`、`seq_at::value` 类外定义已正确，不重复定义/不遗漏；`get`/`make_pair`/`swap`/`exchange` inline 模板跨 TU 地址唯一；`piecewise_construct` 内部链接不 ODR 冲突 | 2.1(2)；2-TU TEST 2/3/6 |
| 外部链接/占位符 | 本模块无 `_Placeholder` 消费；`_Placeholder` 由 functional 1.1.9（task-223）复核 | 2.1(2)；`docs/验证/1.1.9/functional.md` |

## 3. P0 判定与修复

- **P0-1** `include/cxx14/utility/utility.hpp:74-82`：C++11+ 由 `explicit CXX14_DETAIL_CONSTEXPR piecewise_construct_t() CXX14_DETAIL_NOEXCEPT {}` 改为 `explicit piecewise_construct_t() = default;`（`#if CXX14_TT_CXX11`）；C++98 档保留用户提供 `{}`（无 `= default` 能力，B4）。注释同步 1.1.9 说明。效果：`is_trivially_default_constructible`/`is_trivially_constructible`/`is_nothrow_default_constructible` 由 0/0/0 变为 1/1/1（std=1/1/1），隐式 constexpr 可观察。
- **P0-2** `include/cxx14/detail/container/pair.hpp:632-649`：C++11+ 拷贝构造由条件形参改为 `constexpr pair(const pair &) = default;`（`#if CXX14_TT_CXX11`）；C++98 档条件形参回退类型由 `pair&` 改为 `const detail::__pair_unusable&`（任意 `pair` 源均不可绑定，仍保持 `is_copy_constructible<pair<NonCopyable,int>>`=false）。效果：`pair<int,int>`/`pair<const int,int>` 的 `TCC/TMC/NCC/NMC` 由 0 变为与 std 一致（1/1/1/1）；含不可拷贝元素 `pair` 拷贝构造隐式删除（负向 #22）。
- **P0-3** `include/cxx14/detail/container/pair.hpp:700-716`：拷贝赋值保持显式条件形参用户提供 `operator=`（与 GCC 6.4 用户提供条件 `operator=` 语义一致，`TCA/NCA` 保持 false，不改为 `= default`——否则 `TCA` 变 true 反而偏离 GCC 6.4），仅将不可赋值回退形参由 `pair&` 改为 `const detail::__pair_unusable&`；使 `is_assignable<pair&, const pair&>`/`is_assignable<pair&, pair&>` 为 false 且 `pair<const K,V>` 同型赋值由隐式删除拷贝赋值拒绝（负向 #21、更新 `pair_const_assign.cpp`）。
- 库实现头 diff：`utility.hpp` +11/−0、`pair.hpp` +25/−8；无新增宏/可选设施；未改 `index_sequence.hpp`；未改共享平台头。
- P0 判定口径：违反 C++14 标准强制可观察声明语义（平凡/不抛/删除/显式）且与唯一基线 GCC 6.4 直接冲突 → P0；C++98 无 `= default` 无法等价实现的声明面差异 → B4；1.1.5 既定 tag 移动模型（1.1.9 不牵动）→ B5；K1（默认构造无约束）/B-1（条件 noexcept）为既有 B，不重开。

## 4. 测试变更

- 新增 `tests/cxx14/utility/utility_cxx14_decl_link_test.cpp`（503 行，6 TEST，12 条 `CONTRACT:` 标记；只 include `cxx14/utility/utility.hpp`、`cxx14/type_traits/type_traits.hpp`、gtest 与标准头 `<cstddef>/<type_traits>/<typeinfo>/<utility>`）与 `utility_cxx14_decl_link_test_tu2.cpp`（128 行，跨 TU 声明/夹具；由 CMake `<stem>_*.cpp` 规则自动链入，不改 CMake）：
  - `PiecewiseConstructTypeTraitsMatchStd`：`piecewise_construct_t` 平凡默认构造/平凡可拷贝/标准布局/`noexcept`/隐式 constexpr 与宿主 std 逐项对拍；`piecewise_construct` 类型/常量。
  - `PiecewiseConstantCrossTuTypeAndLinkage`：`piecewise_construct` 跨 TU 类型同一、`&`/值语义不要求跨 TU 同址（内部链接，每 TU 一份；与 GCC 6.4 一致）。
  - `IntegerSequenceStaticMembersOdrUseAcrossTu`：`integer_sequence::size` 与 `seq_at<...>::value` 跨 TU ODR-use（地址/值一致，类外定义存在且不重复）。
  - `PairCopyConstructionAndAssignmentRuntime`：`pair` 拷贝构造/拷贝赋值运行期语义（含 `const` 首元素、引用元素写穿、`__pair_unusable` 回退），并以 trait 对拍 std（`TCC/TMC/TCA/TMA`、`NCC/NMC/NCA/NMA` 等按已登记 B 差异断言）。
  - `TagMoveCarrierNotRegressedByDefaultedCopy`：`= default` 拷贝构造不牵动 tag 移动载体（`pair(move_only)` 不可移动但 `pair(const tag<pair>&)` 可用；引用元素 tag 移动绑定同一 referent）。
  - `GetMakePairAndFunctionIdentityAcrossTu`：`cxx14::get<0/1>`、按类型 `get<T>`、`make_pair` 跨 TU 地址同一/类型 typeinfo 相等与返回语义（含 `std::pair` 互操作）。
- 新增 3 条 C++14 负向（`NEG-STD: c++14`，恰 1 条 `NEG-EXPECT` + 1 处 `NEG-LINE`）：
  - `tests/negative/utility/neg_cxx14_pair_copy_assign_deleted.cpp`（18 行，行 18 `a = b;`）：P0-3 `pair<const int,int>` 同型赋值必须被拒绝；`NEG-EXPECT: use of deleted function|implicitly deleted|implicitly-deleted|cannot be assigned because its copy assignment operator|no match for .operator=|no viable overloaded|no matching`。
  - `tests/negative/utility/neg_cxx14_pair_copy_ctor_deleted.cpp`（24 行）：P0-2 含不可拷贝元素 `pair` 拷贝构造必须被拒绝；`NEG-EXPECT: use of deleted function|implicitly-deleted copy constructor|call to deleted constructor|implicitly deleted|no matching|no match`。
  - `tests/negative/utility/neg_cxx14_pair_piecewise_default_ctor_explicit.cpp`（17 行）：P0-1 `piecewise_construct_t t = {};` 显式构造拒绝；`NEG-EXPECT: explicit constructor|explicit in copy-initialization|converting to .*piecewise_construct_t`。
  - 更新 `tests/negative/utility/pair_const_assign.cpp` 的 `NEG-EXPECT`（+4/−1 行）以覆盖 1.1.9 后的隐式删除诊断（C++98/C++14 档两编译器首错定位见 §2.1(5)）。
- 既有测试：`tests/cxx14/utility/` 5 TU/21 TEST、`tests/unit/utility/` 12 TU/68 TEST、既有 20 条负向未改；合计 `tests/cxx14/utility/` 6 TU/27 TEST，负向 23 条。
- 测试纯度为 0 违规（`test_purity --gate` 16/16 PASS；无 `CXX14_*`/标准宏/条件编译/detail 头）；`check_test_includes.py` PASS。

## 5. B 类边界与 C 类

- **B4（C++98 档声明面边界，B）**：C++98 无 `= default`，`piecewise_construct_t` 默认构造为用户提供 `explicit ... {}`（非平凡）；`pair` 拷贝构造/拷贝赋值保持显式条件形参载体（C++98 档 `TCC/TMC/NCC/NMC` 不可观察为平凡）；C++11+ 档按 P0-1/P0-2 恢复平凡/不抛与 GCC 6.4 对齐。证据：§2.1(3)(4)、契约 §1.5 B4、`min_u.cpp` C++98 路径。
- **B5（`pair` 移动保持 tag 载体，B；1.1.5 B-2 不回退）**：C++14 `pair(pair&&) = default` 未恢复；移动走 `pair(const tag<pair<T1,T2>>&)`/`operator=(const tag<pair<T1,T2>>&)`（元素 tag 构造/赋值优先、拷贝回退、引用元素绑定同一 referent）。故 native move-only 元素的 `pair<M,int>` 的 `is_move_constructible`/`is_move_assignable` 本库=0、std=1（tag 载体移动仍可用；`make_pair(move_only)` 属 K2 不适用）。证据：§2.1(3)、`final_probe2` 行 `pair<NativeMoveOnly,int>`、2-TU TEST 5、契约 §1.5 B5。
- **既有 B 项不回退**：1.1.5 B-1（条件 `noexcept`：`pair<int,int>` NMA std=1/cx=0；`swap`/自由 `swap` 等）、B-2（tag 移动 → 本条 B5）、K1（`pair<NoDefault,int>`/`pair<int&,int>` 的 `is_default_constructible` 本库=1 vs std=0，C++98 载体无 SFINAE 默认构造约束）、K2（`make_pair(move_only)` 拒绝）、K3（标量 `swap` 不重载）、K4（`declval` 返回形态）、K5（`integer_sequence` 形态/`size` 静态成员与 `seq_at`）均保持原登记，不重开。
- **C 类**：C1 `piecewise_construct_t` 受限载体（pair 分段构造入口不提供）沿用；`piecewise_construct` 常量保留内部链接（与 GCC 6.4 相同，不改成外部可见实体）。
- **D 类**：#40 `cxx14::rel_ops` 显式不提供（`rel_ops_not_provided.cpp` 固定）沿用。
- **1.1.8 三族**：properties/align/TLS 结论不变（属性零消费、`pair` 自然对齐、无 TLS 公开 API/内部载体）；本轮未改 `pair` 成员与对齐。

## 6. P1/P2 与文档交接

- **P1 = 0**：无其它既有可观察声明/链接缺陷；`piecewise_construct` 链接、`integer_sequence::size`/`seq_at` ODR、`get`/`make_pair` 跨 TU 地址/类型均正确（0 改动）。
- **P2-1（已做）**：新增 2-TU 声明/链接测试（6 TEST / 12 条 `CONTRACT:` 标记）；两编译器严格档 6/6 PASS；C++98/11/14 头自足 6/6 PASS。
- **P2-2（已做）**：新增 3 条 C++14 负向、更新 `pair_const_assign.cpp`；负向 20→23；双编译器 23/23 PASS。
- **P2-3（已做）**：`docs/test-contract/utility.md` 同步：§0 计数/测试目录/完成状态（cxx14 6 TU/27 TEST、负向 23、新增 B4–B5）；§1 行 #4/#7/#22 更新（= default/回退形参/内部链接）；§1.5 新增 B4–B5；§3 #21–#23 与 #2 更新；§8 清单追加 1.1.9；§14 新增 1.1.9 复核章节（§14.1–§14.6）。新建 `docs/验证/1.1.9/utility.md`（本报告）。
- **交接**：`cxx14.md` 中 utility 相关计数（cxx14 6 TU/27 TEST、负向 23 条）由 umbrella-version 任务统一同步；本任务未改 `cxx14.md`、根文档、README、`docs/验证/1.1.9/` 其它模块报告。
- **未执行声明**：GCC 6.4 实机、MSVC/其它平台矩阵、`-m32`、全量 3 机 ctest、覆盖率门禁（本轮未重跑 coverage，沿用 1.1.6 口径）、ASan/UBSan 矩阵未执行；全量构建/集成 ctest 由 lead/集成统一执行。

## 7. 验证与证据

环境：g++ 15.2.0、clang++ 22.1.2（`Linux 7.0.0-31-generic`，x86_64）；独立路径 `/tmp/w118b7-9/`；gtest 源码位于 `third_party/googletest`（自建 `libgtest.a`/`libgtest_main.a` 于 `/tmp/w118b7-9/gtest/`）；独立构建目录 `/tmp/w118b7-9/build`（Debug/Ninja，g++ 15.2.0）；未使用共享 `build-1.1.6-lead`。

| 命令 / 项 | 结果 |
|---|---|
| `tests/cxx14/utility/utility_cxx14_decl_link_test.cpp` + `_tu2.cpp` 严格档（`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests` + gtest，g++/clang++） | 两编译器 rc=0、0 告警；**6/6 TEST PASS**（g++ 与 clang++） |
| 既有 `tests/cxx14/utility/` 5 TU 严格档（g++/clang++） | 5/5 目标、21/21 TEST PASS ×2（合计 6 TU/27 TEST） |
| 头文件自足：`min_u.cpp` g++/clang++ × `{c++98,c++11,c++14}` 严格档 | 6/6 编译 PASS、运行 rc=0 |
| 修复前后 trait 对拍：`final_probe2.cpp`（g++/clang++ C++14 严格档） | 2/2 rc=0；两编译器输出逐字节一致；矩阵见 §2.1(3) |
| `python3 tools/run_negative_tests.py --repo . --module utility --cxx g++` | **23 项，FAIL 0**（含新 3 条 + 更新后 `pair_const_assign.cpp`） |
| `python3 tools/run_negative_tests.py --repo . --module utility --cxx clang++` | **23 项，FAIL 0** |
| `python3 tools/check_contract_refs.py --repo . --module utility` | **5 项，FAIL 0**（契约文件 1；A/B 契约行 39；B 边界行 5；标记 187 个/20 文件） |
| `python3 tools/test_purity.py --repo . --module utility --gate` | **16 项，FAIL 0** |
| `python3 tools/check_test_includes.py --repo .` | **PASS**（1517 条 cxx14 include，允许 21 头，0 条细粒度/detail include） |
| `python3 tools/check_license_headers.py --repo .` | **bad=0**（total=1209 derived=68 self=1141） |
| 独立构建：utility 相关目标（unit 12 + cxx14 6 + regression 3 + integration 1）构建 + `ctest -R utility` | utility 目标构建 rc=0、0 告警；`ctest -R utility` **22/22 PASS**（`100% tests passed, 0 tests failed out of 22`）。注：11:28 全量 `ninja` 在其它模块目标 `tests/cxx14_test_unit_error_error_linkage_odr_test`（error worker 1.1.9 并发改动中，`same_type` 匿名命名空间定义缺失）链接失败，非本模块/非本写域；本模块 22 项测试均已构建并全部通过 |
| `git diff --check`；`git diff --stat`（写域） | rc=0；`utility.hpp` +11/−0、`pair.hpp` +25/−8、`pair_const_assign.cpp` +4/−1、`docs/test-contract/utility.md` +27/−14 及 §14 追加；其余为新增未跟踪文件 |
| `git status --porcelain -- <写域>` | `M`：`include/cxx14/utility/utility.hpp`、`include/cxx14/detail/container/pair.hpp`、`tests/negative/utility/pair_const_assign.cpp`、`docs/test-contract/utility.md`；`??`：2 个 cxx14 TU、3 条新负向、本报告 |

> **未执行声明**：三机严格验证（centos6/win11/macos）未执行，由 lead 在打 tag 前统一执行；全量 `ctest` 未执行（仅运行 utility 相关 22 项，全量留给 lead 集成）；`coverage_report.py --module utility --gate` 未在本轮重跑（本轮为声明面/模板元编程改动，覆盖率口径沿用 1.1.6）；GCC 6.4 未实机运行（仅 `third_party/gcc-6.4/` 源码对照）；MSVC / macOS / Windows / `-m32` 未实机；以上结果均为本次在 `/tmp/w118b7-9/` 实际执行。

## 8. 跨模块风险交接

1. **写域**：仅 `include/cxx14/utility/utility.hpp`、`include/cxx14/detail/container/pair.hpp`（`pair` 语义实体按范围 §5 归 utility）、`tests/cxx14/utility/utility_cxx14_decl_link_test.cpp` + `_tu2.cpp`、`tests/negative/utility/{pair_const_assign.cpp,neg_cxx14_pair_copy_assign_deleted.cpp,neg_cxx14_pair_copy_ctor_deleted.cpp,neg_cxx14_pair_piecewise_default_ctor_explicit.cpp}`、`docs/test-contract/utility.md`、`docs/验证/1.1.9/utility.md`；未改共享平台头/根文档/CMake/tools/version；未 commit/未切分支/未建 worktree。
2. **与 container 的写域**：`pair` 实体位于 `include/cxx14/detail/container/pair.hpp`（1.1.6 起 utility 拥有 `pair` 公开语义）；本轮改拷贝构造/拷贝赋值回退形参，未触碰 `container/**` 其它头。1.1.9 期间 container worker 并发修改 `container/**`（曾观察到 `allocator.hpp` 瞬时编译错误，随后由该 worker 修复），本模块最终构建/ctest 在稳定后执行。若 container 后续改 `pair` 拷贝/移动语义，需同步 `docs/test-contract/utility.md` §1.5 B4–B5 与 2-TU 测试。另：11:28 全量 `ninja` 观察到 `tests/cxx14_test_unit_error_error_linkage_odr_test`（error 模块，匿名命名空间 `same_type` 未定义）链接失败，属其它 worker 并发改动，与本模块无关，已回报 lead 供集成时留意。
3. **与 move 的接口**：`tag<T>`/`rvalue<T>`/`move_traits` 载体在 `include/cxx14/detail/move/`，本轮只读引用；`pair` tag 移动模型未改；若 move 1.1.9 修改 `tag` 载体声明需回归本模块 2-TU TEST 5。
4. **与 functional 的写域**：占位符 `_Placeholder`/`placeholders::_N` 外部链接归 functional（task-223 已完成并验证）；本模块无占位符消费，无冲突。
5. **与 tuple 的互操作**：`pair` 的 `tuple_size`/`tuple_element` 读取经 `type_traits`/`tuple` 既有实现，本轮未改；2-TU 测试只读调用。
6. **与 1.1.8 报告**：`docs/验证/1.1.8/utility.md` 中 `utility.hpp` 319 行/`pair.hpp` 818 行、cxx14 5 TU/21 TEST、负向 20 条为本轮前状态；本报告记录 1.1.9 后 330/835 行、6 TU/27 TEST、负向 23 条，两报告并存（1.1.8 结论与 P0=0 不回退）。
7. **残余风险**：（a）`pair` 移动 `= default` 未恢复（B5；若未来恢复需同步 1.1.5 B-2/tag 移动测试与 `TMC/NMC/MC/MA` 断言）；（b）K1 家族默认构造约束差异（C++98 载体限制，1.1.9 不重开）；（c）C++98 档声明面（B4）不可观察平凡性；（d）GCC 6.4/MSVC/三机矩阵未实机；（e）1.1.9 期间并发改动其它共享头可能造成瞬时波动，最终结果以 2026-12-23 11:20–11:25 实测为准。
8. **1.1.9 复核 F1（发布前补充）**：`tuple` 侧 `include/cxx14/tuple/tuple.hpp:111-124` 的 `piecewise_construct_t` 默认构造由 C++11+ 条件形参载体同步为 `explicit piecewise_construct_t() = default`，与 utility 侧成为同一宏守卫、同一份定义（`explicit` 保留；C++98 两边仍 `{}`，B4）；`tests/cxx14/tuple/tuple_cxx14_odr_link_test.cpp` 在 include 后新增 tuple-first `is_trivially_default_constructible`/`is_default_constructible` 两个 `static_assert`（先包含 tuple/聚合头不再因两定义分型使默认构造非平凡），文件 291→301 行；未新增 TU/目标，utility 头/负向/契约计数不变；本机严格档 tuple 2-TU 4/4 PASS（g++/clang++），详见 `docs/验证/1.1.9/tuple.md`。

## 9. 结论

- **P0 = 3（已修）**：P0-1 `piecewise_construct_t` C++11+ `explicit ... = default`；P0-2 `pair` 拷贝构造 C++11+ `constexpr pair(const pair&) = default`；P0-3 `pair` 拷贝赋值保持用户提供条件 `operator=` 且不可赋值回退形参改为 `const __pair_unusable&`（`pair<const K,V>` 同型赋值诊断/`is_assignable` 对齐 std 与 GCC 6.4）。
- **P1 = 0**：无其它既有可观察声明/链接缺陷；ODR/内部链接/跨 TU 地址正确。
- **P2 = 3（已做）**：2-TU 声明/链接测试（6 TEST / 12 `CONTRACT:` 标记）+ 3 条 C++14 负向 + 更新 `pair_const_assign.cpp`；契约 §0/§1/§1.5/§3/§8/§14 与本报告同步。
- **B 类**：新增 B4（C++98 声明面载体）、B5（tag 移动不回退）；1.1.6–1.1.8 结论与计数不回退（1.1.5 B-1/B-2、K1–K5 保留）。
- **1.1.9 复核 F1（发布前补充）**：tuple 侧 `piecewise_construct_t` 同步 `= default` + tuple-first 平凡默认构造 `static_assert` 2 个（`tuple_cxx14_odr_link_test.cpp`，301 行）；utility 实现/负向/P0–P2/计数不变。
- **验证**：两编译器严格档 6/6 PASS（新 2-TU）、合计 6 TU/27 TEST PASS；头自足 C++98/11/14 6/6；负向 23/23 PASS ×2；契约 5/5（A/B 39、B 边界 5、标记 187/20 文件）；纯度 16/16；includes/license/diff-check 均 PASS；独立 Ninja 构建 `ctest -R utility` 22/22 PASS；未 commit、未越界。
- **遗留/未执行**：GCC 6.4 实机、MSVC/三机矩阵、`-m32`、全量 ctest、覆盖率门禁、ASan/UBSan 未执行（见 §6/§7 未执行声明）；`cxx14.md` 计数交接 umbrella-version；无阻塞项。
