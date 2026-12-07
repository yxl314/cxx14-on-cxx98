# container 狩猎探针（task-24，可复跑）

全部探针遵循「同一源码编译两次」的差分模式：
参考侧 `g++ -std=c++14 -DREF_SIDE`（宿主 std 容器），被测侧
`g++ -std=c++98 -I ../../../include`（cxx14 容器），输出逐行 diff。

| 文件 | 用途 | 运行方式 |
|---|---|---|
| `gen_ops.py` | 生成 1e5/类随机 op 流 `ops.bin` | `python3 gen_ops.py ops.bin` |
| `fuzz_ref.cpp` / `fuzz_cc.cpp` / `fuzz_common.inc` | 差分随机模糊：17 容器 + vector\<bool\> + deque 块边界（1,440,154 op） | 见 `_hunt/container-findings.md` §5 |
| `exceptions.cpp` | 抛异常调度下的逐 op trace（用于定位拷贝次数差异，非判据） | 两侧编译后 diff |
| `exc_invariants.cpp` | **异常注入不变量/可用性**判据探针（ASan/UBSan 配合） | 两侧各自应 `fail=0` |
| `semantics.cpp` | 比较器等价类 / rehash 引用稳定 / splice / 哈希冲突 / ±0.0 契约 / 关系运算符 | 两侧输出 diff |
| `api_semantics.cpp` | insert/erase 返回值、hint insert、自引用元素、move-only tag 路径、emplace 0~8 元 | 两侧输出 diff |
| `api_compat.sh` | C++14 API 签名矩阵（43 条；输出 `api_compat.txt`） | `bash api_compat.sh ../../.. api_compat.txt` |
| `pred_check.sh` | remove_if/unique/适配器谓词二次核对（命名空间谓词；局部类在 C++98 不可作模板实参属语言限制） | `bash pred_check.sh ../../..` |
| `alloc.cpp` / `alloc_clean.cpp` | 分配器传播（POC-CA/SW/SOC/tag 移动）| 两侧输出 diff |
| `probe_32bit.cpp` / `probe_reserve64.cpp` | max_size / reserve/rehash(SIZE_MAX) 极端入参 | 直接运行 |

说明：`ops.bin`、二进制与 trace 不提交（`gen_ops.py` 可重建；diff 结果已摘要进报告）。
