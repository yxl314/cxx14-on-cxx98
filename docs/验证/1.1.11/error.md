# 1.1.11 负向测试修订 · error 模块报告

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.11 负向测试修订（N1/N2/N3 重分类） |
| 模块 | `error`（`include/cxx14/error/**`、`include/cxx14/detail/error/**`） |
| 任务 | task-266（原 owner w118b-8，QUOTA 后由 lead 收口） |
| 分支 / 基线 | `ver1111/integration`，1.1.10 发布后基线 `40de7fe5` |
| 参考 | C++14 N4140 `[syserr]`/`[except]`/`[new]`/`[type.info]`/`[unord.hash]`；GCC 6.4 `third_party/gcc-6.4/include/c++/6/system_error`、`bits/exception_ptr.h`、`bits/exception.h`；宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` |
| 结论 | 负向 **28 条 → 24 条**；N1 **18 条**、N2 **6 条**、**N3 4 条删除（清零）**；库/正测/CMake 零改动 |
| 改动 | 删 4 条 N3；24 条补 `1.1.11 N1/N2 依据` 注释；`docs/test-contract/error.md` §0/§3/§8/§19；本报告 |
| 状态 | **完成**（已实测回填） |

## 0. 结论摘要

- 对 error 全部 28 条负向逐条判定：**N1 18、N2 6、N3 4 删除**；N3 清零。
- **N3 删除 4 条**：`neg_exception_uncaught_exception.cpp`、`neg_exception_unexpected.cpp`、`neg_exception_set_unexpected.cpp`（三者是 C++98/14 标准设施，本库 D 政策不提供，按 1.1.11 规则释放负向锁定，D 行保留）；`neg_string_not_exported.cpp`（`cxx14::string` 公开面收缩政策，非标准名/非 C++14 要求）。
- **N2 6 条**：`copy_exception`、`get_terminate`、`hash<error_code>`、`get_new_handler`、`type_info::hash_code`、`bad_array_new_length`——均 C++11+ 标准设施，C++98 宿主不可表达，沿用 C/D 类不提供，报告写替代写法。
- **N1 18 条**：`error_category` 抽象/不可拷贝；`error_code`/`error_condition` 显式转换与构造约束（含 1.1.9/1.1.10 P0 默认实参/errc 约束）；`errc` struct 边界（B）；`override` 三条；`rethrow_exception` non-noexcept；`error_code` 自然对齐；`thread_local` 抽象 category；`throw_with_nested` final 原样抛出。
- 契约 A/B 53 行（A39/B6）不变；C 4/D 4 行保留并加 1.1.11 注记。
- 库源码/正测/CMake 0 改动；`git diff --check` rc=0；仅动负向、契约与本报告。

## 1. 判定规则（口径）

| 类 | 含义 | 处理 |
|---|---|---|
| N1 | C++14 明确禁止/不提供；GCC 6.4 与宿主 std（`-std=c++14`）同样拒绝 | 保留；补 C++14 条款/源码锚点 + 真实诊断 |
| N2 | C++14 合法但 C++98 不可表达，或仅 C++11+ 设施且库明确不提供 | 保留；登记替代写法 |
| N3 | 锁定 D 政策不提供的 C++98/14 标准设施、旧契约/实现细节形状 | 删除/改写；D/C 行保留 |

- `NEG-STD`：原 5 条 `NEG-STD: c++14`（`override` 三条、`throw_with_nested`、`rethrow_exception`、`error_code` 对齐等）保持不变；删除项均为默认 C++98 编译。
- 依据顺序：C++14 条款 → GCC 6.4 源码锚点/公开面 → 宿主 std 探针 → 真实编译诊断。

## 2. 24 条分类总表（删除后编号）

| # | 用例文件 | 判定 | 依据 / 处理 |
|---|---|---|---|
| 1 | `neg_error_bad_array_new_length.cpp` | **N2** | `bad_array_new_length` 是 C++11 `<new>` 类型；C++98 无，D 政策不提供；替代 `bad_alloc`/`length_error`。保留 |
| 2 | `neg_error_category_abstract.cpp` | **N1** | `error_category` 纯虚 `name`/`message`，抽象类不可实例化；GCC 6.4/宿主 std 同拒。保留 |
| 3 | `neg_error_category_copy.cpp` | **N1** | `error_category` 拷贝构造私有/删除；GCC 6.4 同形，宿主 std 同拒。保留 |
| 4 | `neg_error_code_alignment_not_weakened.cpp` | **N1** | 1.1.8 对齐约束：`error_code` 含 `const error_category*`，自然对齐不得弱于指针；反命题必败（B/对齐边界）。保留 |
| 5 | `neg_error_code_enum_extra_arg.cpp` | **N1** | `error_code` 多参构造无匹配；1.1.9 默认实参约束 P0 回归；C++14 同拒。保留 |
| 6 | `neg_error_code_errc_brace.cpp` | **N1** | 1.1.10 P0：`is_error_code_enum<errc>` 为 false，`error_code` 不得借 `errc{}` 值初始化；C++14 同拒。保留 |
| 7 | `neg_error_code_from_errc.cpp` | **N1** | `errc` 只能经 `make_error_code` 转 `error_code`，无隐式转换；GCC 6.4/宿主 std 同拒。保留 |
| 8 | `neg_error_code_to_condition.cpp` | **N1** | `error_code`→`error_condition` 须显式 `make_error_condition`，无隐式转换；宿主 std 同拒。保留 |
| 9 | `neg_error_condition_brace_arg.cpp` | **N1** | 1.1.9 默认实参约束：`__error_ctor_pass` 默认构造私有，空花括号第二实参不得绕过；C++14 同拒。保留 |
| 10 | `neg_error_condition_errc_brace_arg.cpp` | **N1** | 1.1.10 P0：`error_condition(errc, 0)` 第二实参不得被 0/空指针/默认构造吸收；C++14 同拒。保留 |
| 11 | `neg_error_condition_extra_arg.cpp` | **N1** | 1.1.9 P0：枚举模板构造不得以默认实参吸收第二实参；C++14 同拒。保留 |
| 12 | `neg_error_condition_to_code.cpp` | **N1** | `error_condition`→`error_code` 须显式 `make_error_code`，无隐式转换；宿主 std 同拒。保留 |
| 13 | `neg_error_errc_scoped_type.cpp` | **N1** | C++14 `errc` 是枚举；本库 C++98 以 struct 模拟（B 边界），不能按枚举类型构造；宿主 std 为枚举。保留（B） |
| 14 | `neg_error_get_new_handler.cpp` | **N2** | `get_new_handler` 是 C++11 `[new.handler]` 设施；C++98 只有 `set_new_handler`，C 类不提供；替代保存 `set_new_handler` 返回值。保留 |
| 15 | `neg_error_noreturn_not_noexcept.cpp` | **N1** | `rethrow_exception` 为 `[[noreturn]]` 但非 `noexcept`；GCC 6.4 `bits/exception_ptr.h:67` 同形；反命题必败。保留 |
| 16 | `neg_error_override_looser_noexcept.cpp` | **N1** | C++14 override 异常规范不得更松；宿主 std 同拒。保留 |
| 17 | `neg_error_override_missing_const.cpp` | **N1** | C++14 override 缺 const 不覆盖基类虚函数，ill-formed；宿主 std 同拒。保留 |
| 18 | `neg_error_override_wrong_return.cpp` | **N1** | C++14 override 返回型不协变，ill-formed；宿主 std 同拒。保留 |
| 19 | `neg_error_thread_local_abstract_category.cpp` | **N1** | 抽象类不可定义 `thread_local` 对象；宿主 std 同拒。保留 |
| 20 | `neg_error_throw_with_nested_deleted_copy.cpp` | **N1** | 1.1.7 P0：`throw_with_nested` 对 final/删除拷贝类型不包装、原样抛出；回归包装路径则报删除拷贝。保留 |
| 21 | `neg_error_type_info_hash_code.cpp` | **N2** | `type_info::hash_code` 是 C++11 `[type.info]` 设施；C++98 宿主无，C 类不提供；替代 `name()` 哈希/`type_index`。保留 |
| 22 | `neg_exception_copy_exception.cpp` | **N2** | `copy_exception` 是 C++11 期设施（C++14 标准不要求），C++98 不可表达；替代 `make_exception_ptr`。保留 |
| 23 | `neg_exception_get_terminate.cpp` | **N2** | `get_terminate` 是 C++11 `[exception.terminate]` 设施；C++98 无；替代 `set_terminate` 返回旧处理器。保留 |
| 24 | `neg_hash_error_code.cpp` | **N2** | `hash<error_code>` 是 C++11 `[syserr.hash]` 设施；C++98 无 `std::hash`，C 类不提供；替代自定义哈希。保留 |

## 3. N3 删除清单（4 条，均删除）

| 原 # | 文件 | 原锁定 | 删除理由 | 契约处置 |
|---|---|---|---|---|
| 1 | `neg_exception_uncaught_exception.cpp` | `std::uncaught_exception` 不提供（D） | C++98/14 标准设施（[except.uncaught]）；本库 D 政策不提供，非 C++14 禁止；释放负向锁定 | D 行保留；1.1.12 不实现（如需另议）；替代：宿主 `std::uncaught_exception` |
| 2 | `neg_exception_unexpected.cpp` | `unexpected_handler` 不提供（D） | C++14 仍提供 `unexpected_handler`（[exception.unexpected]）；本库 D 政策不提供 | D 行保留；替代：宿主 `<exception>` 或 `set_unexpected` 保存 |
| 3 | `neg_exception_set_unexpected.cpp` | `set_unexpected` 不提供（D） | 同上，C++14 合法标准设施；D 政策不提供 | D 行保留；替代：宿主 `std::set_unexpected` |
| 16 | `neg_string_not_exported.cpp` | `cxx14::string` 不导出（A 约束） | 公开面收缩政策，非标准名/非 C++14 要求；锁旧 API 面 | A 行注记 1.1.11 取消负向锁定；替代：`std::string` |

## 4. 保留依据与诊断稳定性

- N1 18 条均有实际 g++/clang++ 编译失败诊断；`NEG-EXPECT` 未逐字绑定，实测 24/24 双编译器 PASS。
- N2 6 条均有 C/D 行与替代写法；其中 `hash<error_code>`、`get_new_handler`、`type_info::hash_code` 在 C++11+ 宿主可用、C++98 不可表达，保留为 C 类不提供。
- 1.1.9/1.1.10 P0 约束（默认实参/errc 构造面）的负向全部保留，确保后续不回归。
- `error_code` 对齐负向保留为 1.1.8 对齐 B 边界证据；`thread_local` 抽象 category 保留为 1.1.8 TLS 证据。

## 5. 写域与零改动声明

- 写域：`tests/negative/error/**`、`docs/test-contract/error.md`、`docs/验证/1.1.11/error.md`。
- **未改**：`include/cxx14/error/**`、`include/cxx14/detail/error/**`、`tests/unit/error/**`、`tests/cxx14/error/**`、`tests/CMakeLists.txt`、`tools/**`、其它模块文件。
- 24 条保留项只加首部 `1.1.11 N1/N2 依据` 注释，未改 `NEG-STD`/`NEG-EXPECT`/`NEG-LINE`/断言行。

## 6. 验证记录

| 项 | 命令 | 结果 |
|---|---|---|
| 负向 g++ | `python3 tools/run_negative_tests.py --repo . --module error --cxx g++` | **24/24 PASS**，FAIL 0 |
| 负向 clang++ | `... --cxx clang++` | **24/24 PASS**，FAIL 0 |
| 契约 | `python3 tools/check_contract_refs.py --repo . --module error` | **5/5 PASS**（A/B 53 行不变） |
| 纯净度 | `python3 tools/test_purity.py --repo . --module error --gate` | **16/16 PASS** |
| ctest | `ctest --test-dir /home/wpx/桌面/tmp/cxx14-1111-build-w118b-3 -R error` | **23/23 PASS** |
| diff 卫生 | `git diff --check` | rc=0 |

## 7. 未执行声明

- 独立三机（centos6/win11/macos）未在模块任务内执行；按 1.1.11 发布口径在全部模块收口后统一跑 8 配置。
- 1.1.0–1.1.10 历史轮次未复跑；库源码/正测/CMake 零改动，不适用历史回归。
- 覆盖率门禁未重跑（负向文件不参与覆盖统计；error 库零改动）。

## 8. 问题与备注

- 原 owner w118b-8 在 QUOTA 中断前未动 error 负向；本报告由 lead 从 1.1.10 基线逐条判定并实测，非沿用旧结论。
- 删除 4 条后全仓负向总数由 527 降到 523（若其它模块无新增）；1.1.11 最终计数以全仓汇总为准。
- C/D 行（get_terminate/get_new_handler/type_info::hash_code/hash<error_code>/bad_array_new_length/uncaught_exception/unexpected_handler/set_unexpected）全部保留，仅取消“负向锁定”，不改变“不提供”政策。

## 9. 结论

error 模块 28→24，N3 清零（N1 18/N2 6/N3 4 删），保留项全部有依据/替代写法，双编译器负向、契约、纯度、ctest 全过；库源码、正测、CMake 零改动。**完成**。
