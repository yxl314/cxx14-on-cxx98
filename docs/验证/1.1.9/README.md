# 1.1.9 模块验证报告索引：声明与链接

> 状态：**进行中**（未打 tag；集成分支 `ver119/integration`，基线 `1df01f22` / 1.1.8）
> 属性族：声明与链接（static/inline/friend/using/默认实参、extern "C"、extern template、显式实例化、ODR/链接）
> 参考基准：GCC 6.4 源码 + C++14 标准；宿主 `std::` 仅标准强制可观察语义对照
> 模块报告：20 个模块各一份 `docs/验证/1.1.9/<module>.md`（9 节）；三机报告 `docs/验证/1.1.9-three-machine.md`（发布前生成）

## 模块报告

| 模块 | 任务 | 状态 | 报告 |
|---|---|---|---|
| algorithm | task-221 | 重放/进行中 | `algorithm.md` |
| atomic | task-227 | 进行中 | `atomic.md` |
| bitset | task-228 | 进行中 | `bitset.md` |
| chrono | task-225 | 进行中 | `chrono.md` |
| concurrency | task-219 | 重放中 | `concurrency.md` |
| container | task-217 | 重放中 | `container.md` |
| cstddef | task-229 | 待开始 | `cstddef.md` |
| cstdint | task-230 | 待开始 | `cstdint.md` |
| error | task-224 | 重放中 | `error.md` |
| functional | task-223 | 重放中 | `functional.md` |
| iterator | task-222 | 重放/进行中 | `iterator.md` |
| memory | task-231 | 待开始 | `memory.md` |
| move | task-232 | 待开始 | `move.md` |
| smart_ptr | task-218 | 重放中 | `smart_ptr.md` |
| tuple | task-226 | 重放中 | `tuple.md` |
| type_traits | task-220 | 重放中 | `type_traits.md` |
| typeindex | task-233 | 已完成（1.1.9 初版） | `typeindex.md` |
| umbrella-version | task-236 | 待开始 | `umbrella-version.md` |
| utility | task-234 | 待开始 | `utility.md` |
| variadic | task-235 | 待开始 | `variadic.md` |

## 口径

- 每份报告须含 9 节：头部表、审计口径与 P 级、C++14 规范清单、P0 修复、P1/B 登记、P2/测试补充、验证命令与结果、跨模块登记、未执行/边界声明。
- 2-TU 链接/ODR 测试按 `接口属性审查范围.md` §6.3：`<stem>_test.cpp` + `<stem>_test_*.cpp` 自动链接；负向仅编译期（`NEG-STD: c++14`），链接期以 2-TU 正向测试覆盖。
- 版本进行中：本机简单编译/ctest；打 tag 前三机（centos6/win11/macos）严格验证。
- 不更新 `九机验证报告.md`（仅 1.2.0 更新）。
