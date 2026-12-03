# api_guard Win32 正向覆盖 fixture

非库代码；用于证明 `win32_time_api` 规则不是空转：

- `cxx14/detail/platform/os/win32/fake_win32.hpp`（owner_paths）调用
  `Sleep`/`QueryPerformanceCounter`/`GetSystemTimeAsFileTime` → 允许（owned）；
- `cxx14/concurrency/bad_win32.hpp`（公共模块）调用同样三个 API → 必须违规。

需要 Windows target 头（mingw-w64 或 Windows SDK）与 `clang-query`。复现：

```bash
WIN_INC=/path/to/x86_64-w64-mingw32/include
cat > /tmp/api_guard_win32_cdb.json <<EOF2
[
  {
    "directory": "/tmp",
    "file": "/tmp/api_guard_win32_probe.cpp",
    "command": "clang++ --target=x86_64-w64-mingw32 -std=c++98 -I $(pwd)/src/include -isystem $WIN_INC -fsyntax-only /tmp/api_guard_win32_probe.cpp"
  }
]
EOF2
python3 ../../../../src/tools/api_guard.py \
  --repo "$(pwd)/src" --rules ../../../../config/api_rules.json \
  --platform windows --compile-db /tmp/api_guard_win32_cdb.json \
  --json /tmp/api_guard_win32.json
```

期望：整体退出码 1（fixture 故意含公共模块违规）；`win32_time_api` 命中 6（owner 3 +
公共 3）、违规 3；owner 3 条 `owned=true`，公共 3 条在 `violation_details`。
