# 1.1.11 负向测试修订 · memory 模块报告

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.11 负向测试修订（N1/N2/N3 重分类） |
| 模块 | `memory`（`include/cxx14/memory/**`、`include/cxx14/detail/memory/**`） |
| 任务 | task-273（原 owner w118b-8，QUOTA 后由 lead 收口） |
| 分支 / 基线 | `ver1111/integration`，1.1.10 发布后基线 `40de7fe5` |
| 参考 | C++14 N4140 `[memory]`/`[allocator.requirements]`/`[allocator.traits]`/`[default.allocator]`/`[util.dynamic.safety]`/`[ptr.launder]`/`[specialized.destroy]`；GCC 6.4 `third_party/gcc-6.4/include/c++/6/memory`、`bits/allocator.h`、`bits/alloc_traits.h`；宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` |
| 结论 | 负向 **25 条 → 24 条**；N1 **22 条**、N2 **2 条**、**N3 1 条删除（清零）**；库/正测/CMake 零改动 |
| 改动 | 删 1 条 N3；24 条补 `1.1.11 N1/N2 依据` 注释；`docs/test-contract/memory.md` §0/§3/§16；本报告 |
| 状态 | **完成**（已实测回填） |

## 0. 结论摘要

- 对 memory 全部 25 条负向逐条作 N1/N2/N3 判定（`docs/1.1.11计划书.md` §3）：**N1 22、N2 2、N3 1 删除**；N3 清零。
- **N3 删除 1 条（位置锁）**：`neg_memory_gc_hook_not_noexcept.cpp`。原反命题 `static_assert(noexcept(cxx14::declare_reachable(...)))` 必失败，锁定 GCC 6.4 `memory:147` 对 GC 钩子的“非 noexcept”实现定义异常规范；C++14 标准未强制 `declare_reachable`/`undeclare_reachable` 的异常规范，属实现选择，按 N3 删除。删除后 GC 钩子签名/可调用性仍由正测与 §13 覆盖。
- **N1 22 条**：C++17/C++20 新增名（`align_val_t`、`destroy_at`、`launder`、`to_address`、`uninitialized_*`、`allocate_bytes`/`deallocate_bytes`/`construct_at`/`destroy_at` 等）本库 C++14 明确不提供；C++14 明确 ill-formed（`allocator_traits` 无 `value_type`、`allocator<void>` 无 `allocate`/`construct`、move-only 左值 `construct`、`alignas` 非 2 的幂、`allocator_arg_t` 非 trivial/POD、非多态 `dynamic_cast`、final 派生、override 无虚函数、`get_pointer_safety` 非 noexcept、`pointer_traits` 无 `rebind`、Note A 非类型形参无默认）。
- **N2 2 条**：`neg_allocator_traits_rebind_alloc_not_provided.cpp`（C++14 alias template；C++98 替代 `rebind_traits<U>` / `cxx14::__alloc_rebind<A,U>::type`）；`neg_memory_allocate_shared_align_over_256_bucket.cpp`（C++14 合法 over-aligned；本库 `aligned_storage` 1..256 桶 B-11/#47 边界，替代 ≤256 对齐/显式对齐分配器/手工 `aligned_storage`）。
- 负向空池：memory 不依赖共享 `tests/negative/cxx14/` 池；契约 A/B 49 行（A35/B12/C1/D1）不变。
- 库源码/正测/CMake 0 改动；`git diff --check` rc=0；仅动负向、契约与本报告。
- 说明：task-273 原 owner 在 QUOTA 中断前已完成 24 条注释/1 条删除；lead 接续完成契约、报告与验证。

## 1. 判定规则（口径）

| 类 | 含义 | 处理 |
|---|---|---|
| N1 | C++14 明确禁止/不提供；GCC 6.4 与宿主 std（`-std=c++14`）同样拒绝 | 保留；补 C++14 条款/源码锚点 + 真实诊断 |
| N2 | C++14 合法但 C++98 不可表达，或仅 C++11+ 设施且库明确不提供 | 保留；登记替代写法 |
| N3 | 旧契约/实现细节形状锁，不是标准要求 | 删除或改写 |

- `NEG-STD`：24 条保留项逐文件核对，均带 `NEG-STD: c++14`；C++98 无负向项。
- 依据顺序：C++14 条款 → GCC 6.4 源码锚点/公开面 → 宿主 std 探针（p01–p25）→ 真实编译诊断（措辞无关正则）。
- 删除后负向总数 24；申报合计 527 的 memory 部分由 25 调整为 24，最终合计以全仓重算为准（1.1.11 发布文档统一回填）。

## 2. 24 条分类总表

| # | 用例文件 | 判定 | 依据 / 处理 |
|---|---|---|---|
| 1 | `neg_align_val_t_not_provided.cpp` | **N1** | `align_val_t` 是 C++17 `[new.delete]` 对齐重载新增名；C++14 无；std 对拍 p07 rc=1；D 类不提供。保留 |
| 2 | `neg_allocator_traits_allocate_bytes_not_provided.cpp` | **N1** | `allocate_bytes`/`deallocate_bytes`/`allocate_object`/`construct_at`/`destroy_at` 是 C++20/23 `[allocator.traits.members]` 新增；std 对拍 p09 rc=1；D 类不提供。保留 |
| 3 | `neg_allocator_traits_no_value_type.cpp` | **N1** | C++14 `[allocator.traits.types]` `value_type` 定义为 `A::value_type`，缺失即 ill-formed；std 对拍 p13 rc=1；契约 #13。保留 |
| 4 | `neg_allocator_traits_rebind_alloc_not_provided.cpp` | **N2** | C++14 alias template `rebind_alloc`（std 对拍 p01 rc=0）；C++98 无 alias template 不可诚实模拟（契约 #18 C 类）；替代 `rebind_traits<U>` / `cxx14::__alloc_rebind`。保留 |
| 5 | `neg_allocator_void_no_allocate_member.cpp` | **N1** | C++14 `[default.allocator]` `allocator<void>` 只含 `pointer`/`const_pointer`/`value_type`/`rebind`，无 `allocate`/`deallocate`；std 对拍 p10 rc=1；契约 #9。保留 |
| 6 | `neg_cxx14_allocator_traits_construct_move_only_lvalue.cpp` | **N1** | C++14 `[allocator.traits.members]` `construct` 按 `forward<Args>(args)...` 转发；左值 move-only 实参走删除拷贝，ill-formed；std 对拍 p22 rc=1；契约 #21。保留 |
| 7 | `neg_cxx14_allocator_void_no_construct_member.cpp` | **N1** | `allocator<void>` 特化无 `construct`（标准最小面）；std 对拍 p21 rc=1；GCC 6.4 C++11+ 的 `construct`/`destroy` 属扩展，登记 B #47。保留 |
| 8 | `neg_destroy_at_not_provided.cpp` | **N1** | `destroy_at` 是 C++17 `[specialized.destroy]` 新增名；std 对拍 p02 rc=1；D 类不提供。保留 |
| 9 | `neg_launder_not_provided.cpp` | **N1** | `launder` 是 C++17 `[ptr.launder]` 新增名；std 对拍 p06 rc=1；D 类不提供。保留 |
| 10 | `neg_memory_alignas_non_power_of_two.cpp` | **N1** | C++14 `[dcl.align]/2`：`alignas` 对齐值须为 2 的幂；`alignas(3)` ill-formed；std 对拍 p19 rc=1。保留 |
| 11 | `neg_memory_allocate_shared_align_over_256_bucket.cpp` | **N2** | C++14 合法 over-aligned `allocate_shared`（std 对拍 p20 rc=0）；本库 1..256 对齐桶 B-11/§13；替代 ≤256 对齐/堆对象/显式对齐分配器/手工 `aligned_storage`。保留 |
| 12 | `neg_memory_allocator_arg_t_not_pod.cpp` | **N1** | C++14 `[allocator.tag]` `allocator_arg_t` 为 PL/trivial/standard-layout（POD）；反命题必败；std 对拍 p25 rc=1；契约 #48。保留 |
| 13 | `neg_memory_allocator_arg_t_not_trivial.cpp` | **N1** | 同上，`explicit allocator_arg_t() = default` 保证 trivial；std 对拍 p23 rc=1；契约 #48（1.1.10 P0-1 回归）。保留 |
| 14 | `neg_memory_allocator_arg_t_not_trivially_default_constructible.cpp` | **N1** | 同上，trivially default constructible；std 对拍 p24 rc=1；契约 #48。保留 |
| 15 | `neg_memory_allocator_not_polymorphic.cpp` | **N1** | `allocator` 无虚函数；`[expr.dynamic.cast]/6` 要求源类型多态；std 对拍 p14 rc=1；契约 #14。保留 |
| 16 | `neg_memory_final_allocator_derivation.cpp` | **N1** | `[class.derived]/1` 禁止从 final 类派生；std 对拍 p16 rc=1；契约 #16。保留 |
| 17 | `neg_memory_get_pointer_safety_noexcept_revoked.cpp` | **N1** | C++14 `[util.dynamic.safety]` `get_pointer_safety()` 声明为 noexcept；反命题必败；std 对拍 p18 rc=1；GCC 6.4 `memory:147` 同形。保留 |
| 18 | `neg_memory_override_without_virtual.cpp` | **N1** | `[class.virtual]` `override` 只能标注覆盖基类虚函数的成员；无基类虚函数即 ill-formed；std 对拍 p15 rc=1；契约 #15。保留 |
| 19 | `neg_pointer_traits_rebind_missing.cpp` | **N1** | C++14 `[pointer.traits.types]/5` `rebind` 只来自 `P::rebind<U>` 或类模板 `P<U,Args...>`；非模板指针无匹配；std 对拍 p12 rc=1；契约 #28。保留 |
| 20 | `neg_rebind_nontype_template_no_default.cpp` | **N1** | C++14 `[allocator.traits.types]` Note A：非类型模板形参无默认 → ill-formed；std 对拍 p11 rc=1；契约 #17/#24。保留 |
| 21 | `neg_to_address_not_provided.cpp` | **N1** | `to_address` 是 C++20 `[pointer.conversion]` 新增名；std 对拍 p05 rc=1；D 类不提供。保留 |
| 22 | `neg_uninitialized_default_construct_not_provided.cpp` | **N1** | `uninitialized_default_construct` 是 C++17 `[specialized.construct]` 新增名；std 对拍 p04 rc=1；D 类不提供。保留 |
| 23 | `neg_uninitialized_move_not_provided.cpp` | **N1** | `uninitialized_move` 是 C++17 `[specialized.construct]` 新增名；std 对拍 p03 rc=1；D 类不提供。保留 |
| 24 | `neg_uses_allocator_construction_args_not_provided.cpp` | **N1** | `uses_allocator_construction_args` 是 C++20 `[allocator.uses.construction]` 新增名；std 对拍 p08 rc=1；D 类不提供。保留 |

## 3. N3 删除清单（1 条，无改写）

| 文件 | 处理 | N3 理由 | 证据去向 |
|---|---|---|---|
| `neg_memory_gc_hook_not_noexcept.cpp` | 删除 | 锁 GCC 6.4 对 GC 钩子的“非 noexcept”实现定义异常规范；C++14 标准未强制，属实现选择，非公开契约 | GC 钩子签名/可调用性仍由 `tests/cxx14/memory/memory_cxx14_type_attrs_test.cpp` 正测与 1.1.8 报告 §13 覆盖 |

- 删除后 `tests/negative/memory/` 24 条全部可归入 N1/N2；无改写。
- 编号迁移：旧 #17 删除，旧 #18–#25 → 新 #17–#24；契约 §3 已同步。

## 4. 保留依据与诊断稳定性

- N1 22 条的 `NEG-EXPECT` 均覆盖 g++/clang++ 实际诊断（`no member named`、`no matching function`、`static assertion failed`、`incomplete type`、`deleted function` 等族），未使用逐字诊断；本轮实测两编译器 24/24 PASS。
- N2 2 条均登记契约 C/B 行与替代写法；`rebind_alloc` 的真实 C++14 探针 p01 返回 rc=0（合法接口），证实保留为 N2 而非 N1。
- `allocator_arg_t` 三条 N1 是 1.1.10 P0-1 的属性回归：修复后 `is_trivial`/`is_trivially_default_constructible`/`is_pod` 均为 1，反命题必败；契约 #48 已记。

## 5. 写域与零改动声明

- 写域：`tests/negative/memory/**`、`docs/test-contract/memory.md`、`docs/验证/1.1.11/memory.md`。
- **未改**：`include/cxx14/memory/**`、`include/cxx14/detail/memory/**`、`include/cxx14/detail/platform/**`、`tests/unit/memory/**`、`tests/cxx14/memory/**`、`tests/CMakeLists.txt`、`tools/**`、其它模块文件。
- 负向文件仅注释新增/删除 1 文件；`NEG-STD`/`NEG-EXPECT`/`NEG-LINE` 未放宽。

## 6. 验证记录

| 项 | 命令 | 结果 |
|---|---|---|
| 负向 g++ | `python3 tools/run_negative_tests.py --repo . --module memory --cxx g++` | **24/24 PASS**，FAIL 0 |
| 负向 clang++ | `... --cxx clang++` | **24/24 PASS**，FAIL 0 |
| 契约 | `python3 tools/check_contract_refs.py --repo . --module memory` | **5/5 PASS**（A/B 49 行不变） |
| 纯净度 | `python3 tools/test_purity.py --repo . --module memory --gate` | **16/16 PASS** |
| ctest | `ctest --test-dir /home/wpx/桌面/tmp/cxx14-1111-build-w118b-3 -R memory` | **21/21 PASS**（0.18 s，复用 1029 目标全量构建） |
| diff 卫生 | `git diff --check` | rc=0 |

## 7. 未执行声明

- 独立三机（centos6/win11/macos）未在模块任务内执行；按 1.1.11 发布口径在全部模块收口后统一跑 8 配置。
- 1.1.0–1.1.10 历史轮次未复跑；库源码/正测/CMake 零改动，不适用历史回归。
- 覆盖率门禁未重跑（负向文件不参与覆盖统计；memory 库零改动）。

## 8. 问题与备注

- 原 owner w118b-8 在 QUOTA 中断前已完成全部 24 条注释与 1 条删除，本报告由 lead 接续并按当前树实测；未改动其判断。
- memory 负向总数 25→24 会使全仓负向总数由 527 降到 526（若其它模块无新增）；1.1.11 最终计数以全仓 `run_negative_tests` 汇总为准，发布文档统一回填。
- 共享 `tests/negative/cxx14/` 池不含 memory 前缀，无跨模块计数争议。

## 9. 结论

memory 模块 N3 清零（25→24，N1 22/N2 2/N3 1 删），24 条保留项全部有 C++14 依据/替代写法，两编译器负向、契约、纯度、ctest 全过；库源码、正测、CMake 零改动。**完成**。
