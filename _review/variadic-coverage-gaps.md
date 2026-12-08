# variadic 覆盖率缺口登记（task-65）

口径：`python3 tools/coverage_report.py --build-dir _cov --module variadic --gate`（linux/gcc 15.2，gcov）
当前：**line 100.0%（36/36）**，branch 38.10%（32/84）。未覆盖分支均为 `new` 表达式的异常清理边（EH）
或纯编译期头（C 类）；0~8 元 apply/in_place 全部已由 Row18b/19/35 真实实例化覆盖（行覆盖 100%）。

cxx14/variadic/variadic.hpp:186 [EH] construct 0 元 apply 的 new 表达式异常清理边（T 构造/分配抛异常时执行；Row35 已覆盖，gcov EH 边无独立可执行行）
cxx14/variadic/variadic.hpp:193 [EH] construct 0 元 in_place 的 placement new 异常清理边（同上）
cxx14/variadic/variadic.hpp:212 [EH] construct 1 元 apply 的 new 表达式异常清理边（同上）
cxx14/variadic/variadic.hpp:217 [EH] construct 1 元 in_place 的 placement new 异常清理边（同上）
cxx14/variadic/variadic.hpp:237 [EH] construct 2 元 apply 的 new 表达式异常清理边（同上）
cxx14/variadic/variadic.hpp:242 [EH] construct 2 元 in_place 的 placement new 异常清理边（同上）
cxx14/variadic/variadic.hpp:264 [EH] construct 3 元 apply 的 new 表达式异常清理边（同上）
cxx14/variadic/variadic.hpp:269 [EH] construct 3 元 in_place 的 placement new 异常清理边（同上）
cxx14/variadic/variadic.hpp:293 [EH] construct 4 元 apply 的 new 表达式异常清理边（同上）
cxx14/variadic/variadic.hpp:299 [EH] construct 4 元 in_place 的 placement new 异常清理边（同上）
cxx14/variadic/variadic.hpp:327 [EH] construct 5 元 apply 的 new 表达式异常清理边（同上）
cxx14/variadic/variadic.hpp:333 [EH] construct 5 元 in_place 的 placement new 异常清理边（同上）
cxx14/variadic/variadic.hpp:362 [EH] construct 6 元 apply 的 new 表达式异常清理边（同上）
cxx14/variadic/variadic.hpp:368 [EH] construct 6 元 in_place 的 placement new 异常清理边（同上）
cxx14/variadic/variadic.hpp:399 [EH] construct 7 元 apply 的 new 表达式异常清理边（同上）
cxx14/variadic/variadic.hpp:405 [EH] construct 7 元 in_place 的 placement new 异常清理边（同上）
cxx14/variadic/variadic.hpp:438 [EH] construct 8 元 apply 的 new 表达式异常清理边（同上）
cxx14/variadic/variadic.hpp:445 [EH] construct 8 元 in_place 的 placement new 异常清理边（同上）

# 注：cxx14/variadic/typelist.hpp 为纯编译期头（类型表/别名/枚举，无运行时可执行行），
# gcov 对该头无任何行号数据，故不产生带行号的缺口条目（不在未覆盖清单中）。
