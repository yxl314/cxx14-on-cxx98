# memory 模块 1.1.7 审查报告（virtual / override / final 接口属性族）

- 模块：memory（公开聚合头 `include/cxx14/memory/memory.hpp` + `include/cxx14/memory/allocator.hpp`，共 2 个公开头 183 行；实现层 `include/cxx14/detail/memory/**` 与 `include/cxx14/detail/container/allocator.hpp`）
- 任务：`task-177`（owner worker-6，1.1.7 审查线程池；顺序 task-164 smart_ptr → task-177 memory）
- 分支 / 基线提交：`ver117/integration` @ `e282d19b`（只读基线；未 commit / 未切分支 / 未建 worktree）
- 审查日期：2026-12-21（夜间中断）/ 2026-12-22（独立验证目录重建并全量复跑）
- 工作树基线：`git status --short` 显示 1.1.7 启动后 T0/T1（`override_spec.hpp`、`platform.hpp`、`run_negative_tests.py`）与其它 worker 模块已有并发改动；本任务仅改/新增下列文件：
  - `tests/cxx14/memory/memory_cxx14_virtual_final_test.cpp`（新增，339 行，5 TEST / 48 `static_assert` / 26 `EXPECT_*` / 2 `ASSERT_*` / 8 处 `// CONTRACT: memory:<行>`）
  - `tests/negative/memory/neg_memory_allocator_not_polymorphic.cpp`、`neg_memory_override_without_virtual.cpp`、`neg_memory_final_allocator_derivation.cpp`（新增，3 文件共 115 行，均 `NEG-STD: c++14`）
  - `docs/test-contract/memory.md`（同步 §0/§1/§3 + 新增 §12；245 → 260 行，+28/−13）
  - `docs/验证/1.1.7/memory.md`（新增，本报告）
  - **memory 库头 0 改动**：`include/cxx14/memory/**`、`include/cxx14/detail/memory/**`、`include/cxx14/detail/container/allocator.hpp` 的 `git diff --stat` 为空。
- 独立构建/验证目录：`/tmp/cxx14-117-worker6`（`mem/` 为独立脚本与 gtest 1.8.1 源编译库，`build/` 为独立 CMake 构建树；未使用共享 `build-1.1.6`/`build-1.1.7`，未与其它 worker 并发跑全量构建）。该目录于 2026-12-22 晨间因 `/tmp` 清理重建，本报告 §6 全部结果均为重建后重新实测。

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | memory 模块无多态类/虚析构/虚覆盖/final 继承；无库头硬错误路径（§3） |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项 |
| **P2** | **0** | 契约 §12、本报告、正向/负向用例随本任务闭环；`docs/验证/1.1.6/memory.md` 为历史快照不回改 |
| **B 类边界** | **4（B-1…B-4）** | 无虚函数层次、`is_final` 不提供公开接口、C++98 载体边界沿用 1.1.6、不新增 `std::pointer_safety` 等契约外名字（§4） |
| **C 类（明确不提供）** | 1 | `is_final` 维持 C 类不提供（不新增公开接口/不伪装 `false_type`）；`allocator_traits::rebind_alloc` 等既有 C 类不变 |

- **审计结论**：memory 模块的公开面与实现层**完全没有 `virtual` / `override` / `final` / `__is_final` 用法**（`grep -rnE '\b(virtual|override|final|__is_final)\b' include/cxx14/memory include/cxx14/detail/memory include/cxx14/detail/container/allocator.hpp` 命中 0），没有公开多态类、没有虚析构/虚覆盖/final 继承；`allocator_traits` / `pointer_traits` / `uses_allocator` 对用户 `final` 分配器、`final` 指针类、`final` 目标类型只做类型组合（不继承用户类型），因此 1.1.7 §4 的 final/override 类 P0 在 memory 侧不成立。
- **范围对照**：`接口属性审查范围.md` §4.2 memory 行（“无虚函数；allocator_traits/uses_allocator 不继承用户类型；detail/container/allocator.hpp 无 final 风险；复核 final 分配器组合”）；§4.4 内部 final 候选 memory 0 项；6 个公开多态类 memory 0 个；`override` 缺口 memory 0 条（`-Wsuggest-override` 伞头 TU 0 告警）。
- **与 smart_ptr 联动**：task-164 修复的 `_Sp_alloc_rebind` final 分配器 P0 在 memory 侧边界已由本任务实测确认：`FinalAlloc`（final、空、嵌套 rebind）经 `allocator_traits` / `rebind_traits` / `uses_allocator` / `allocate_shared` 正常实例化与运行；`detail/container/allocator.hpp` 的 `__alloc_rebind` 本身只做类型选择、不派生 final 类，无需改动（§7）。
- **验证概览**：新 C++14 TU 5/5（g++ 与 clang++ 严格档）；`ctest -R memory` **17/17 PASS**（12 unit + 5 cxx14）；负向 16/16（g++ 与 clang++，含新增 3 条 `NEG-STD: c++14`）；既有 unit 12 主 TU + 1 辅助 TU / 87 TEST、cxx14 5 TU / 22 TEST 全 PASS；`test_purity.py --module memory --gate` 16 项 FAIL 0；`check_contract_refs.py --repo . --module memory` 5/5 PASS（A/B 契约行 43 条、契约标记 161 个/15 文件）、全仓 23/23 PASS；`check_test_includes.py` PASS（1305 条）；`check_license_headers.py` total=1016/derived=68/self=948/bad=0；`platform_guard.py --gate` 10 项 FAIL 0；`git diff --check` rc=0；`-Wsuggest-override` 伞头 TU 0 告警；库头 0 改动。

## 1. 审计口径与范围

### 1.1 判定口径（与 `docs/1.1.7计划书.md` §6 / `接口属性审查范围.md` §4.3 一致）

- **P0**：公开多态类虚析构缺失/异常规范错误；纯虚未实现；覆盖签名/返回型/异常规范错误；`override` 未生效；`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL` 在 C++14 被清空或破坏 C++98/严格档构建；用户 `final` 触发库头硬错误；C++98/严格档回归。
- **P1**：C++98 可近似但本轮未做（本模块 0 项）。
- **P1-B / B**：C++98/平台载体边界，不写 A（本模块 B-1…B-4）。
- **P2**：测试/契约/文档（本任务随写域完成）。
- **C**：明确不提供（`is_final`；既有 `rebind_alloc` 等）。

### 1.2 审计对象与写域

- 写域（task-177 writeScopes）：`include/cxx14/memory`、`tests/cxx14/memory`、`tests/unit/memory`、`tests/negative/memory`、`docs/test-contract/memory.md`、`docs/验证/1.1.7/memory.md`。
- 只读对照：GCC 6.4 参考头 `third_party/gcc-6.4/include/c++/6/bits/{allocator.h,alloc_traits.h,ptr_traits.h,uses_allocator.h,stl_construct.h,stl_uninitialized.h}` 与 `ext/new_allocator.h`（`grep -cE '\b(virtual|override|final|__is_final)\b'` 均为 0）；`docs/接口属性审查范围.md` §4、`docs/1.1.7计划书.md` §4、`docs/铁面测试规范.md`、`tests/cxx14/README.md`、`docs/验证/1.1.6/memory.md`。
- T0/T1 依赖（lead 已完成，task-161/162；本任务只读引用/使用）：
  - `include/cxx14/detail/platform/compiler/override_spec.hpp`：`CXX14_DETAIL_OVERRIDE` / `CXX14_DETAIL_FINAL`（C++14+ 展开，C++98/C++11 为空）与 `CXX14_DETAIL_IS_FINAL(_Tp)`（GCC<4.7 回退 0，否则 `__is_final(_Tp)`）；由 `platform.hpp` include。memory 模块无虚函数/final 站点，**不引用**这组宏。
  - `tools/run_negative_tests.py`：支持 `NEG-STD: c++14`（缺省 `c++98`），自动以 `-std=c++14` 编译负向用例；本任务 3 条新负向均使用该标记。
- 基线环境：宿主 `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`clang++ 22.1.2`（Ubuntu 26.04.1 LTS x86_64）；严格档统一 `-O2 -Wall -Wextra -Werror -pedantic-errors`（unit 用 `-std=c++98`，cxx14 用 `-std=c++14`）。GCC 6.4 仅源码对照，未实机。

### 1.3 检查面与结构扫描（当前树）

1. **`virtual` / `override` / `final` / `__is_final` 站点**：`include/cxx14/memory`、`include/cxx14/detail/memory`、`include/cxx14/detail/container/allocator.hpp` 合计命中 **0**；`grep` 结构扫描（`class/struct` 带 `virtual|final`）亦 0。
2. **继承站点（全部为库内基类，不继承用户类型）**：
   - `detail/memory/allocator_traits.hpp:248`：`class allocator_traits : public cxx14::detail::container::__alloc_construct_ops<_Alloc>`（容器子集 `detail/container/allocator.hpp:1401` 同形）。
   - `detail/container/allocator.hpp:1586` `__alloc_traits : public allocator_traits<_Alloc>`；`:1620` `__alloc_rebind_traits : public allocator_traits<typename __alloc_rebind<_Alloc, _Up>::type>`。
   - `detail/container/allocator.hpp:286` `__allocator_base : public new_allocator<_Tp>`；`:315` `allocator : public __allocator_base<_Tp>`。
   - `detail/container/allocator.hpp` 的 `__alloc_construct_ops` / `__alloc_is_move_tag` / `__alloc_has_construct` 等派生自库内空标签或 `true_type`/`false_type`；`detail/memory/uses_allocator.hpp` 的 `__uses_allocator_helper` 派生自 `false_type`/`integral_constant`；`__uses_alloc0/1/2` 派生自 `__uses_alloc_base`；`detail/memory/pointer_safety.hpp` 为 enum-class 载体（非多态）；`pointer_traits` 无基类。
   - 上述基类均非多态、无虚析构、不标 `final`，不存在 final 基类派生问题。
3. **`final` 用户类型组合复核**：`allocator_traits` / `rebind_traits` / `pointer_traits` / `uses_allocator` 均以模板参数组合用户类型，不继承 `_Alloc` / `_Ptr` / 目标类型；`__alloc_rebind` 只做类型选择（嵌套 `rebind` 优先，否则 Note A 1~8 类型形参模板）。`FinalAlloc`（final、空、嵌套 rebind）、`FinalPtr`（final 指针类）、`FinalTarget`（final 目标类型）经 `allocate_shared` 实测可用（§5.2）。
4. **`override` / 异常规范 / 访问控制**：memory 无虚函数 → 无 override 缺口、无虚析构异常规范、无访问控制问题；`-Wsuggest-override` 伞头 TU 0 告警（§6 #9）。
5. **C++14 对拍矩阵**：GCC 6.4 memory 参考头 0 个 `virtual/override/final/__is_final`；cxx14 memory 同；无差异项（§3）。
6. **1.1.5/1.1.6 语义保持**：1.1.6 的 `allocator_arg_t`/`pointer_safety` constexpr 修复、1.1.5 的分配器/`allocator_traits` 边界与既有测试全部未动且 PASS（§5.4）。
7. **`std::pointer_safety` 边界（B-2）**：不新增任何 `std::pointer_safety` 相关名字；#45 保留 1.1.6 载体（`struct pointer_safety { enum _enum ... }`），本轮只锁定其非多态/非 final/无虚析构（§4 B-4）。

### 1.4 与 GCC 6.4 对照摘要

| 审计项 | GCC 6.4 | cxx14 当前 | 结论 |
|---|---|---|---|
| memory 参考头 `virtual/override/final/__is_final` | 0 | 0 | 一致，无差异项 |
| 公开多态类 | 0 | 0 | 无虚析构/override 缺口 |
| `allocator_traits` 基类 | 无用户类型继承 | 库内 `__alloc_construct_ops` 基类 | 非多态，无 final 问题 |
| final 分配器经 `allocator_traits` / `allocate_shared` | 可用 | 可用（§5.2 实测） | 一致 |
| `is_final` 公开接口 | 不提供 | 不提供（C 类） | 一致 |
| `-Wsuggest-override`（memory 伞头） | — | 0 条 | 一致 |

## 2. 修改文件清单

| 文件 | 变更 | 行数/规模 |
|---|---|---|
| `tests/cxx14/memory/memory_cxx14_virtual_final_test.cpp` | 新增 C++14 对拍测试（公开类型非多态/非 final、final 分配器/指针/目标组合、uses_allocator final 矩阵、allocate_shared final 组合） | 339 行 / 5 TEST / 48 `static_assert` / 26 `EXPECT_*` / 2 `ASSERT_*` / 8 标记 |
| `tests/negative/memory/neg_memory_allocator_not_polymorphic.cpp` | 新增负向（公开类型不可 `dynamic_cast<void*>`） | 22 行 |
| `tests/negative/memory/neg_memory_override_without_virtual.cpp` | 新增负向（无基类虚函数时 `override` 被拒） | 25 行 |
| `tests/negative/memory/neg_memory_final_allocator_derivation.cpp` | 新增负向（直接派生 final 分配器被拒） | 68 行 |
| `docs/test-contract/memory.md` | §0 计数、§1 行 #1/#11/#17/#26/#27/#38/#39/#45 测试列与 1.1.7 注记、§3 NEG-14…NEG-16、新增 §12 | 245 → 260 行（+28/−13） |
| `docs/验证/1.1.7/memory.md` | 本报告 | 新增 |

未改：`include/cxx14/memory/**`、`include/cxx14/detail/memory/**`、`include/cxx14/detail/container/allocator.hpp`（memory 库头 0 改动）、其它模块、共享平台头、CMake、tools、根文档、版本号；未 commit / 未切分支。

## 3. P0 判定：0 项

- **公开多态类虚析构/覆盖**：memory 无多态类，不存在虚析构缺失、纯虚未实现、覆盖签名/异常规范错误。
- **`override` 未生效**：无虚函数覆盖站点；`-Wsuggest-override` 伞头 TU 0 告警。
- **用户 `final` 触发库头硬错误**：`allocator_traits` / `pointer_traits` / `uses_allocator` 不继承用户类型；`__alloc_rebind` 只做类型选择；`allocate_shared` 路径的 `_Sp_alloc_rebind` 已由 task-164（smart_ptr）组合化修复，本任务实测 `FinalAlloc` 经 `allocate_shared` 可用（§5.2 `AllocateSharedWithFinalAllocatorAndFinalTarget`）。
- **`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL` 破坏构建**：memory 不引用这两组宏（无 final/override 站点），C++98 与 C++14 严格档均通过。
- **C++98/严格档回归**：既有 unit 87 TEST 与 cxx14 22 TEST 全 PASS（§6）。

结论：P0 = 0，无红→绿修复项。

## 4. 属性边界、B 类登记与未规定项

| # | 边界 | 说明 / 证据 |
|---|---|---|
| B-1 | memory 无虚函数/多态层次 | 公开面与实现层 `virtual/override/final/__is_final` 0 站点；无虚析构/覆盖/访问控制问题；`-Wsuggest-override` 伞头 0 告警；C++98 与 C++14 行为一致 |
| B-2 | `is_final` 维持 C 类不提供 | 不新增 `cxx14::is_final` 公开接口（不伪装 `false_type`）；`is_final` 探测走编译器内建/`std::is_final`（C++14 测试用 `std::is_final` 锁定 final 类型，不要求本库提供）；沿用既有负向 `tests/negative/type_traits/neg_is_final_not_provided.cpp` |
| B-3 | C++98 载体边界沿用 1.1.6 | `rebind_traits` 嵌套类载体、`rebind_alloc` C 类不提供、`pointer_traits<P>::element_type` 模板指针边界（#17/#18/#24/#26/#28/#30/#36/#37）口径不变；本轮不升级/不降级 |
| B-4 | 不新增 `std::pointer_safety` 等契约外名字 | B-2 边界：不新增 `std::pointer_safety` 相关公开面；#45 保留 1.1.6 载体，本轮只锁定其非多态/非 final/无虚析构 |

- 其它未规定/既有边界（不变）：`allocator`/`new_allocator` 的 `address/construct/destroy/max_size` 保留成员、`allocator_traits::is_always_equal` 扩展、`allocator_traits::rebind_traits` 载体、`__alloc_rebind`/`__alloc_traits` 扩展名、over-aligned 分配、`R2-S1` 诊断面、`R2-S2` noexcept 分叉等 1.1.6 及以前登记全部保留原文口径。
- 1.1.6 `constexpr`/auto 族与 1.1.5 语义未动；`docs/验证/1.1.6/memory.md` 为历史快照不回改。

## 5. 测试整改与负向

### 5.1 新增 `tests/cxx14/memory/memory_cxx14_virtual_final_test.cpp`（C++14，339 行 / 5 TEST / 48 `static_assert`）

- `TEST(MemoryCxx14VirtualFinal, PublicTypesNonPolymorphicAndNotFinal)`（CONTRACT `memory:1` / `:39` / `:45`，标记 `:138-140`）：`allocator`/`new_allocator`/`allocator_traits`/`pointer_traits`/`allocator_arg_t`/`pointer_safety` 的 `is_polymorphic == false`、`has_virtual_destructor == false`、`is_final == false`；`allocator` 可正常派生（非 final，运行期行为）。
- `TEST(MemoryCxx14VirtualFinal, FinalAllocatorThroughAllocatorTraits)`（CONTRACT `memory:11` / `:17`，标记 `:193-194`）：`FinalAlloc`（final、空、嵌套 `rebind`）经 `allocator_traits`：`allocator_type`/`value_type` 透传、`is_always_equal` 空类回退 `true`、`rebind_traits<long>` 经嵌套 rebind、`allocate`/`construct`/`destroy`/`deallocate` 钩子计数、`max_size` 透传、`select_on_container_copy_construction`；`allocator_traits` 非多态/非 final、不派生 `FinalAlloc`。
- `TEST(MemoryCxx14VirtualFinal, FinalPointerThroughPointerTraits)`（CONTRACT `memory:26` / `:27`，标记 `:247-248`）：`FinalPtr`（final 指针类）经 `pointer_traits` 主模板：`pointer`/`element_type`/`difference_type`/`rebind<long>::other`/`pointer_to`；`pointer_traits<int*>::rebind<long>::other` 为 `long*`；`FinalPtr` 可正常构造/解引用/偏移。
- `TEST(MemoryCxx14VirtualFinal, UsesAllocatorWithFinalAllocator)`（CONTRACT `memory:38`，标记 `:285`）：`uses_allocator<T, Alloc>` 对 final 分配器的转换矩阵（同类型、跨类型、`const` 限定、不可转换 `new_allocator` 等 8 组静态断言）；`uses_allocator` 非多态/非 final。
- `TEST(MemoryCxx14VirtualFinal, AllocateSharedWithFinalAllocatorAndFinalTarget)`（无标记，跨模块）：`FinalAlloc<int>` + `FinalTarget`（final）经 `allocate_shared` 分配、`weak_ptr` 观察、`sp.reset()` → weak 过期、weak 析构后 `deallocate` 计数 1（控制块与元素配平）；`make_shared<FinalTarget>` 正常。
- 只经公开聚合头 `#include <cxx14/memory/memory.hpp>` + 标准头 + gtest；不引用 `CXX14_DETAIL_*`/`cxx14::detail::`；不写宿主 std 实现定义差异断言（`sizeof`/地址/哈希/文案均不断言）。

### 5.2 新增负向 3 条（`tests/negative/memory/`，均 `NEG-STD: c++14`）

| # | 文件 | 锁定 |
|---|---|---|
| NEG-14 | `neg_memory_allocator_not_polymorphic.cpp` | memory 公开类型不可 `dynamic_cast<void*>`（`not polymorphic`） |
| NEG-15 | `neg_memory_override_without_virtual.cpp` | 成员函数 `override` 无基类虚函数可覆盖被拒（`marked .override.\|does not override`） |
| NEG-16 | `neg_memory_final_allocator_derivation.cpp` | 直接派生 final 分配器被拒（`cannot derive from .final.\|is marked .final.`）；同时正路径 `allocator_traits<FinalAlloc<int>>` 可实例化 |

- 诊断行均以 `// NEG-LINE` 对齐（g++/clang++ 实测诊断落在同一行）；既有 NEG-01…NEG-13 未弱化/未删除；`run_negative_tests.py --module memory` g++/clang++ 均 **16/16 PASS、FAIL 0**。

### 5.3 既有测试

- `tests/unit/memory/` 12 个主 TU + 1 个辅助 TU（`memory_smoke_test_tu2.cpp`）/ 87 TEST——C++98 严格档 g++/clang++ 全 PASS；未改。
- `tests/cxx14/memory/` 5 TU / 22 TEST（1.1.6 的 constexpr/auto 3 TEST、explicit_traits 2 TEST、special_members 4 TEST、noexcept 8 TEST + 1.1.7 新 5 TEST）——C++14 严格档 g++/clang++ 全 PASS。
- 未删/未弱化/未跳过任何既有测试；负向 13→16。

## 6. 真实轻量验证（2026-12-22，独立路径 `/tmp/cxx14-117-worker6`）

| # | 命令/探针 | 结果 |
|---|---|---|
| 1 | 新 TU 独立编译+运行（g++ / clang++ 严格档 C++14，gtest 1.8.1 源编译库） | 5/5 PASS × 2（`memory_cxx14_virtual_final_test`） |
| 2 | 独立脚本 `run.sh`（gtest 1.8.1 源编译；unit `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors`，cxx14 `-std=c++14` 同严格档） | `UNIT_g++: tests=87 fail=0`；`UNIT_clang++: tests=87 fail=0`；`CXX14_g++: tests=22 fail=0`；`CXX14_clang++: tests=22 fail=0` |
| 3 | `cmake -S . -B /tmp/cxx14-117-worker6/build -DCMAKE_BUILD_TYPE=Debug` → `cmake --build <17 个 memory 目标> -j4` → `ctest --test-dir /tmp/cxx14-117-worker6/build -R memory -j4 --output-on-failure` | configure rc=0；build rc=0（17 目标）；**100% tests passed, 0 failed out of 17** |
| 4 | 负向：`python3 tools/run_negative_tests.py --repo . --module memory --cxx g++ --gate`；同 `--cxx clang++` | 均 **16 项 PASS、FAIL 0** |
| 5 | `python3 tools/test_purity.py --repo . --module memory --gate` | 16 项 **FAIL 0**（R1…R16 全 0） |
| 6 | `python3 tools/check_contract_refs.py --repo . --module memory`；`python3 tools/check_contract_refs.py --repo .` | 5/5 PASS（A/B 契约行 43 条、契约标记 161 个/15 文件）；全仓 **23/23 PASS、FAIL 0** |
| 7 | `python3 tools/check_test_includes.py --repo .`；`python3 tools/check_license_headers.py --repo .`；`python3 tools/platform_guard.py --repo . --gate` | includes PASS（1305 条/0 细粒度）；license total=1016 derived=68 self=948 bad=0；platform_guard 10 项 **FAIL 0** |
| 8 | `git diff --check`；`git diff --stat -- docs/test-contract/memory.md`；`git status --short tests/cxx14/memory tests/negative/memory` | diff rc=0；contract +28/−13（245→260 行）；新增测试/负向 4 文件为 untracked |
| 9 | 结构扫描 + `-Wsuggest-override`（g++ 15.2 伞头 C++14 严格档 + `-Wsuggest-override`；clang++ 同严格档） | `virtual/override/final/__is_final` 命中 0；g++/clang++ rc=0（0 告警） |
| 10 | `git diff --stat -- include/cxx14/memory include/cxx14/detail/memory include/cxx14/detail/container/allocator.hpp` | 空（memory 库头 0 改动） |

未执行/未覆盖：GCC 6.4 实机（仅源码对照）、MSVC/多机矩阵、`-m32`、全量 CTest/全仓构建（由集成统一执行）；`FinalAlloc`/`FinalPtr` 探针只验证标准可观察语义，不绑定宿主 std 实现定义细节。

## 7. 跨模块登记与残余风险

1. **smart_ptr（task-164）联动**：`allocate_shared`/`shared_ptr(ptr, deleter, alloc)` 的 final 分配器 P0 由 smart_ptr 写域 `_Sp_alloc_rebind` 组合化修复；memory 侧 `allocator_traits`/`rebind_traits`/`uses_allocator` 与 final 分配器组合已实测可用（§5.2），`detail/container/allocator.hpp` 的 `__alloc_rebind` 不派生 final 类、无需改动；`_Sp_counted_ptr_inplace` 使用 `allocator_traits<_Alloc>` 做元素 construct/destroy 的路径在 `FinalAlloc` 下正常（钩子计数均衡）。
2. **container**：`detail/container/allocator.hpp` 归 memory 写域（本任务只读复核，未改）；`__alloc_traits`/`__alloc_rebind_traits` 为容器子集 traits 公开别名，保持与 `allocator_traits` 的既有差异登记（#25）。
3. **type_traits / tuple**：`is_final` 维持 C 类不提供（`type_traits` 写域既有负向）；`final` 空元素/EBO 的 `CXX14_DETAIL_IS_FINAL` 属 tuple/container 写域，memory 无此路径。
4. **契约同步**：§0/§1/§3/§12 已同步（cxx14 5 TU/22 TEST、负向 16、45 行契约）；`docs/API分析/api-comparison/memory.md` 无行数/行号相关过期项需改（本任务未动）；`docs/验证/1.1.6/memory.md` 为历史快照不回改。
5. **残余风险**：（a）memory 无虚函数/多态层次，无 override/final 兼容性风险；（b）`-Wsuggest-override` 为附加检查（非全局编译标志），伞头 TU 0 告警；（c）GCC 6.4 未实机、MSVC/多机/-m32 由集成验收；（d）`is_final` 不提供为 C 类边界（用户需用编译器内建/`std::is_final` 探测 final，C++14 测试已按此锁定）；（e）既有 C++98 载体边界（`rebind_traits` 嵌套类、`rebind_alloc` 不提供、模板指针 `element_type` 边界）未变。

## 8. 整改历史

| 日期 | 项 | 内容 |
|---|---|---|
| 2026-12-21 | task-177（worker-6） | 只读审计（memory 库头 0 `virtual/override/final/__is_final`；无 P0/P1）→ 新增 C++14 对拍 TU（5 TEST，final 分配器/指针/目标 + 非多态/非 final 锁定）→ 新增负向 3 条（NEG-14…NEG-16，`NEG-STD: c++14`）→ 契约 §0/§1/§3/§12 同步 → 本报告 |
| 2026-12-22 | worker-6 复跑 | `/tmp/cxx14-117-worker6` 夜间被清理后重建独立脚本/CMake 构建树，重跑 unit 87/87（g++/clang++）、cxx14 22/22（g++/clang++）、ctest memory 17/17、负向 16/16（g++/clang++）、purity 16 项 FAIL 0、contract 5/5 与全仓 23/23、includes/license/platform_guard 全绿、`git diff --check` rc=0；无新增改动（仅本报告验证记录） |
