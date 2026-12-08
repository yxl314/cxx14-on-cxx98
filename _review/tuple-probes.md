# tuple 签名级接口探针记录（task-65，v8.3）

- 探针文件：`tests/unit/tuple/api_conformance_test.cpp`（gtest TU 自动注册；GLOB 无需改 CMakeLists）
- 覆盖：契约 `docs/test-contract/tuple.md` §1 全部 **A/B 行 39 条**（行号 1~29、33~42；C/D 行 30~32 由负向用例覆盖）
- 每个块标记 `// CONFORMANCE-ROW: tuple:<行号>` 且含至少一个 `CXX14_CONFORMANCE_*` 宏；全部 TEST 真实调用接口一次（编译期签名 + 运行期执行双约束）。
- 重点覆盖：0~8 元构造/赋值、引用/const 元素、数组退化、转换构造**隐式**（`CXX14_CONFORMANCE_IMPLICIT`，历史 T-01/T-02）、`make_tuple` 解包 `reference_wrapper`（T-03）、`tie`/`forward_as_tuple`/`get`（按值/引用/const/tag 右值载体四形态）/`tuple_cat`（单源/双源）/比较六件套/`uses_allocator` 相关类型可见性、pair 互操作、`tuple_size`/`tuple_element`（含 cv）、布局 EBO、move-only 元素、异常安全。

## 红绿证据

| 项 | 结果 |
|---|---|
| `g++ -std=c++98 -Wall -Wextra -pedantic -Werror -fsyntax-only` | PASS（0 告警） |
| `clang++ -std=c++98 -Wall -Wextra -pedantic -Werror -fsyntax-only` | PASS（0 告警） |
| `ctest -L cxx14_module_tuple` | **13/13 PASS**（12 行为 TU + 1 探针 TU，探针 42 TEST） |
| `python3 tools/conformance_guard.py --repo . --module tuple --gate` | **PASS**（契约行=42，探针标记=39） |

历史缺陷（探针现已编译期锁定，行为测试此前漏抓）：
- T-01/T-02 转换构造 explicit 性 → `CXX14_CONFORMANCE_IMPLICIT(cxx14::tuple<long>, (cxx14::make_tuple(1)))` 等 4 处；
- T-03 `make_tuple(reference_wrapper)` 解包 → Row14 真实调用并校验 `tuple<int&>` 绑定；
- TB-TUPLE-01 `get<T>` 重复类型 → Row41 正向 + 负向 `neg_get_type_ambiguous.cpp`。

本轮无新增接口缺陷（首轮探针即绿）；覆盖率由探针 TU 补足模板实例化（见 `_review/tuple-coverage-gaps.md` 的 EH 边登记）。
