# smart_ptr 签名级接口探针证据（task-67，2026-12-08，分支 probe/rev-build @ 1f776c6）

## 交付
- 探针文件：tests/unit/smart_ptr/api_conformance_test.cpp（47 个 TEST / 47 条 A/B 契约行标记，C++98、无条件编译）
- 门禁：python3 tools/conformance_guard.py --repo . --module smart_ptr --gate → PASS
  - 红：基线 95e43b0 无探针文件 → 0 标记、47 行“缺少签名级探针”（_review/smart_ptr-probe-red.log）
  - 绿：新增探针后 → PASS（_review/smart_ptr-probe-green.log）

## 接口缺陷（先红后绿）
- 本模块 **0 个签名级实现缺陷**；未修改 include/cxx14/smart_ptr/**。
- 探针编译期发现的差异均为“探针期望/用例错误”，已在探针内修正（见契约 §5）。

## 覆盖率
- 命令与实测数字见 docs/test-contract/smart_ptr.md §4/§5；缺口登记见 _review/smart_ptr-coverage-gaps.md。
