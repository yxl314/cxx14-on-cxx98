# 1.1.11 负向测试修订 · chrono 模块报告

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.11 负向测试修订（N1/N2/N3 重分类） |
| 模块 | `chrono`（`include/cxx14/chrono/chrono.hpp`、`ratio.hpp`） |
| 任务 | task-267（原 owner w118b-3，QUOTA 后由 lead 收口） |
| 分支 / 基线 | `ver1111/integration`，1.1.10 发布后基线 `40de7fe5` |
| 参考 | C++14 N4140 `[time]`/`[time.duration]`/`[time.point]`/`[time.clock]`/`[ratio]`；GCC 6.4 `third_party/gcc-6.4/include/c++/6/chrono`、`ratio`；宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` |
| 结论 | 负向 **30 条 → 29 条**；N1 **24 条**、N2 **5 条**、**N3 1 条删除（清零）**；库/正测/CMake 零改动 |
| 改动 | 删 1 条 N3；29 条补 `1.1.11 N1/N2 依据` 注释；`docs/test-contract/chrono.md` §0/§3/§6/§10/§18；本报告 |
| 状态 | **完成**（已实测回填） |

## 0. 结论摘要

- 对 chrono 全部 30 条负向逐条判定：**N1 24、N2 5、N3 1 删除**；N3 清零。
- **N3 删除 1 条**：`neg_numeric_limits_not_exported.cpp`——锁 `cxx14::numeric_limits` 不导出（1.0.3 公开面收缩/政策项），非 C++14 要求；§10 公开面事实保留，取消负向锁定。
- **N2 5 条**：`neg_chrono_literals_absent.cpp`（C++14 用户定义字面量，C++98 不可表达）、`neg_common_type_nine_durations.cpp`（C++98 无变参模板，上限 8）、`neg_cpp17_chrono_absent.cpp`（C++17 及以后 chrono 扩展）、`neg_chrono_duration_cv_rep_std_boundary.cpp`（B #61）、`neg_duration_mod_float_rep.cpp`（B #51）。
- **N1 24 条**：时钟 noexcept、非多态/无状态空类型/自然对齐/平凡性边界（1.1.7/1.1.8/1.1.10 证据）、duration/time_point 构造与转换约束、`duration_cast`/`time_point_cast` 目标约束、ratio 溢出/除零/负分母、跨 clock 运算、隐式窄化、浮点 rep 等。
- 契约 61 行（A41/B10/C9/D1）不变；负向 30→29。
- 库源码/正测/CMake 0 改动；`git diff --check` rc=0；仅动负向、契约与本报告。

## 1. 判定规则（口径）

| 类 | 含义 | 处理 |
|---|---|---|
| N1 | C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同样拒绝 | 保留；补 C++14 条款/源码锚点 + 真实诊断 |
| N2 | C++14 合法但 C++98 不可表达，或 B 类边界 | 保留；登记替代/边界 |
| N3 | 锁公开面收缩/旧契约/实现形状，非 C++14 要求 | 删除/改写 |

- `NEG-STD`：保留项中 `NEG-STD: c++14` 与默认 C++98 均保持不变；删除项为默认 C++98。
- 依据顺序：C++14 条款 → GCC 6.4 源码锚点/公开面 → 宿主 std 探针 → 真实编译诊断。

## 2. 分类总表

### 2.1 N2（5 条，保留）

| # | 用例文件 | 依据 / 处理 |
|---|---|---|
| 1 | `neg_chrono_literals_absent.cpp` | C++14 `chrono_literals`（`""s`/`""ms` 等）依赖 UDL，C++98 不可表达；C 类不提供。替代：`seconds(n)`/`milliseconds(n)` |
| 2 | `neg_common_type_nine_durations.cpp` | C++98 无变参模板，`common_type` 特化上限 8 元；9 元拒绝是 C++98 载体边界。替代：嵌套 `common_type` 或显式 `duration_cast` |
| 3 | `neg_cpp17_chrono_absent.cpp` | C++17 及以后 `<chrono>` 扩展（`floor`/`ceil`/`round`/`weekday` 等）C++14 不要求；D 类不提供 |
| 4 | `neg_chrono_duration_cv_rep_std_boundary.cpp` | B #61：cv 限定 rep 的 `duration` 在本库兼容构造器下不可用；C++14 合法但 C++98 载体限制 |
| 5 | `neg_duration_mod_float_rep.cpp` | B #51：C++14 浮点 rep 的 `operator%=` 为 SFINAE 软失败；本库普通成员调用时硬错 |

### 2.2 N1（24 条，保留）

| 用例文件 | 依据 / 锁定 |
|---|---|
| `neg_chrono_clock_noexcept_spec.cpp` | 1.1.8：时钟 `now()`/`to_time_t`/`from_time_t` 的 noexcept 规格不可削弱 |
| `neg_chrono_clock_not_polymorphic.cpp` | 1.1.7：时钟类型非多态，`dynamic_cast` 源须多态 |
| `neg_chrono_clock_stateless_empty.cpp` | 1.1.8：时钟保持无状态空类型（无数据成员/无虚表） |
| `neg_chrono_duration_natural_align.cpp` | 1.1.8：duration/time_point 自然对齐、无隐藏过度对齐 |
| `neg_chrono_duration_not_polymorphic.cpp` | 1.1.7：duration 非多态 |
| `neg_chrono_duration_triviality_boundary.cpp` | 1.1.10：duration 默认构造保持用户提供 `duration() : __r()`（B #11） |
| `neg_chrono_duration_cast_without_target.cpp` | `duration_cast` 显式模板实参，无无目标调用 |
| `neg_chrono_duration_ctor_second_arg_int.cpp` | duration 无 `(int,int)` 构造，锁尾随默认实参不吸收第二实参 |
| `neg_chrono_ratio_not_in_chrono_namespace.cpp` | C++14 `[time.syn]` ratio 不在 chrono 命名空间；本库 ratio 位于 `cxx14` |
| `neg_chrono_time_point_cross_clock_ctor.cpp` | 跨 clock 转换构造无匹配 |
| `neg_chrono_time_point_ctor_second_arg_int.cpp` | time_point 无第二实参为整数的构造 |
| `neg_duration_cast_to_nonduration.cpp` | `ToDur` 非 duration 时无重载 |
| `neg_duration_implicit_narrow.cpp` | 有损方向必须显式 `duration_cast` |
| `neg_duration_period_nonpositive.cpp` | Period 必须是正 ratio（num>0） |
| `neg_duration_period_not_ratio.cpp` | Period 必须是 ratio 特化 |
| `neg_duration_rep_duration.cpp` | rep 本身不能是 duration |
| `neg_ratio_add_den_overflow.cpp` | ratio_add 最终分母不可表示 → ill-formed |
| `neg_ratio_add_overflow.cpp` | ratio_add 结果溢出 → ill-formed |
| `neg_ratio_divide_zero.cpp` | ratio_divide 除零 ill-formed |
| `neg_ratio_multiply_overflow.cpp` | ratio_multiply 溢出 ill-formed |
| `neg_ratio_zero_den.cpp` | ratio<Num,Den> Den!=0 |
| `neg_time_point_cast_to_nonduration.cpp` | `ToDur` 非 duration 无重载 |
| `neg_time_point_cross_clock_ops.cpp` | 不同 clock 无算术/比较运算符 |
| `neg_time_point_implicit_from_duration.cpp` | time_point 的 duration 构造为 explicit |

## 3. N3 删除清单（1 条）

| 文件 | 原锁定 | 删除理由 | 契约处置 |
|---|---|---|---|
| `neg_numeric_limits_not_exported.cpp` | `cxx14::numeric_limits` 不导出（1.0.3 公开面收缩） | 锁公开面/政策项，非 C++14 要求；1.0.3 收缩事实已在 §10 记录 | §10 保留事实并注记 1.1.11 取消负向锁定；替代：宿主 `std::numeric_limits` |

- 删除后 29 条全部归入 N1/N2；无改写。

## 4. 保留依据与诊断稳定性

- N1 24 条均有真实 g++/clang++ 编译失败诊断；`NEG-EXPECT` 未逐字绑定，实测 29/29 双编译器 PASS。
- N2 5 条均有 C/B 行与替代/边界；`duration_mod_float_rep`、`cv_rep_std_boundary` 为 B 类登记，保留而非删除。
- 形状类负向（非多态、无状态、自然对齐、平凡性）与 1.1.7/1.1.8/1.1.10 正测同口径；不属“本应支持的合法接口”缺口。

## 5. 写域与零改动声明

- 写域：`tests/negative/chrono/**`、`docs/test-contract/chrono.md`、`docs/验证/1.1.11/chrono.md`。
- **未改**：`include/cxx14/chrono/**`、`tests/unit/chrono/**`、`tests/cxx14/chrono/**`、`tests/CMakeLists.txt`、`tools/**`、其它模块文件。
- 29 条保留项只加首部 `1.1.11 N1/N2 依据` 注释，未改 `NEG-STD`/`NEG-EXPECT`/`NEG-LINE`/断言行。

## 6. 验证记录

| 项 | 命令 | 结果 |
|---|---|---|
| 负向 g++ | `python3 tools/run_negative_tests.py --repo . --module chrono --cxx g++` | **29/29 PASS**，FAIL 0 |
| 负向 clang++ | `... --cxx clang++` | **29/29 PASS**，FAIL 0 |
| 契约 | `python3 tools/check_contract_refs.py --repo . --module chrono` | **5/5 PASS**（A/B 51 行不变） |
| 纯净度 | `python3 tools/test_purity.py --repo . --module chrono --gate` | **16/16 PASS** |
| ctest | `ctest --test-dir /home/wpx/桌面/tmp/cxx14-1111-build-w118b-3 -R chrono` | **23/23 PASS** |
| diff 卫生 | `git diff --check` | rc=0 |

## 7. 未执行声明

- 独立三机（centos6/win11/macos）未在模块任务内执行；按 1.1.11 发布口径在全部模块收口后统一跑 8 配置。
- 1.1.0–1.1.10 历史轮次未复跑；库源码/正测/CMake 零改动，不适用历史回归。
- 覆盖率门禁未重跑（负向文件不参与覆盖统计；chrono 库零改动）。

## 8. 问题与备注

- 原 owner w118b-3 在 QUOTA 中断前未动 chrono 负向；本报告由 lead 从 1.1.10 基线逐条判定并实测。
- 删除 1 条后全仓负向总数继续下降；1.1.11 最终计数以全仓汇总为准。
- §10 的 `numeric_limits` 公开面收缩事实保留，仅取消负向锁定；不改变 1.0.3 政策。

## 9. 结论

chrono 模块 30→29，N3 清零（N1 24/N2 5/N3 1 删），保留项全部有依据/替代写法，双编译器负向、契约、纯度、ctest 全过；库源码、正测、CMake 零改动。**完成**。
