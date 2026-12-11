# example/ —— 移植验证基线（vendored，2026-12 重新内嵌）

本目录内嵌三个开源项目的**上游源码快照**，用于「消费方保持其原有语言标准（C++11/14，以
**C++14 标准模式**为主）、只把功能模块的 std 设施替换为 `cxx14::`」的移植验证。三个快照均已删除 `.git`，作为本仓普通源码内嵌，
不参与本仓构建（未加入 CMake），也不进入 `tests/` 门禁与覆盖率统计。

| 目录 | 项目 | 版本 | 上游 | pin commit | 详细报告 |
|---|---|---|---|---|---|
| `cpp-sort/` | cpp-sort（C++14 排序库） | 1.17.3 | https://github.com/Morwenn/cpp-sort | `54a0587bb87d5345a94b207479ee8e5e026d9966` | `reports/cpp-sort/PORTING.md` |
| `concurrentqueue/` | moodycamel::ConcurrentQueue | v1.0.5 | https://github.com/cameron314/concurrentqueue | `9afb99746f0f5fc94ac8aef737053ae0481ba8d1` | `reports/concurrentqueue/PORTING.md` |
| `range-v3/` | range-v3（header-only） | 0.12.0 | https://github.com/ericniebler/range-v3 | `a81477931a8aa2ad025c6bda0609f38e09e4d7ec` | `reports/range-v3/PORTING.md` |

说明：

- 版本与 pin 与历史移植轮（v8.3.1 吸收轮）一致，便于对照当年报告与最小复现。
- **复验基线**：三个项目的 port-v5 复验已于 **main `519a21bf`（2026-12-11）** 前完成并合并
  （逐项目基线 `9b062289`；在该基线上本库已合并 type_traits 标准版本分支 A1–A4/B5、A5 mem_fn、
  B6/B9 iterator、B8 emplace、B13 `cstdint`/`cstddef`、N1 等修复）。逐项目细节、复验命令与
  证据见上表「详细报告」列的 `reports/<project>/PORTING.md`；三项目汇总与跨项目结论见
  `移植报告.md` / `移植问题发现.md`。
- `range-v3/doc/gh-pages` 是文档子模块（非库本体），未内嵌；其 `.gitmodules` 一并移除。
  库本体与 `test/` 测试完整。
- 移植工作建议：以本目录为基线**就地修改并提交**（git diff 即补丁）；若需可重放补丁，
  可先用 `git diff` 生成 patch 再应用。移植口径见各项目 `PORTING.md`；核心约束是
  「消费方保持 **C++14 标准模式**（`-std=c++14`/`-std=gnu++14`；MSVC `/std:c++14` 或默认
  C++14 模式），只替换本库覆盖的功能模块」，`std::move/std::forward` 与可变参数模板保持宿主。
- 移植后状态（port-v5）：三个项目全部移植成功、测试全绿（cpp-sort 1356/1356、CQ 45/45×4、
  range-v3 255/255×2）；A 类缺陷 A1–A5 已随库修复全部闭环；B 类 B5/B8/B9/B13 已修复、
  B6/B10 部分修复；残余 B/C 边界见 `移植问题发现.md`。
- 许可证：各目录自带上游 LICENSE（`cpp-sort/LICENSE.txt`、`concurrentqueue/LICENSE.md`、
  `range-v3/LICENSE.txt`），以各自条款为准。

## 原版基线

三个项目的**未移植原版**（同一 pin）另存于 `third_party/example/`，用于对照与移植脚本重放：
`diff -rq third_party/example/<project> example/<project>` 可查看全部移植改动。
