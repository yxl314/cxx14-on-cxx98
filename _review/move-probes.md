# move · 签名级接口探针证据（task-68 / v8.3）

- 探针文件：`tests/unit/move/api_conformance_test.cpp`（558 行，30 个 TEST，30 条标记）
  对应 `docs/test-contract/move.md` §1 的 30 条 A/B 行（C 行 24/25/26/27/29 由负向用例锁定）。
  锁定 tag<T>/tag<T&>/tag<const T&>、rvalue<T> 全入口（堆/左值/tag/复制即转移/空态/release）、
  move_traits/move_traits_base 协议、is_tag/is_rvalue、move 八形态（平凡/资源/tag/rvalue/四 cv 数组/函数、
  const/volatile 降级）、move_if_noexcept 两分支、fwd/forward、swap 类/数组、exchange 两入口、
  自定义 nothrow_move 定制点、载体对齐/析构回收。
- 门禁：
  ```text
  $ python3 tools/conformance_guard.py --repo . --module move --gate
    move           契约行= 35  探针标记= 30  探针文件=1
  PASS
  ```
- 运行：`_b`/`_cov` 均 30/30 PASS。
- 覆盖率（`_cov`）：原始 line 98.87%（175/177）/ branch 79.1%（68/86）；登记
  `_review/move-coverage-gaps.md` 的 16 条 EH 锚点后 line 100%（161/161）/ branch 100%（41/41）。
- 先红后绿：把 `tag<T>::get()` 返回类型从 `_M_reference` 改成 `_M_value_type`（左值→值）→
  探针 TU 编译失败（`using rvalue as lvalue` 等），还原后通过；日志
  `_review/gen/red-green-move.log`。
- 新发现（契约文档级，已修）：move #26（`forward<T>` 任意类型完美转发，C 类）原先只有“契约登记”
  而无负向用例文件，门禁 FAIL；补充 `tests/negative/move/neg_forward_perfect_forwarding_not_provided.cpp`
  （`forward<int&>(x)` 需要引用折叠 → C++98 “forming reference to reference”），契约证据列已更新。
