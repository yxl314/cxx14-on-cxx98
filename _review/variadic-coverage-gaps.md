# variadic 覆盖率缺口登记（task-65）

口径：`python3 tools/coverage_report.py --build-dir _cov --module variadic --gate`（linux/gcc 15.2，gcov）
当前：**line 100.0%（36/36）**，branch 38.10%（32/84）。未覆盖分支均为 `new` 表达式的异常清理边（EH）
或纯编译期头（C 类）；0~8 元 apply/in_place 全部已由 Row18b/19/35 真实实例化覆盖（行覆盖 100%）。


# 注：cxx14/variadic/typelist.hpp 为纯编译期头（类型表/别名/枚举，无运行时可执行行），
# gcov 对该头无任何行号数据，故不产生带行号的缺口条目（不在未覆盖清单中）。
