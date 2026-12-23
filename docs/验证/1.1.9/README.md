# 1.1.9 模块验证报告索引：声明与链接

> 状态：**已发布（2026-12-23；20 报告 20/20）**（annotated tag `1.1.9`，发布源码 `6cee3cf4`；集成分支 `ver119/integration` 已合并并清理；基线 `1df01f22` / 1.1.8）
> 属性族：声明与链接（static/inline/friend/using/默认实参、extern "C"、extern template、显式实例化、ODR/链接）
> 参考基准：GCC 6.4 源码 + C++14 标准；宿主 `std::` 仅标准强制可观察语义对照
> 模块报告：20 个模块各一份 `docs/验证/1.1.9/<module>.md`（9 节；20/20 已落盘，见下表）；三机报告 `docs/验证/1.1.9-three-machine.md`（8/8 配置、3544 项次全部通过）
> 本机验证：`build-1.1.9-lead` **1026/1026 targets**；ctest **491/491**（490 通过 + 1 skipped `api_inventory_guard`，52.53 s）；负向 **458/458**（g++/clang++ 各 458）；测试口径 477 = 283 unit + 17 integration + 41 regression + 136 C++14，+14 infra = 491；旧编译器口径 341 = 477 − 136。

## 模块报告

| 模块 | 任务 | 状态 | P0 | 报告 |
|---|---|---|---|---|
| algorithm | task-221 | 已完成（1.1.9） | P0=0 | `algorithm.md` |
| atomic | task-227 | 已完成（1.1.9） | P0=1 已修 | `atomic.md` |
| bitset | task-228 | 已完成（1.1.9） | P0=0 | `bitset.md` |
| chrono | task-225 | 已完成（1.1.9） | P0=0 | `chrono.md` |
| concurrency | task-219 | 已完成（1.1.9） | P0=2 已修 | `concurrency.md` |
| container | task-217 | 已完成（1.1.9） | P0=1 已修（+1 跨模块协作） | `container.md` |
| cstddef | task-229 | 已完成（1.1.9） | P0=0 | `cstddef.md` |
| cstdint | task-230 | 已完成（1.1.9） | P0=0 | `cstdint.md` |
| error | task-224 | 已完成（1.1.9） | P0=1 已修 | `error.md` |
| functional | task-223 | 已完成（1.1.9） | P0=5 已修 | `functional.md` |
| iterator | task-222 | 已完成（1.1.9） | P0=1 已修 | `iterator.md` |
| memory | task-231 | 已完成（1.1.9） | P0=2 已修 | `memory.md` |
| move | task-232 | 已完成（1.1.9） | P0=1 已修 | `move.md` |
| smart_ptr | task-218 | 已完成（1.1.9） | P0=3 已修 | `smart_ptr.md` |
| tuple | task-226 | 已完成（1.1.9） | P0=0 | `tuple.md` |
| type_traits | task-220 | 已完成（1.1.9） | P0=0 | `type_traits.md` |
| typeindex | task-233 | 已完成（1.1.9，清空后重做） | P0=0 | `typeindex.md` |
| umbrella-version | task-236 | 已完成（1.1.9） | P0=1 已修 | `umbrella-version.md` |
| utility | task-234 | 已完成（1.1.9） | P0=3 已修 | `utility.md` |
| variadic | task-235 | 已完成（1.1.9） | P0=0 | `variadic.md` |

## 口径

- 每份报告须含 9 节：头部表、审计口径与 P 级、C++14 规范清单、P0 修复、P1/B 登记、P2/测试补充、验证命令与结果、跨模块登记、未执行/边界声明。
- 2-TU 链接/ODR 测试按 `接口属性审查范围.md` §6.3：`<stem>_test.cpp` + `<stem>_test_*.cpp` 自动链接；负向仅编译期（`NEG-STD: c++14`），链接期以 2-TU 正向测试覆盖。
- 20/20 份模块报告已落盘（截至 2026-12-23 11:28）；三机验证 8/8 配置、3544 项次全部通过（`docs/验证/1.1.9-three-machine.md`）。表中 P0 列为各报告 §0/结论摘要的简写；各模块测试/负向/契约计数与 P1/B/P2 明细以各报告和 `docs/test-contract/*.md` 为准，本索引不作总数汇总。
- 版本已发布：本机 1026/1026 targets、ctest 491/491（490 通过 + 1 skipped `api_inventory_guard`，52.53 s）、负向 458/458；三机（centos6/win11/macos）8 配置严格验证 3544 项次全过；发布源码 `6cee3cf4`，annotated tag `1.1.9`。
- 不更新 `九机验证报告.md`（仅 1.2.0 更新）。
