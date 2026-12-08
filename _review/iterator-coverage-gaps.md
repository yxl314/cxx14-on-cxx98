# iterator 模块覆盖率缺口（task-67 复核，2026-12-08）

口径：include/cxx14/iterator/iterator.hpp（单头），-O0 + --coverage。
结论：**无缺口**。加入签名探针 TU 后重跑：line 337/337 = 100.0%、
branch 50/50 = 100.0%，0 条例外，`--gate` PASS。
本文件无机器可解析缺口行。
