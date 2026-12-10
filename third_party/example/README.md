# 移植项目原版基线（示例项目）

本目录存放三个**未移植**的上游源码快照，作为 `example/` 中移植版的对照基线与重放来源。
引入时间与 `example/` 内嵌时相同（历史 pin 一致），均已删除 `.git`，作为本仓普通源码内嵌。
**不参与本仓构建、测试、覆盖率与门禁统计。**

| 目录 | 项目 | 版本 | 上游 | pin commit | 对应移植版 |
|---|---|---|---|---|---|
| `cpp-sort/` | cpp-sort（C++14 排序库） | 1.17.3 | https://github.com/Morwenn/cpp-sort | `54a0587bb87d5345a94b207479ee8e5e026d9966` | `example/cpp-sort` |
| `concurrentqueue/` | moodycamel::ConcurrentQueue | v1.0.5 | https://github.com/cameron314/concurrentqueue | `9afb99746f0f5fc94ac8aef737053ae0481ba8d1` | `example/concurrentqueue` |
| `range-v3/` | range-v3（header-only） | 0.12.0 | https://github.com/ericniebler/range-v3 | `a81477931a8aa2ad025c6bda0609f38e09e4d7ec` | `example/range-v3` |

用途：

- **对照**：`example/<project>` 是移植到本库 `cxx14` 的版本；本目录是同一 pin 的原始版本，
  可用 `diff -rq third_party/example/<project> example/<project>` 查看全部移植改动。
- **重放**：`example/reports/<project>/scripts/` 的转换脚本以本目录为输入可重建移植版
  （cpp-sort 已实现“从基线重放与工作树逐字节一致”）。
- **审计**：许可证与上游文件保持原样（各目录自带 LICENSE/README）。

说明：

- 与 `example/` 一致，range-v3 的 `doc/gh-pages` 文档子模块未内嵌、其 `.gitmodules` 已移除；
  库本体与 `test/` 完整。
- 三个项目的移植口径、结果与库问题整理见 `example/移植报告.md`、`example/移植问题发现.md`。
