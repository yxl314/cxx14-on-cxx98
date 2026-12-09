# 源码分发与安装包（Source Distribution vs Install Package）

本库是 header-only 库，但**源码树 ≠ 安装包**：源码分发包含构建元数据，安装包只含可消费产物。
本文件是这一契约的权威说明（`cmake/cxx14_install.cmake`、`tools/install_export_guard.py`、
`tools/check_layout.py` 都引用本文件）。

## 1. 为什么 `include/cxx14/<module>/CMakeLists.txt` 放在公开头树里

主流 header-only 库（fmt / nlohmann / spdlog / Catch2 / doctest）的 `include/` 内只有
`.hpp`；本库有 19 个 `CMakeLists.txt`（`include/` 根 1 个 + 18 个模块/detail 目录各 1 个）
与 2 个 `README.md`。这是**有意取舍**，原因是硬约束：

- **CMake 2.8.12 兼容**：CMake < 3.13 的 `install(TARGETS ...)` 只能安装「当前目录
  定义」的目标。要让 2.8.12 也能 `install`，模块接口目标 `cxx14::<module>` 的
  `install(TARGETS)` 必须与目标定义同目录 → 定义落在 `include/cxx14/<module>/CMakeLists.txt`。
  （跨目录 install 的替代写法实测在 CMake 3.5.2/3.12.4 直接 configure 失败，见
  `_fix/build/repro-prefix*` 复现记录。）
- **模块自洽**：每个模块目录自带构建描述，新增/删除模块只改一处，17 个模块接口目标
  可独立被 `add_subdirectory` 消费（`cxx14::<module>`）。

## 2. 安装包契约（机器可验证）

`cmake --install <build> --prefix <p>` 后，`$p/include/` 只允许头文件（`.hpp` / 兼容 `.h`）：

| 类别 | 源码树 | 安装包 |
|---|---|---|
| 公开头 | `include/cxx14/**/*.hpp`（181 个） | ✅ 全部安装 |
| 构建元数据 | `include/**/CMakeLists.txt`（19 个） | ❌ 排除（`PATTERN "CMakeLists.txt" EXCLUDE`） |
| 说明文档 | `include/**/README.md`（2 个） | ❌ 排除（`PATTERN "README.md" EXCLUDE`） |
| 许可 | 根 `COPYING3` / `COPYING.RUNTIME` / `LICENSE` | ✅ 安装到 `share/cxx14/` |
| 包配置 | `cmake/cxx14-config.cmake.in` | ✅ `lib/cmake/cxx14/{cxx14-config,cxx14-config-version,cxx14Targets*}.cmake` |
| 静态库 | `src/libs.cpp` → `libcxx14_smart_ptr.a` | ✅ 安装（仅版本 TU；头文件全量 header-only） |

**门禁**：`tools/install_export_guard.py`（ctest 标签 `cxx14_infra`）对安装树做逐文件断言——
出现任何非头文件即 FAIL 并列出路径；`run_all.py` 自动纳入该项。打包器（vcpkg / Conan /
发行版）应只搬运 `cmake --install` 产物，不要直接复制 `include/` 目录。

## 3. 打包器指引

- **vcpkg / Conan**：`portfile.cmake` 用 `vcpkg_cmake_configure` + `vcpkg_cmake_install`，
  不要 `file(COPY include/ ...)`——否则会把 19 个 CMakeLists 与 2 个 README 带进包。
- **发行版 RPM/DEB**：`%install` 用 `cmake --install`（DESTDIR 语义），`%files`
  收 `%{_includedir}/cxx14/**/*.hpp`、`%{_libdir}/libcxx14_smart_ptr.a`、
  `%{_libdir}/cmake/cxx14/`、`%{_datadir}/cxx14/COPYING*`。
- **单头/amalgamation**：暂未提供 `single_include/` 产物（结构评审 P2-7，v9 规划）。
- **32 位 i386 / 无 486 RMW 目标**：8 字节 `__atomic_*` 会降级为 libatomic 调用，
  消费者需给使用 8 字节原子的 target 链接 `-latomic`（详见 README「32 位 / i386
  目标与 libatomic」；本库测试的 CMake 用真实编译+链接探测自动处理，不按编译器
  名/架构名硬编码）。

## 4. 相关文档与门禁

- 语言口径：**库只承诺 C++98；C++11/14/17/20 编译器可编译本库（C++98 代码），
  但不提供基于 C++11 的精确语义（B 类边界）**（详见 `docs/cxx14兼容说明.md` §1/§5）。
- 布局纪律（L1–L7）：`tools/check_layout.py`（`layout_guard`）——公开头树、伞头聚合、
  detail 只允许库头包含、消费者只允许伞头/模块聚合头。
- 版本与兼容承诺：`docs/VERSIONING.md`。
- 安装/消费示例：`README.md` §安装与查找；`example/taskforge` 是消费方集成示例
  （顶层 `-DCXX14_BUILD_EXAMPLES=ON` 接入，或作为独立工程单独构建）。
