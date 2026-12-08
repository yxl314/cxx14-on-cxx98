# move 覆盖率缺口登记（v8.3 签名级探针轮 · task-68）

口径：`python3 tools/coverage_report.py --build-dir _cov --module move --gate`（lcov，-O0）。
原始（未登记例外）：line 98.87%（175/177）、branch 79.1%（68/86）；
登记下列锚点后：line **100%**（161/161）、branch **100%**（41/41）→ gate PASS。

> 行号按当前工作树 `include/cxx14/move/move.hpp` 核对；全部为 EH 清理臂 /
> cleanup landing-pad（异常传播语义本身由 15 个 throwing 注入用例真实覆盖）。
> 现有 `docs/test-contract/move.coverage-exceptions` 为旧行号（330/338/…/1017），
> 由 lead 统一迁移。

## 锚点（机器可解析：`<相对路径>:<行号> [分类] 理由`）

```text
cxx14/move/move.hpp:403 [EH] steal_dispatch<false> 放置构造 ::new 的 EH 清理臂（正常路径不执行）
cxx14/move/move.hpp:411 [EH] steal_dispatch<true> 放置构造 T(tag<T>) 的 EH 清理臂
cxx14/move/move.hpp:419 [EH] heap_dispatch<false> new T(__src) 的分配失败 EH 清理臂
cxx14/move/move.hpp:426 [EH] heap_dispatch<true> new T(tag<T>(__src)) 的分配失败 EH 清理臂
cxx14/move/move.hpp:551 [EH] rvalue(T*) 窃取失败 catch 内 delete __p 的 EH 臂（析构违约再抛路径）
cxx14/move/move.hpp:557 [EH] rvalue(T*) 正常路径 delete __p 的 EH 臂（析构不抛是契约前提）
cxx14/move/move.hpp:675 [EH] release 的 catch 内 delete __p 的 EH 臂（析构违约再抛路径）
cxx14/move/move.hpp:730 [EH] make_rvalue 返回 rvalue<T> 的函数收尾 cleanup landing-pad
cxx14/move/move.hpp:736 [EH] make_rvalue_copy 中 new T(v) 的分配/构造失败 EH 清理臂
cxx14/move/move.hpp:737 [EH] make_rvalue_copy 返回 rvalue<T> 的函数收尾 cleanup landing-pad
cxx14/move/move.hpp:997 [EH] swap_dispatch<true,true> 三交换的临时量 EH 清理边
cxx14/move/move.hpp:998 [EH] 同上（第二次 move 赋值的 EH 清理边）
cxx14/move/move.hpp:999 [EH] 同上（第三次 move 赋值的 EH 清理边）
cxx14/move/move.hpp:1000 [EH] 同上（函数收尾 cleanup landing-pad）
cxx14/move/move.hpp:1169 [EH] exchange(T&, const T&) 返回 T 的函数收尾 cleanup landing-pad
cxx14/move/move.hpp:1266 [EH] exchange(T&, const tag<T>&) 返回 rvalue<T> 的函数收尾 cleanup landing-pad
```

## 可达性自查

- 全部为 gcov 结构性不可达的 EH 清理边/cleanup landing-pad；无普通条件分支登记。
- v8.3 探针新增真实调用：tag/rvalue 全入口、move 八形态（含四 cv 数组/函数左值）、
  move_if_noexcept 两分支、fwd/forward、swap 类/数组、exchange 两入口、move_traits 定制；
  补测后仍不可达的才登记。
