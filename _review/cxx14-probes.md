# cxx14（伞头）· 签名级接口探针证据（task-68 / v8.3）

- 探针文件：`tests/unit/cxx14/api_conformance_test.cpp`（279 行，14 个 TEST，14 条标记）
  对应 `docs/test-contract/cxx14.md` §1 的 14 条 A/B 行；**只包含伞头**（不逐个 include 模块头），
  因此伞头漏导出任何模块都会编译失败。锁定 17 模块代表名、版本宏/函数、聚合导出、
  重复包含幂等、公开面纯净（不依赖 detail）、无 GCC 内部名 alias、跨模块不越界、多 TU 类型身份。
- 门禁：
  ```text
  $ python3 tools/conformance_guard.py --repo . --module cxx14 --gate
    cxx14          契约行= 17  探针标记= 14  探针文件=1
  PASS
  ```
- 运行：`_b`/`_cov` 均 14/14 PASS。
- 覆盖率：**无分母**（`coverage_report.py --module cxx14` 显式拒绝；伞头/版本头在
  `UMBRELLA_EXCLUDED` 中，0 可执行行）。等价验收：`-R unit_cxx14` 32/32 PASS +
  17 个 selfsuff 独立头 TU + 6 个 order 矩阵 TU；详见 `_review/cxx14-coverage-gaps.md`。
- 先红后绿：从 `include/cxx14/cxx14.hpp` 临时删除 `#include <cxx14/bitset/bitset.hpp>` →
  探针编译失败（`‘bitset’ in namespace ‘cxx14’ does not name a template type`），还原后通过；
  日志 `_review/gen/red-green-cxx14.log`。
- 新发现（契约文档级，已修）：
  1. #15（F8 ext_shim 防护）原 D 类要求负向文件，但该诊断在**预处理期**（负向运行器判 MISCONFIG）
     且黑盒禁止 include detail → 重分类为 **B** 并在探针锁定正常路径；
  2. #17（MSVC 平台边界）原 D 类同样无负向文件 → 重分类为 **B**（GNU/Clang 为 A），
     探针锁“伞头可编译 + 聚合导出可用”；MSVC 哨兵分支仍由 umbrella_macro_* 测试承担。
