# tuple 覆盖率缺口登记（task-65）

口径：`python3 tools/coverage_report.py --build-dir _cov --module tuple --gate`（linux/gcc 15.2，gcov）
当前：**line 100.0%（667/667）**，branch 98.71%（230/233）。未覆盖 3 条均为 gcov 异常清理边（EH），
已用「元素构造/比较运算符抛异常」用例尝试覆盖，gcov 仍记 0/0（EH 边无独立可执行行），按 [EH] 登记。

cxx14/tuple/tuple.hpp:598 [EH] 2 元 _Tuple_impl 初始化列表（_Inherited(_a1), _Base(_a0)）的异常清理边：已构造基类在后续基类构造抛异常时析构的可执行路径；已用抛异常拷贝构造元素覆盖，gcov 该 EH 边无独立可执行行
cxx14/tuple/tuple.hpp:1880 [EH] __tuple_compare::__eq 的 `&&` 右操作数（递归比较）异常清理边：比较运算符抛异常时执行；已用抛异常 operator== 覆盖，gcov EH 边无独立可执行行
cxx14/tuple/tuple.hpp:1887 [EH] __tuple_compare::__less 的 `&&` 右操作数（!__less(u,t) 递归比较）异常清理边：operator< 抛异常时执行；已用抛异常 operator< 覆盖，gcov EH 边无独立可执行行
