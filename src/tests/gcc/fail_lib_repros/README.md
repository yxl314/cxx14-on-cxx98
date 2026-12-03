# 库差异回归用例（GCC 6.4 FAIL-LIB 复现，真实测试，不是"已知失败清单"）

本目录的每个 `.cpp` 都是从 GCC 6.4 原生 testsuite 的 FAIL-LIB 归类中抽出的
**最小真实用例**：它们用纯 C++98 表达、可独立编译运行，任何一条失败都直接
指向 cxx14 库的一个行为缺陷，**必须修库，不得以"已知失败/放宽"放行**。

- 本目录不是白名单：不参与任何 PASS 白名单，不配置 SKIP，不产生"已知失败"豁免。
- `src/tools/run_gcc_tests.py` 的门禁口径不变：`FAIL-LIB > 0` 时进程退出非 0。
- 这些文件同时作为 infra 真实测试注册到 CTest（`-DCXX14_ENABLE_INFRA_TESTS=ON`
  后目标名 `cxx14_repro_<文件名>`，LABELS=`cxx14_infra`）；任一失败即门禁红。

## 当前状态（2026-12-03，本机 g++ 15.2.0，`-std=c++98` 实测）

7 个用例全部 **编译通过 + 运行返回 0（PASS）**：

| 文件 | 原 GCC 6.4 测试 | 当时记录的库差异 | 当前状态 |
| --- | --- | --- | --- |
| `less_std_less.cpp` | `shared_ptr/comparison/less` | `operator<` 未走 `std::less`，`std::less<T*>` 定制度被绕过 | PASS（已修复，回归保留） |
| `shared_from_unique_array.cpp` | `shared_ptr/cons/unique_ptr_array` | `__shared_ptr` 自数组 `unique_ptr` 构造时指针类型不匹配 | PASS（已修复，回归保留） |
| `shared_from_unique_ref_deleter.cpp` | `shared_ptr/cons/unique_ptr_deleter_ref_1` | 引用删除器在 EBO helper 形成"引用的引用" | PASS（已修复，回归保留） |
| `make_shared_no_rtti.cpp` | `shared_ptr/creation/58594-no-rtti`、`shared_ptr/misc/42019` | `typeid(__tag)` 表达式形式在 `-fno-rtti` 下非法 | PASS（已修复，回归保留） |
| `make_shared_class_operator_new.cpp` | `shared_ptr/creation/dr402` | 未限定 placement new 命中类的 `operator new` | PASS（已修复，回归保留） |
| `allocate_shared_private_dtor.cpp` | `shared_ptr/creation/private` | `allocate_shared` 未走分配器成员 `construct/destroy`（LWG2070） | PASS（已修复；gtest 回归：`unit/smart_ptr/shared_ptr_allocator_construct_destroy_test.cpp`） |
| `unique_ptr_array_null_constant.cpp` | `unique_ptr/cons/ptr_deleter` | 模板构造 SFINAE 不接受空指针常量 `0` | PASS（已修复，回归保留） |

结论：本目录的"已知失败"结论已过时；当前无已知失败。若任一用例再次失败，
按真实库缺陷处理并报告，不恢复 FAIL-LIB 放行口径。

## 手工运行

```bash
cd src/tests/gcc/fail_lib_repros
for f in *.cpp; do
  echo "== $f"
  extra=
  [ "$f" = "make_shared_no_rtti.cpp" ] && extra=-fno-rtti
  g++ -std=c++98 $extra -I ../../../include "$f" -o /tmp/repro.out \
    && /tmp/repro.out || echo "FAIL: $f"
done
```

说明：`make_shared_no_rtti.cpp` 需 `-fno-rtti`；其余用默认 RTTI 即可。
