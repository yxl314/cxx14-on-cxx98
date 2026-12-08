# bitset · 签名级接口探针证据（task-68 / v8.3）

- 探针文件：`tests/unit/bitset/api_conformance_test.cpp`（717 行，55 个 TEST，55 条 `CONFORMANCE-ROW` 标记）
  逐行对应 `docs/test-contract/bitset.md` §1 的 55 条 A/B 契约行；每条块内至少 1 个
  `CXX14_CONFORMANCE_*` 宏 + 真实调用（不取地址空转）；覆盖 N=0/1/33/63/64/65/100/128 全实例化、
  全部 ctor/member/operator/`to_string` 六形态/流 I/O/hash/`_Find_first`/`_Find_next`。
- 门禁：
  ```text
  $ python3 tools/conformance_guard.py --repo . --module bitset --gate
  公开接口签名级探针门禁：1 个模块 / 55 条接口契约行
    bitset         契约行= 55  探针标记= 55  探针文件=1
  PASS
  ```
- 运行（Release `_b` / 覆盖率 `_cov` 均 55/55 PASS）：
  ```text
  $ cmake --build _b -j4 --target cxx14_test_unit_bitset_api_conformance_test && _b/tests/cxx14_test_unit_bitset_api_conformance_test
  [  PASSED  ] 55 tests.
  ```
- 覆盖率（`_cov`，lcov，-O0）：原始 line 96.23%（485/504）/ branch 89.4%（161/180）；
  登记 `_review/bitset-coverage-gaps.md` 的 23 条结构性锚点后 line 100%（481/481）/ branch 100%（157/157）。
- 先红后绿（签名变异）：把 `bitset::size()` 返回类型 `size_t` 改成 `int` →
  探针编译失败（`static_cast` 签名不符），`git checkout` 还原后编译通过：
  ```text
  error: invalid ‘static_cast’ from type ‘int (cxx14::bitset<8>::*)() const’
         to type ‘cxx14_probe_sig_t’ {aka ‘long unsigned int (cxx14::bitset<8>::*)() const’}
  ```
  完整日志：`_review/gen/red-green-bitset.log`。
- 新发现（契约文档级，已修）：bitset 契约 #48/#49 原写“自由 `operator<<(const bitset&, size_t)`”，
  但 `std::bitset` 与实现均**无自由移位运算符**（[bitset.operators] 仅 `&/|/^` 与流 I/O），
  移位只有成员 `operator<<(size_t) const`。已更正契约签名与标准条款（[bitset.members]），
  探针按成员形态锁定并通过（修复提交见本分支 git log）。
