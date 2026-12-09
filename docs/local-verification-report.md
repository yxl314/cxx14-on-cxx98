# 本机验证报告（阶段2，main 1d6631f）

环境：Ubuntu 26.04，gcc 15.2 / clang 22.1，CMake 4.2.3，4 核 build-lock 串行。

| 项 | 结果 |
|---|---|
| gcc Debug/Release（INFRA） | 375/375 PASS，0 warning |
| clang Debug/Release（INFRA） | 375/375 PASS，0 warning |
| ASan+UBSan（-static-libasan） | 375/375 PASS，0 sanitizer 报告 |
| TSan | 375/375 PASS，0 竞态报告 |
| 覆盖率（public-only） | line 13882/13882、branch 2281/2281 = 100%，例外 376 条锚点 0 失效 |
| 伞头告警 | --std c++98 与 --all-standards（gcc+clang）PASS，0 告警 |
| 单头矩阵 | 1810 项：1770 全绿，40 项 Windows 专属头 #error（C 类预期），0 未预期失败 |
| install 树 | 181 头 / 0 CMakeLists / 0 README |
| consumer 矩阵 | c++98/11/14/17 × 模块头/伞头 = 8/8 PASS（-Werror） |
| examples | 四模式各 5/5，合计 20/20 PASS |

FIX-L 修复：AUD-001 libatomic 探针（5c5b081）、thread.hpp 单头自足（1d6631f）。
run_all：16/16 PASS。
