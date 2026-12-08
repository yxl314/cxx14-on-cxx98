# variadic 签名级接口探针记录（task-65，v8.3）

- 探针文件：`tests/unit/variadic/api_conformance_test.cpp`（gtest TU 自动注册）
- 覆盖：契约 `docs/test-contract/variadic.md` §1 全部 **A/B 行 32 条**（行号 1~31、34；C 行 32/33 由负向用例覆盖）
- 每个块标记 `// CONFORMANCE-ROW: variadic:<行号>` 且含至少一个 `CXX14_CONFORMANCE_*` 宏；全部 TEST 真实调用接口一次。
- 重点覆盖：`null_type`/`typelist` 尾递归、`tuple_size`/`tuple_element`（含 cv 转发与元素 cv 幂等）、`contains`/`index_of`（命中/未命中哨兵 npos）、`push_front`/`push_back`/`concat`、64/96 元深表、`construct<T,TL>` **0~8 元全档** `apply`/`in_place` 实例化、值/引用/函数/数组/volatile/成员指针/`tag<X>` 元素转发、`CXX14_TYPELIST_1..8`/统一入口/`CXX14_PP_NARG` 计数 1~16、异常边（构造抛异常清理）。

## 红绿证据

| 项 | 结果 |
|---|---|
| `g++ -std=c++98 -Wall -Wextra -pedantic -Werror -fsyntax-only` | PASS（0 告警） |
| `clang++ -std=c++98 -Wall -Wextra -pedantic -Werror -fsyntax-only` | PASS（0 告警） |
| `ctest -L cxx14_module_variadic` | **7/7 PASS**（6 行为 TU + 1 探针 TU，探针 34 TEST） |
| `python3 tools/conformance_guard.py --repo . --module variadic --gate` | **PASS**（契约行=34，探针标记=32） |

无新增接口缺陷（首轮探针即绿）。文档-实现偏差按契约 #34 登记：公开契约**不含** `detail::reverse`，探针只做类型表可用性锁定。
