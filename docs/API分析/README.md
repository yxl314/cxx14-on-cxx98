# API 分析 · 差分与模拟（20 模块一一对应）

本目录按**公开模块**组织：每个模块一篇文档，同时给出「差分（C++14 相对 C++98/本库）」与「模拟（A/B/C/D 判定与边界）」。
顺序固定为：algorithm、atomic、bitset、chrono、concurrency、container、cstddef.hpp、cstdint.hpp、detail、error、functional、iterator、memory、move、smart_ptr、tuple、type_traits、typeindex、utility、variadic。

| # | 模块 | 文档 | 主要标准头 / 性质 |
|---:|---|---|---|
| 1 | `algorithm` | [01-algorithm.md](01-algorithm.md) | <algorithm>、<numeric> |
| 2 | `atomic` | [02-atomic.md](02-atomic.md) | <atomic> |
| 3 | `bitset` | [03-bitset.md](03-bitset.md) | <bitset> |
| 4 | `chrono` | [04-chrono.md](04-chrono.md) | <chrono>、<ratio> |
| 5 | `concurrency` | [05-concurrency.md](05-concurrency.md) | <thread>、<mutex>、<condition_variable>、<future>、<shared_mutex> |
| 6 | `container` | [06-container.md](06-container.md) | <array> <vector> <deque> <list> <forward_list> <map> <set> <unordered_map> <unordered_set> 及适配器 <stack> <queue> |
| 7 | `cstddef.hpp` | [07-cstddef.md](07-cstddef.md) | <cstddef> |
| 8 | `cstdint.hpp` | [08-cstdint.md](08-cstdint.md) | <cstdint> |
| 9 | `detail` | [09-detail.md](09-detail.md) | 无 |
| 10 | `error` | [10-error.md](10-error.md) | <exception>、<system_error> |
| 11 | `functional` | [11-functional.md](11-functional.md) | <functional> |
| 12 | `iterator` | [12-iterator.md](12-iterator.md) | <iterator> |
| 13 | `memory` | [13-memory.md](13-memory.md) | <memory> |
| 14 | `move` | [14-move.md](14-move.md) | 无直接标准头 |
| 15 | `smart_ptr` | [15-smart_ptr.md](15-smart_ptr.md) | <memory> |
| 16 | `tuple` | [16-tuple.md](16-tuple.md) | <tuple> |
| 17 | `type_traits` | [17-type_traits.md](17-type_traits.md) | <type_traits> |
| 18 | `typeindex` | [18-typeindex.md](18-typeindex.md) | <typeindex> |
| 19 | `utility` | [19-utility.md](19-utility.md) | <utility> |
| 20 | `variadic` | [20-variadic.md](20-variadic.md) | 无 |

## 阅读约定

- **差分口径**：C++11 计入 C++14；C++17 及以后排除。
- **判定档位**：A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟）。
- 每篇文档的「来源」为该模块在原五域文档中的对应部分；原五域文档（`cxx14差分-0x`、`cxx14模拟-0x`）已按模块拆分并移出仓库，备份在仓库外 `.comment-clean/api-analysis-legacy/`。

## 相关文档

- 逐条测试契约：[`../test-contract/`](../test-contract/README.md)
- 总体兼容说明：[`../cxx14兼容说明.md`](../cxx14兼容说明.md)
- 公开面与模块清单：[`../../README.md`](../../README.md)

## 1.0.6 逐模块 API 对照表

- 新的逐模块 A/B/C/D API 对照表见 [`api-comparison/README.md`](api-comparison/README.md)（22 篇：17 公开模块 + 伞头/特殊模块）。
- 口径（1.0.6 发布时）：完整 GCC6.4 C++14 公开面差 **A1482 / B1570 / C297 / D652 = 4001**；C++98 已有部分标注 inherited/forwarding。

## 1.0.7 A 类复审口径

- A 类接口逐行复审与 bug 修复后，口径更新为 **A1468 / B1584 / C297 / D652 = 4001**（14 行 A→B 降级登记）。
- 详见 [`api-surface/classification-1.0.7.md`](api-surface/classification-1.0.7.md) 与 [`../1.0.7报告.md`](../1.0.7报告.md)；1.0.3/1.0.5 历史口径保留在原文件（`classification-summary.md`、`classification-1.0.5.md`）。

## 1.1.8 当前口径（2026-12-22）

- 各模块文档的契约行数（A/B/C/D）、测试计数（`tests/unit/`、`tests/cxx14/`、`tests/negative/`）与 1.1.8 结论，以 [`../test-contract/`](../test-contract/README.md) 与 `docs/验证/1.1.8/<模块>.md` 为准（18 篇报告已交付：16/17 公开模块 + `cstddef`/`cstdint` 两个顶层模块；`functional` 的 1.1.8 复核截至本次清理尚未交付，`detail` 无独立报告，文档不引用其 1.1.8 结论）。
- 1.0.6（A1482/B1570/C297/D652）与 1.0.7（A1468/B1584/C297/D652）的 4001 行口径为发布时历史快照，保留于 `api-comparison/`、`api-surface/`。
