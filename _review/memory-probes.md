# memory 签名级接口探针证据（task-67，2026-12-08，分支 probe/rev-build @ 1f776c6）

## 交付
- 探针文件：tests/unit/memory/api_conformance_test.cpp（43 个 TEST / 43 条 A/B 契约行标记，C++98、无条件编译）
- 门禁：python3 tools/conformance_guard.py --repo . --module memory --gate → PASS
  - 红：基线 95e43b0 无探针文件 → 0 标记、43 行“缺少签名级探针”（_review/memory-probe-red.log）
  - 绿：新增探针后 → PASS（_review/memory-probe-green.log）

## 接口缺陷（先红后绿）
- 本模块 **0 个签名级实现缺陷**；未修改 include/cxx14/memory/**。
- 探针编译期发现的差异均为“探针期望/用例错误”，已在探针内修正（见契约 §5）。

## 覆盖率
- 命令与实测数字见 docs/test-contract/memory.md §4/§5；缺口登记见 _review/memory-coverage-gaps.md。
