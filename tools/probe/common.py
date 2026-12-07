#!/usr/bin/env python3
"""跨模块 adversarial 探测的公共设施（probe_*.py 共用）。

设计目标
    * 不修改 include/ 下任何头文件，只编译/运行/收集证据；
    * 三端编译器：开发机 g++15 / clang++22 / GCC 4.4.7（本机 /home/wpx/opt/gcc-4.4，
      与 el6 上的 GCC 4.4.7 同版本）；
    * 探测脚本可脱离 CMake 直接运行，便于复跑：

        python3 tools/probe/probe_headers.py --repo .

    * 每个脚本以退出码表达结论：0 = 全部符合预期，1 = 有不符合项（证据见输出）。
"""

from __future__ import annotations

import concurrent.futures
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

# tools/probe/common.py -> src
DEFAULT_REPO = Path(__file__).resolve().parents[2]
DEFAULT_JOBS = min(16, (os.cpu_count() or 4))

CXX98_FLAGS = ["-std=c++98", "-Wall", "-Wextra", "-pedantic"]

# ext_shim 宏作用域里成对 push/pop 的宏（EXT_SHIM_MACROS 探针用）
EXT_SHIM_PUSHED = [
    "CXX14_HAS_RTTI",
    "__GTHREADS",
    "__throw_exception_again",
    "__catch",
    "__try",
    "__glibcxx_function_requires",
    "__glibcxx_assert",
    "_GLIBCXX_DEBUG_PEDASSERT",
    "_GLIBCXX_SYNCHRONIZATION_HAPPENS_AFTER",
    "_GLIBCXX_SYNCHRONIZATION_HAPPENS_BEFORE",
    "_GLIBCXX_THROW_OR_ABORT",
    "_GLIBCXX_END_NAMESPACE_VERSION",
    "_GLIBCXX_BEGIN_NAMESPACE_VERSION",
    "final",
    "nullptr",
]

# 宿主常见宏（包含伞头前后必须保持原值/原状态）
HOST_MACROS = ["NDEBUG", "assert", "errno", "min", "max", "NULL", "EOF", "__cplusplus"]


def repo_paths(repo: str | os.PathLike) -> tuple[Path, Path]:
    """返回 (include 目录, testsuite util 目录)。"""
    repo = Path(repo).resolve()
    return repo / "include", repo / "third_party" / "gcc-6.4" / "testsuite" / "util"


def list_headers(include: Path) -> list[str]:
    """include/cxx14 下全部 .hpp，返回相对 include 的 posix 路径（18 个）。"""
    return sorted(
        p.relative_to(include).as_posix()
        for p in (include / "cxx14").rglob("*.hpp")
    )


def compiler_version(exe: str) -> str:
    """返回编译器版本串（解析 `--version` 第一行里的 X.Y[.Z]）。"""
    rc, out = run([exe, "--version"])
    m = re.search(r"(\d+\.\d+(?:\.\d+)?)", out or "")
    return m.group(1) if m else "?"


def compiler_is_44(exe: str) -> bool:
    return compiler_version(exe).startswith("4.4")


def compilers(include_gcc44: bool = True,
              only: list[str] | None = None) -> "dict[str, str]":
    """发现当前机器可用编译器，返回 name -> 可执行文件路径。

    命名规则（按真实版本，便于报告写清三端）：
      * g++     : 系统默认 g++（el6 = GCC 4.4.7；开发机 = GCC 15.2）
      * g++44   : 明确是 GCC 4.4.x 的 g++（若默认 g++ 就是 4.4，则与 g++ 同路径）
      * g++9    : /usr/local/bin/g++-9 或 PATH 里的 g++-9（el6 = GCC 9.1.1）
      * clang++ : 若有 clang
    """
    import re as _re  # noqa: F401  (compiler_version 已用，此处保持字面直观)
    found: dict[str, str] = {}
    for name, exe in (("g++", "g++"), ("clang++", "clang++"),
                      ("g++9", "/usr/local/bin/g++-9"), ("g++9", "g++-9")):
        if name in found:
            continue
        path = exe if os.path.isabs(exe) and os.access(exe, os.X_OK) else shutil.which(exe)
        if path:
            found[name] = path
    # 只有「独立路径」的 GCC 4.4 才另立 g++44；若默认 g++ 就是 4.4（el6），
    # 平台探测脚本会按版本自动把它当 4.4 端，避免同一编译器重复跑两遍。
    if include_gcc44 and "g++44" not in found:
        gcc44 = os.environ.get("GCC44")
        if not gcc44:
            candidates = [
                "/home/wpx/opt/gcc-4.4/bin/g++",
                "/home/wpx/opt/gcc-4.4/bin/x86_64-unknown-linux-gnu-g++",
            ]
            gcc44 = next((c for c in candidates if os.access(c, os.X_OK)), None)
        if not gcc44:
            gcc44 = shutil.which("g++-4.4")
        if gcc44:
            found["g++44"] = gcc44
    if only:
        found = {k: v for k, v in found.items() if k in only}
    return found


def run(cmd, stdin: str | None = None, cwd=None, timeout: float = 240,
        env: dict | None = None):
    """运行命令，返回 (returncode, stdout+stderr 文本)。"""
    p = subprocess.run(
        [str(c) for c in cmd],
        input=stdin,
        cwd=str(cwd) if cwd else None,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        encoding="utf-8",
        errors="replace",
        timeout=timeout,
        env=env,
    )
    return p.returncode, p.stdout


def cxx98_compat_flags(cxx: str) -> list[str]:
    """GCC 5~14 在 -std=c++98 下对两处「C++11 化」名称给兼容告警，而这两处是
    本库 C++98 公开 API 不可回避的写法：
      * cxx14::nullptr 对象（identifier ‘nullptr’ is a keyword in C++11）；
      * ext_shim_end 的 pop_macro 恢复宿主变参宏（anonymous variadic macros）。
    对这类 GCC 在探测编译时统一加 -Wno-*；GCC 4.4.7 / 15.2 / clang 不需要。
    """
    name = Path(cxx).name
    if "clang" in name:
        return []
    ver = compiler_version(cxx)
    try:
        major = int(ver.split(".")[0])
    except ValueError:
        return []
    if 5 <= major <= 14:
        return ["-Wno-c++11-compat", "-Wno-variadic-macros"]
    return []


def compile_text(text: str, cxx: str, include: Path, extra_flags=None,
                 suffix: str = ".cpp", timeout: float = 240):
    """把一段源码编译（链接）成可执行文件到临时目录，返回 (rc, output, binary)。"""
    tmp = Path(tempfile.mkdtemp(prefix="cxx14probe-"))
    src = tmp / ("test" + suffix)
    src.write_text(text, encoding="utf-8")
    binary = tmp / ("a.exe" if is_msvc(cxx) else "a.out")
    cmd, binary = build_command(cxx, src, binary, include, extra_flags)
    rc, out = run(cmd, cwd=tmp, timeout=timeout)
    return rc, out, binary

# ---------------------------------------------------------------------------
# MSVC 适配（task-55 跨平台门禁）：cl.exe 不接受 -std=/-pedantic/-fsyntax-only
# /-o；源码与头注释为 UTF-8，必须 /utf-8（cl 默认系统代码页 cp936 会把中文
# 注释解码成非法字节 → C2001/C4819）；模板语义检查需要真实 /c（/Zs 不实例化）。
# ---------------------------------------------------------------------------
def is_msvc(cxx) -> bool:
    name = Path(str(cxx)).name.lower()
    return name in ("cl.exe", "cl") or name.startswith("clang-cl")


def msvc_flags() -> list[str]:
    return ["/nologo", "/EHsc", "/utf-8", "/Zc:__cplusplus", "/std:c++14"]


def build_command(cxx, src, binary, include, extra_flags=None):
    """返回 (cmd, binary)：GCC/Clang 用 -std=c++98 -o，MSVC 用 /std:c++14 /Fe。"""
    extra = list(extra_flags or [])
    if is_msvc(cxx):
        cmd = [str(cxx)] + msvc_flags() + ["/I", str(include)] + extra + [
            str(src), "/Fe" + str(binary)]
        return cmd, binary
    cmd = [str(cxx), *CXX98_FLAGS, *extra, "-I", str(include),
           str(src), "-o", str(binary)]
    if "-pthread" not in cmd:
        cmd.append("-pthread")
    return cmd, binary


def compile_file(cxx, src, binary, include, extra_flags=None, timeout=300):
    """编译（链接）单个源文件；跨编译器命令形态差异收口在此。"""
    cmd, _ = build_command(cxx, src, binary, include, extra_flags)
    return run(cmd, timeout=timeout)


def compile_only(text: str, cxx: str, include: Path, extra_flags=None,
                 suffix: str = ".cpp", timeout: float = 240):
    """只做语法/编译检查（-fsyntax-only），返回 (rc, output)。"""
    tmp = Path(tempfile.mkdtemp(prefix="cxx14probe-"))
    src = tmp / ("test" + suffix)
    src.write_text(text, encoding="utf-8")
    if is_msvc(cxx):
        obj = tmp / "test.obj"
        cmd = ([cxx] + msvc_flags() + list(extra_flags or [])
               + ["/I", str(include), "/c", str(src), "/Fo" + str(obj)])
        return run(cmd, cwd=tmp, timeout=timeout)
    flags = list(extra_flags or []) + cxx98_compat_flags(cxx)
    cmd = [cxx, *CXX98_FLAGS, *flags,
           "-I", str(include), "-fsyntax-only", str(src)]
    return run(cmd, cwd=tmp, timeout=timeout)


def warning_count(output: str) -> int:
    import re as _re
    return output.count("warning:") + len(_re.findall(r"warning C\d+", output))


def parallel_map(fn, items, jobs: int | None = None):
    """并发 map（保持输入顺序）。"""
    jobs = jobs or DEFAULT_JOBS
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as ex:
        return list(ex.map(fn, items))


class ProbeResult:
    """一个探测项的结果汇总：按 (组, 用例) 记录 PASS/FAIL/EXPECTED-FAIL。"""

    def __init__(self, title: str):
        self.title = title
        self.rows: list[tuple[str, str, str, str]] = []  # 组, 用例, 状态, 说明

    def add(self, group: str, case: str, ok: bool, note: str = "",
            expected_fail: bool = False) -> None:
        if expected_fail:
            ok = not ok
            status = "PASS(预期失败)" if ok else "FAIL(预期失败却通过)"
        else:
            status = "PASS" if ok else "FAIL"
        self.rows.append((group, case, status, note))

    def add_raw(self, group: str, case: str, status: str, note: str = "") -> None:
        self.rows.append((group, case, status, note))

    def failures(self) -> list[tuple]:
        return [r for r in self.rows if r[2].startswith("FAIL")]

    def print(self, show_pass: bool = True, max_note: int = 120) -> None:
        print("=" * 100)
        print(self.title)
        print("=" * 100)
        groups: dict[str, list] = {}
        for row in self.rows:
            groups.setdefault(row[0], []).append(row)
        for group, rows in groups.items():
            print("\n[%s]" % group)
            for _, case, status, note in rows:
                if not show_pass and status.startswith("PASS"):
                    continue
                note = (note or "").replace("\n", " ")
                if len(note) > max_note:
                    note = note[: max_note - 1] + "…"
                print("  %-28s %-22s %s" % (status, case, note))
        failed = self.failures()
        print("\n小结：%d 项，FAIL %d 项。" % (len(self.rows), len(failed)))
        return None

    def exit_code(self) -> int:
        return 1 if self.failures() else 0


def add_common_args(ap) -> None:
    ap.add_argument("--repo", default=str(DEFAULT_REPO),
                    help="src 目录（含 include/ 与 third_party/），默认此脚本上溯两级")
    ap.add_argument("--jobs", type=int, default=DEFAULT_JOBS, help="并行度")
    ap.add_argument("--cxx", action="append", default=None,
                    help="只测指定编译器（可重复：g++ / clang++ / gcc44）")


def main_guard(fn) -> None:
    try:
        code = fn()
    except KeyboardInterrupt:
        sys.exit(130)
    sys.exit(code)
