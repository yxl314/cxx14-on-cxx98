# cxx14（伞头）覆盖率缺口登记（v8.3 签名级探针轮 · task-68）

口径说明：伞头 **不进覆盖率分母**（`CMakeLists.txt` 的 `UMBRELLA_EXCLUDED`：
`cxx14.hpp`、`version.hpp`）；`coverage_report.py` 的模块清单只有 17 个公开模块，
`--module cxx14` 被工具显式拒绝：

```text
coverage_report: ERROR: --module 必须是 17 个公开模块之一：algorithm atomic bitset
chrono concurrency container error functional iterator memory move smart_ptr tuple
typeindex type_traits utility variadic
```

因此本模块**没有 line/branch 分母**，不需要也不预建无效例外文件（契约 cxx14.md §5 口径）。

## 锚点

```text
（无：伞头/版本头 0 可执行行，不在覆盖率分母内；若未来基建 owner 把 cxx14 纳入分母，
  应使用 `module-zero-executable-lines` 指令，而非逐行锚点。）
```

## 等价验收（替代覆盖率门禁）

- `python3 tools/conformance_guard.py --repo . --module cxx14 --gate` → PASS
  （17 契约行：14 条 A/B 有签名级探针、3 条 C/D 有负向用例）。
- `ctest --test-dir _cov -R unit_cxx14` → 32/32 PASS（含 17 个 selfsuff 独立头 TU、
  6 个 order 矩阵 TU、umbrella oracle/export/macro 系列）。
- 17 个公开模块覆盖率口径不变（伞头未引入可执行代码）；本文件不登记任何行。
