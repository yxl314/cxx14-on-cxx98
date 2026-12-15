#!/usr/bin/env python3
"""公开接口覆盖率报表与门禁（Phase 0 测试重写，task-45）。

口径（与 lead 确认）
  * 分母：只统计 `include/cxx14/<模块>/**.hpp`，**排除路径中任意 `detail/`**
    （私有实现）；伞头 `cxx14/cxx14.hpp` 与 `cxx14/version.hpp` 不计入任何模块
    （伞头契约由 cxx14 模块的导出/自足/宏哨兵测试负责，不靠行覆盖）。
  * line：gcov 可执行行（DA 记录）；branch：gcov 分支记录（BRDA）。
    注意 gcov 语义：**只统计真实编译过的行/分支**（模板未实例化的代码不会出现
    在分母里）——这是行覆盖率的标准口径；「头是否被 include / 接口是否可编译」
    由契约文件与 -fsyntax-only 类测试另管。
  * 平台分支：gcov 只统计本平台编译过的行（未编译行无 DA 记录），因此
    `--platform linux` 天然只算 Linux 可达分支；`--platform` 只做合法性校验 +
    其它平台专属文件排除（不手工解析 #if；这是 lead 确认的最省事口径）。
  * `--module <m>` 单模块模式：模块任务只需构建/运行本模块测试目标，然后
    `coverage_report.py --build-dir <build> --module <m> --gate` 自查，不必跑全库。
  * `--gate`：目标模块 line<100% 或 branch<100%（或该模块零覆盖率数据）→ 退出 1，
    并打印未覆盖行/分支清单（`头文件:行号: 源码片段`）。非 gate 模式只报表。
  * 零测试集（Phase 0 初始状态）：所有模块 0 数据 → 报表 0%，gate 退出 1 并
    列出「无覆盖率数据」，这是**预期行为**，不是骨架坏了。

数据来源（按优先级，`--backend auto` 自动选）
  1. lcov 后端：`geninfo`（lcov 包内二进制；无 root 环境也支持 ~/.local 本地解包）
     采集 `.info`，Python 直接解析 DA/BRDA 记录（比解析 genhtml 文本稳定）。
  2. gcov 后端（降级，无需 lcov）：逐个 `.gcda` 跑 `gcov -b -c -j`，解析
     `.gcov.json.gz`；同一头文件多个 TU 的数据按「任一执行即覆盖/分支计数取最大」
     合并（lcov 后端在 info 层已完成同类合并，优先用它）。
     当前沙箱无法 apt 安装 lcov（无 root/审批），本机用 `~/.local/lcov` 本地解包
     lcov 2.0-1 验证 lcov 后端；无 lcov 环境自动走 gcov 后端。

用法
  python3 tools/coverage_report.py --build-dir build-cov
  python3 tools/coverage_report.py --build-dir build-cov --gate
  python3 tools/coverage_report.py --build-dir build-cov --module error --gate
  python3 tools/coverage_report.py --build-dir build-cov --format json
退出码：0 = 报表成功/gate 通过；1 = gate 未达 100%；2 = 用法/环境/数据错误。
"""
from __future__ import print_function

import argparse
import glob
import gzip
import hashlib
import json
import os
import re
import shutil
import sys
import tempfile

_HERE = os.path.dirname(os.path.abspath(__file__))
if _HERE not in sys.path:
    sys.path.insert(0, _HERE)
from gate import proc as proc_mod            # noqa: E402
from gate.console import configure_stdio  # noqa: E402
from gate import profile                    # noqa: E402

PROF = profile.load()

# 分母口径的模块清单/伞头与版本头/detail 标记全部来自项目档案。
PUBLIC_MODULES = PROF.modules
UMBRELLA_EXCLUDED = PROF.top_allowed_files
INLINE_DETAIL_MARK = "/" + PROF.detail_dir + "/"
PUBLIC_HEADER_EXTS = (".hpp", ".h")

# 其它平台专属路径：Linux 分母排除 Windows 后端文件（当前公开模块目录下没有
# 平台专属文件，保留此表给未来平台后端；--platform 只影响排除，不解析 #if）。
PLATFORM_EXCLUDE_RE = {
    "linux": re.compile(r"(?:win32|msvc|mingw|windows)", re.IGNORECASE),
    "windows": re.compile(r"(?:/unix/|/posix/|linux|darwin)", re.IGNORECASE),
    "macos": re.compile(r"(?:win32|msvc|mingw)", re.IGNORECASE),
}


# ---------------------------------------------------------------------------
# 小工具
# ---------------------------------------------------------------------------
def die(msg, code=2):
    print("coverage_report: ERROR: %s" % msg, file=sys.stderr)
    sys.exit(code)


def detect_platform(arg):
    cur = {"linux": "linux", "win32": "windows", "darwin": "macos"}.get(
        sys.platform, sys.platform)
    if arg in (None, "", "auto"):
        return cur
    if arg not in PLATFORM_EXCLUDE_RE:
        die("--platform 只接受 auto/linux/windows/macos（当前 %s）" % arg)
    if arg != cur:
        die("--platform=%s 与本机平台 %s 不一致：gcov 数据只能在本机采集，"
            "其它平台请在对应机器上单独跑" % (arg, cur))
    return arg


def _candidates(names, extra_candidates):
    """按优先级拼接候选可执行路径（PATH 命中的在前，显式候选在后）。"""
    candidates = []
    for name in names:
        path = shutil.which(name)
        if path:
            candidates.append(path)
    candidates.extend(extra_candidates)
    return candidates


def _local_lcov_env(cand):
    """无 root 本地解包的 lcov：~/.local/lcov/usr/bin/geninfo 需要 PERL5LIB
    指向同前缀的 lib/lcov 与 share/perl5（含 perl 版本架构目录）。"""
    prefix = os.path.dirname(os.path.dirname(cand))  # .../usr
    if not prefix.endswith("/usr"):
        return {}
    cand_root = os.path.dirname(prefix)
    libdir = os.path.join(prefix, "lib", "lcov")
    if not os.path.isdir(libdir):
        return {}
    perl_lib = os.path.join(prefix, "share", "perl5")
    parts = [libdir, perl_lib]
    for arch in glob.glob(os.path.join(prefix, "lib", "*", "perl5", "*")):
        if os.path.isdir(arch):
            parts.append(arch)
    env = {}
    env["PERL5LIB"] = os.pathsep.join(
        [p for p in parts if p] + [os.environ.get("PERL5LIB", "")])
    env["PERL5LIB"] = env["PERL5LIB"].rstrip(os.pathsep)
    env["PATH"] = os.path.join(cand_root, "usr", "bin") + os.pathsep + \
        os.environ.get("PATH", "")
    return env


def find_tool(names, extra_candidates=()):
    """返回 (可执行路径, 需要的环境变量 dict)。"""
    for cand in _candidates(names, extra_candidates):
        if os.path.isfile(cand):
            return cand, _local_lcov_env(cand)
    return None, {}


def run(cmd, env_extra=None, cwd=None):
    env = dict(os.environ)
    env.update(env_extra or {})
    return proc_mod.run_capture(cmd, timeout=None, cwd=cwd, env=env)


def tool_version(path, env):
    p = run([path, "--version"], env)
    first = (p.stdout or p.stderr or "").splitlines()
    return first[0] if first else ""


# ---------------------------------------------------------------------------
# 后端 1：lcov / geninfo（info 文件直接解析）
# ---------------------------------------------------------------------------
def _lcov_attempts(geninfo, build_dir, info_path, modern, ignore):
    """geninfo 命令写法（新→旧依次尝试；老版本不认的开关靠下一个兜底）。"""
    base = [geninfo, build_dir, "--output-filename", info_path,
            "--ignore-errors", ignore]
    attempts = []
    if modern:
        # lcov 2.x：--filter exception 去掉 gcov 的 throw:true 异常边（BRDA 里
        # block/branch 以 'e' 开头），这些边只有「标准库分配失败」才可能走到，
        # 属于结构性不可达，必须排除出分支分母，否则 100% 分支覆盖不可达。
        attempts.append(base + ["--branch-coverage", "--filter", "exception"])
        attempts.append(base + ["--branch-coverage"])
    # lcov 1.16+：同义开关（老版本 geninfo_no_exception_branch）
    attempts.append(base + ["--rc", "branch_coverage=1",
                            "--rc", "geninfo_no_exception_branch=1"])
    attempts.append(base + ["--rc", "branch_coverage=1"])
    attempts.append(base + ["--branch-coverage", "--rc", "branch_coverage=1"])
    return attempts


def _info_ready(info_path):
    return os.path.isfile(info_path) and os.path.getsize(info_path) > 0


def _retryable_option_error(last):
    """老版本不认 --branch-coverage 之类参数时，才值得继续尝试下一种写法。"""
    return ("unknown option" in last or "unrecognized" in last
            or "--branch-coverage" in last)


def _run_lcov_attempts(attempts, env, info_path):
    """逐个尝试 geninfo 写法；返回 (是否成功, 最后一次 stderr 尾部)。"""
    last = ""
    for cmd in attempts:
        if os.path.exists(info_path):
            os.remove(info_path)
        p = run(cmd, env)
        last = (p.stderr or "")[-1200:]
        if p.returncode == 0 and _info_ready(info_path):
            return True, last
        if not _retryable_option_error(last):
            break
    return False, last


def capture_lcov(repo, build_dir, info_path, verbose=False):
    """用 geninfo 采集覆盖率到 info_path；返回 True/False（工具不可用/失败）。"""
    geninfo, env = find_tool(
        ["geninfo"], [os.path.expanduser("~/.local/lcov/usr/bin/geninfo")])
    if not geninfo:
        return False
    version = tool_version(geninfo, env)
    modern = True
    m = re.search(r"version\s+(\d+)\.", version)
    if m and int(m.group(1)) < 2:
        modern = False
    ignore = "mismatch,gcov,source,negative"
    if modern:
        ignore += ",inconsistent"
    attempts = _lcov_attempts(geninfo, build_dir, info_path, modern, ignore)
    ok, last = _run_lcov_attempts(attempts, env, info_path)
    if ok:
        if verbose:
            print("[coverage] lcov backend: %s (%s)" %
                  (os.path.basename(geninfo), version or "?"))
        return True
    if verbose:
        print("[coverage] geninfo 失败，降级 gcov 后端；末尾输出：%s" % last[-400:])
    return False


def _parse_da(body, cur):
    """DA:<line>,<count> 记录；字段不足/非数字一律忽略（不中断解析）。"""
    if len(body) < 2:
        return
    try:
        cur["lines"][int(body[0])] = int(body[1])
    except ValueError:
        pass


def _parse_brda(body, cur):
    """BRDA:<line>,<block>,<branch>,<taken> 记录（taken 取历次最大值）。"""
    if len(body) < 4:
        return
    try:
        # 异常边（throw:true）：geninfo 用 block/branch 以 'e' 开头
        # 的 BRDA 表示；只有标准库 bad_alloc 才可能走到 → 结构性
        # 不可达，排除出分母（--filter exception 未生效时兜底）。
        if body[1].startswith("e") or body[2].startswith("e"):
            return
        key = (int(body[0]), body[1], body[2])
        taken = 0 if body[3] in ("-", "") else int(body[3])
        old = cur["branches"].get(key, 0)
        cur["branches"][key] = max(old, taken)
    except ValueError:
        pass


def parse_info(info_path):
    """解析 lcov .info → {abs_file: {"lines": {lineno: count},
                                     "branches": {(lineno, block, branch): taken}}}"""
    files = {}
    cur = None
    for raw in open(info_path, encoding="utf-8", errors="replace"):
        line = raw.strip()
        if line.startswith("SF:"):
            cur = files.setdefault(line[3:], {"lines": {}, "branches": {}})
        elif not line or cur is None:
            continue
        elif line.startswith("DA:"):
            _parse_da(line[3:].split(","), cur)
        elif line.startswith("BRDA:"):
            _parse_brda(line[5:].split(","), cur)
    return files


# ---------------------------------------------------------------------------
# 后端 2：gcov -j（降级，无 lcov 也可用）
# ---------------------------------------------------------------------------
def capture_gcov(build_dir, verbose=False):
    """逐个 .gcda 跑 gcov -b -c -j，解析 .gcov.json.gz，合并成与 info 相同结构。"""
    gcov = shutil.which("gcov")
    if not gcov:
        return None
    gcda_files = []
    for dirpath, dirnames, filenames in os.walk(build_dir):
        dirnames.sort()
        for fn in sorted(filenames):
            if fn.endswith(".gcda"):
                gcda_files.append(os.path.join(dirpath, fn))
    if not gcda_files:
        return {}
    files = {}
    tmp_root = tempfile.mkdtemp(prefix="cxx14-cov-gcov-")
    try:
        for gcda in gcda_files:
            objdir = os.path.dirname(gcda)
            tmp = tempfile.mkdtemp(dir=tmp_root)
            p = run([gcov, "-b", "-c", "-j", "-o", objdir, gcda], cwd=tmp)
            jsons = glob.glob(os.path.join(tmp, "*.gcov.json.gz"))
            if p.returncode != 0 or not jsons:
                if verbose:
                    print("[coverage] gcov 失败：%s：%s" %
                          (gcda, (p.stderr or "").splitlines()[:1]))
                continue
            for js in jsons:
                _merge_gcov_json(js, files)
    finally:
        shutil.rmtree(tmp_root, ignore_errors=True)
    return files


def _merge_gcov_json(path, files):
    try:
        with gzip.open(path, "rt", encoding="utf-8", errors="replace") as f:
            data = json.load(f)
    except (OSError, ValueError):
        return
    for entry in data.get("files", []):
        filename = entry.get("file")
        if not filename:
            continue
        cur = files.setdefault(filename, {"lines": {}, "branches": {}})
        per_line_branch_idx = {}
        # 旧格式（format_version 1）在 file 级带 branches；新格式在 line 级带。
        if isinstance(entry.get("branches"), list):
            for idx, br in enumerate(entry["branches"]):
                lineno = int(br.get("line_number", 0))
                key = (lineno, "g0", str(idx))
                cur["branches"][key] = max(
                    cur["branches"].get(key, 0), int(br.get("count", 0)))
        for ln in entry.get("lines", []):
            lineno = int(ln.get("line_number", 0))
            if lineno <= 0:
                continue
            cur["lines"][lineno] = max(
                cur["lines"].get(lineno, 0), int(ln.get("count", 0)))
            for br in ln.get("branches", []) or []:
                if br.get("throw") is True:
                    # gcov 异常边（抛异常才走）：结构性不可达，排除分母。
                    continue
                idx = per_line_branch_idx.get(lineno, 0)
                per_line_branch_idx[lineno] = idx + 1
                key = (lineno, "g0", str(idx))
                cur["branches"][key] = max(
                    cur["branches"].get(key, 0), int(br.get("count", 0)))


# ---------------------------------------------------------------------------
# 覆盖率例外登记（文档化不可达分支；coverage-exceptions 文件）
# ---------------------------------------------------------------------------
# 文件格式（文本，每行一条）：
#   <相对 include 根的路径>:<行号>    [原因文本]
#   cxx14/error/system_error.hpp:478   gcov cleanup landing-pad（返回 string）
# '#' 开头为注释；空行忽略。登记项从 line/branch 分母中剔除，并在输出里
# 单独报告条数，避免「登记了但没生效」的静默失败。
MODULE_DIRECTIVE_RE = re.compile(
    r"^module-zero-executable-lines\s*:\s*(.*)$")


def check_module_zero_executable(repo, module):
    """检查模块是否真的交付了测试（tests/unit/<module>/*_test.cpp ≥1）。"""
    repo_abs = os.path.abspath(repo)
    # 两种真实布局都要支持：
    #   ① <proj>/tests/unit/<module>/  （本项目：--repo .）
    #   ② <proj>/tests/unit/<module>/      （repo 直接指向含 include/ 的目录）
    candidates = [
        os.path.join(repo_abs, "tests", "unit", module),
        os.path.join(os.path.dirname(repo_abs), "tests", "unit", module),
    ]
    tests_root = None
    for c in candidates:
        if os.path.isdir(c):
            tests_root = c
            break
    if tests_root is None:
        return False
    for dirpath, _dirnames, filenames in os.walk(tests_root):
        for fn in filenames:
            if fn.endswith("_test.cpp"):
                return True
    return False


def line_anchor(text):
    """源码行锚点：规范化空白后取 sha1 前 12 位。

    v8.3 起例外登记不再以「行号」为唯一身份（头文件上方插行会让行号漂移，
    导致例外静默失效或误剔除真实未覆盖行）。登记项写成
    `<file>:<line> sha=<anchor> [分类] 理由`，门禁逐条核对当前源码该行的
    锚点：不一致 = 锚点失效 = FAIL（必须人工复核后重新登记），绝不允许
    「登记了但早就不能对上」的静默失败。
    """
    norm = re.sub(r"\s+", " ", (text or "").strip())
    return hashlib.sha1(norm.encode("utf-8", "replace")).hexdigest()[:12]


EXC_ENTRY_RE = re.compile(
    r"^(\S+?):(\d+)\s+sha=([0-9a-f]{12})(?:\s+\[([^\]]*)\])?(?:\s+(.*))?$")


class _SourceCache(object):
    """按仓库相对路径缓存头文件源码行（同一份例外文件只读一次）。"""

    def __init__(self, repo):
        self._repo = repo
        self._cache = {}

    def get(self, rel):
        if rel not in self._cache:
            self._cache[rel] = self._read(rel)
        return self._cache[rel]

    def _read(self, rel):
        if not self._repo:
            return None
        cand = os.path.join(self._repo, "include", rel)
        if not os.path.isfile(cand):
            return None
        return open(cand, encoding="utf-8", errors="replace").read().splitlines()


def _exception_rel(raw_rel):
    """登记路径 → 仓库相对 include 根的路径（兼容 include/ 前缀与反斜杠）。"""
    rel = raw_rel.replace("\\", "/")
    for prefix in ("include/", "include/"):
        if rel.startswith(prefix):
            return rel[len(prefix):]
    return rel


def _malformed_exception(line):
    return "格式错误（应为 `<file>:<line> sha=<12hex> [分类] 理由`）：" + line


def _anchor_error(rel, lineno, want, lines):
    """校验登记行锚点；返回 None（通过）或失败原因文本。"""
    if lines is None:
        return "例外文件引用的头文件不存在：%s" % rel
    if lineno < 1 or lineno > len(lines):
        return "例外行号越界：%s:%d（文件共 %d 行）" % (rel, lineno, len(lines))
    got = line_anchor(lines[lineno - 1])
    if got != want:
        return ("锚点失效：%s:%d 期望 sha=%s 实际 sha=%s（该行源码已变，"
                "须人工复核后重新登记）源码：%r"
                % (rel, lineno, want, got, lines[lineno - 1].strip()[:120]))
    return None


def _exception_reason(m):
    cls = m.group(4) or ""
    reason = m.group(5) or ""
    return ("[%s] %s" % (cls, reason)).strip()


def load_coverage_exceptions(path, repo=None):
    """-> ({relpath: {lineno: reason}}, 非法/失效行列表, 模块级指令 dict)

    格式（每行一条）：
        cxx14/bitset/bitset.hpp:176 sha=0123456789ab [平台] 理由
    '#' 开头注释；'module-zero-executable-lines: <原因>' 为模块级指令。
    锚点必须与 repo 当前源码对应行匹配，否则记入 bad（门禁 FAIL）。
    """
    out, bad, directives = {}, [], {}
    if not path or not os.path.isfile(path):
        return out, bad, directives
    sources = _SourceCache(repo)

    for raw in open(path, encoding="utf-8", errors="replace"):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        dm = MODULE_DIRECTIVE_RE.match(line)
        if dm:
            directives["module-zero-executable-lines"] = dm.group(1).strip()
            continue
        m = EXC_ENTRY_RE.match(line)
        if not m:
            bad.append(_malformed_exception(line))
            continue
        rel = _exception_rel(m.group(1))
        lineno = int(m.group(2))
        if not repo:
            bad.append("无 --repo，无法校验锚点：%s" % line)
            continue
        err = _anchor_error(rel, lineno, m.group(3), sources.get(rel))
        if err:
            bad.append(err)
            continue
        out.setdefault(rel, {})[lineno] = _exception_reason(m)
    return out, bad, directives


def is_excepted(exceptions, rel, lineno):
    return bool(exceptions) and lineno in exceptions.get(rel, ())


# ---------------------------------------------------------------------------
# 分母/模块归属/聚合
# ---------------------------------------------------------------------------
def classify_file(abs_path, include_root):
    """-> (module, relpath) 或 None（detail/伞头/非公开模块一律不进分母）。"""
    p = os.path.abspath(abs_path).replace("\\", "/")
    root = include_root.replace("\\", "/").rstrip("/") + "/"
    if not p.startswith(root):
        return None
    rel = p[len(root):]
    if INLINE_DETAIL_MARK in ("/" + rel):
        return None
    parts = rel.split("/")
    if len(parts) < 3 or parts[0] != PROF.package:
        return None
    mod = parts[1]
    if mod in UMBRELLA_EXCLUDED:
        return None
    if mod not in PUBLIC_MODULES:
        return None
    if not rel.lower().endswith(PUBLIC_HEADER_EXTS):
        return None
    return mod, rel


def disk_module_headers(repo, module):
    root = os.path.join(repo, "include", PROF.package, module)
    out = []
    for dirpath, dirnames, filenames in os.walk(root):
        rel_dir = os.path.relpath(dirpath, root).replace(os.sep, "/")
        dirnames[:] = sorted(d for d in dirnames if d != "detail")
        if rel_dir == "detail" or "/detail" in ("/" + rel_dir):
            continue
        for fn in sorted(filenames):
            if fn.lower().endswith(PUBLIC_HEADER_EXTS):
                rel = ("%s/%s/%s" % (PROF.package, module, fn)
                       if rel_dir == "." else
                       "%s/%s/%s/%s" % (PROF.package, module, rel_dir, fn))
                out.append(rel)
    return out


def aggregate(files, repo, module=None):
    """按模块聚合 gcov 数据。返回 {module: {rel: {"lines":..., "branches":...}}}"""
    include_root = os.path.join(repo, "include")
    per_module = dict((m, {}) for m in PUBLIC_MODULES)
    for abs_path, cov in files.items():
        hit = classify_file(abs_path, include_root)
        if not hit:
            continue
        mod, rel = hit
        if module and mod != module:
            continue
        per_module[mod][rel] = cov
    return per_module


_COUNT_KEYS = ("line_covered", "line_total", "branch_covered", "branch_total",
               "excepted_lines", "excepted_branches", "eh_bookkeeping_branches",
               "raw_branch_covered", "raw_branch_total")


def _excepted_lines(cov, rel, exceptions):
    """先剔除文档化不可达行（登记在 <module>.coverage-exceptions）。"""
    if not exceptions:
        return set()
    return set(ln for ln in exceptions.get(rel, ()) if ln in cov["lines"])


def _excepted_branch_keys(cov, rel, exc_lines, exceptions):
    """分支：某行被登记为不可达时，该行全部分支一并剔除。"""
    if not exceptions:
        return set()
    return set(k for k in cov["branches"]
               if k[0] in exc_lines or is_excepted(exceptions, rel, k[0]))


def _arm_sort_key(a):
    """臂编号排序键：数字臂在前（按数值），非数字臂按字符串稳定排后。"""
    try:
        return (0, int(a))
    except (TypeError, ValueError):
        return (1, str(a))


def _branch_arms(cov, exc_keys, src_lines):
    """归并模板实例化产生的分支臂。

    v1.3 模板实例化并集归并：同一行上不同 basic block（= 同一条件在
    不同模板实例化下的副本，或 &&/|| 短路块）的分支臂按 arm 编号归并，
    「该 arm 在任一 block 被取到」即算覆盖。否则 18 个模板头里同一
    条件被多实例化会重复计入分母，branch 100% 在数学上不可达。
    v1.4：按「行 × block × 臂序号」归并。gcov/lcov 的 branch 编号是
    该 block 内出现的全局序号（不同实例化的 block 编号不连续、不对齐，
    如 block0={0,2,3}、block1={0,2,4,5}）；v1.3 直接按编号并集会引入
    「单实例化独有编号」的幽灵臂。这里改为：每个 block 内按臂出现顺序
    归一化为序号 0..k-1，再跨 block 按序号并集——语义为「该行第 i 个
    分支方向在任一实例化中被取到即算覆盖」。

    返回 (branch_total, branch_covered, eh_bookkeeping)。
    """
    eh_bookkeep = 0
    per_line_blocks = {}
    for k, t in cov["branches"].items():
        if k in exc_keys:
            continue
        if not is_decision_point(src_lines, k[0]):
            # 普通语句上的编译器 EH 记账边（调用点 landing pad）：不进分母
            eh_bookkeep += 1
            continue
        ln, blk, arm = k
        per_line_blocks.setdefault(ln, {}).setdefault(blk, {})[arm] = t
    arms = {}
    for ln, blocks in per_line_blocks.items():
        positions = {}
        for _blk, arm_map in blocks.items():
            ids = sorted(arm_map, key=_arm_sort_key)
            for pos, aid in enumerate(ids):
                if pos not in positions:
                    positions[pos] = False
                if arm_map[aid] > 0:
                    positions[pos] = True
        arms[ln] = positions
    bt = sum(len(p) for p in arms.values())
    bc = sum(1 for p in arms.values() for v in p.values() if v)
    return bt, bc, eh_bookkeep


# ---------------------------------------------------------------------------
# gcov <= 14 口径归一化：函数签名续行（v1.6）
# ---------------------------------------------------------------------------
# 多行函数定义
#     inline system_clock::time_point
#     system_clock::now() noexcept
#     {
# 在 gcov 15（Linux 基线）下不为「函数名所在续行」产 DA 记录；gcov 14
# （macOS 门禁机 Homebrew g++-14 实测）会为该续行产出 DA:<line>,0，而函数体
# 行正常计数。该续行不含任何语句，不是真实未覆盖代码；若计入分母，任何
# gcov <= 14 的机器都会在同一批签名上假 FAIL。这里统一归一化：**未覆盖**
# 且源码以 throw()/noexcept 结尾、其后（允许空行/注释/构造函数初始化列表）
# 紧跟函数体 `{` 的续行，不计入行分母、也不列入未覆盖清单。真实未覆盖的
# 函数仍会因函数体行未覆盖而 FAIL，故不降低门禁强度。
_SIGNATURE_TAIL_RE = re.compile(r"(?:throw\s*\(\s*\)|noexcept)\s*$")


def _strip_line_comment(text):
    """去掉行尾 // 注释（仅用于签名归一化的文本判定）。"""
    idx = text.find("//")
    return text[:idx] if idx >= 0 else text


def _function_body_follows(lines, lineno):
    """lineno 的续行之后是否紧跟函数体 `{`（可跨初始化列表/注释/空行）。"""
    i = lineno  # lines 0-based：行号 lineno 的下一行下标即 lineno
    while i < len(lines):
        text = _strip_line_comment(lines[i]).strip()
        i += 1
        if not text:
            continue
        if text.startswith("{"):
            return True
        if text.startswith((":", ",")):
            if "{" in text:
                return True
            continue
        return False
    return False


def signature_continuation_lines(cov, src_lines):
    """返回「未覆盖的函数签名续行」行号集合（gcov<=14 归一化，见上）。"""
    out = set()
    if not src_lines:
        return out
    for lineno, count in cov.get("lines", {}).items():
        if count > 0 or lineno < 1 or lineno > len(src_lines):
            continue
        text = _strip_line_comment(src_lines[lineno - 1]).strip()
        if _SIGNATURE_TAIL_RE.search(text) and \
                _function_body_follows(src_lines, lineno):
            out.add(lineno)
    return out


def _file_stats(rel, cov, exceptions, repo):
    """单个头文件的覆盖率统计（含例外剔除与分支臂归并）。"""
    src_lines = read_source(repo, rel)
    sig_lines = signature_continuation_lines(cov, src_lines)
    exc_lines = _excepted_lines(cov, rel, exceptions)
    exc_keys = _excepted_branch_keys(cov, rel, exc_lines, exceptions)
    retired = exc_lines | sig_lines
    bt, bc, eh_bookkeep = _branch_arms(cov, exc_keys, src_lines)
    return {
        "line_covered": sum(1 for ln, c in cov["lines"].items()
                            if c > 0 and ln not in retired),
        "line_total": len(cov["lines"]) - len(retired),
        "branch_covered": bc, "branch_total": bt,
        "excepted_lines": len(exc_lines), "excepted_branches": len(exc_keys),
        "eh_bookkeeping_branches": eh_bookkeep,
        "raw_branch_covered": sum(1 for t in cov["branches"].values() if t > 0),
        "raw_branch_total": len(cov["branches"]),
    }


def _nodata_row(rel):
    return {"file": rel, "line_covered": 0, "line_total": 0,
            "branch_covered": 0, "branch_total": 0, "has_data": False}


def _summary_row(rel, stats):
    return {"file": rel, "line_covered": stats["line_covered"],
            "line_total": stats["line_total"],
            "branch_covered": stats["branch_covered"],
            "branch_total": stats["branch_total"], "has_data": True}


def _module_summary(headers, files, repo, exceptions):
    totals = dict((key, 0) for key in _COUNT_KEYS)
    file_rows = []
    nodata = []
    for rel in headers:
        cov = files.get(rel)
        if not cov or not cov["lines"]:
            nodata.append(rel)
            file_rows.append(_nodata_row(rel))
            continue
        stats = _file_stats(rel, cov, exceptions, repo)
        for key in _COUNT_KEYS:
            totals[key] += stats[key]
        file_rows.append(_summary_row(rel, stats))
    totals["files"] = file_rows
    totals["nodata_headers"] = nodata
    totals["disk_headers"] = len(headers)
    totals["data_headers"] = len(headers) - len(nodata)
    return totals


def summarize(per_module, repo, platform, exceptions=None):
    """-> {module: {line_covered, line_total, branch_covered, branch_total,
                   files: [...], nodata_headers: [...]}}"""
    out = {}
    for mod in PUBLIC_MODULES:
        out[mod] = _module_summary(
            disk_module_headers(repo, mod), per_module.get(mod, {}), repo,
            exceptions)
    return out


def pct(covered, total):
    if total <= 0:
        return 0.0
    return 100.0 * covered / total


# ---------------------------------------------------------------------------
# 未覆盖清单
# ---------------------------------------------------------------------------
def read_source(repo, rel):
    path = os.path.join(repo, "include", rel)
    if not os.path.isfile(path):
        return None
    return open(path, encoding="utf-8", errors="replace").read().splitlines()


def snippet(lines, lineno):
    if lines is None or lineno < 1 or lineno > len(lines):
        return ""
    text = lines[lineno - 1].strip()
    if len(text) > 160:
        text = text[:157] + "..."
    return text


# ---------------------------------------------------------------------------
# 分支口径：只统计「控制流决策点」上的分支（v1.5）
# ---------------------------------------------------------------------------
# 背景：gcov 在含调用/构造/析构的普通语句（`new T(...)`、`f(...)`、赋值右侧
# 调用等）上也会生成分支臂：正常落板臂 + 异常落板（landing pad）臂。异常臂在
# -O0 下永远 taken=0（除非真的抛异常），而 `geninfo --filter exception` 只剔除
# gcov 标记 `throw:true` 的臂——调用点 EH 臂不带该标记，于是残留在分支分母里，
# 造成「行为测试全绿但分支覆盖率永远 <100%」。这不是测试缺口（只有
# std::bad_alloc 之类异常才可达），因此口径明确为：
#   分支分母 = 控制流决策点（if/for/while/switch/case/catch/?:/&&/||）上的臂；
#   普通语句上的分支臂 = 编译器 EH 记账，不计入分母，数量在报表/JSON 单列。
# 该口径同时适用于 lcov 与 gcov 两个后端（两者都从同一份 gcov 计数而来）。
_DECISION_RE = re.compile(
    r"\b(if|for|while|switch|catch)\s*\("
    r"|\bcase\b|\bdefault\s*:"
    r"|(?<!\?)\?[^:;]*:(?!:)|&&|\|\|")

_STMT_TEXT_CACHE = {}


def _statement_text(lines, lineno):
    """把 lineno 所在语句拼成一行：向前回溯到上一条 `;`/`{`/`}`，向后到语句终止。"""
    key = (tuple(lines), lineno)
    cached = _STMT_TEXT_CACHE.get(key)
    if cached is not None:
        return cached
    start = lineno - 1
    i = start
    while i > 0:
        prev = lines[i - 1].strip()
        if prev.endswith((";", "{", "}")):
            break
        i -= 1
        start = i
    parts = []
    j = max(start, lineno - 1)
    while j < len(lines):
        line = lines[j].strip()
        parts.append(line)
        if line.endswith((";", "{", "}")):
            break
        j += 1
    text = " ".join(parts)
    _STMT_TEXT_CACHE[key] = text
    return text


def is_decision_point(lines, lineno):
    """该行所在语句是否为控制流决策点（决定其分支臂是否计入分母）。"""
    if lines is None or lineno < 1 or lineno > len(lines):
        return False
    text = _statement_text(lines, lineno).lstrip()
    if text.startswith("#"):
        return False
    code = text.split("//")[0]
    return bool(_DECISION_RE.search(code))


def iter_uncovered(per_module, summary, repo, module, exceptions=None):
    """逐条产出模块的未覆盖项 (rel, lineno, kind, lines)。

    kind：nodata（整个头文件无覆盖率数据，lineno=0）/ line / "branch b/n"；
    统一 uncovered_items 与 uncovered_structured 两个视图的判定口径
    （has_data、is_excepted、is_decision_point 只此一处）。
    """
    cov_mod = per_module.get(module, {})
    for row in sorted(summary[module]["files"], key=lambda r: r["file"]):
        rel = row["file"]
        if not row["has_data"]:
            yield rel, 0, "nodata", None
            continue
        cov = cov_mod.get(rel)
        if cov is None:
            continue
        lines = read_source(repo, rel)
        sig_lines = signature_continuation_lines(cov, lines)
        for lineno in sorted(cov["lines"]):
            if cov["lines"][lineno] <= 0 and \
                    not is_excepted(exceptions, rel, lineno) and \
                    lineno not in sig_lines:
                yield rel, lineno, "line", lines
        for (lineno, block, branch), taken in sorted(cov["branches"].items()):
            if taken <= 0 and not is_excepted(exceptions, rel, lineno) and \
                    is_decision_point(lines, lineno):
                yield rel, lineno, "branch %s/%s" % (block, branch), lines


def uncovered_items(per_module, summary, repo, module, max_items, exceptions=None):
    """返回 [(file:line, kind, snippet)]；kind=line/uncovered-branch。"""
    if summary[module]["line_total"] == 0:
        return [("", "无覆盖率数据",
                 "模块 %d 个公开头文件均未被任何测试 TU 编译/实例化" %
                 summary[module]["disk_headers"])]
    items = []
    for rel, lineno, kind, lines in iter_uncovered(
            per_module, summary, repo, module, exceptions):
        if kind == "nodata":
            items.append((rel, "无覆盖率数据（该头文件未被任何测试 TU 编译/实例化）",
                          ""))
        else:
            items.append(("%s:%d" % (rel, lineno), kind, snippet(lines, lineno)))
    if max_items and len(items) > max_items:
        items = items[:max_items] + [("...", "%d 条未覆盖项被截断" %
                                      (len(items) - max_items), "")]
    return items



def uncovered_structured(per_module, summary, repo, module, exceptions=None):
    """结构化未覆盖清单（JSON 用；例外锚点迁移脚本消费）。

    -> [{"file","line","kind","snippet"}]；kind=line/uncovered-branch/nodata。
    """
    out = []
    for rel, lineno, kind, lines in iter_uncovered(
            per_module, summary, repo, module, exceptions):
        out.append({"file": rel, "line": lineno, "kind": kind,
                    "snippet": snippet(lines, lineno) if lines else ""})
    return out


# ---------------------------------------------------------------------------
# 主流程
# ---------------------------------------------------------------------------
def _build_parser():
    ap = argparse.ArgumentParser(
        description="公开接口覆盖率报表/门禁（Phase 0 测试重写，task-45）")
    ap.add_argument("--repo", default=".", help="源码根（默认 .；新布局仓库根）")
    ap.add_argument("--build-dir", default="",
                    help="覆盖率构建目录（--info 复用时可不给）")
    ap.add_argument("--format", choices=["text", "json"], default="text")
    ap.add_argument("--gate", action="store_true",
                    help="门禁：目标模块 line/branch 未达 100%% 或零数据 → 退出 1")
    ap.add_argument("--module", default="",
                    help="只判某个模块（模块任务自查；不跑全库）")
    ap.add_argument("--platform", default="auto",
                    choices=["auto", "linux", "windows", "macos"],
                    help="平台口径校验（默认 auto=本机；数据只能本机采集）")
    ap.add_argument("--backend", choices=["auto", "lcov", "gcov"], default="auto")
    ap.add_argument("--info", default="",
                    help="复用已有 lcov .info（跳采集；调试/快跑）")
    ap.add_argument("--max-items", type=int, default=200,
                    help="未覆盖清单最多打印条数（0=不限；默认 200）")
    ap.add_argument("--exceptions", default="",
                    help="覆盖率例外登记文件（文档化不可达分支；默认在 --module "
                         "模式下自动读 <repo>/docs/test-contract/"
                         "<module>.coverage-exceptions）")
    ap.add_argument("--no-exceptions", action="store_true",
                    help="不加载任何例外登记（迁移/审计用：拿原始未覆盖清单）")
    ap.add_argument("--verbose", action="store_true")
    return ap


def _validate_args(args, build_dir):
    """校验参数/环境；返回平台名。"""
    if not args.info and not args.build_dir:
        die("必须给 --build-dir 或 --info")
    if build_dir and not os.path.isdir(build_dir):
        die("--build-dir 不存在：%s" % build_dir)
    platform = detect_platform(args.platform)
    if args.module and args.module not in PUBLIC_MODULES:
        die("--module 必须是 17 个公开模块之一：%s" % " ".join(PUBLIC_MODULES))
    return platform


def _capture_backend(args, repo, build_dir):
    """采集覆盖率数据；返回 (files, backend)。"""
    if args.info:
        if not os.path.isfile(args.info):
            die("--info 文件不存在：%s" % args.info)
        return parse_info(args.info), "lcov(info)"
    files = None
    backend = ""
    if args.backend in ("auto", "lcov"):
        info_path = os.path.join(build_dir, "coverage.info")
        if capture_lcov(repo, build_dir, info_path, args.verbose):
            files = parse_info(info_path)
            backend = "lcov"
        elif args.backend == "lcov":
            die("lcov 后端不可用（geninfo 未装/采集失败）；可改用 --backend gcov")
    if files is None and args.backend in ("auto", "gcov"):
        files = capture_gcov(build_dir, args.verbose)
        if files is None:
            die("gcov 未安装，且 lcov 后端不可用")
        backend = "gcov"
    if files is None:
        die("无法采集覆盖率数据")
    return files, backend


def _exception_file(repo, module):
    return os.path.join(repo, PROF.contract("%s.coverage-exceptions" % module))


def _load_one_exception_file(cand, repo, verbose, quiet=False):
    """读单份 .coverage-exceptions：有不可解析行即 die；非 quiet 时报告条数。"""
    exc, bad, directives = load_coverage_exceptions(cand, repo)
    if bad:
        die("--exceptions 有 %d 行无法解析：%s（%s）" %
            (len(bad), "；".join(bad[:3]), cand))
    if verbose and not quiet:
        print("[coverage] 例外登记：%s（%d 条）" %
              (cand, sum(len(v) for v in exc.values())))
    return exc, directives


def _load_module_exceptions(repo, module, verbose):
    cand = _exception_file(repo, module)
    if not os.path.isfile(cand):
        return {}, {}
    return _load_one_exception_file(cand, repo, verbose)


def _load_full_exceptions(repo, verbose):
    """[F5 修复] 全库模式按 17 个公开模块合并加载全部例外文件与指令。

    全库门禁（无 --module）此前完全不加载任何 .coverage-exceptions，导致
    「已登记例外仍计入分母」→ 13+ 模块假 FAIL。
    """
    merged = {}
    directive_modules = set()
    directives = {}
    for mod in PUBLIC_MODULES:
        cand = _exception_file(repo, mod)
        if not os.path.isfile(cand):
            continue
        exc, d = _load_one_exception_file(cand, repo, verbose)
        merged.update(exc)
        if d.get("module-zero-executable-lines"):
            directive_modules.add(mod)
        directives.update(d)
    directives["_directive_modules"] = directive_modules
    return merged, directives


def _load_exceptions(args, repo):
    """按 --exceptions/--module/全库 选择例外登记；返回 (exceptions, directives)。"""
    if args.no_exceptions:
        return {}, {}
    if args.exceptions:
        return _load_one_exception_file(args.exceptions, repo, args.verbose)
    if args.module:
        return _load_module_exceptions(repo, args.module, args.verbose)
    return _load_full_exceptions(repo, args.verbose)


def _vacuum_modules(args, directives, repo):
    """模块级指令：公开头全部为聚合头（仅 include/using，0 可执行行）时，
    覆盖率分母天然为 0。这类模块按「真空 100%」判定，但必须同时满足：
      ① 例外文件里显式登记 module-zero-executable-lines: <原因>
      ② 该模块确实交付了测试（tests/unit/<模块>/*_test.cpp ≥1）
    否则视为"测试未交付"，仍然 FAIL。
    """
    if args.module:
        candidates = ([args.module]
                      if directives.get("module-zero-executable-lines") else [])
    else:
        registered = directives.get("_directive_modules", ())
        candidates = (sorted(registered)
                      if isinstance(registered, (set, list)) else [])
    return set(mod for mod in candidates
               if check_module_zero_executable(repo, mod))


def _collect_summaries(args, files, repo, platform, exceptions):
    """v8.3 收口：全库模式逐模块 aggregate + 逐模块例外（与 --module 同路径）。

    全库模式此前把 17 个模块的例外合并成一个 dict 后一次性 summarize，导致
    「某模块的例外被另一模块的文件覆盖/统计口径漂移」，出现同一份 gcov 数据
    在 --module X 下 PASS、全库模式 FAIL 的不一致；逐模块汇总保证两种入口
    判定一致。
    """
    if args.module:
        per_module = aggregate(files, repo, args.module)
        return per_module, summarize(per_module, repo, platform, exceptions)
    per_module = aggregate(files, repo, None)
    summary = {}
    for mod in PUBLIC_MODULES:
        pm = aggregate(files, repo, mod)
        exc = {}
        cand = _exception_file(repo, mod)
        if not args.no_exceptions and os.path.isfile(cand):
            exc, _d = _load_one_exception_file(cand, repo, args.verbose,
                                               quiet=True)
        summary[mod] = summarize(pm, repo, platform, exc)[mod]
    return per_module, summary


def _json_payload(platform, backend, build_dir, modules, summary, per_module,
                  repo, exceptions):
    payload = {
        "platform": platform,
        "backend": backend,
        "build_dir": build_dir,
        "modules": {},
    }
    for mod in modules:
        s = summary[mod]
        payload["modules"][mod] = {
            "line": {"covered": s["line_covered"], "total": s["line_total"],
                     "percent": round(pct(s["line_covered"],
                                          s["line_total"]), 2)},
            "branch": {"covered": s["branch_covered"],
                       "total": s["branch_total"],
                       "percent": round(pct(s["branch_covered"],
                                            s["branch_total"]), 2)},
            "disk_headers": s["disk_headers"],
            "data_headers": s["data_headers"],
            "excepted_lines": s["excepted_lines"],
            "excepted_branches": s["excepted_branches"],
            "raw_branch_covered": s["raw_branch_covered"],
            "raw_branch_total": s["raw_branch_total"],
            "eh_bookkeeping_branches": s["eh_bookkeeping_branches"],
            "files": s["files"],
            "uncovered": uncovered_structured(per_module, summary, repo, mod,
                                              exceptions),
        }
    return payload


_HEADER_FMT = "  %-12s %8s %10s %10s %10s"
_ROW_FMT = "  %-12s %7.1f%% %10s %9.1f%% %10s%s"
_TOTAL_FMT = "  %-12s %7.1f%% %10s %9.1f%% %10s"


def _module_note(s, mod, vacuum_modules):
    """text 报表行尾注记：聚合头/无数据/部分头文件有数据。"""
    if s["line_total"] == 0 and mod in vacuum_modules:
        return "  <- 聚合头（0 可执行行，已登记；测试已交付）"
    if s["line_total"] == 0:
        return "  <- 无覆盖率数据"
    if s["data_headers"] < s["disk_headers"]:
        return "  <- 头文件有数据 %d/%d" % (s["data_headers"],
                                            s["disk_headers"])
    return ""


def _print_text_report(platform, backend, build_dir, modules, summary,
                       vacuum_modules, exceptions, single_module):
    """---- 输出：text 表 ----"""
    print("== 公开接口覆盖率（platform=%s, backend=%s）" %
          (platform, backend))
    print("   build: %s" % build_dir)
    print("   口径：include/cxx14/<模块>/**（排除 detail/ 与伞头；"
          "gcov 只统计本平台编译过的行/分支；异常边/文档化不可达已剔除）")
    if exceptions:
        total = sum(len(v) for v in exceptions.values())
        print("   例外登记：%d 条（已从分母剔除）" % total)
    print("")
    header = _HEADER_FMT % ("模块", "line%", "lines", "branch%", "branches")
    print(header)
    print("  " + "-" * (len(header) - 2))
    for mod in modules:
        s = summary[mod]
        print(_ROW_FMT % (
            mod, pct(s["line_covered"], s["line_total"]),
            "%d/%d" % (s["line_covered"], s["line_total"]),
            pct(s["branch_covered"], s["branch_total"]),
            "%d/%d" % (s["branch_covered"], s["branch_total"]),
            _module_note(s, mod, vacuum_modules)))
    if not single_module:
        lc = sum(summary[m]["line_covered"] for m in modules)
        lt = sum(summary[m]["line_total"] for m in modules)
        bc = sum(summary[m]["branch_covered"] for m in modules)
        bt = sum(summary[m]["branch_total"] for m in modules)
        print("  " + "-" * (len(header) - 2))
        print(_TOTAL_FMT % (
            "合计", pct(lc, lt), "%d/%d" % (lc, lt),
            pct(bc, bt), "%d/%d" % (bc, bt)))
    print("")


def _gate_failures(modules, summary, vacuum_modules):
    failed = []
    for mod in modules:
        s = summary[mod]
        if mod in vacuum_modules:
            continue
        if s["line_total"] == 0:
            failed.append((mod, "无覆盖率数据（模块测试尚未交付/未构建）"))
        elif s["line_covered"] < s["line_total"]:
            failed.append((mod, "line %.2f%% < 100%%（%d/%d）" % (
                pct(s["line_covered"], s["line_total"]),
                s["line_covered"], s["line_total"])))
        elif s["branch_covered"] < s["branch_total"]:
            failed.append((mod, "branch %.2f%% < 100%%（%d/%d）" % (
                pct(s["branch_covered"], s["branch_total"]),
                s["branch_covered"], s["branch_total"])))
    return failed


def _print_gate_failure(failed, per_module, summary, repo, args, exceptions):
    print("== 未覆盖清单 ==")
    for mod, why in failed:
        print("")
        print("-- %s：%s" % (mod, why))
        for loc, kind, snip in uncovered_items(
                per_module, summary, repo, mod, args.max_items,
                exceptions):
            print("  %-60s [%s] %s" % (loc, kind, snip))
    print("")
    print("覆盖率门禁 FAIL：%d 个模块未达 100%%（%s）" %
          (len(failed), "；".join("%s(%s)" % (m, w)
                                  for m, w in failed[:8])))
    if len(failed) > 8:
        print("  ... 其余 %d 个模块同上" % (len(failed) - 8))


def _print_gate_pass(modules, vacuum_modules):
    extra = ""
    if vacuum_modules:
        extra = "；聚合头模块（0 可执行行，已登记）：%s" % " ".join(
            sorted(vacuum_modules))
    print("覆盖率门禁 PASS：%d 个模块 line/branch 均 100%%%s" %
          (len(modules), extra))


def _finish_gate(args, modules, summary, vacuum_modules, per_module, repo,
                 exceptions):
    """---- gate ----；返回进程退出码。"""
    failed = _gate_failures(modules, summary, vacuum_modules)
    if failed and args.gate:
        _print_gate_failure(failed, per_module, summary, repo, args, exceptions)
        return 1
    if args.gate:
        _print_gate_pass(modules, vacuum_modules)
    elif failed and args.format != "json":
        print("（未加 --gate；以上 %d 个模块未达 100%%，仅报表）" % len(failed))
    return 0


def main():
    configure_stdio()
    args = _build_parser().parse_args()
    repo = os.path.abspath(args.repo)
    build_dir = os.path.abspath(args.build_dir) if args.build_dir else ""
    platform = _validate_args(args, build_dir)
    files, backend = _capture_backend(args, repo, build_dir)
    exceptions, directives = _load_exceptions(args, repo)
    vacuum_modules = _vacuum_modules(args, directives, repo)
    per_module, summary = _collect_summaries(args, files, repo, platform,
                                             exceptions)
    modules = [args.module] if args.module else list(PUBLIC_MODULES)
    if args.format == "json":
        payload = _json_payload(platform, backend, build_dir, modules, summary,
                                per_module, repo, exceptions)
        print(json.dumps(payload, ensure_ascii=False, indent=2))
    else:
        _print_text_report(platform, backend, build_dir, modules, summary,
                           vacuum_modules, exceptions, bool(args.module))
    return _finish_gate(args, modules, summary, vacuum_modules, per_module,
                        repo, exceptions)


if __name__ == "__main__":
    sys.exit(main())
