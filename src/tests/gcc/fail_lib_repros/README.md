# FAIL-LIB 最小复现代码

`src/tools/run_gcc_tests.py` 在纯 C++98 profile 下把 GCC 6.4 testsuite 的
C++11 惯用法机械适配后，仍有 8 个测试失败且**测试源码本身已是 C++98 可表达**，
因此归因于库（FAIL-LIB）。这里给出每个根因的最小复现代码，供修库后逐条验收：

```bash
cd src/tests/gcc/fail_lib_repros
for f in *.cpp; do
  echo "== $f"
  g++ -std=c++98 -I ../../../include "$f" -o /tmp/repro.out && /tmp/repro.out
done
# 需要 -fno-rtti 的两个用例单独跑：
g++ -std=c++98 -fno-rtti -I ../../../include make_shared_no_rtti.cpp -o /tmp/r && /tmp/r
```

| 文件 | 对应检测用例 | 根因 / 期望修复方向 |
| --- | --- | --- |
| `less_std_less.cpp` | `shared_ptr/comparison/less` | `__shared_ptr::operator<` 现在是裸 `<`；GCC 原文经 `std::less<_CT>` 比较，测试依赖 `std::less<A*>` 定制度。改为走 `std::less`。运行返回 1（本应 0）。 |
| `shared_from_unique_array.cpp` | `shared_ptr/cons/unique_ptr_array` | `__shared_ptr(const tag<unique_ptr<_Tp1,_Del>>&)` 里的 `_M_ptr` 对数组形制是 `A(*)[]`，把 `unique_ptr<A[]>::pointer`（`A*`）赋进去编译失败。需按数组形制取 `element_type*`。 |
| `shared_from_unique_ref_deleter.cpp` | `shared_ptr/cons/unique_ptr_deleter_ref_1` | 删除器类型为 `D&` 时 `_Sp_ebo_helper<0, D&>` 形成"引用的引用"。需对引用删除器做退化（`remove_reference`）。 |
| `make_shared_no_rtti.cpp` | `shared_ptr/creation/58594-no-rtti`、`shared_ptr/misc/42019` | `_Sp_make_shared_tag` 路径用 `typeid(__tag)`（表达式），`-fno-rtti` 下非法。改成 `typeid(_Sp_make_shared_tag)`（type-id）即可保持 RTTI-free。 |
| `make_shared_class_operator_new.cpp` | `shared_ptr/creation/dr402` | `variadic::construct<T,...>::in_place` 用未限定 placement new，命中类的 `operator new(size_t)`。改成 `::new (storage) T(...)`。 |
| `allocate_shared_private_dtor.cpp` | `shared_ptr/creation/private` | **已修复**：`allocator_traits` 的 construct/destroy 改为优先分配器成员（缺省回退 placement new / 直接析构），`allocate_shared` 控制块就地构造/析构走该分派（LWG2070）。回归测试：`src/tests/unit/smart_ptr/shared_ptr_allocator_construct_destroy_test.cpp`。 |
| `unique_ptr_array_null_constant.cpp` | `unique_ptr/cons/ptr_deleter` | `unique_ptr<T[], D>` 的模板 Ctor SFINAE 不接受空指针常量 `0`（测试里的 `nullptr` 被适配为 `0`）。需要允许 `0`/空指针常量，或提供非模板 `pointer` 形参重载。 |
