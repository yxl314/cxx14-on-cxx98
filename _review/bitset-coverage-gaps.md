# bitset 覆盖率缺口登记（v8.3 签名级探针轮 · task-68）

口径：`python3 tools/coverage_report.py --build-dir _cov --module bitset --gate`（lcov 后端，
`-O0 --coverage` 权威基线；仅统计 `include/cxx14/bitset/**`）。
原始（未登记例外）：line 96.23%（485/504）、branch 89.4%（161/180）；
登记下列锚点后：line **100%**（481/481）、branch **100%**（157/157）→ gate PASS。

> 行号按当前工作树 `include/cxx14/bitset/bitset.hpp` 核对（分支行也列入，分支按行剔除）。
> 现有 `docs/test-contract/bitset.coverage-exceptions` 为旧行号（152/153/593…），由 lead 统一迁移。

## 锚点（机器可解析：`<相对路径>:<行号> [分类] 理由`）

```text
cxx14/bitset/bitset.hpp:175 [platform] _S_init_hi_word 的 if (__dw) 分支：LP64 上 sizeof(uint64_t)==sizeof(unsigned long) 恒 false，仅 ILP32/LLP64 执行（-m32 变体实测覆盖）
cxx14/bitset/bitset.hpp:176 [platform] 高半字写入 __w[1] = _WordT(__val >> __shift)：仅 sizeof(uint64_t) > sizeof(unsigned long) 平台执行
cxx14/bitset/bitset.hpp:616 [UB] _Base_bitset<0>::_S_whichbit 声明行：仅 bitset<0> 的 UB 索引路径可达
cxx14/bitset/bitset.hpp:617 [UB] 同上实现行（__pos % BITS_PER_WORD）
cxx14/bitset/bitset.hpp:620 [UB] _Base_bitset<0>::_S_maskbit 声明行：仅 UB 索引路径可达
cxx14/bitset/bitset.hpp:621 [UB] 同上实现行（static_cast<_WordT>(1) << _S_whichbit）
cxx14/bitset/bitset.hpp:631 [UB] _Base_bitset<0>::_M_getword（非 const）声明行：合法调用不可达
cxx14/bitset/bitset.hpp:633 [UB] 同上：防御性 __throw_out_of_range（"should never get this far"）
cxx14/bitset/bitset.hpp:638 [UB] _Base_bitset<0>::_M_getword（const）声明行：合法调用不可达
cxx14/bitset/bitset.hpp:639 [UB] 同上：返回 0 的防御性实现行
cxx14/bitset/bitset.hpp:658 [UB] _Base_bitset<0>::_M_do_left_shift 声明行：N=0 时 __shift_position<0>::_S_in_range 恒 false，公共 operator<<= 只走 _M_do_reset
cxx14/bitset/bitset.hpp:659 [UB] 同上：空实现行
cxx14/bitset/bitset.hpp:662 [UB] _Base_bitset<0>::_M_do_right_shift 声明行：同上
cxx14/bitset/bitset.hpp:663 [UB] 同上：空实现行
cxx14/bitset/bitset.hpp:1219 [EH] operator[] 返回 reference 代理的构造 cleanup 边（reference ctor 非 noexcept；合法调用不抛）
cxx14/bitset/bitset.hpp:1255 [EH] to_string<CharT,Traits,Alloc>() 返回 basic_string 的 cleanup landing-pad（闭括号）
cxx14/bitset/bitset.hpp:1266 [EH] to_string<CharT,Traits,Alloc>(zero,one) 返回 basic_string 的 cleanup landing-pad
cxx14/bitset/bitset.hpp:1273 [EH] to_string<CharT,Traits>() 委托重载的 return 行 EH 边
cxx14/bitset/bitset.hpp:1281 [EH] to_string<CharT,Traits>(zero,one) 委托重载的 return 行 EH 边
cxx14/bitset/bitset.hpp:1290 [EH] to_string<CharT>() 委托重载的 return 行 EH 边
cxx14/bitset/bitset.hpp:1299 [EH] to_string<CharT>(zero,one) 委托重载的 return 行 EH 边
cxx14/bitset/bitset.hpp:1306 [EH] to_string()（char 非模板）委托重载的 return 行 EH 边
cxx14/bitset/bitset.hpp:1313 [EH] to_string(zero,one)（char 非模板）委托重载的 return 行 EH 边
```

## 可达性自查

- 以上均为**结构性不可达**：平台宽度分支、`bitset<0>` 的契约外/UB 索引路径、返回非平凡对象
  （`basic_string`）的 EH cleanup 边；无一条是「可达但没写测试」的普通分支。
- 已尝试补测的路径：v8.3 探针新增 `N=0/1/33/63/64/65/100/128` 全实例化 + `to_string`
  六形态真实调用 + 空串/自定义字符/流 I/O/hash/_Find_*；补测后仍不可达的才登记。
- 结构同型旧登记（20 条，旧行号）见 `docs/test-contract/bitset.coverage-exceptions`；
  本文件按当前行号重列，交由 lead 迁移。
