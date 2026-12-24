# 1.1.11 验证报告索引（负向测试修订）

> 状态：**已发布（2026-12-24，tag `1.1.11`）** — 集成分支 `ver1111/integration`（自 `main` 1.1.10 发布提交 `7660218f` 分出；发布源码 `5b1327ae`）；工作树 `/home/wpx/桌面/tmp/cxx14-111-base`。版本 `1.1.11` / `10111`；三机 8 配置、3754 项次全部通过，见 `docs/验证/1.1.11-three-machine.md`。基线 1.1.10 已发布（2026-12-24，tag `1.1.10`，发布源码 `cc508d85`；三机 8/8 配置、3754 项次全过，见 `docs/验证/1.1.10-three-machine.md`）。
> 参考：`third_party/gcc-6.4/`（唯一统一基准）+ C++14 标准条款；宿主 `std::` 仅作标准强制可观察语义的补充对照（实现定义项锁 GCC 6.4）。本轮**不改库源码**（确属库缺陷先留证据并回报 lead 统筹）。
> 模块报告：`docs/验证/1.1.11/<module>.md`（9 节 + 未执行声明：头部表、分类规则/口径、逐条 N1/N2/N3 分类表、删除/改写清单、N1 依据、N2 登记与替代写法、负向计数与验证、跨模块、遗留与未执行声明、结论）。
> 计划与专章：`docs/1.1.11计划书.md`；`接口属性审查范围.md` §8（1.1.11 专章）。

## 模块报告

> 状态说明：**进行中** = 已 claim/开始盘点或修订；**待处理** = 任务 ready、等待 worker 领取；**完成** = 报告落盘并已 complete。计数口径：`负向基线` 为 1.1.10 发布时实测条数（目录计数）；`分类 N1/N2/N3`、`删除/改写`、`负向计数` 为模块完成后回填的真实结果，未完成前不预填、不虚构。

| 模块 | 任务 | 状态 | 负向基线 | 分类 N1/N2/N3 | 删除/改写 | 报告 |
|---|---|---|---|---|---|---|
| container | task-259 | 完成 | 55 | 41 / 12 / 0 | 删 2 | [container.md](container.md) |
| smart_ptr | task-260 | 完成 | 38 | 26 / 8 / 0 | 删 4 / 改 11 | [smart_ptr.md](smart_ptr.md) |
| concurrency | task-261 | 完成 | 34 | 22 / 5 / 0 | 删 7 | [concurrency.md](concurrency.md) |
| type_traits | task-262 | 完成 | 58 | 19 / 37 / 0 | 删 2 | [type_traits.md](type_traits.md) |
| algorithm | task-263 | 完成 | 21 | 13 / 3 / 0 | 删 7 / 增 2 / 改 1 | [algorithm.md](algorithm.md) |
| iterator | task-264 | 完成 | 17 | 13 / 1 / 0 | 删 3 | [iterator.md](iterator.md) |
| functional | task-265 | 完成 | 34 | 21 / 7 / 0 | 删 6 | [functional.md](functional.md) |
| error | task-266 | 完成 | 28 | 18 / 6 / 0 | 删 4 | [error.md](error.md) |
| chrono | task-267 | 完成 | 30 | 24 / 5 / 0 | 删 1 | [chrono.md](chrono.md) |
| tuple | task-268 | 完成 | 30 | 19 / 11 / 0 | 无删除；补注 30 | [tuple.md](tuple.md) |
| atomic | task-269 | 完成 | 27 | 11 / 14 / 0 | 删 2 | [atomic.md](atomic.md) |
| bitset | task-270 | 完成 | 14 | 8 / 0 / 0 | 删 6 | [bitset.md](bitset.md) |
| cstddef | task-271 | 完成 | 10（目录 3 + 池 7） | 8 / 1 / 0 | 删 1（保留 9 = 目录 3 + 池 6） | [cstddef.md](cstddef.md) |
| cstdint | task-272 | 完成 | 12（目录 7 + 池 5） | 12 / 0 / 0 | 补注 12 | [cstdint.md](cstdint.md) |
| memory | task-273 | 完成 | 25 | 22 / 2 / 0 | 删 1 | [memory.md](memory.md) |
| move | task-274 | 完成 | 24 | 13 / 10 / 0 | 删 1 | [move.md](move.md) |
| typeindex | task-275 | 完成 | 12 | 10 / 0 / 0 | 删 2 | [typeindex.md](typeindex.md) |
| utility | task-276 | 完成 | 26 | 20 / 4 / 0 | 删 2（非 `neg_`） | [utility.md](utility.md) |
| variadic | task-277 | 完成 | 14 | 6 / 4 / 0 | 删 4 | [variadic.md](variadic.md) |
| umbrella-version | task-278 | 完成 | 18（`tests/negative/cxx14/` 池内非 cstddef/cstdint 前缀） | 14 / 3 / 0 | 删 1 | [umbrella-version.md](umbrella-version.md) |

**基线合计**：**527** 条 = 515 条 `neg_*.cpp` + utility 12 条非 `neg_` 前缀；`NEG-STD: c++14` 215、`NEG-STD: c++98` 1、无标记 311。`tests/negative/cxx14/` 为 30 条共享池（umbrella-version 18 + cstddef 7 + cstdint 5），按模块归属后 cstddef 10、cstdint 12、umbrella-version 18；其余 17 模块为各自目录计数；共享池不重复求和（详见 `docs/1.1.11计划书.md` §2）。

**汇总（20/20 完成）**：负向 **527 → 473**（删 56 / 增 2，净 -54）；分类 **N1 340 / N2 133 / N3 0**；N3 清零；全部保留项有 C++14 依据/替代写法；各模块契约行同步、`check_contract_refs`/`test_purity`/负向双编译器全过。三机 8 配置 3754 项次全部通过；已 bump 版本号并发布（tag `1.1.11`）。

## 口径

- 分类规则：**N1** = C++14 明确禁止（ill-formed/deleted/无匹配/明确不提供），保留并补 C++14 依据（标准条款 + GCC 6.4 源码/测试锚点 + 诊断或正测/`std::` 对照）；**N2** = C++98 语言边界（C++14 合法但纯 C++98 不可表达/库明确不提供），保留为 B/C 并写清替代写法；**N3** = 实现假设（旧契约/旧分类/实现细节推导），**删除或改写**且本轮 N3 清零。
- 负向文件规范：`tests/negative/<module>/`；C++14 用例文件头 `// NEG-STD: c++14`，`NEG-EXPECT`/`NEG-LINE` 与真实诊断对应；负向必须真实编译失败，不得以放宽期望或删正测断言换取通过。
- 验证命令（模块回归）：`python3 tools/run_negative_tests.py --repo . --module <module> --cxx g++` 与 `--cxx clang++`；`python3 tools/check_contract_refs.py --repo . --module <module>`；`python3 tools/test_purity.py --repo . --module <module> --gate`；相关 ctest；结果以真实输出为准。
- 契约：各模块更新 `docs/test-contract/<module>.md`（C/B 行、计数、负向清单、§14 记录）；共享 `docs/test-contract/cxx14.md` 由 umbrella-version（task-278）在 cstddef/cstdint 精确增量齐后**串行合并**（两者不直接改该文件，只在报告/回报中给增量建议）。
- 版本进行中本机简单编译/测试；打 tag 前执行三机 8 配置严格验证（`docs/验证/1.1.11-three-machine.md`）；**不更新 `九机验证报告.md`**（仅 1.2.0 更新）。
- 历史报告保留：`docs/验证/1.1.10/README.md`、`docs/验证/1.1.10-three-machine.md`（3754 项次）；1.1.11 报告为已发布快照。
