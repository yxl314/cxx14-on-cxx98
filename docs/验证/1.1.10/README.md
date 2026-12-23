# 1.1.10 验证报告索引（类型 / 成员 / 模板属性）

> 状态：**进行中（2026-12-23 启动）** — 分支 `ver1110/integration`（自 `main` `b591ff97` 分出），基线 1.1.9 已发布（tag `1.1.9`，源码 `cc587924`）。
> 参考：`third_party/gcc-6.4/`（唯一统一基准）；C++14 标准条款为语义准绳；宿主 `std::` 仅作标准强制可观察语义的对照。C++98 目标保持纯 C++98 可编译；C++11+ 标准拼写按宏分层并登记 B。
> 模块报告：`docs/验证/1.1.10/<module>.md`（9 节；头部表/审计口径/P 级/C++14 规范清单与对照/P0 修复/测试/验证/跨模块/遗留/结论/未执行声明）。

## 模块报告

| 模块 | 任务 | 状态 | P0 | 报告 |
| --- | --- | --- | --- | --- |
| container | task-237 | 待处理 | — | `docs/验证/1.1.10/container.md` |
| smart_ptr | task-238 | 待处理 | — | `docs/验证/1.1.10/smart_ptr.md` |
| concurrency | task-239 | 待处理 | — | `docs/验证/1.1.10/concurrency.md` |
| type_traits | task-240 | 待处理 | — | `docs/验证/1.1.10/type_traits.md` |
| algorithm | task-241 | 待处理 | — | `docs/验证/1.1.10/algorithm.md` |
| iterator | task-242 | 待处理 | — | `docs/验证/1.1.10/iterator.md` |
| functional | task-243 | 待处理 | — | `docs/验证/1.1.10/functional.md` |
| error | task-244 | 待处理 | — | `docs/验证/1.1.10/error.md` |
| chrono | task-245 | 待处理 | — | `docs/验证/1.1.10/chrono.md` |
| tuple | task-246 | 待处理 | — | `docs/验证/1.1.10/tuple.md` |
| atomic | task-247 | 待处理 | — | `docs/验证/1.1.10/atomic.md` |
| bitset | task-248 | 待处理 | — | `docs/验证/1.1.10/bitset.md` |
| cstddef | task-249 | 待处理 | — | `docs/验证/1.1.10/cstddef.md` |
| cstdint | task-250 | 待处理 | — | `docs/验证/1.1.10/cstdint.md` |
| memory | task-251 | 待处理 | — | `docs/验证/1.1.10/memory.md` |
| move | task-252 | 待处理 | — | `docs/验证/1.1.10/move.md` |
| typeindex | task-253 | 待处理 | — | `docs/验证/1.1.10/typeindex.md` |
| utility | task-254 | 待处理 | — | `docs/验证/1.1.10/utility.md` |
| variadic | task-255 | 待处理 | — | `docs/验证/1.1.10/variadic.md` |
| umbrella-version | task-256 | 待处理 | — | `docs/验证/1.1.10/umbrella-version.md` |

## 口径

- 各模块报告须含 9 节与未执行声明；计数口径以真实执行输出为准，不虚构未执行结果。
- 2-TU/3-TU 链接/ODR 测试可编入 CI 自动发现（如 `<stem>_test.cpp` + `<stem>_test_tu2.cpp`）；负向用 `tests/negative/<module>/neg_*.cpp`（C++14 头 `NEG-STD: c++14`，g++/clang++ 双编译器）。
- 既有 1.1.6–1.1.9 结论不回退；新发现跨模块/共享问题登记并回报 lead。
- 版本进行中本机简单编译/测试；打 tag 前执行三机 8 配置严格验证（`docs/验证/1.1.10-three-machine.md`）；**不更新 `九机验证报告.md`**（仅 1.2.0 更新）。
- 1.1.9 历史报告与三机记录保留：`docs/验证/1.1.9/README.md`、`docs/验证/1.1.9-three-machine.md`（3544 项次）。
