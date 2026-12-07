# smart_ptr TSan/ASan 可复现入口（task-37 P3-5）

契约 `docs/test-contract/smart_ptr.md` 的 TSan/ASan 勾选项此前缺仓库内可复现入口；
本目录复用 task-36 狩猎 harness（`stress_smart.cpp`）补上：

```bash
_hunt/smart_ptr-tsan/run_sanitizers.sh          # TSan(scale=1,3) + ASan/LSan/UBSan
_hunt/smart_ptr-tsan/run_sanitizers.sh --tsan   # 只跑 TSan
CXX=clang++-22 _hunt/smart_ptr-tsan/run_sanitizers.sh
```

覆盖：引用计数并发拷贝 ≥1e6 次 RMW、`weak_ptr::lock` 与最后 `shared_ptr` 释放
竞态、`enable_shared_from_this` 并发、`shared_ptr` 原子自由函数锁池/CAS 死锁、
`make_shared`/`allocate_shared` 并发创建销毁。退出码 0 = 0 data race / 0 leak /
0 UBSan 报告且 0 失败；`build/logs/` 保留原始报告供审计（已 gitignore）。

仓库自带 CTest 的 TSan 复核（并发路径用例）：

```bash
cmake -S . -B build-tsan -DBUILD_TESTING=ON \
  -DCMAKE_CXX_FLAGS="-fsanitize=thread -O1 -g -fno-omit-frame-pointer" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=thread"
cmake --build build-tsan -j
ctest --test-dir build-tsan -R smart_ptr --output-on-failure
```
