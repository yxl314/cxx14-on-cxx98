# example/ —— 移植验证基线（vendored，2026-12 重新内嵌）

本目录内嵌三个开源项目的**上游源码快照**，用于「消费方仍用 C++11/14 编译、只把功能模块的
std 设施替换为 `cxx14::`」的移植验证。三个快照均已删除 `.git`，作为本仓普通源码内嵌，
不参与本仓构建（未加入 CMake），也不进入 `tests/` 门禁与覆盖率统计。

| 目录 | 项目 | 版本 | 上游 | pin commit |
|---|---|---|---|---|
| `cpp-sort/` | cpp-sort（C++14 排序库） | 1.17.3 | https://github.com/Morwenn/cpp-sort | `54a0587bb87d5345a94b207479ee8e5e026d9966` |
| `concurrentqueue/` | moodycamel::ConcurrentQueue | v1.0.5 | https://github.com/cameron314/concurrentqueue | `9afb99746f0f5fc94ac8aef737053ae0481ba8d1` |
| `range-v3/` | range-v3（header-only） | 0.12.0 | https://github.com/ericniebler/range-v3 | `a81477931a8aa2ad025c6bda0609f38e09e4d7ec` |

说明：

- 版本与 pin 与历史移植轮（v8.3.1 吸收轮）一致，便于对照当年报告与最小复现。
- `range-v3/doc/gh-pages` 是文档子模块（非库本体），未内嵌；其 `.gitmodules` 一并移除。
  库本体与 `test/` 测试完整。
- 移植工作建议：以本目录为基线**就地修改并提交**（git diff 即补丁）；若需可重放补丁，
  可先用 `git diff` 生成 patch 再应用。移植口径见历史 `example/port/reports/*`（已归档出仓）
  与各项目移植报告；核心约束是「消费方保持 C++11/14，只替换本库覆盖的功能模块」，
  `std::move/std::forward` 与可变参数模板保持宿主。
- 许可证：各目录自带上游 LICENSE（`cpp-sort/LICENSE.txt`、`concurrentqueue/LICENSE.md`、
  `range-v3/LICENSE.txt`），以各自条款为准。

## 原版基线

三个项目的**未移植原版**（同一 pin）另存于 `third_party/example/`，用于对照与移植脚本重放：
`diff -rq third_party/example/<project> example/<project>` 可查看全部移植改动。
