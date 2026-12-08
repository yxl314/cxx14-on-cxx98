# utility 覆盖率缺口登记（v8.3 签名级探针轮 · task-68）

口径：`python3 tools/coverage_report.py --build-dir _cov --module utility --gate`（lcov，-O0）。

结果：`utility` line **100.0%**（22/22）、branch **0/0** → gate **PASS**（无例外、无未覆盖行）。

## 锚点

```text
（无：本模块当前无结构性缺口，也未登记任何例外行；index_sequence.hpp 为结构性无数据头，
 由 docs/test-contract/utility.md §6 登记其替代验证手段，不进 coverage-exceptions。）
```

## 可达性自查

- v8.3 探针新增 38 条接口行真实调用（pair 构造/赋值族、tuple_size/tuple_element/get 三形态、
  make_pair、成员/非成员 swap、exchange 两入口、move/move_if_noexcept/forward、declval、
  integer_sequence 族含 N=16384、seq_at、序列 tuple 接口）。
- 探针补测后覆盖率未下降（utility.hpp 22/22 仍 100%），无新增未覆盖行。
