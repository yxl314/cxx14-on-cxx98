# utility · 签名级接口探针证据（task-68 / v8.3）

- 探针文件：`tests/unit/utility/api_conformance_test.cpp`（560 行，38 个 TEST，38 条标记）
  对应 `docs/test-contract/utility.md` §1 的 38 条 A/B 行（C 行 23、D 行 40 由负向用例锁定）。
  锁定 pair 构造族（默认/二参/拷贝/隐式/显式/tag×3/std::pair 互操作）、赋值（拷贝/转换）、
  tuple_size/tuple_element/get 三形态（可变/const/tag）、比较六件套、make_pair、
  piecewise_construct_t、成员/非成员 swap、exchange 两入口（含 pair move-only）、
  move/move_if_noexcept/forward、declval、integer_sequence 全族（含 N=16384）、seq_at、
  序列 tuple 接口。
- 门禁：
  ```text
  $ python3 tools/conformance_guard.py --repo . --module utility --gate
    utility        契约行= 40  探针标记= 38  探针文件=1
  PASS
  ```
- 运行：`_b`/`_cov` 均 38/38 PASS。
- 覆盖率（`_cov`）：line **100.0%**（22/22）/ branch 0/0 → gate PASS（无未覆盖行、无例外登记）。
- 先红后绿：把 `pair::swap` 返回类型 `void` 改成 `int` → 探针编译失败
  （`static_cast` 签名不符），还原后通过；日志 `_review/gen/red-green-utility.log`。
- 新发现（契约文档级，已修）：utility #40（rel_ops，D 类）证据列原仅写“负向用例”未给出
  可解析文件路径，门禁 FAIL；改为显式引用 `tests/negative/utility/rel_ops_not_provided.cpp`。
