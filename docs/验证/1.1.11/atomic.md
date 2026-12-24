# 1.1.11 负向测试修订 · atomic 模块报告

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.11 负向测试修订（N1/N2/N3 重分类） |
| 模块 | `atomic`（`include/cxx14/atomic/atomic.hpp`、`detail/atomic/**`） |
| 任务 | task-269（原 owner w118b-6；QUOTA 后由 lead 收口） |
| 分支 / 基线 | `ver1111/integration`，1.1.10 发布后基线 `40de7fe5` |
| 参考 | C++14 N4140 `[atomics]`；GCC 6.4 `third_party/gcc-6.4/include/c++/6/atomic`、`bits/atomic_base.h`；宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` |
| 结论 | 负向 **27 条 → 25 条**；N1 **11 条**、N2 **14 条**、**N3 2 条删除（清零）**；库/正测/CMake 零改动 |
| 改动 | 删 2 条 N3；25 条补 `1.1.11 N1/N2 依据` 注释；`docs/test-contract/atomic.md` §0/§3/§20；本报告 |
| 状态 | **完成**（已实测回填） |

## 0. 结论摘要

- 对 atomic 全部 27 条负向逐条判定：**N1 11、N2 14、N3 2 删除**；N3 清零。
- **N3 删除 2 条**：`neg_atomic_flag_data_type_not_exported.cpp`（锁 `CXX14_ATOMIC_FLAG_DATA_TYPE` 不导出）、`neg_atomic_pointer_ops_not_exported.cpp`（锁 `atomic_pointer_ops` 不导出）——1.0.3 公开面收缩政策项，非 C++14 要求；§1.8 公开面事实保留，取消负向锁定。
- **N2 14 条**：C++11/20 设施或 C++98 兼容面边界——`char16` 别名、`atomic_flag::init`、`atomic_init`、shim 名不泄漏、成员指针 const 转换、C++98 私有拷贝（C++11+ deleted 形态）、泛型 `atomic<T>`/`atomic<long double>`、`kill_dependency`、`atomic_load_explicit`、`memory_order`、`atomic_signal_fence`、`store` 的 `memory_order` 参数、`atomic_thread_fence`；均写替代/边界。
- **N1 11 条**：对齐上界/下界、非多态（base/`atomic_int`/`atomic_flag`/spinlock）、final 派生、C++14 拷贝删除 3 条、`void*` 算术拒绝。
- 契约 §1.8/§3 计数同步：目录 27→25，§3 标题注记删除项；A/B/C/D 行数不变（历史快照保留）。
- 库源码/正测/CMake 0 改动；`git diff --check` rc=0；仅动负向、契约与本报告。

## 1. 判定规则（口径）

| 类 | 含义 | 处理 |
|---|---|---|
| N1 | C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同样拒绝 | 保留；补 C++14 条款/源码锚点 + 真实诊断 |
| N2 | C++14 合法但 C++98 兼容面不可表达/本库 C++98 兼容面不提供，或 B 类边界 | 保留；登记替代/边界 |
| N3 | 锁公开面收缩/旧契约/实现细节，非 C++14 要求 | 删除/改写 |

- `NEG-STD`：保留项 `NEG-STD: c++14` 保持不变。
- 依据顺序：C++14 条款 → GCC 6.4 源码锚点/公开面 → 宿主 std 探针 → 真实编译诊断。

## 2. N2 14 条

| # | 用例文件 | 依据 / 处理 |
|---|---|---|
| 1 | `neg_atomic_char16_alias_not_provided.cpp` | C++11 `char16_t`/别名设施；C++98 不可表达，C 类不提供 |
| 2 | `neg_atomic_flag_init_not_provided.cpp` | C++20 `atomic_flag::init` 接口；C++14 不要求、C++98 不可表达 |
| 3 | `neg_atomic_init_not_provided.cpp` | C++11 `atomic_init` 自由函数在 C++98 兼容面不提供；替代为构造/赋值 |
| 4 | `neg_atomic_shim_names_not_leaked.cpp` | B 边界：`detail::atomic_builtin_shim` 内部名只在 detail 作用域可见，不承诺公开面 |
| 5 | `neg_conversion_member_pointer_const_form.cpp` | C++98 兼容面边界：成员指针 const 形态转换；C++14 合法但纯 C++98 不可表达 |
| 6 | `neg_copy_constructor_private.cpp` | C++98 错误形态边界：拷贝构造私有未定义（C++11+ 为 deleted，C++98 无 `=delete`） |
| 7 | `neg_generic_long_double_not_provided.cpp` | C++20 泛型 `atomic<T>`；C++14 不要求、C++98 不可表达 |
| 8 | `neg_generic_type_not_provided.cpp` | C++20 泛型 `atomic<T>`；C++14 不要求、C++98 不可表达 |
| 9 | `neg_kill_dependency_not_provided.cpp` | C++11 `kill_dependency` 自由函数在 C++98 兼容面不提供 |
| 10 | `neg_load_explicit_not_provided.cpp` | C++11 `atomic_load_explicit` 自由函数在 C++98 兼容面不提供 |
| 11 | `neg_memory_order_not_provided.cpp` | C++11 `memory_order` 枚举在 C++98 兼容面不提供 |
| 12 | `neg_signal_fence_not_provided.cpp` | C++11 `atomic_signal_fence` 自由函数在 C++98 兼容面不提供 |
| 13 | `neg_store_order_parameter_not_provided.cpp` | C++11 `memory_order` 参数形态在 C++98 兼容面不提供 |
| 14 | `neg_thread_fence_not_provided.cpp` | C++11 `atomic_thread_fence` 自由函数在 C++98 兼容面不提供 |

## 3. N1 11 条

| # | 用例文件 | 依据 / 锁定 |
|---|---|---|
| 1 | `neg_atomic_alignment_not_weakened.cpp` | 1.1.8 对齐下界：`alignof(atomic_llong) >= max(sizeof, alignof)` |
| 2 | `neg_atomic_not_overaligned.cpp` | 1.1.8 对齐上界：`alignof(atomic<T>) <= alignof(max_align_t)` |
| 3 | `neg_atomic_base_not_polymorphic.cpp` | 1.1.7：公开兼容基类非多态 |
| 4 | `neg_atomic_final_holder_derivation.cpp` | `[class.derived]` final 不可作基类；1.1.7 P0 回归 |
| 5 | `neg_atomic_flag_not_polymorphic.cpp` | 1.1.7：`atomic_flag` 非多态 |
| 6 | `neg_atomic_int_not_polymorphic.cpp` | 1.1.7：`atomic_int` 非多态 |
| 7 | `neg_atomic_spinlock_not_polymorphic.cpp` | 1.1.7：`spinlock` 非多态 |
| 8 | `neg_cxx14_atomic_copy_assign_deleted.cpp` | `[atomics.types.generic]/3`：拷贝赋值 deleted |
| 9 | `neg_cxx14_atomic_copy_ctor_deleted.cpp` | `[atomics.types.generic]/3`：拷贝构造 deleted |
| 10 | `neg_cxx14_atomic_flag_copy_ctor_deleted.cpp` | `[atomics.flag]/3`：`atomic_flag` 拷贝构造 deleted |
| 11 | `neg_void_pointer_arithmetic_rejected.cpp` | `[expr.add]`：`void*` 算术 ill-formed（GCC 扩展仅警告） |

## 4. N3 删除清单（2 条）

| 文件 | 原锁定 | 删除理由 | 契约处置 |
|---|---|---|---|
| `neg_atomic_flag_data_type_not_exported.cpp` | `CXX14_ATOMIC_FLAG_DATA_TYPE` 不导出（1.0.3 公开面收缩） | 锁公开面/政策项，非 C++14 要求；§1.8 已记录收缩事实 | §1.8 保留事实并注记 1.1.11 取消负向锁定 |
| `neg_atomic_pointer_ops_not_exported.cpp` | `atomic_pointer_ops` 不导出（1.0.3 公开面收缩） | 同上；非 C++14 要求 | §1.8 保留事实并注记 1.1.11 取消负向锁定 |

- 删除后 25 条全部归入 N1/N2；无改写。

## 5. 写域与零改动声明

- 写域：`tests/negative/atomic/**`、`docs/test-contract/atomic.md`、`docs/验证/1.1.11/atomic.md`。
- **未改**：`include/cxx14/atomic/**`、`include/cxx14/detail/atomic/**`、`tests/unit/atomic/**`、`tests/cxx14/atomic/**`、`tests/CMakeLists.txt`、`tools/**`、其它模块文件。
- 25 条保留项只加首部 `1.1.11 N1/N2 依据` 注释，未改 `NEG-STD`/`NEG-EXPECT`/`NEG-LINE`/断言行。

## 6. 验证记录

| 项 | 命令 | 结果 |
|---|---|---|
| 负向 g++ | `python3 tools/run_negative_tests.py --repo . --module atomic --cxx g++` | **25/25 PASS**，FAIL 0 |
| 负向 clang++ | `... --cxx clang++` | **25/25 PASS**，FAIL 0 |
| 契约 | `python3 tools/check_contract_refs.py --repo . --module atomic` | **5/5 PASS** |
| 纯净度 | `python3 tools/test_purity.py --repo . --module atomic --gate` | **16/16 PASS** |
| ctest | `ctest --test-dir /home/wpx/桌面/tmp/cxx14-1111-build-w118b-3 -R atomic` | **23/23 PASS**（注册的 atomic 测试；负向由脚本执行） |
| diff 卫生 | `git diff --check` | rc=0 |

## 7. 未执行声明

- 独立三机（centos6/win11/macos）未在模块任务内执行；按 1.1.11 发布口径在全部模块收口后统一跑 8 配置。
- 1.1.0–1.1.10 历史轮次未复跑；库源码/正测/CMake 零改动，不适用历史回归。
- 覆盖率门禁未重跑（负向文件不参与覆盖统计；atomic 库零改动）。

## 8. 问题与备注

- 原 owner w118b-6 在 QUOTA 中断前已完成 1.1.9/1.1.10 审计但未落 1.1.11 分类；本报告由 lead 从 1.1.10 基线逐条判定并实测。
- N3 两条与 error 的公开面收缩项同口径：保留 §1.8 事实、取消负向锁定，不扩大公开面。
- `atomic_shim_names_not_leaked` 归 N2（B12/B13 边界），不删除；1.1.9 修复保持。

## 9. 结论

atomic 模块 27→25，N3 清零（N1 11/N2 14/N3 2 删），保留项全部有依据/替代写法，双编译器负向、契约、纯度、ctest 全过；库源码、正测、CMake 零改动。**完成**。
