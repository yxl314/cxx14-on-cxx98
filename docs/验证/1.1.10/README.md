# 1.1.10 验证报告索引（类型 / 成员 / 模板属性）

> 状态：**已发布（2026-12-24，tag `1.1.10`，发布源码 `cc508d85`；20/20 模块报告与三机 8/8 配置、3754 项次全过）** — 分支 `ver1110/integration`（自 `main` `b591ff97` 分出），最终验证源码 `cc508d85`；基线 tag `1.1.9` = `cc587924`。三机验证记录见 [`docs/验证/1.1.10-three-machine.md`](../1.1.10-three-machine.md)。
> 参考：`third_party/gcc-6.4/`（唯一统一基准）；C++14 标准条款为语义准绳；宿主 `std::` 仅作标准强制可观察语义的对照。C++98 目标保持纯 C++98 可编译；C++11+ 标准拼写按宏分层并登记 B。
> 模块报告：`docs/验证/1.1.10/<module>.md`（9 节 / §0–§9；头部表/审计口径/P 级/C++14 规范清单与对照/P0 修复/测试/验证/跨模块/遗留/结论/未执行声明）。

## 模块报告

> 计数口径以各报告与最终命令输出为准（`负向` 为模块负向总条数/通过数）；`B` 为本轮新增或新登记的 B 类边界数（历史 B 行沿用的不重复计）。

| 模块 | 任务 | 状态 | P0 | P1 / 新增 B | P2（测试 / 负向 / 契约 / 关键改动） | 报告 |
| --- | --- | --- | --- | --- | --- | --- |
| container | task-237 | 完成 | **4**（已修：`map`/`multimap::value_compare` 三别名；`vector<int>::iterator` 非字面；9 透明 `<void>` 单头不可达；适配器分配器扩展 ctor 被 `{}` 绕过） | P1 0；新 B 3（seq #139、assoc #49/#50） | cxx14 +1 TU/10 TEST、unit +1 TU/3 TEST；负向 55/55；契约两半区 §14/报告 | [container.md](container.md) |
| smart_ptr | task-238 | 完成 | **1**（已修：`default_delete` 默认构造 C++11+ `= default` → trivial/POD/literal） | P1 0；新 B 5 | cxx14 +1 TU/4 TEST；负向 +3（总 38/38）；契约 57 A/B 行 | [smart_ptr.md](smart_ptr.md) |
| concurrency | task-239 | 完成 | **2**（已修：三锁标签默认构造 `= default` 恢复 trivial/literal；`mutex`/`once_flag` 拷贝 `= delete` 封印） | P1 0；新/更新 B 5（B-1…B-5） | cxx14 +1 TU/5 TEST；负向 +4（总 34/34）；契约 599 行 / §16；报告 | [concurrency.md](concurrency.md) |
| type_traits | task-240 | 完成 | **1**（已修：BUG-TT-018，C++11/14 档 0 元平凡构造内建误归保守近似） | P1 0；新 B 1（§7 #26 / §8 #9、B40） | cxx14 +3 TU/9 TEST、unit +1 TU/5 TEST；负向 +1（总 58/58）；契约/报告 | [type_traits.md](type_traits.md) |
| algorithm | task-241 | 完成 | **0**（库实现零改动） | P1 0；新 B 0（A90/B3/C8/D1 不变） | cxx14 9 TU/38 TEST、unit 23 主+1 辅/270 TEST；负向 17→21；契约 493 行；ctest 30/30 | [algorithm.md](algorithm.md) |
| iterator | task-242 | 完成 | **1**（已修：`iterator.hpp` 2250 行，+18 净增） | P1 0；新 B 0（既有 2 边界入契约注记） | cxx14 10 TU/34 TEST、unit 16 TU/82 TEST；负向 15→17；契约 46 行（475 行）；ctest 28/28 | [iterator.md](iterator.md) |
| functional | task-243 | 完成 | **3**（已修：`function`/`reference_wrapper`/`mem_fn` 成员 typedef）+ **跨模块 P0 1**（9 透明 `<void>` 特化迁 `detail/container/functional.hpp`） | P1 0；新 B 2（#64/#65） | cxx14 10 TU/50 TEST、unit 16 TU/118 TEST；负向 29→34；契约 552 行/65 行；ctest 30/30 | [functional.md](functional.md) |
| error | task-244 | 完成 | **1**（已修：`system_error.hpp` 723→750 行，+2 对重载） | P1 0；新 B 2（B4/B5，共 5 条边界） | cxx14 6 TU/35 TEST、unit 13 TU/112 TEST、regression 1/1；负向 28/28；ctest 20/20 | [error.md](error.md) |
| chrono | task-245 | 完成 | **0**（库零改动） | P1 0；新 B 1（#61，B-1…B-3） | cxx14 +6 TEST、unit +5 TEST；负向 +2（总 30/30）；契约 #61/§17；ctest 23/23 | [chrono.md](chrono.md) |
| tuple | task-246 | 完成 | **2**（已修：`detail::__tuple_ctor_pass` 公开默认构造致 `{}` 被默认实参吸收；`tuple` 主模板默认构造缺参与约束） | P1 0；新 B 2（T4、K16） | cxx14 +2-TU 目标 5 TEST；负向 26→30；契约 48→53 行；ctest 28/28 | [tuple.md](tuple.md) |
| atomic | task-247 | 完成 | **1**（已修：`atomic.hpp` 2769→2781 行，+68/−56） | P1 0；新 B 1（B14） | cxx14 8 TU/29 TEST；负向 24→27；契约 57 行（A34/B11/C8/D4） | [atomic.md](atomic.md) |
| bitset | task-248 | 完成 | **0**（库零改动） | P1 0；新 B 1（§1.2 B4 内部助手/载体） | cxx14 11 TU/42 TEST、unit 12 TU/99 TEST；负向 10→14；契约 §15/§1.2/§3；ctest 21/21 | [bitset.md](bitset.md) |
| cstddef | task-249 | 完成 | **0**（库零改动） | P1 0；新 B 1（B-16） | cxx14 +1 TU/7 TEST；负向 20/20（cstddef 目录 3/3）；契约增量已并入 `cxx14.md` | [cstddef.md](cstddef.md) |
| cstdint | task-250 | 完成 | **0**（库零改动） | P1 0；新 B 1（B-17） | cxx14 +1 TU/10 TEST；负向 16→25；契约增量已并入 `cxx14.md` | [cstdint.md](cstdint.md) |
| memory | task-251 | 完成 | **1**（已修：`allocator_arg_t` 默认构造 C++11+ `= default`） | P1 0；新 B 1（#49；#39/#45 沿用） | cxx14 9 主 TU/44 TEST；负向 22→25；契约 299→316 行 | [memory.md](memory.md) |
| move | task-252 | 完成 | **1**（已修：`exchange` 泛型转发 `U&&` / `U = T`） | P1 0；新 B 1（B4） | 新增类型/成员/模板与 `tag<void>` 测试；负向 24/24；契约 300 行 / 36 行契约（`move.hpp` 1457 行） | [move.md](move.md) |
| typeindex | task-253 | 完成 | **0**（库零改动） | P1 0；新 B 1（B8） | cxx14 +1 TU/5 TEST（总 5 TU/20 TEST）；负向 8→12（12/12）；契约 30 行 | [typeindex.md](typeindex.md) |
| utility | task-254 | 完成 | **1**（已修：BUG-UTILITY-009，`pair()` 默认构造 C++11+ 双约束） | P1 0；新 B 1（B6，B5 派生） | cxx14 +1 TU/3 TEST；负向 23→26；契约 §15；报告 | [utility.md](utility.md) |
| variadic | task-255 | 完成 | **0**（库零改动） | P1 0；新 B 3（B8–B10） | cxx14 6 TU/24 TEST、unit 15 TU/82 TEST；负向 12→14；契约 360 行/§1.6/§12；ctest 22/22 | [variadic.md](variadic.md) |
| umbrella-version | task-256 | 完成 | **0**（库零改动） | P1 0；新 B 1（B-18） | unit 25 主+29 辅/119 TEST；负向 16→30；版本 bump 1.1.10/10110；ctest 64/64 | [umbrella-version.md](umbrella-version.md) |

**汇总（按上表逐行加总，供发布文档引用）**：20/20 模块完成；**P0 = 19 项**（模块内；container 的 P0-3 与 functional 跨模块 P0 为同一 9 透明特化迁移，不重复计）；**P1 = 0**；**新增/登记 B 类边界 = 33 项**（3+5+5+1+0+0+2+2+1+2+1+1+1+1+1+1+1+1+3+1）。负向/测试/契约按模块见各行；`tests/negative/cxx14/` 为共享池（cstddef 20、cstdint 25、umbrella-version 30 为阶段性快照，不重复求和）；各模块最终负向、测试与契约数均以对应报告和该行标注为准。

## 口径

- 各模块报告须含 9 节（§0–§9）与未执行声明；计数口径以真实执行输出为准，不虚构未执行结果。
- 2-TU/3-TU 链接/ODR 测试可编入 CI 自动发现（如 `<stem>_test.cpp` + `<stem>_test_tu2.cpp`）；负向用 `tests/negative/<module>/neg_*.cpp`（C++14 头 `NEG-STD: c++14`，g++/clang++ 双编译器）。
- 既有 1.1.6–1.1.9 结论不回退；新发现跨模块/共享问题登记并回报 lead。
- 版本进行中本机简单编译/测试（20 份报告均为本机 g++ 15.2.0 / clang++ 22.1.2 严格档实测）；打 tag 前执行三机 8 配置严格验证（`docs/验证/1.1.10-three-machine.md`）；**不更新 `九机验证报告.md`**（仅 1.2.0 更新）。
- 1.1.9 历史报告与三机记录保留：`docs/验证/1.1.9/README.md`、`docs/验证/1.1.9-three-machine.md`（3544 项次）。
