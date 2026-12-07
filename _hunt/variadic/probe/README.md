# variadic 狩猎探针（task-46，可复跑）

差分模式：同一源码编译两次（`-std=c++14 -DREF_SIDE` = std/变参模板参考侧；
`-std=c++98 -I ../../../include` = cxx14 被测侧），输出逐行 diff。

| 文件 | 用途 |
|---|---|
| `construct.cpp` | 0~8 元 `apply`/`in_place`、引用/const/数组/函数/成员指针元素、tag 移动（源 -1）、in_place 对齐 |
| `traits.cpp` | typelist 查询（tuple_size/tuple_element/cv/contains/index_of）与变换（push_front/push_back/concat/reverse）类型检查 |
| `macros.sh` | 预处理展开断言（TYPELIST_1..8 深度、`CXX14_TYPELIST()` 分派 1~8、9~16 元显式错误、空调用不静默、裸逗号计数、宏卫生/无重定义/无污染） |
| `warnings.sh` | 告警谱（gcc15/gcc11/clang22/gcc5.4/gcc4.4.7）+ `-Wvariadic-macros` pragma 生效性根因 |
| `align_test.cpp` | 测试设施 `vtest::storage<T>` 对齐（超对齐类型 in_place 潜伏 UB 证据） |

结果文件：`construct_*.trace`、`traits_*.trace`、`macros.txt`、`warnings.txt`（二进制不提交）。
已知差异/B 类边界见 `_hunt/variadic-findings.md` §3。
