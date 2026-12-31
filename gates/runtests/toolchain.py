"""工具链：编译器别名、位数旗标、优化旗标、生成器、构建命令与 shell 链。

旗标规则
  1. 优化档只经 `-DCMAKE_BUILD_TYPE=Release` 与
     `-DCMAKE_CXX_FLAGS_RELEASE="<opt> -DNDEBUG"` 下发，不拼接
     `-DCMAKE_CXX_FLAGS=-O<N>`（后者会被 Release 配置旗标覆盖）。覆盖
     FLAGS_RELEASE 会清掉 CMake 注入的运行时旗标，因此 MSVC 族自带 `/MD`；
     Windows 上使用 MSVC-ABI 的 clang/clang++ 自带
     `-D_DLL -D_MT -Xclang --dependent-lib=msvcrt`（msvc_crt_flags）。
     GNU 原生面（Linux/macOS clang、g++/MinGW）不追加额外旗标。
  2. 非 MSVC 的 32 位使用双旗标：`-m32` 同时写入 CFLAGS、CXXFLAGS 与
     EXE_LINKER_FLAGS。
  3. MSVC 位数由 vcvars 环境决定（cl=x64、cl32=x86），需配 --pre-hook。
  4. sanitizer 编译段追加到 FLAGS_RELEASE，linker 同步注入同一条
     `-fsanitize` 串；MSVC 族不支持 --san。
  5. `cmake --build -jN` 需要 CMake >= 3.8；旧版用 `-- -jN` 透传给构建工具。
  6. clang 族自动指定同目录同族的 C 编译器（c_compiler_for），避免 CMake
     在 Windows 上探测到 MSVC cl 造成 C/C++ 混用；用户通过 `--` 透传的
     `-DCMAKE_C_COMPILER=...` 排在后面并覆盖内置值。
"""


import os
import re

from . import rtproc

from shlex import quote as shell_quote

GNU = "gnu"
MSVC = "msvc"

# 编译器别名 → (驱动可执行名, 家族, 强制位数或 None)
# 别名之外接受绝对/相对路径（wrapper 场景，如 ccache-g++ 或构建机包装脚本）。
CC_ALIASES = {
    "g++": ("g++", GNU, None),
    "gcc": ("gcc", GNU, None),
    "clang++": ("clang++", GNU, None),
    "clang": ("clang", GNU, None),
    "cl": ("cl", MSVC, 64),
    "cl32": ("cl", MSVC, 32),
}

# --san 通道词表：用户子集 → 编译器 -fsanitize 取值。拼接顺序固定按
# SAN_ORDER，保证同一子集的旗标串逐字节一致。
SAN_ORDER = ("asan", "ubsan")
SAN_FLAGS = {"asan": "address", "ubsan": "undefined"}

# `cmake --build -jN` 的原生支持起点
NATIVE_BUILD_J_SINCE = (3, 8)

WIN = "win"
UNIX = "unix"


class Toolchain:
    """一个 combo 解析后的可执行工具链事实（驱动路径、家族、位数）。"""

    __slots__ = ("alias", "exe", "family", "bits", "notes")

    def __init__(self, alias, exe, family, bits, notes=None):
        self.alias = alias
        self.exe = exe
        self.family = family
        self.bits = bits
        self.notes = list(notes or [])

    @property
    def is_msvc(self):
        return self.family == MSVC

    def __repr__(self):
        return "Toolchain(%s -> %s, %s, %d)" % (
            self.alias, self.exe, self.family, self.bits)


def platform_name():
    """当前主机平台归类（win/unix），供生成器与 pre-hook 选择。"""
    if os.name == "nt":
        return WIN
    return UNIX


def _family_by_name(name):
    low = os.path.basename(name).lower()
    if low in ("cl.exe", "cl", "clang-cl", "clang-cl.exe"):
        return MSVC
    return GNU


def resolve_cxx(spec, bits):
    """把 `--cxx` 取值解析成 Toolchain；返回 (Toolchain 或 None, 错误)。

    别名走 CC_ALIASES；其余原样当驱动路径（wrapper 场景），家族按文件名
    猜测（cl*.exe → msvc，其余按 gnu 旗标族处理）。别名带强制位数时
    必须与 combo 位数一致（cl32↔32、cl↔64）。
    """
    spec = (spec or "").strip()
    if not spec:
        return None, "--cxx 为空"
    key = spec.lower()
    if key in CC_ALIASES:
        exe, family, forced = CC_ALIASES[key]
        if forced is not None and forced != int(bits):
            return None, ("编译器别名 %s 固定为 %d 位，与 combo 位数 %d 冲突"
                          % (spec, forced, int(bits)))
        return Toolchain(spec, exe, family, int(bits)), None
    if "/" in spec or "\\" in spec or os.path.isabs(spec):
        if not os.path.exists(spec):
            return None, "编译器路径不存在：%s" % spec
        return Toolchain(spec, spec, _family_by_name(spec), int(bits)), None
    return None, ("未知编译器别名 %r（可用：%s；也可直接给可执行文件路径）"
                  % (spec, "/".join(sorted(CC_ALIASES))))


# clang 族的同族 C 驱动名（键 = --cxx basename 去掉 .exe 后小写）。
# clang-cl 的 C++/C 共用同一驱动（CMake 按文件后缀分派），故指向自身。
CLANG_C_DRIVER = {"clang": "clang", "clang++": "clang",
                  "clang-cl": "clang-cl"}


def c_compiler_for(tc):
    """clang 族要指定的同族 C 驱动（`-DCMAKE_C_COMPILER=` 的取值）；其余 None。

    只给 CXX_COMPILER 时 CMake 会自行探测 C 编译器，Windows 上的
    standalone LLVM 可能探测到 MSVC 的 cl，造成 C/C++ 工具链混用。
    同目录派生保证使用用户指定驱动旁边的 C 驱动；目标名沿用驱动的 `.exe`
    后缀（大小写不敏感），无后缀时保持裸名。clang-cl 的 C/C++ 共用同一驱动。
    gcc/g++ 与 MSVC cl 不注入：前者同族概率高，后者的 C 驱动由 vcvars 环境决定。
    """
    target = CLANG_C_DRIVER.get(driver_name(tc.exe))
    if target is None:
        return None
    directory = os.path.dirname(str(tc.exe or ""))
    if not directory:
        return target                    # 裸别名：C 驱动同样交给 PATH 找
    # 仅随 .exe（保留大小写）；其他包装器后缀（如 .cmd/.bat）不跟随。
    ext = os.path.splitext(os.path.basename(str(tc.exe)))[1]
    if ext.lower() == ".exe":
        target = target + ext
    return os.path.join(directory, target)


def opt_flag(family, opt):
    """优化档 → 旗标（单一来源里的 <opt> 段）。

    MSVC 无 /O0 与 /O3：0→/Od、1→/O1、2/3→/O2（/O2 即 MSVC 最高优化档，
    3 视作 2 并记说明，避免拼出不存在的 /O3）。
    """
    opt = int(opt)
    if family == MSVC:
        if opt <= 0:
            return "/Od"
        if opt == 1:
            return "/O1"
        return "/O2"
    return "-O%d" % opt


def flags_release(family, opt):
    """CMAKE_CXX_FLAGS_RELEASE 全值（**优化档唯一入口**，含 NDEBUG）。"""
    if family == MSVC:
        # 覆盖式赋值会清掉 CMake 注入的 CRT 旗标，必须自带 /MD
        return "/MD %s /DNDEBUG" % opt_flag(MSVC, opt)
    return "%s -DNDEBUG" % opt_flag(GNU, opt)


# Windows clang×MSVC-ABI 所需的 CRT 旗标（msvcrt + /MD 语义）。
MSVC_CRT_FLAGS = "-D_DLL -D_MT -Xclang --dependent-lib=msvcrt"

# 在 Windows 上按 MSVC-ABI 工作的 clang 驱动（basename，去 .exe、小写）。
# clang-cl 不在此列：它归 MSVC 家族分支，那个分支已经自带 /MD。
MSVC_ABI_CLANG = ("clang", "clang++")


def driver_name(exe):
    """驱动文件名归一：basename + 去 .exe + 小写（Windows 大小写不敏感）。"""
    name = os.path.basename(str(exe or "").replace("\\", "/")).lower()
    if name.endswith(".exe"):
        name = name[:-4]
    return name


def msvc_crt_flags(family, exe, plat=None):
    """clang×Windows（MSVC-ABI）需要补回 CRT 旗标；其余组合返回 ""。

    判定只依据两个事实：平台为 win，且驱动为 clang/clang++ 且家族属于 GNU
    旗标族（clang-cl 归 MSVC 分支并自带 /MD，Windows 上的 g++/MinGW 不在
    该集合，Linux/macOS clang 由平台挡掉）。
    """
    if family != GNU or (plat or platform_name()) != WIN:
        return ""
    if driver_name(exe) not in MSVC_ABI_CLANG:
        return ""
    return MSVC_CRT_FLAGS


def flags_release_crt(family, opt, exe=None, plat=None):
    """FLAGS_RELEASE 全值 + clang×win 的 CRT 旗标（优化档唯一入口）。"""
    base = flags_release(family, opt)
    crt = msvc_crt_flags(family, exe, plat)
    return "%s %s" % (base, crt) if crt else base


def parse_san(text):
    """解析 `--san` 取值 → (规范化子集 tuple, 错误或 None)；默认空=关闭。

    逗号子集（asan,ubsan），大小写不敏感、去重、恒按 SAN_ORDER 排序
    （旗标串与目录后缀不随书写顺序漂移）。
    """
    raw = str(text or "").strip()
    if not raw:
        return (), None
    picked = []
    for token in raw.split(","):
        key = token.strip().lower()
        if not key:
            continue
        if key not in SAN_FLAGS:
            return None, ("--san 取值 %r 不在允许集合 %s（逗号子集，"
                          "空=关闭）" % (token.strip(), "/".join(SAN_ORDER)))
        if key not in picked:
            picked.append(key)
    if not picked:
        return None, "--san 给了空值（关闭请直接省略 --san）"
    return tuple(k for k in SAN_ORDER if k in picked), None


def san_compile_flags(san):
    """FLAGS_RELEASE 追加段（子集空 → 空串；frame pointer 与 -g 保栈可读）。"""
    san = tuple(san or ())
    if not san:
        return ""
    return ("-fsanitize=%s -fno-omit-frame-pointer -g"
            % ",".join(SAN_FLAGS[k] for k in san))


def san_linker_flags(san):
    """linker 注入值：与编译段使用同一条 -fsanitize 串。"""
    san = tuple(san or ())
    if not san:
        return ""
    return "-fsanitize=%s" % ",".join(SAN_FLAGS[k] for k in san)


def san_msvc_error(alias=None):
    """MSVC 面 --san 的拒绝文案（中文，单一来源供 cli 与异常共用）。"""
    where = ("（格 %s）" % alias) if alias else ""
    return ("MSVC/cl 不支持 --san%s：cl 的 sanitizer 不在本工具承诺面，"
            "请用 g++/clang++ 或去掉 --san" % where)


def flags_release_san(family, opt, san=(), exe=None, plat=None):
    """优化档 + sanitizer 的 FLAGS_RELEASE 全值（MSVC×san 抛错）。

    exe/plat 用于判定 clang×win 的 CRT 旗标；缺省按当前主机平台判定。
    """
    san = tuple(san or ())
    if san and family == MSVC:
        raise ValueError(san_msvc_error())
    base = flags_release_crt(family, opt, exe, plat)
    extra = san_compile_flags(san)
    return "%s %s" % (base, extra) if extra else base


def bits_defines(family, bits):
    """位数 → cmake 旗标 dict（值均为字符串，供 builder 拼 -D）。

    非 MSVC 且 32 位：-m32 三处齐发（C/CXX/EXE 链接器）。MSVC 位数由
    vcvars 决定，这里不产生旗标，缺 pre-hook 时由调用方给出提示。
    """
    if family == MSVC or int(bits) == 64:
        return {}
    return {
        "CMAKE_C_FLAGS": "-m32",
        "CMAKE_CXX_FLAGS": "-m32",
        "CMAKE_EXE_LINKER_FLAGS": "-m32",
    }


def have_tool(name):
    """PATH 里是否有某可执行文件（经 rtproc，不抛异常）。"""
    return rtproc.have_tool(name)


def pick_generator(cxx_family, plat=None, ninja=None):
    """未显式 --generator 时的自动选择。

    PATH 里有 ninja → Ninja（最快，跨平台一致）；否则 Unix 用 Unix
    Makefiles，Windows+MSVC 用 NMake Makefiles（cl 环境内可用），
    Windows 其余给 MSYS Makefiles（有 msys make 时可用）。
    """
    plat = plat or platform_name()
    ninja = have_tool("ninja") if ninja is None else bool(ninja)
    if ninja:
        return "Ninja"
    if plat == UNIX:
        return "Unix Makefiles"
    if cxx_family == MSVC:
        return "NMake Makefiles"
    return "MSYS Makefiles"


def is_multi_config(generator):
    """多配置生成器（VS/nmake×MSVC 等）需要 --config Release。"""
    low = (generator or "").lower()
    return ("visual studio" in low or "msbuild" in low
            or "xcode" in low or ("nmake" in low and "makefiles" in low))


def parallel_args(generator, jobs, cmake_ver=None):
    """构建工具并行参数（总核预算 N 在 combo 内的落地形式）。

    CMake >= 3.8（或未提供版本）时 Ninja 使用 `-jN`；CMake < 3.8 时
    `cmake --build -jN` 不可用，Ninja 退回 `-- -jN` 透传。Unix Makefiles
    使用 `-- -jN`，MSBuild 使用 `-- /m:N`，NMake 不支持并行返回空。
    """
    jobs = max(1, int(jobs))
    low = (generator or "").lower()
    native_j = cmake_ver is None or cmake_ver >= NATIVE_BUILD_J_SINCE
    if "ninja" in low:
        return (["-j%d" % jobs] if native_j else ["--", "-j%d" % jobs])
    if "visual studio" in low or "msbuild" in low:
        return ["--", "/m:%d" % jobs]
    if "nmake" in low:
        return []
    return ["--", "-j%d" % jobs]


def build_command(cmake, generator, jobs, build_dir, cmake_ver=None):
    """cmake --build 命令（cwd 必须是构建目录，兼容 cmake 2.8.12）。"""
    cmd = [cmake, "--build", "."]
    if is_multi_config(generator):
        cmd += ["--config", "Release"]
    cmd += parallel_args(generator, jobs, cmake_ver)
    return cmd


def _win_quote(arg):
    """cmd.exe 参数引用：含空格/特殊字符才加引号（不做 POSIX 单引号）。"""
    if arg and not re.search(r"[ \t\"&|<>^]", arg):
        return arg
    return '"%s"' % arg.replace('"', '""')


def shell_chain(hook, cmd, plat=None):
    """pre-hook 与被调命令编成**同一次 shell 调用**（环境必须继承）。

    vcvars/zcvs 之类钩子只在自身进程里改环境，`cmd /c call hook` 后另起
    进程等于没跑。因此整串交一个 shell：
      win : cmd /c "call <hook> && cmake ..."
      unix: bash  -c '<hook> && cmake ...'
    返回可直接交给 Popen 的 argv 列表（不启用 shell=True，避免二次解析）。
    """
    plat = plat or platform_name()
    if plat == WIN:
        body = "call %s && %s" % (hook, " ".join(_win_quote(c)
                                                 for c in cmd))
        return ["cmd", "/c", body]
    body = "set -e; . %s && %s" % (shell_quote(hook),
                                   " ".join(shell_quote(c) for c in cmd))
    return ["bash", "-c", body]


def compiler_version_line(exe):
    """编译器版本首行（进 state 供人核对）；失败返回占位串不抛异常。"""
    rc, text = rtproc.capture([exe, "--version"],
                              timeout=rtproc.PROBE_TIMEOUT)
    text = (text or "").strip()
    if rc != 0:
        return "<unknown: 无法执行 %s>" % exe
    lines = text.splitlines()
    return lines[0][:200] if lines else "<unknown>"


def display_cmd(cmd, plat=None):
    """命令行的**可复制**渲染（dry-run 打印用）。

    执行走 argv 列表不需要引号，但打印出来的行如果值里有空格（如
    `-DCMAKE_CXX_FLAGS_RELEASE=-O2 -DNDEBUG`），人复制到 shell 就会被拆开
    ——所以按目标平台补 shell 引用，让 dry-run 的样例就是可粘的正确命令。
    """
    plat = plat or platform_name()
    if plat == WIN:
        return " ".join(_win_quote(arg) for arg in cmd)
    return " ".join(shell_quote(arg) for arg in cmd)
