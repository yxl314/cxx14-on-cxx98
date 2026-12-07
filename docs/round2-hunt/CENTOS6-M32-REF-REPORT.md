# CENTOS6-M32-REF-REPORT — centos6 32 位 C++14 参考编译器修复（task-23）

- 执行：infra（agent），2026-12-07 10:43–10:53 CST
- 目标机：`centos6`（`ssh centos6` → 192.168.253.130，CentOS 6.10 / 2.6.32-754.35.1.el6.x86_64 / 4C / 3.8G）
- 交付物：本报告 + 证据目录 `~/桌面/tmp/cxx14-local/reports/evidence/centos6-m32/`；同时补一份到 `honor-all/M32-CENTOS6-EVIDENCE/rebuild-20261207/`
- 结论：**成功**。`g++-9 -m32 -std=c++14` 可编译/链接/运行（32 位 ELF）；36 个 stdref 全部编译通过；矩阵 32 位组 ORACLE 参考侧环境已恢复。
- 纪律：未改代码仓库、未动 honor、未动其它机器；只改 centos6 自身工具链（/opt、/opt/rh 下），改动前已备份。

---

## 1. 结论速览

| 验收项 | 结果 |
|---|---|
| `g++-9 -m32 -std=c++14` 探针编译+链接+运行（`<memory>/<string>/<type_traits>/<vector>`） | ✅ rc=0，`ELF 32-bit LSB executable, Intel 80386`，运行输出 `probe ptr=4 p=3 s=ok v=7 r=2` |
| `-static-libstdc++`（矩阵 ORACLE 链路口径）同探针 | ✅ rc=0，32 位 ELF，运行 `probe 42 ok 4` |
| 36 个 `<name>_stdref.cpp` 用 `g++-9 -m32 -std=c++14 -O2 -Wall -Wextra -pedantic -I<oracle>` 编译 | ✅ **36/36 compile OK**（0 fail） |
| 36 个 stdref 目标文件 32 位静态链接（`-static-libstdc++` + 空 main 桩） | ✅ 35/36 link+run OK；1 个已知非环境问题：`variadic_oracle_stdref` 的 `vtest::variadic_target::ctor_calls` 由被测 TU 提供（与 R2 修复报告 §4.4 记录完全一致，真实矩阵链接时由 test TU 补齐） |
| 混合链路（driver 系统 g++4.4.7 -m32 -O2 C++98 + g++-9 -m32 -static-libstdc++ 链接） | ✅ link rc=0，32 位 ELF，运行 OK |
| devtoolset-9 `9/32/` 断链修复 | ✅ `libstdc++.a` 等已由 9.3.0 32 位真实产物替换；改动前完整备份 + sha256 manifest |
| 耗时 | 端到端 **10:44:03 → 10:51:24 ≈ 7.5 分钟**（下载 80s + configure 1s + make 270s + install 28s + patch/verify ~30s） |

---

## 2. 前置检查（修复前状态）

```bash
$ ls -d /opt/gcc9m32 /opt/gcc9build          -> 均不存在（需重建）
$ /usr/local/bin/g++-9 --version | head -1   -> g++ (GCC) 9.1.1 20190605 (Red Hat 9.1.1-2)
$ cat /usr/local/bin/g++-9                   -> #!/bin/bash 包装脚本：. /opt/rh/devtoolset-9/enable; exec g++ "$@"
$ /usr/bin/g++ --version | head -1           -> g++ (GCC) 4.4.7 20120313（host 编译器，C++98）
$ rpm -q glibc-devel.i686                    -> glibc-devel-2.12-1.212.el6_10.3.i686（32 位 glibc 头/crt 已装）
$ command -v {make,tar,xz,curl,wget,bzip2,gzip,patch,flex,bison,m4,perl,gcc,g++} -> 全部 OK
$ curl -sI https://mirrors.aliyun.com/gnu/gcc/gcc-9.3.0/gcc-9.3.0.tar.xz -> HTTP/1.1 200 OK（网络可用）
$ df -h /                                    -> 50G 余 39G；/home 73G 余 26G
$ D=/opt/rh/devtoolset-9/root/usr/lib/gcc/x86_64-redhat-linux/9/32
$ ls $D | grep -i stdc
  libstdc++.a -> ../../../i686-redhat-linux/9/libstdc++.a            (断链)
  libstdc++fs.a -> ...                                                (断链)
  libstdc++_nonshared.a -> ...                                        (断链)
  libstdc++.so = RHEL GROUP 脚本（INPUT(/usr/lib/libstdc++.so.6 -lstdc++_nonshared)）
$ /usr/local/bin/g++-9 -m32 -std=c++14 /tmp/t0.cpp -o /tmp/t0
  ld: 找不到 -lstdc++_nonshared  -> 复现 ENV-REPORT §3 R1
```

**关键校准**：`/usr/local/bin/g++-9` 是 devtoolset-9（9.1.1）的包装脚本；本次自建的是上游 GCC **9.3.0** 的 32 位 target libgcc/libstdc++，GCC 9.x 内 ABI/GLIBCXX 版本兼容（`GLIBCXX_3.4.28`），与 R2 已通过的组合一致。host 编译器**不需要 C++11**：GCC 9.3.0 顶层 configure 强制 `CXX -std=gnu++98`，本次直接用系统 g++ 4.4.7 作 host 构建成功（未设 CC/CXX）。

---

## 3. 执行步骤（全部在 centos6 本机，原生构建，不跨机拷贝）

复现脚本（4 个，已归档到 `evidence/centos6-m32/`）：

```
scp 01-fetch.sh 02-build.sh 03-install-patch.sh 04-verify.sh centos6:~/m32build/
ssh centos6 'bash ~/m32build/01-fetch.sh'        # 下载 + 解压 + in-tree 依赖
ssh centos6 'bash ~/m32build/02-build.sh'        # configure + make（后台，约 4.5-5min）
ssh centos6 'bash ~/m32build/03-install-patch.sh'# sudo install + 补 devtoolset 9/32（sudo 口令 123）
ssh centos6 'bash ~/m32build/04-verify.sh'       # 全套验证
```

### 3.1 源码与依赖下载（10:44:03–10:45:23，80s）

```
[ok] gcc-9.3.0.tar.xz 70533868 bytes      <- https://mirrors.aliyun.com/gnu/gcc/gcc-9.3.0/
[ok] gmp-6.1.2.tar.xz 1946336 bytes       <- https://mirrors.aliyun.com/gnu/gmp/
[ok] mpfr-4.0.2.tar.xz 1441996 bytes      <- https://mirrors.aliyun.com/gnu/mpfr/
[ok] mpc-1.1.0.tar.gz 701263 bytes        <- https://mirrors.aliyun.com/gnu/mpc/（注意只有 .tar.gz）
[in-tree] gmp -> gmp-6.1.2 / mpfr -> mpfr-4.0.2 / mpc -> mpc-1.1.0
```
解压到 `/opt/gcc9build/gcc-9.3.0/`，三个依赖解压为源码树内目录（`gcc-9.3.0/gmp` 等）并软链；isl 不需要（`--without-isl`）。

### 3.2 configure + make（10:45:59–10:50:29，270s）

```bash
cd /opt/gcc9build/gcc-9.3.0 && mkdir -p build && cd build
../configure --prefix=/opt/gcc9m32 --enable-languages=c,c++ --disable-bootstrap \
  --enable-multilib --without-isl \
  --disable-libsanitizer --disable-libssp --disable-libquadmath \
  --disable-libgomp --disable-libatomic --disable-libvtv \
  --disable-libstdcxx-pch --disable-werror
# CONFIGURE_RC=0（1s，host_cc=gcc 4.4.7 / host_cxx=g++ 4.4.7）
make -j4 all-target-libgcc all-target-libstdc++-v3
# MAKE_RC=0（270s = 4m30s，--disable-bootstrap）
```

日志：`/opt/gcc9build/logs/build.log`（3.86MB，已归档 `build.log.gz`）。

### 3.3 install + 补 devtoolset（10:50:29–10:50:57，28s）

```bash
sudo make install-target-libgcc install-target-libstdc++-v3   # INSTALL_RC=0
D=/opt/rh/devtoolset-9/root/usr/lib/gcc/x86_64-redhat-linux/9/32
# 1) 备份：cp -a $D/. /opt/gcc9build/devtoolset9-32-backup/  + sha256/readlink manifest
# 2) 先 rm -f 断链，再 cp 真实 32 位产物：
sudo rm -f $D/{libstdc++.a,libstdc++fs.a,libstdc++.so,libstdc++.so.6}
sudo cp -f /opt/gcc9m32/lib/{libstdc++.a,libstdc++fs.a,libsupc++.a} $D/
sudo cp -f /opt/gcc9m32/lib/gcc/x86_64-pc-linux-gnu/9.3.0/32/{libgcc.a,libgcc_eh.a,libgcov.a} $D/
sudo cp -f /opt/gcc9m32/lib/gcc/x86_64-pc-linux-gnu/9.3.0/32/crt*.o $D/
sudo cp -f /opt/gcc9m32/lib/libstdc++.so.6.0.28 $D/
sudo ln -sf libstdc++.so.6.0.28 $D/libstdc++.so.6
sudo ln -sf libstdc++.so.6 $D/libstdc++.so
```

**与上次（R2 修复）相比的改进**：上次 `cp` 未先删断链导致 `libstdc++.a` 仍是坏链（patch.log 中 `cp: 无法通过符号链接…`），静态链接其实走了别处；本次先 `rm -f` 再 `cp`，`9/32/libstdc++.a` 成为**真实 32 位 ar archive（25,906,966B，成员均为 ELF 32-bit i386）**，`-static-libstdc++` 链路更可靠。

### 3.4 产物清单（`/opt/gcc9m32`，150MB）

| 文件 | 大小(B) | 类型校验 |
|---|---|---|
| `lib/libstdc++.a` | 25,906,966 | current ar archive；成员 `ELF 32-bit LSB relocatable, Intel 80386` |
| `lib/libstdc++fs.a` | 6,822,354 | ar archive |
| `lib/libsupc++.a` | 925,772 | ar archive |
| `lib/libstdc++.so.6.0.28` | 13,999,707 | `ELF 32-bit LSB shared object, Intel 80386` |
| `lib/libgcc_s.so.1` | — | `ELF 32-bit` |
| `lib/gcc/x86_64-pc-linux-gnu/9.3.0/32/libgcc.a` | 7,329,386 | ar archive（成员 ELF 32-bit） |
| `.../32/libgcc_eh.a` | 286,114 | ar archive |
| `.../32/libgcov.a` | 480,002 | ar archive |
| `.../32/crtbegin*.o crtend*.o crtfastmath.o crtprec*.o` | — | 9 个 32 位 crt |

- **glibc 兼容性**：32 位 `libstdc++.so.6.0.28` 需要的最高符号版本 `GLIBC_2.6`，32 位 `libgcc_s.so.1` 最高 `GLIBC_2.2.4` → 在 EL6（glibc 2.12）上可运行（也证明本次为 **centos6 原生构建**，未跨机拷贝）。
- 备份（可回滚）：`/opt/gcc9build/devtoolset9-32-backup/`（cp -a 原始 9/32 全量）+ `/opt/gcc9build/devtoolset9-32-manifest-20261207-105057.txt`（每个原文件的 sha256 / SYMLINK 目标）。

### 3.5 修补后 `9/32/` 关键条目

```
-rw-r--r--  1948    12月7 10:50 crtbegin.o ... (9 个 crt*.o)
-rw-r--r--  7329386 12月7 10:50 libgcc.a          <- 本次 9.3.0 32 位构建
-rw-r--r--  286114  12月7 10:50 libgcc_eh.a
-rw-r--r--  25906966 12月7 10:50 libstdc++.a      <- 真实 32 位 archive（不再是断链！）
-rw-r--r--  6822354 12月7 10:50 libstdc++fs.a
-rwxr-xr-x  13999707 12月7 10:50 libstdc++.so.6.0.28
lrwxrwxrwx  libstdc++.so -> libstdc++.so.6
lrwxrwxrwx  libstdc++.so.6 -> libstdc++.so.6.0.28
lrwxrwxrwx  libstdc++_nonshared.a -> ../../../i686-redhat-linux/9/libstdc++_nonshared.a   # 仍是断链，见 §6
-rw-r--r--  925772 12月7 10:50 libsupc++.a
```

---

## 4. 验证证据（`/opt/gcc9build/logs/verify.log` 原文，2026-12-07T10:51:10～10:51:24）

```
g++-9: g++ (GCC) 9.1.1 20190605 (Red Hat 9.1.1-2)
system g++: g++ (GCC) 4.4.7 20120313 (Red Hat 4.4.7-23)

=== 2. 32 位 C++14 探针（memory/string/type_traits/vector）===
--- 2a 裸命令 g++-9 -m32 -std=c++14 ---
compile+link_rc=0
/tmp/t2bare: ELF 32-bit LSB executable, Intel 80386, ... dynamically linked
run: probe ptr=4 p=3 s=ok v=7 r=2          # 注：运行时需 LD_LIBRARY_PATH=/opt/gcc9m32/lib（见 §6）
run_rc=0
--- 2b -static-libstdc++（矩阵口径）---
compile+link_rc=0
/tmp/t2st: ELF 32-bit LSB executable, Intel 80386, ... dynamically linked
run: probe ptr=4 p=3 s=ok v=7 r=2
run_rc=0
--- 2c 动态带 -L/-rpath ---
compile+link_rc=0
run: probe ptr=4 p=3 s=ok v=7 r=2 ; run_rc=0

=== 3. system g++ 4.4.7 -m32 对照（C++98）=== system_g++_m32_c_rc=0

=== 4. 36 个 stdref 编译（g++-9 -m32 -std=c++14 -O2 -Wall -Wextra -pedantic）===
stdref_compile_ok=36 fail=0

=== 5. stdref 目标文件链接（-static-libstdc++，全部 36 个；配空 main 桩）===
main_stub_rc=0
stdref_link_ok=35 fail=1
LINK-FAIL variadic_oracle_stdref :: undefined reference to `vtest::variadic_target::ctor_calls`
   # 该符号定义在被测侧 __tests__/variadic/variadic_oracle_test.cpp，真实矩阵 link 时由 test TU 提供，
   # 非环境问题（与 M32-CENTOS6-EVIDENCE/VERIFY-REPORT.txt §5 记录一致）

=== 6. 混合链路（driver g++4.4.7 C++98 + stdref g++9 C++14 + g++9 -static-libstdc++ 链接）===
driver_compile_rc=0 / mixed_link_rc=0 / /tmp/mixed98: ELF 32-bit LSB executable / run: driver98 ok run_rc=0

=== 8. 动态依赖 === linux-gate + libstdc++.so.6 + libm + libgcc_s + libc + /lib/ld-linux.so.2（32 位）
==================== VERIFY DONE 2026-12-07T10:51:24+0800 ====================
```

补充直接复测（artifacts.txt）：

```
$ /usr/local/bin/g++-9 -m32 -std=c++14 /tmp/v.cpp -o /tmp/vbare
$ file /tmp/vbare -> ELF 32-bit LSB executable, Intel 80386, ... dynamically linked
$ /tmp/vbare      -> /usr/lib/libstdc++.so.6: version `CXXABI_1.3.9' not found   # 裸动态运行需 LD_LIBRARY_PATH
$ /usr/local/bin/g++-9 -m32 -std=c++14 -static-libstdc++ /tmp/v.cpp -o /tmp/vst
$ /tmp/vst        -> probe 42 ok 4                                              # 矩阵口径 ✅
```

---

## 5. 矩阵使用口径（给跑矩阵的 agent）

1. **centos6 的 32 位组（gcc32/clang32）现在可直接跑**：`run_group.py` 的 stdref 自动探测会选中 `/usr/local/bin/g++-9`（`--stdref-cxx=/usr/local/bin/g++-9` 也可显式指定，与 R2 修复报告的 driver 补丁一致）。
2. stdref 编译命令由 runner 生成：`g++-9 -std=c++14 -O2 -Wall -Wextra -pedantic -m32 -I <module>/oracle -c <name>_stdref.cpp -o <obj>`；跨编译器链接时 runner 自动加 `-static-libstdc++` —— **该口径已验证通过（36/36 可编译、35/36 可静态链接运行，1 个符号由 test TU 提供）**。
3. 不要给 32 位组设置 `LD_LIBRARY_PATH=/opt/gcc9m32/lib`（用 `-static-libstdc++` 后无运行时依赖）；只有手工做**动态** 32 位 C++14 程序时才需要 `LD_LIBRARY_PATH=/opt/gcc9m32/lib`（否则会撞系统 libstdc++ 4.4.7 的 `CXXABI_1.3.9 not found`）。
4. clang 3.4.2 -m32 组不依赖 g++-9 的 libstdc++ 动态库（32 位组 clang32 的 ORACLE 参考侧同样用 g++-9 + `-static-libstdc++` 链接，已验证）。
5. 若后续需要重跑/对比：先 `ssh centos6 'ls /opt/gcc9m32/lib/libstdc++.so.6.0.28 && /usr/local/bin/g++-9 -m32 -std=c++14 -static-libstdc++ /tmp/any.cpp'` 做 smoke。

---

## 6. 未解决项 / 注意（非阻塞）

| # | 项 | 说明 | 建议 |
|---|---|---|---|
| C1 | `9/32/libstdc++_nonshared.a` 仍是坏符号链接 | 上游 GCC 9.3.0 **不产出**该文件（RHEL 私有拆分）；`libstdc++.so` 已不再是 RHEL GROUP 脚本，**无任何引用方**，实测裸链接/静态链接均 rc=0 | 保留原样即可（与 R2 修复一致）；如追求干净可记录说明后删除断链，无功能影响 |
| C2 | 32 位 `libasan.a/libubsan.a/libatomic.a/libitm.a/libquadmath.a` 仍是断链 | 本次只构建 `all-target-libgcc all-target-libstdc++-v3`，未构建 sanitizer/atomic/itm/quadmath 的 32 位库 | 当前矩阵 32 位组不需要 32 位 sanitizer；若将来要在 centos6 跑 `-m32 -fsanitize=*`，需追加 `all-target-libsanitizer` 等目标（需独立评估，不建议本轮做） |
| C3 | 磁盘占用 | `/opt/gcc9build` = 2.7G（其中 build 目录 1.8G）、`/opt/gcc9m32` = 150M；`/` 余 36G | 保留 `build/` 便于复查；确认矩阵通过后可 `rm -rf /opt/gcc9build/gcc-9.3.0/build` 回收 1.8G |
| C4 | 裸动态运行需 `LD_LIBRARY_PATH=/opt/gcc9m32/lib` | EL6 系统 libstdc++ 4.4.7 无 `CXXABI_1.3.9`；矩阵口径 `-static-libstdc++` 不受影响 | 已在 §5 写明；不要在矩阵里加该环境变量 |
| C5 | 本次未跑完整 16 组矩阵 | 验收要求为「探针 + stdref 编译」（已全过）；centos6 上当前没有可用的完整测试仓库树（`/home/wpx/cxx14_on_cxx98` 无 `src/tests/unit`、无 `run_group.py`） | 若 lead 需要矩阵回归，需先把当前仓库树同步到 centos6（或用 `drive_matrix.sh` 从本机驱动），约 16 组 × 5–13min |

---

## 7. 复现与回滚

**复现**（全部脚本在 `evidence/centos6-m32/`）：
```
scp 0{1,2,3,4}-*.sh centos6:~/m32build/
ssh centos6 'bash ~/m32build/01-fetch.sh && bash ~/m32build/02-build.sh'
ssh centos6 'bash ~/m32build/03-install-patch.sh'
ssh centos6 'bash ~/m32build/04-verify.sh'
```

**回滚**（恢复修补前的 devtoolset 9/32）：
```
D=/opt/rh/devtoolset-9/root/usr/lib/gcc/x86_64-redhat-linux/9/32
echo 123 | sudo -S rm -rf "$D"
echo 123 | sudo -S cp -a /opt/gcc9build/devtoolset9-32-backup "$D"
# 之后 g++-9 -m32 会回到「找不到 -lstdc++_nonshared」状态（原状）
```

---

## 8. 证据清单（`reports/evidence/centos6-m32/`）

| 文件 | 内容 |
|---|---|
| `01-fetch.sh`,`02-build.sh`,`03-install-patch.sh`,`04-verify.sh` | 本次使用的完整脚本（可直接重跑） |
| `fetch.log` | 下载/解压日志（含 4 个 tarball 大小、in-tree 软链） |
| `build.log.gz` | configure+make 全量日志（3.86MB → 178KB；含 `CONFIGURE_RC=0/MAKE_RC=0/BUILD-OK`） |
| `install.log.gz` | install + patch 日志（含 patch 前后 `9/32` 列表、backup 建立） |
| `verify.log` | 全套验证原始输出（§4 引用） |
| `artifacts.txt` | 修复后 `9/32` 列表、产物 size/ELF/GLIBC 校验、备份 manifest、磁盘占用 |
| `devtoolset9-32-manifest-20261207-105057.txt` | 修补前每个原文件的 sha256 / SYMLINK 目标（回滚依据） |
| `oracle-dirs.tgz` | 从本地仓库 `on_cxx98` 打包的 18 个 oracle 目录（36 个 `*_stdref.cpp` + 头文件），供 centos6 编译验证 |

---

*附：本次改动仅限 centos6：`/opt/gcc9m32`（新建）、`/opt/gcc9build`（新建，源码/日志/备份）、`/opt/rh/devtoolset-9/.../9/32`（备份后替换 32 位库）。未触碰 honor 与其它机器。*
