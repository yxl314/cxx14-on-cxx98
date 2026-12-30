"""configure / build 驱动（cmake 2.8.12 兼容：一律在构建目录内 `cmake <src>`）。

命令面铁律
    * **不使用** `-S/-B`（cmake < 3.13 没有）；configure 统一
      `cwd=构建目录 + cmake <源目录> -D...`，这是 2.8.12 起就成立的
      out-of-source 唯一通吃写法。
    * 优化档只经 `CMAKE_CXX_FLAGS_RELEASE` 下发（见 toolchain 模块头铁律
      1），并配合 `CMAKE_BUILD_TYPE=Release`；多配置生成器另带
      `--config Release`。
    * --san 通道：FLAGS_RELEASE 追加 -fsanitize 串之外，**linker 同步
      注入** `-DCMAKE_EXE_LINKER_FLAGS=<同一条 -fsanitize 串>`（asan 漏
      linker 是经典坑）；与 32 位 -m32 的 EXE_LINKER 合并为单个 -D
      （重复同名 -D 后者覆盖前者，-m32 会静默丢失 = 同坑变体）。
    * `-- <透传>` 尾段原样追加在 configure 参数末尾（用户逃生口，如
      -DCMAKE_AR=...）；本工具不解释其内容。
    * 已知局限（宿主要件类，报红先排这两条再怀疑矩阵）：
      - `--san asan --bits 32`：asan 的 **32 位版**运行库要另装
        （Debian/Ubuntu `lib32libasan-*`）。缺它时 32 位格在**链接期**报
        `cannot find -lasan`；multilib 只保证 -m32 能编，编得过≠链得过。
      - `--cxx clang*` × Windows MSVC-ABI：需在 **vcvars 环境内**运行
        （standalone clang 的链接依赖 MSVC 的 LIB/LIBPATH：oldnames.lib、
        msvcrtd.lib）；缺环境时 CMakeTestCCompiler 的 lld-link 一手报错
        在案（w11 2026-12-30）。两形态都可用：`--pre-hook "vcvarsall.bat
        x64"`，或直接在已初始化的 Developer 命令行里跑（父环境继承）。
        本包钉 C 驱动（铁律 6）只解决「C 探到 MSVC cl 的混树」，不代替
        环境初始化。
    * 产物存在性预检：build rc=0 后仍以 `ctest -N` 能列出用例为准；
      configure/build 失败或列不出用例 → 该格 ctest 记 BUILD-FAILED，
      绝不产生「N tests failed (Not Run)」的假象。
"""

from __future__ import absolute_import

import os
import re
import shutil

from . import rtproc
from . import state as state_mod
from . import toolchain

CFG_LOG = "cfg"
BUILD_LOG = "build"

# `ctest -N` 清单枚举超时（大树遍历比探测慢，但远短于真实构建）
LIST_TIMEOUT = 600


class BuildResult(object):
    """一格构建的结果（rc 语义：0 成功；None 表示未执行/dry-run）。"""

    __slots__ = ("combo", "bld", "rc_cfg", "rc_build", "artifacts_ok",
                 "notes", "log_cfg", "log_build", "seconds", "toolchain",
                 "cases")

    def __init__(self, combo, bld, tc):
        self.combo = combo
        self.bld = bld
        self.toolchain = tc
        self.rc_cfg = None
        self.rc_build = None
        self.artifacts_ok = False
        self.notes = []
        self.log_cfg = None
        self.log_build = None
        self.seconds = 0
        self.cases = []

    @property
    def ok(self):
        """构建格是否可信（configure+build 双 0 且产物预检通过）。"""
        return (self.rc_cfg == 0 and self.rc_build == 0
                and self.artifacts_ok)

    @property
    def failed(self):
        return not self.ok


def find_cmake():
    """定位 cmake（绝对路径或 PATH，可用环境变量 CMAKE 覆盖）。"""
    return rtproc.find_cmake()


def cmake_version(cmake=None):
    """(major, minor)；解析失败按 (0, 0)（调用方按「太老」保守处理）。"""
    return rtproc.cmake_version(cmake or find_cmake())


def infra_value(infra, cmake_ver):
    """--infra auto|on|off → CXX14_ENABLE_INFRA_TESTS 取值字符串。

    auto：cmake < 3.5 时 infra 门禁（python 脚本类）不可靠 → OFF；否则 ON。
    """
    infra = (infra or "auto").lower()
    if infra == "on":
        return "ON"
    if infra == "off":
        return "OFF"
    if infra == "auto":
        return "OFF" if cmake_ver < (3, 5) else "ON"
    raise ValueError("--infra 只接受 auto/on/off：%s" % infra)


def cmake_args_for(combo, tc, infra="ON", generator=None,
                   build_type="Release", extra=None, plat=None):
    """一格 configure 的参数列表（不含 cmake 程序与源目录）。

    plat 是给 CRT 判定用的平台事实（win 的 clang 走 MSVC-ABI，见
    toolchain 模块头 1）；不给就按当前主机 platform_name() 判定，绝不会
    「忘了传」就静默丢掉三件套。GNU 原生面（linux/mac 的 clang、任何机器
    的 g++）串逐字节不变。
    """
    args = ["-DCMAKE_BUILD_TYPE=%s" % build_type,
            "-DCMAKE_CXX_COMPILER=%s" % tc.exe,
            "-DCMAKE_CXX_FLAGS_RELEASE=%s"
            % toolchain.flags_release_san(tc.family, combo.opt, combo.san,
                                          tc.exe, plat),
            "-DCXX14_ENABLE_INFRA_TESTS=%s" % infra]
    if generator:
        args += ["-G", generator]
    defines = dict(toolchain.bits_defines(tc.family, combo.bits))
    c_pin = toolchain.c_compiler_for(tc)
    if c_pin:
        # clang 族同族钉 C 驱动（toolchain 模块头铁律 6，win11 混树一手
        # 根修）。走 defines 字典 = 排在 extra 透传**之前**：用户显式给
        # `-- -DCMAKE_C_COMPILER=…` 时靠 cmake 的 last-wins 覆盖内置值。
        defines["CMAKE_C_COMPILER"] = c_pin
    san_link = toolchain.san_linker_flags(combo.san)
    if san_link:
        # sanitizer 链接段与 -m32 合并进同一个 -DCMAKE_EXE_LINKER_FLAGS
        defines["CMAKE_EXE_LINKER_FLAGS"] = " ".join(
            [defines.get("CMAKE_EXE_LINKER_FLAGS", ""), san_link]).strip()
    for key, value in sorted(defines.items()):
        args.append("-D%s=%s" % (key, value))
    return args + list(extra or [])


def configure_command(cmake, src, args):
    """configure 命令行（cwd=构建目录执行；全 cmake 版本通吃）。"""
    return [cmake, src] + list(args)


def log_path(logs, combo, kind):
    """单格单日志文件路径：<combo>.<cfg|build|ctest>.log。"""
    return os.path.join(logs, "%s.%s.log" % (combo.name, kind))


def run_logged(cmd, cwd, log, pre_hook=None, plat=None):
    """执行命令并把合并输出**覆盖写**进日志文件；返回 (rc, 秒)。

    rc 与子进程一致（127=无法执行，原因也会落进日志）。超时用
    rtproc.build_timeout()（默认 4 小时）：交叉机全量构建可超 30 分钟，
    按脚本门禁的 300s 一刀切会把「机器慢」写成「构建红」。
    pre-hook 与 cmake 必须同进程环境，故先编成一次 shell 调用再执行
    （见 toolchain.shell_chain）。
    """
    if pre_hook:
        cmd = toolchain.shell_chain(pre_hook, cmd, plat)
    return rtproc.run_logged(cmd, cwd, log, timeout=rtproc.build_timeout())


def count_warnings(log):
    """build 日志 warning 计数（大小写敏感子串，与六机现行口径一致）。"""
    if not log or not os.path.isfile(log):
        return 0
    total = 0
    try:
        handle = open(log, "rb")
    except (OSError, IOError):
        return 0
    try:
        for raw in handle:
            total += raw.decode("utf-8", "replace").count("warning")
    except (OSError, IOError):
        pass
    finally:
        handle.close()
    return total


CTEST_CASE_RE = re.compile(r"^\s*Test\s*#[0-9]+:\s*(.+?)\s*$", re.MULTILINE)


def list_cases(bld, filters=None):
    """`ctest -N [过滤]` 列用例名（不用 --test-dir，老 ctest 兼容靠 cwd）。

    返回 (用例名列表, rc, 原始文本)。rc!=0 或一条都解析不到 = 产物不可信。
    """
    rc, text = rtproc.capture(["ctest", "-N"] + list(filters or []), cwd=bld,
                              timeout=LIST_TIMEOUT)
    return CTEST_CASE_RE.findall(text), rc, text


def precheck_artifacts(bld):
    """产物存在性预检：`ctest -N` 能列出至少一条用例才算构建可信。

    这是「假象防线」：cmake 生成成功但编译中断/目标缺失时直接跑 ctest，会
    得到成片 Not Run 并计入 failed，把构建问题伪装成测试问题。
    """
    names, rc, _text = list_cases(bld)
    return (rc == 0 and len(names) > 0), names


def make_state(combo, tc, cmake, generator, infra, extra, res, root,
               plat=None):
    """组装这一格的 state 字典（build 落盘、list/test 校验复用）。

    `flags_release` 记的是**这一格真正下发的那一串**（含 clang×win 的
    CRT 三件套），所以这里必须与 cmake_args_for 用同一个 plat，否则账本
    会与实际命令行漂移，事后对账就成了猜谜。
    """
    return {
        "combo": combo.name,
        "cxx": combo.cxx,
        "cxx_path": tc.exe,
        "bits": combo.bits,
        "opt": combo.opt,
        "san": list(combo.san),
        "generator": generator or "",
        "src_id": state_mod.source_id(root),
        "cmake_version": "%d.%d" % cmake_version(cmake),
        "compiler_version_line": toolchain.compiler_version_line(tc.exe),
        "flags_release": toolchain.flags_release_san(tc.family, combo.opt,
                                                     combo.san, tc.exe, plat),
        "infra": infra,
        "extra_cmake_args": list(extra or []),
        "built_utc": state_mod.utc_stamp(),
        "rc": {"cfg": res.rc_cfg, "build": res.rc_build},
    }


def show_plan(bld, cfg_cmd, bld_cmd, pre_hook, plat, say):
    """dry-run 的三行打印：cfg / build / state 落点（人工可整行复制复跑）。"""
    # 打印的必须是**真正会执行的那一条**：带 pre-hook 时执行的是整串
    # shell 链（hook && cmake），只打印内层 cmake 会误导人工复跑。
    shown_cfg = (toolchain.shell_chain(pre_hook, cfg_cmd, plat)
                 if pre_hook else cfg_cmd)
    shown_bld = (toolchain.shell_chain(pre_hook, bld_cmd, plat)
                 if pre_hook else bld_cmd)
    say("  [cfg   ] cd %s && %s"
        % (bld, toolchain.display_cmd(shown_cfg, plat)))
    say("  [build ] cd %s && %s"
        % (bld, toolchain.display_cmd(shown_bld, plat)))
    say("  [state ] %s" % os.path.join(bld, state_mod.STATE_FILE))


def ensure_dirs(*paths):
    """目录就绪（构建目录 + 日志目录）；已存在则跳过。"""
    for path in paths:
        if not os.path.isdir(path):
            os.makedirs(path)


def run_stages(res, cfg_cmd, bld_cmd, pre_hook, plat):
    """configure →（成功才）build；rc / 耗时 / 备注记在 res 上。

    configure 非 0 就不进 build：构建文件都没生成出来时，build 的 rc 只是
    噪音，还会把「一个参数写错」写成两条红。
    """
    res.rc_cfg, sec = run_logged(cfg_cmd, res.bld, res.log_cfg,
                                 pre_hook=pre_hook, plat=plat)
    res.seconds += sec
    if res.rc_cfg != 0:
        res.notes.append("configure 失败（rc=%d），未进入 build" % res.rc_cfg)
        return res
    res.rc_build, sec = run_logged(bld_cmd, res.bld, res.log_build,
                                   pre_hook=pre_hook, plat=plat)
    res.seconds += sec
    if res.rc_build != 0:
        res.notes.append("build 失败（rc=%d）" % res.rc_build)
    return res


def check_artifacts(res, bld):
    """两阶段都 rc=0 才做产物预检（假象防线见模块头）；结果记在 res 上。"""
    if res.rc_cfg == 0 and res.rc_build == 0:
        res.artifacts_ok, res.cases = precheck_artifacts(bld)
        if not res.artifacts_ok:
            res.notes.append("产物预检未通过（ctest -N 列不出用例）")
    return res


def build_combo(combo, root, bld, logs, cmake, tc, infra="ON",
                generator=None, extra=None, pre_hook=None, jobs=1,
                fresh=False, dry=False, say=None, plat=None,
                cmake_ver=None):
    """一格 configure+build（产物预检 + state 落盘）；返回 BuildResult。

    dry=True 只经 say 回调打印完整命令行，不创建目录、不执行任何东西。
    cmake_ver=(major,minor) 决定 --build 并行形态（<3.8 走 `-- -jN` 透传，
    u16×3.5.1 教训）；缺省时就近探测一次。
    """
    res = BuildResult(combo, bld, tc)
    args = cmake_args_for(combo, tc, infra=infra, generator=generator,
                          extra=extra, plat=plat)
    cfg_cmd = configure_command(cmake, root, args)
    if cmake_ver is None:
        cmake_ver = cmake_version(cmake)
    bld_cmd = toolchain.build_command(cmake, generator or "", jobs, bld,
                                      cmake_ver=cmake_ver)
    if dry:
        res.notes.append("dry-run")
        if say:
            show_plan(bld, cfg_cmd, bld_cmd, pre_hook, plat, say)
        return res

    if fresh and os.path.isdir(bld):
        shutil.rmtree(bld, ignore_errors=True)
    ensure_dirs(bld, logs)
    res.log_cfg = log_path(logs, combo, CFG_LOG)
    res.log_build = log_path(logs, combo, BUILD_LOG)
    run_stages(res, cfg_cmd, bld_cmd, pre_hook, plat)
    check_artifacts(res, bld)
    state_mod.write_state(bld, make_state(combo, tc, cmake, generator,
                                          infra, extra, res, root,
                                          plat=plat))
    return res
