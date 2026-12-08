# algorithm 模块签名级接口探针记录（v8.3 接口级防逃逸）

> 基线：`probe/base 95e43b0`（v8.2.0 收口）。探针文件：
> `tests/unit/algorithm/api_conformance_test.cpp`（1 个 TU，93 个 TEST，
> 1172 行 + 头注释）。签名来源：`docs/test-contract/algorithm.md` §1 契约表
> （102 行 = A 87 / B 6 / C 8 / D 1），A/B 共 93 行各一个
> `// CONFORMANCE-ROW: algorithm:<行号>` 标记，块内至少一个
> `CXX14_CONFORMANCE_*` 宏并有真实调用。

## 1. 覆盖口径

| 项 | 数值 |
|---|---|
| 契约 A/B 行 | 93（A 87 + B 6） |
| 探针标记 | 93 / 93（无空标记、无悬空标记） |
| 探针 TEST | 93（每行一个 TEST，真实调用接口至少一次） |
| C/D 行负向证据 | 9 行全部可解析（tests/negative/algorithm/*.cpp，含新增 initializer_list 用例） |
| 门禁 | `python3 tools/conformance_guard.py --repo . --module algorithm --gate` → **PASS**（102 契约行 / 93 探针 / 1 探针文件） |

模板边界实例化（按契约列逐一）：iter 类别 input/forward/bidirectional/
random-access（`ProbeIt<..., tag>`）、标准 `std::list<int>::iterator` 双向形态
（inplace_merge，BUG-ALGO-001 回归）、自定义谓词/比较器、双范围版本、
无谓词/谓词两形态、无比较器/比较器两形态、0~N 元（fill_n/copy_n/generate_n 等）。

## 2. 先红后绿（故意改坏签名 → 探针编译失败 → 还原 → 绿）

**注入**：临时移除 `include/cxx14/algorithm/algorithm.hpp` 的
`equal(first1,last1,first2,last2,pred)` 四迭代器 + 谓词重载
（改回无谓词版本，模拟契约承诺的重载缺失）：

```
RED 命令：g++ -std=c++98 -Iinclude -Itests -Ithird_party/googletest/include \
             -c tests/unit/algorithm/api_conformance_test.cpp
RED 结果：rc=1
  tests/unit/algorithm/api_conformance_test.cpp:281: error: no matching function for call to
      'equal(InIt&, InIt&, InIt&, InIt&, bool (&)(int, int))'
  tests/api_probe/conformance.hpp:99: error: invalid 'static_cast' from
      '<unresolved overloaded function type>' to 'bool (*)(InIt, InIt, InIt, InIt, bool (*)(int,int))'
  （直指 Row016_Equal4 的 CXX14_CONFORMANCE_FUNC 精确签名绑定）
```

**还原**：`cp algorithm.hpp.bak → include/cxx14/algorithm/algorithm.hpp`；

```
GREEN 命令：同上；rc=0，warns=0（-Wall -Wextra）
GREEN 运行：cxx14_test_unit_algorithm_api_conformance_test → [ PASSED ] 93 tests
```

结论：探针对「重载缺失 / 返回类型不符 / 参数不符 / 模板不可实例化」是**硬编译失败**，
不依赖行为断言或行覆盖率；任何契约行接口退化都会在 CI 编译期变红。

## 3. 基线排查结论（未发现新接口缺陷）

- v8.2.0 已知接口级逃逸：`vector::insert` 返回 void / `bind<void>` 已在
  container/functional 模块的 conformance 探针中锁定（本任务只负责 algorithm 模块）。
- 历史 `BUG-ALGO-001`（inplace_merge 双向迭代器编译失败）：Row067 用
  `std::list<int>::iterator` + 自定义 BidiIt 两种形态精确实例化并通过，
  回归由编译期锁定。
- `mismatch/equal` 四迭代器形态、`search_n` 谓词形态、`partial_sort_copy`
  输出区间形态、`min/max` 返回 `const T&`、`minmax` B 类按值 pair、
  `move/unique/stable_partition` 的 move-only 入口均按契约锁定。
- 唯一契约/实现口径澄清：`cxx14::swap` 只对类/联合类型与数组启用
  （标量/指针按 move 契约 `#27` 是 C 类显式不提供，用 `std::swap`）；
  因此 Row101 以类类型 + `int*` iter_swap 探针锁定，与 module move 契约一致，
  不属 algorithm 模块缺陷。

## 4. 命令与产物

```
# 探针编译 + 运行（Release build_probe）
g++ -std=c++98 -Iinclude -Itests -Ithird_party/googletest/include -Wall -Wextra \
    -c tests/unit/algorithm/api_conformance_test.cpp   # rc=0 warns=0
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --target \
    cxx14_test_unit_algorithm_api_conformance_test
./build/tests/cxx14_test_unit_algorithm_api_conformance_test  # 93/93 PASS

# 门禁
python3 tools/conformance_guard.py --repo . --module algorithm --gate  # PASS
```

日志：`_hunt/probe_gen/red.log`（红）、`_hunt/probe_gen/green.log`（绿）、
`_hunt/probe_gen/build2.log`（93/93 运行前构建）。
