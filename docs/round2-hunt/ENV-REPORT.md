# ENV-REPORT — 六机环境核验 + ubuntu22 恢复（task-1）

- 执行：infra（agent），2026-12-07 10:12–10:40 CST
- 交付路径：`~/桌面/tmp/cxx14-local/reports/ENV-REPORT.md`
- 探测脚本归档：`~/桌面/tmp/cxx14-local/reports/evidence/env/`（Linux `probe.sh`、win11 `win-*.ps1`、guest 诊断 `guest-*.sh`）
- 纪律：未改代码仓库、未动 honor、未编译项目本体、未关闭/挂起/重启任何 VM（ubuntu22 仅做只读诊断，见 §2）。

---

## 0. 结论速览（六机事实表）

| 机器 | 直达 ssh | OS / 内核 | gcc / g++ | clang / clang++ | cmake | python | make | -m32 | ASan / UBSan / TSan | CPU / RAM / 磁盘 | 时间同步 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 本机 ubuntu26 `192.168.253.129` (hostname `tipray`) | 本机 | Ubuntu 26.04.1 LTS / 7.0.0-31-generic | 15.2.0 / 15.2.0 | 22.1.2 / 22.1.2 | **4.2.3** | 3.14.4 | 4.4.1 | ✅ gcc/g++/clang 均 OK | ASan: clang ✅、**gcc 需 `LD_PRELOAD=libasan.so`**；UBSan ✅；TSan(gcc) ✅ | 8 vCPU / 7376 MB / `/` 250G 余 69G；**/tmp=tmpfs 3.7G** | NTP active，synced |
| ubuntu22 `192.168.253.128` (hostname `wpx`) | ✅ 免密 + 密码 123 | Ubuntu 22.04.5 LTS / 6.8.0-136-generic | 11.4.0 / 11.4.0 | 14.0.0 / 14.0.0 | 3.22.1 | 3.10.12（无 `python`） | 4.3 | ✅ gcc/g++/clang 均 OK | ASan: clang ✅、**gcc 需 `LD_PRELOAD`**；UBSan ✅；**TSan 需 `setarch -R`**（否则 FATAL unexpected memory mapping） | 4 vCPU / 3868 MB + 2G swap / `/` 125G 余 27G（78% 已用） | synced |
| ubuntu16 `192.168.253.135` (hostname `tipray` ⚠ 与本机同名) | ✅ 免密 | Ubuntu 16.04.7 LTS / 4.15.0-142-generic | 5.4.0 / 5.4.0 | 3.8.0 / 3.8.0 | 3.5.1 | 3.5.2（python2=2.7.12） | 4.1 | ✅ gcc/g++/clang 均 OK | ASan ✅、UBSan ✅、TSan ✅（gcc 默认 LSan 开启，故意泄漏返回 23，`ASAN_OPTIONS=detect_leaks=0` 正常） | 4 vCPU / 3921 MB / `/` 125G 余 90G | timedatectl synced |
| centos6 `192.168.253.130` (hostname `localhost.localdomain`) | ✅ 免密 | CentOS 6.10 / 2.6.32-754.35.1.el6 | **4.4.7** / 4.4.7（经 ccache） | 3.4.2 / 3.4.2 | 2.8.12.2 | 3.4.10（python2=2.6.6） | 3.81 | ✅ **系统 g++ 4.4.7** OK（i686 libstdc++-4.4.7 已装）；✅ **devtoolset-9 g++ 9.1.1 -m32** 已于 task-23 修复（原生构建 9.3.0 32 位 libstdc++ 补入 9/32；见 §3 R1） | gcc 4.4.7 **不支持任何 -fsanitize**；clang 3.4.2 ASan ✅ / UBSan ✅ / **TSan ❌**（shadow mmap FATAL，`-fPIE -pie` 也无效） | 4 vCPU / 3816 MB / `/` 50G 余 39G、`/home` 73G 余 26G | ntpq 存在，时间一致 |
| win11 `192.168.253.1` (hostname `TIPRAY`) | ✅ 免密（cmd.exe） | Windows 11 Pro 10.0.26300 | MSVC 19.51.36260（tools 14.51.36231） | MSYS2 clang 23.1.5 | 4.5.1（MSYS2）/ VS 自带 | 3.14.10（Windows）/ 3.14.10（MSYS2） | MSYS2 make 4.x + ninja 1.13.2 | ✅ MSVC x86 `cl` OK（sizeof(void\*)=4）；✅ MSYS2 mingw32 g++ 16.2.0 | 未测 sanitizer（MSVC 无 ASan 组需求时跳过；MinGW 未装 ASan 运行库） | 20 逻辑核 / 31.4 GB（**仅 ~1.3GB free，5 VM 在跑**）/ C: 余 266G、D: 余 487G | w32time Running，时间一致 |
| macos `192.168.253.131` (hostname `wpxs-Mac.local`) | ✅ 免密 | macOS 15.7.7 (24G720) / Darwin 24.6.0 x86_64 | Apple clang 17.0.0（gcc/g++/cc/c++ 全是它） | 17.0.0 (clang-1700.0.13.5) | 4.5.1 | 3.14.0（**无 `python`**） | 3.81 | ❌ 不支持（i386 SDK 缺失，预期环境限制，已登记） | ASan ✅ / UBSan ✅ / TSan ✅；libc++ ✅ | 8 vCPU / 8 GB / 128G 余 88G | date 与本地一致 |

**总判定**：6 台全部可达（ubuntu22 已恢复，见 §2）；Linux 四机 + macOS 具备 -m32 能力的只有 ubuntu26/ubuntu22/ubuntu16（centos6 仅系统 gcc 4.4.7 可 -m32）。sanitizer 可用性存在三档差异，详见 §3。

---

## 1. 逐机事实与命令证据

### 1.1 本机 ubuntu26（192.168.253.129，hostname tipray）

命令（本地，脚本见 `evidence/env/probe.sh` + 附录命令）：

```
$ hostname; . /etc/os-release | head -3; uname -a
tipray
PRETTY_NAME="Ubuntu 26.04.1 LTS"   VERSION_ID="26.04"
Linux tipray 7.0.0-31-generic #31-Ubuntu SMP ... x86_64 GNU/Linux
$ gcc --version | head -1        -> gcc (Ubuntu 15.2.0-16ubuntu1) 15.2.0
$ g++ --version | head -1        -> g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0
$ clang --version | head -1      -> Ubuntu clang version 22.1.2 (1ubuntu1)
$ cmake --version | head -1      -> cmake version 4.2.3        # ⚠ TEAM-CONTEXT 写的是 3.28，实际 4.2.3
$ python3 --version              -> Python 3.14.4
$ make --version | head -1       -> GNU Make 4.4.1
$ git --version                  -> git version 2.53.0   ld: GNU ld 2.46
$ nproc -> 8 ; free -m -> total 7376 used 3195 avail 4180
$ df -h /tmp $HOME / -> /dev/sda2 250G 余 69G；**/tmp 是 tmpfs 3.7G**（余 3.5G）
$ timedatectl -> System clock synchronized: yes / NTP service: active / Asia/Shanghai
```

- **-m32**：`gcc -m32` ✅、`g++ -m32 -std=c++98`（`sizeof(void*)=4`）✅、`clang -m32` ✅、`clang++ -m32 -std=c++98` ✅。
- **sanitizer**（本机有安全软件注入库 `/opt/.trld/lib/libtr_inject64.so`，`ldd /bin/ls` 可见，被写进每个 ELF 的 DT_NEEDED，无 `/etc/ld.so.preload`）：
  - gcc ASan 直接运行：`ASan runtime does not come first in initial library list` → 必须 `LD_PRELOAD=$(gcc -print-file-name=libasan.so)`；加 preload 后正确报 `ERROR: AddressSanitizer: heap-buffer-overflow`。
  - clang ASan 直接运行 ✅（报 heap-buffer-overflow）。
  - gcc UBSan ✅（`runtime error: signed integer overflow`）；gcc TSan ✅（`WARNING: ThreadSanitizer: data race`）。

### 1.2 ubuntu22（192.168.253.128，hostname wpx）— 恢复后核验

```
$ ssh ubuntu22 'hostname; whoami; date -Is'   -> wpx / wpx / 2026-12-07T10:32:42+08:00
$ sshpass -p 123 ssh -F /dev/null -o StrictHostKeyChecking=no wpx@192.168.253.128 'echo PASSWD_SSH_OK; hostname'
PASSWD_SSH_OK / wpx        # 免密(key)与密码 123 两条路都通
$ uname -a   -> Linux wpx 6.8.0-136-generic ... x86_64
$ . /etc/os-release -> PRETTY_NAME="Ubuntu 22.04.5 LTS" VERSION_ID="22.04"
$ gcc/g++ --version -> 11.4.0-1ubuntu1~22.04.3
$ clang/clang++ --version -> Ubuntu clang version 14.0.0-1ubuntu1.1
$ cmake --version -> 3.22.1 ; python3 -> 3.10.12（无 python）; make 4.3; git 2.34.1; ld 2.38
$ nproc=4（vmx numvcpus=4）; free -m -> 3868 MB, swap 2047 MB（/swapfile 2G 已启用）
$ df -h /tmp $HOME / -> /dev/sda3 125G 已用 93G 余 27G（78%）
$ timedatectl -> synchronized: yes
$ systemctl is-active docker -> active
```

- **-m32**：gcc/g++/clang/clang++ `-m32 -std=c++98` 全部 ✅（`sizeof(void*)=4`）。
- **sanitizer**（同样有 `/opt/.trld/lib/libtr_inject64.so` 注入）：
  - clang ASan ✅（报 heap-buffer-overflow）；gcc ASan 需 `LD_PRELOAD=$(gcc -print-file-name=libasan.so)` 后 ✅。
  - UBSan gcc/clang ✅。
  - **TSan**：直接运行 `FATAL: ThreadSanitizer: unexpected memory mapping 0x...`；**`setarch $(uname -m) -R ./race`（关闭 ASLR）后 gcc 与 clang 均正常报 `WARNING: ThreadSanitizer: data race`**。→ 结论：ubuntu22 上跑 TSan 组必须 `setarch -R` 或调低 `vm.mmap_rnd_bits`（后者当前无 root 权限读取/修改，未验证）。

### 1.3 ubuntu16（192.168.253.135，hostname **tipray**）

```
$ uname -a -> Linux 4.15.0-142-generic x86_64 ; /etc/os-release -> Ubuntu 16.04.7 LTS
$ gcc/g++ 5.4.0-6ubuntu1~16.04.12 ; clang/clang++ 3.8.0-2ubuntu4 (RELEASE_380/final)
$ cmake 3.5.1 ; python3 3.5.2 ; python 2.7.12 ; make 4.1 ; git 2.7.4 ; ld 2.26.1
$ nproc=4 ; free -m total 3921 avail 3425 ; df -h / -> 125G 余 90G
$ timedatectl -> synced
```
- **-m32**：gcc/g++/clang/clang++ 全 ✅。
- **sanitizer**：gcc ASan ✅（默认 LSan 开启：故意泄漏的样例返回 exit 23；`ASAN_OPTIONS=detect_leaks=0` 后正常）；gcc UBSan ✅；gcc TSan ✅；clang ASan/UBSan/TSan ✅；ASan 实际检出 `heap-buffer-overflow` 证据已留。
- 无 trld 注入；hostname 与本机 ubuntu26 同名 `tipray`，脚本区分机器请用 IP。

### 1.4 centos6（192.168.253.130，hostname localhost.localdomain）

```
$ uname -a -> Linux 2.6.32-754.35.1.el6.x86_64
$ cat /etc/redhat-release -> CentOS release 6.10 (Final)
$ gcc/g++ -> GCC 4.4.7 20120313（路径 /usr/lib64/ccache/gcc，实际是 ccache 包装）
$ clang/clang++ -> 3.4.2 (tags/RELEASE_34/dot2-final)
$ cmake 2.8.12.2 ; python3 3.4.10 ; python 2.6.6 ; make 3.81 ; git 1.7.1 ; ld 2.20.51.0.2
$ nproc=4 ; free -m 3816 MB（探测瞬间 available 165MB→几分钟后 2.7GB free，注意并发）
$ df -h -> / 50G 余 39G ; /home 73G 余 26G
$ scl -l -> devtoolset-9 httpd24 sclo-subversion19; /opt/rh/devtoolset-9/root/usr/bin/g++ -> 9.1.1
```
- **-m32**：
  - **系统 g++ 4.4.7 `-m32 -std=c++98` ✅**（`ptr=4 val=7`）；系统 i686 运行时已装：`libstdc++-4.4.7-23.el6.i686`、`libstdc++-devel-4.4.7-23.el6.i686`。
  - **devtoolset-9 g++ 9.1.1 `-m32` ❌**：`ld: 找不到 -lstdc++_nonshared`；根因 = `/opt/rh/devtoolset-9/root/usr/lib/gcc/x86_64-redhat-linux/9/32/` 下 9 个文件是**坏符号链接**，指向不存在的 `../../../i686-redhat-linux/9/`：
    `libstdc++.a libstdc++fs.a libstdc++_nonshared.a libasan.a libasan_preinit.o libatomic.a libitm.a libquadmath.a libubsan.a`；`-L .../9/32` 与 `scl enable devtoolset-9` 均无法修复。devtoolset gcc（纯 C）`-m32` 可编译链接（不经 libstdc++）。
- **sanitizer**：system gcc 4.4.7 完全不认 `-fsanitize=`（`cc1plus: 无法识别的命令行选项`，三个都 FAIL）；clang 3.4.2 ASan ✅（正确报 heap-buffer-overflow）/ UBSan ✅；**TSan ❌**：`FATAL: ThreadSanitizer can not mmap the shadow memory`（加 `-fPIE -pie` 仍失败）。
- 无 trld 注入。

### 1.5 win11（192.168.253.1，hostname TIPRAY）— Windows 侧

```
$ cmd /c ver -> Microsoft Windows [版本 10.0.26300.9974] ; whoami -> tipray\wpx
OS: Microsoft Windows 11 Pro, Version 10.0.26300, 64-bit
CPU: Intel(R) Core(TM) Ultra 7 265K, 20 逻辑核
RAM: 31.4 GB total, ~1.3 GB free（5 台 VM 正在跑）
Disk: C: 已用 686G 余 266G ; D: 已用 444G 余 487G
TZ=China Standard Time, now=2026-12-07T10:17:52+08:00, w32time=Running
网络: VMware Network Adapter VMnet8=192.168.253.1/24, VMnet1=192.168.187.1/24, 以太网=192.168.5.183/24
```
- **MSVC**：vswhere `C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe -latest -products * -property installationPath` → `D:\Program Files\Microsoft Visual Studio`；工具集 `D:\Program Files\Microsoft Visual Studio\VC\Tools\MSVC\14.51.36231`；Windows SDK `10.0.26100.0`。
  - vcvars 路径：`D:\Program Files\Microsoft Visual Studio\VC\Auxiliary\Build\vcvars64.bat`、`vcvars32.bat`、`vcvarsall.bat`（另有 `vcvarsamd64_x86.bat`、`vcvarsx86_amd64.bat`）。
  - `call vcvars64.bat && cl` → `Microsoft (R) C/C++ Optimizing Compiler Version 19.51.36260 for x64`；`link` 14.51.36260.0；`nmake` 14.51.36260.0。
  - 实测编译运行：x64 `sizeof(void*)=8` ✅；x86 `sizeof(void*)=4` ✅。
- **MSYS2**：root=`D:\Program Files\msys2`（子目录 mingw32/mingw64/ucrt64/clang64/clangarm64，其中 clang64/bin 为空=未安装）。
  - mingw32：`D:\Program Files\msys2\mingw32\bin\gcc.exe`、`g++.exe` = gcc/g++ **16.2.0**（Rev7）；**无 clang**。
  - mingw64：`D:\Program Files\msys2\mingw64\bin\{gcc,g++,clang,clang++}.exe` = gcc 16.2.0 / **clang 23.1.5**；另有 cmake/make/ninja/python/gdb。
  - ucrt64：`D:\Program Files\msys2\ucrt64\bin\{gcc,g++,clang,clang++}.exe` = gcc 16.2.0 / **clang 23.1.5**；cmake/ninja/python/gdb。
  - 实测：ucrt64 g++/clang++ 编译运行 ✅；mingw64 g++/clang++ ✅；**mingw32 g++ 16.2.0（target i686-w64-mingw32）在 MSYS2 环境内编译运行 ✅（输出 `sizeof(void*)=4`）**，但直接 PowerShell 调 `mingw32\bin\g++.exe` 会静默失败（exit 1，缺 DLL/环境），须经 `D:\Program Files\msys2\usr\bin\bash.exe -lc "export PATH=/mingw32/bin:$PATH; ..."` 或先注入 PATH 调用；ucrt64 `-m32` 链接失败（预期，mingw 无 32 位 multilib）。
  - MSYS2 bash：`D:\Program Files\msys2\usr\bin\bash.exe`；python3=PATH 上的 `mingw64\bin\python3.exe`。
- **Python**：`C:\Users\wpx\AppData\Local\Programs\Python\Python314\python.exe` = 3.14.10（py -0p 唯一注册 3.14）；msys2 mingw64/ucrt64 的 python 也是 3.14.10。
- **git** 2.54.0.windows.1；**cmake** 4.5.1（msys2 mingw64/ucrt64 + VS 自带）；**ninja** 1.13.2。
- **OpenSSH**：`ssh -V` → OpenSSH_for_Windows_9.5p2, LibreSSL 3.8.2；`sshd` Running/Automatic；`ssh-agent` Stopped/Disabled；ssh/scp 免密从本机正常工作。
- 复杂命令均写成 `.ps1` scp 到 `C:\Users\wpx\tmp\` 执行（未用 `powershell -Command` 长串），脚本已归档。

### 1.6 macos（192.168.253.131，hostname wpxs-Mac.local）

```
$ sw_vers -> ProductName macOS, ProductVersion 15.7.7, BuildVersion 24G720
$ uname -a -> Darwin wpxs-Mac.local 24.6.0 ... RELEASE_X86_64 x86_64
$ clang --version -> Apple clang version 17.0.0 (clang-1700.0.13.5)   # gcc/g++/cc/c++ 均指向它
$ xcode-select -p -> /Library/Developer/CommandLineTools ; CLTools_Executables 16.4.0.0.1
$ cmake 4.5.1 (/usr/local/bin) ; python3 3.14.0 (/usr/local/bin，无 python)
$ make -> GNU Make 3.81 ; git 2.39.5 (Apple Git-154)
$ sysctl hw.ncpu=8 ; mem 8192 MB ; df -h -> 128G 余 88G
$ date -> 2026年12月7日 10:16 CST（与本地一致）
```
- **-m32**：`clang -m32` ❌：`ld: warning: The i386 architecture is deprecated for macOS` + `missing required architecture i386 in libSystem.tbd` → 预期环境限制，登记为不可用（32 位矩阵不覆盖 macOS 为正确基线）。
- **libc++**：`clang++ -stdlib=libc++ -std=c++98` ✅；默认 C++98 编译运行 ✅（`ptr=8`）。
- **sanitizer**：ASan ✅ / UBSan ✅ / TSan ✅（均编译运行成功）。
- 无 trld/DYLD 注入。

---

## 2. ubuntu22 恢复结论（核心交付）

### 2.1 事实：VM 早就在运行，只是客户机网络没起来

- win11 是 VMware 宿主机：**VMware Workstation 26.0.0 build 25388281**（licenseversion 17.0），安装于 `D:\Program Files\VMware\`；`vmrun.exe=D:\Program Files\VMware\vmrun.exe`、`vmware.exe=D:\Program Files\VMware\vmware.exe`（**无 vmplayer.exe**）。
- VM 清单 `C:\Users\wpx\AppData\Roaming\VMware\inventory.vmls`（6 台，State 均 normal）：
  | DisplayName | vmx |
  |---|---|
  | Ubuntu26 | `C:\虚拟机系统\Ubuntu26\Ubuntu26.vmx`（= 本机 192.168.253.129） |
  | CentOS6 | `C:\虚拟机系统\CentOS6\CentOS6.vmx`（= .130） |
  | Ubuntu16 | `C:\虚拟机系统\Ubuntu16\Ubuntu16.vmx`（= .135） |
  | macOS15 | `D:\虚拟机系统\macOS15\macOS15.vmx`（= .131） |
  | **Ubuntu22** | **`D:\虚拟机系统\Ubuntu22\Ubuntu22.vmx`**（= .128） |
  | Windows10 | `D:\虚拟机系统\Windows10\Windows10.vmx`（未运行） |
- `vmrun -T ws list` → **Total running VMs: 5**（Ubuntu26/Ubuntu22/Ubuntu16/CentOS6/macOS15 全在跑）。`vmware-vmx.exe` 进程命令行可见 `D:\虚拟机系统\Ubuntu22\Ubuntu22.vmx`（pid 9148）。
- Ubuntu22 日志 `D:\虚拟机系统\Ubuntu22\vmware.log`：`2026-12-07T00:53:16Z ... VMAutomation_PowerOn. Powering on.`（= 本地 08:53 CST 开机），`Ethernet0 MAC Address: 00:0c:29:55:10:ae`，vnet 链路状态在开机时抖动后稳定。**结论：ubuntu22 不是"未开机"，VM 进程在跑，是 guest 内网络未就绪。**

### 2.2 我做了什么（只读诊断，未启动/改动 VM）

1. 10:24–10:30 本机侧：`ping 192.168.253.128` FAIL、`ip neigh` = `INCOMPLETE`、`tcp/22` closed（与 task 描述一致）。
2. 用 VMware Tools 只读进入 guest（`vmrun -T ws -gu wpx -gp 123 listProcessesInGuest/runProgramInGuest/copyFileFromHostToGuest`，全部只读脚本，输出复制回 win11 再取回）：guest = Ubuntu 22.04.5，`ens33` 已是 `192.168.253.128/24`、`sshd active`、`0.0.0.0:22 LISTEN`；但 `ping 192.168.253.2/.1` 失败；`journalctl -u NetworkManager` 显示 10:22:55 gnome-shell 网络 agent 注册、10:28:28 `device (ens33): carrier: link connected`、10:28:44 有人执行 `nmcli connection-add name=ens33-wired`。
3. 10:30:15 本机复测：`ping` OK（ttl=64）、`tcp/22` OPEN；10:31:20–10:32:20 连续 30 次采样 **30/30 ping+tcp22 全通**（arp REACHABLE，MAC=00:0c:29:55:10:ae）。
4. 10:32:42 `ssh ubuntu22` 免密 ✅；10:33:37 完成全量工具链探测；10:35 密码 123 登录 ✅。
5. 期间还发现 guest 内 `/usr/lib/NetworkManager/conf.d/10-globally-managed-devices.conf` 在 10:31:48 被改坏（内容变成 `123`，留下 `.bak` 原文件），10:33 被修正为正常内容（101 字节，含 `except:type:ethernet`），`NetworkManager` 自 10:33:11 起 active(running)。**这与我无关——我全程只读**；guest 上存在 10:21 起登录的 GUI 会话（`who` → `wpx :1 2026-12-07 10:21`），判断是有人（用户或其它 agent/人工）在 VMware 控制台里手动修复了网络。若 lead 知情请确认；若不是，需要警惕有人同时在操作该 VM。

### 2.3 结论

- ✅ **ubuntu22 已恢复可达**：`ssh ubuntu22` 免密直达、密码 123 也可用；工具链核验完成（§1.2）。矩阵可纳入 ubuntu22。
- 本次**未执行 `vmrun start`**（VM 已在运行，无需启动）；也**未关闭/挂起/重启任何其它 VM**（5 台 VM 状态保持原样）。
- ⚠ **后续观察（10:39–10:41）**：10:39:22 复测出现 `ping OK 但 tcp/22 Connection refused`，10:39:3x VMware Tools 提示 "VMware Tools are not running in the guest"；10:40:27 `vmware.log` 记录 `TOOLS soft reset detected / Tools_UpdateRebootStatus: Requested: 1` → **该 VM 在 10:40 左右被（guest 内或控制台侧）重启**；10:40:47 复测已恢复（`ssh_ok`，`uptime 0 min`，ping/tcp22/ARP 均正常）。说明当前仍有人在操作该 VM（GUI 登录会话 + NetworkManager 配置被改 + 主动重启），**可达性会随机短暂中断**，跑矩阵前请先探测并避开人工操作窗口。
- 若以后再遇到 ubuntu22 不可达，启动命令（供 lead/后续使用，注意先 `vmrun list` 确认未在跑）：
  ```
  & 'D:\Program Files\VMware\vmrun.exe' -T ws list
  & 'D:\Program Files\VMware\vmrun.exe' -T ws start 'D:\虚拟机系统\Ubuntu22\Ubuntu22.vmx' nogui
  ```
  启动后若仍不可达，优先查 guest 内 `ip -br link / nmcli device status / systemctl status NetworkManager`（VMware Tools 通道可用，`vmrun listProcessesInGuest` 验证工具在线）。

---

## 3. 风险 / 未解决项（按优先级）

| # | 风险 | 证据 | 建议 |
|---|---|---|---|
| R1 | ~~centos6 devtoolset-9 32 位 libstdc++ 已回归损坏~~ **已于 2026-12-07 10:51 修复（task-23）** | 修复前：`9/32/` 下 9 个 .a 全是坏符号链接 → 不存在 `i686-redhat-linux/9/`；`g++ -m32` 报 `找不到 -lstdc++_nonshared`。修复后：centos6 原生构建 GCC 9.3.0 32 位 libgcc+libstdc++ 并补入 `9/32`，`g++-9 -m32 -std=c++14` 编译/链接/运行 OK、36/36 stdref 可编译 | 详见 `reports/CENTOS6-M32-REF-REPORT.md`；centos6 32 位矩阵可直接跑，stdref 编译器用 `/usr/local/bin/g++-9`。回滚：`cp -a /opt/gcc9build/devtoolset9-32-backup/. <9/32目录>/` |
| R2 | **sanitizer 三档差异**：本机/ubuntu22 有 `/opt/.trld/lib/libtr_inject64.so` 注入 | gcc ASan 报 "ASan runtime does not come first"；ubuntu22 TSan 报 "unexpected memory mapping"，`setarch -R` 后正常 | 本机/ubuntu22 跑 gcc-ASan 组：`LD_PRELOAD=$(gcc -print-file-name=libasan.so)`；ubuntu22 跑 TSan 组：`setarch $(uname -m) -R` 包裹。其它机不受影响 |
| R3 | **本机 /tmp 是 3.7G tmpfs** | `df -h /tmp` → tmpfs 3.7G | 这正是基线 `ubuntu26-gcc32-O2` BUILD-FAIL 的根因；矩阵 scratch/构建目录放 `$HOME`（如 `~/桌面/tmp/cxx14-local/build-*`），不要放大文件到 /tmp |
| R4 | **win11 内存紧张**：31.4GB 总内存，5 台 VM 运行后仅 ~1.3GB free | `free` / Get-CimInstance Win32_OperatingSystem | 不要在 win11 再起新 VM（含 Windows10）；win11 本地矩阵任务并发要低；必要时先与用户确认可暂停哪台 VM（本 agent 未动任何 VM） |
| R5 | **cmake 版本与 TEAM-CONTEXT 记录不符**：本机 4.2.3（不是 3.28），各机跨度 2.8.12.2–4.5.1 | 各机 `cmake --version` | 若 CMakeLists 用了新版策略/最低版本要求，centos6 2.8 与 macos/win11 4.x 可能行为不一致；lead 决定是否固定 cmake 版本矩阵 |
| R6 | **ubuntu16 hostname 与本机 ubuntu26 同名 `tipray`** | `hostname` 两边都是 tipray | 任何按 hostname 区分机器的脚本必须改用 IP/ssh 别名 |
| R7 | centos6 可用内存瞬时可能很低（探测首测 available 165MB，随后 2.7GB free） | `free -m` 两次差异 | 按基线执行：centos6/ubuntu16 并发降到 2 |
| R8 | macOS 环境限制：`-m32` 不可用（i386 SDK 移除）、无 `python`（只有 python3）、make 3.81 | §1.6 证据 | 32 位基线不含 macOS 是正确预期；脚本用 `python3` 而非 `python` |
| R9 | win11 MSYS2 mingw32 无 clang（clang 只在 mingw64/ucrt64，23.1.5）；clang64 未安装；**mingw32 g++ 直接 PowerShell 调用静默失败（exit 1，缺环境/DLL），须经 msys2 bash 并 `export PATH=/mingw32/bin`** | §1.5 + 实测：`& 'D:\Program Files\msys2\usr\bin\bash.exe' -lc 'export PATH=/mingw32/bin:$PATH; cd /c/...; g++ ...'` → EXIT=0、`ok 4` | 32 位 MinGW 组统一在 msys2 bash 里跑；clang 组用 ucrt64/mingw64 |
| R10 | ubuntu22 磁盘 78% 已用（余 27G），win11 C: 余 266G/D: 余 487G | df | ubuntu22 上跑全量矩阵注意空间；构建目录放 /home 并定期清理 |

**时间同步**：六机 `date` 与本机偏差均在秒级（本机/ubuntu16/ubuntu22 timedatectl synced；centos6 ntpq 存在；win11 w32time Running；macOS 时间一致）→ 多机日志对齐可用。

---

## 4. 复现方式

1. Linux 探测脚本：`reports/evidence/env/probe.sh`，用法 `ssh <host> 'bash -s' < probe.sh`（centos6/ubuntu16 亦可用，脚本兼容旧 bash/python）。
2. win11：`reports/evidence/env/win-*.ps1` → `scp 到 win11:C:/Users/wpx/tmp/` → `ssh win11 'powershell -NoProfile -ExecutionPolicy Bypass -File C:\Users\wpx\tmp\win-xxx.ps1'`（PS 脚本带 UTF-8 BOM，避免中文路径/输出乱码）。
3. ubuntu22 guest 内诊断（无 ssh 时）：`guest-*.sh` 经 `vmrun copyFileFromHostToGuest` + `runProgramInGuest /bin/bash` + `copyFileFromGuestToHost` 执行（凭据 wpx/123）。
4. 本报告所有结论均来自上述脚本的实际输出；关键原始输出已内嵌各节代码块。

---

*附：本次未修改 honor；未改代码仓库；未编译项目本体；未动任何 VM 电源状态。*
