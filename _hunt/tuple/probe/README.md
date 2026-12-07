# tuple 狩猎探针（task-38，可复跑）

差分模式：同一源码编译两次（`-std=c++14 -DREF_SIDE` = std 参考侧；
`-std=c++98 -I ../../../include` = cxx14 被测侧），输出逐行 diff。

| 文件 | 用途 |
|---|---|
| `layout.cpp` | 39 种 tuple/pair 形态的 sizeof/对齐/EBO/嵌套/引用/const/指针与 pair 成员 offsetof |
| `semantics.cpp` | 11 组运行时语义差分（get/构造/赋值/tag 移动/比较/swap/make_tuple/tie/forward_as_tuple/ignore/tuple_cat/引用与 const 元素/pair 互操作/嵌套/8 元/get<T>/空 tuple） |
| `exc_invariants.cpp` | 异常注入不变量（构造/tag 移动/赋值/swap/cat/make_tuple/tie/比较/转换的活对象计数与异常透传；期望 fail=0 live=0） |
| `api_compat.sh` | C++14 API 类型/返回类型矩阵（60 条；`__typeof__` 取类型，C++98 无 decltype） |
| `api_compat2.sh` | 第二轮：转换语义/比较/volatile/空 tuple tag 移动/嵌套 cat/8 元/ref_wrapper（26 条） |

已知差异（B/C/D 类）见 `_hunt/tuple-findings.md` §5；二进制/trace 不提交（可重建）。
