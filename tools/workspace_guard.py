#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""workspace_guard.py —— 宪法规则 1（工作区合规）执行门禁。

规则 1：合法工作区由 `--workspace-root` / 环境变量 `CXX14_WORKSPACE_ROOT` 指定；
缺省取仓库根的**父目录**（同目录下的兄弟 worktree 均视为合法）。代码、
测试、探针、报告不得写到 /tmp（沙箱例外条款仅允许"只读 home 的 agent"在 /tmp
做临时副本，且必须尽快以 patch/报告交付、不得把 /tmp 路径固化进仓库）。

本工具检查（--gate 时任一 FAIL 即退出码 1）：
  1. git 跟踪路径安全：不得绝对路径 / 含 `..` / 指到仓库外；工作区内的符号链接
     不得逃逸仓库根。
  2. git worktree 合规：所有 worktree 必须位于工作区根之下；
     在沙箱副本（仓库根本身位于 /tmp）中降级为 WARN，不误伤沙箱交付模式。
  3. 源码内 /tmp 绝对路径引用：include/**、tests/**、src/cross/** 与
     CMake/构建脚本零容忍（防止把 /tmp 路径写进代码/测试/构建）；
     tools/** 的 CLI 文档/默认输出目录按已知基线项 R17 记为 WARN。
  4. docs/**、reports/** 中的 /tmp 引用：默认 WARN 并输出迁移清单
     （--strict-docs 升级为 FAIL；历史遗留迁移完成后应在 CI 打开）。

辅助模式：
  --scan-tmp    盘点 /tmp 下未迁移交付物（*.patch/*.diff/fix_*.md）与源码副本、
                构建副本，结合 git worktree list 标注是否仍被活跃 sandbox 使用；
                仅报告，不删除（删除动作由 lead 在确认无 in-flight agent 后执行）。
  --selftest    内置合成用例自检检测逻辑（不依赖真实仓库），供 ctest 门禁注册。
"""
from __future__ import print_function

import argparse
import os
import re
import subprocess
import sys
import tempfile

# 工作区根：运行时由 --workspace-root / CXX14_WORKSPACE_ROOT / 仓库根父目录确定
WORKSPACE_ROOT = None

def default_workspace_root(repo_root):
    """缺省工作区根 = 所有 git worktree 的公共父目录（回退：仓库根父目录）。

    多 worktree 协作时（如 main-project/cxx14-on-cxx98 + main-project/_wt/*），
    以「所有 worktree 路径的公共祖先」为工作区根，避免把兄弟 worktree 误判为
    「逃出工作区」。单 worktree 时等价于仓库根父目录（历史行为）。
    """
    abs_repo = os.path.abspath(repo_root)
    rc, out = _run(["git", "-C", abs_repo, "worktree", "list", "--porcelain"])
    paths = []
    if rc == 0:
        for line in out.splitlines():
            if line.startswith("worktree "):
                paths.append(os.path.abspath(line[len("worktree "):].strip()))
    if paths:
        common = os.path.commonpath(paths)
        # 公共路径若是某个 worktree 本身（单 worktree），退化为其父目录
        if any(p == common for p in paths):
            common = os.path.dirname(common)
        return os.path.normpath(common or os.sep)
    return os.path.normpath(os.path.dirname(abs_repo) or os.sep)
TMP_REF_RE = re.compile(r"(?<![\w.])/tmp/")
CMPL_FILE_RE = re.compile(r"(?<![\w.])/tmp/")

# 生成器/二进制扩展名单（不做内容扫描）
BINARY_EXT = set([".png", ".jpg", ".jpeg", ".gif", ".ico", ".pdf", ".zip",
                  ".gz", ".xz", ".o", ".a", ".so", ".gcda", ".gcno"])


def _run(args, cwd=None):
    try:
        out = subprocess.check_output(args, cwd=cwd, stderr=subprocess.STDOUT)
        return 0, out.decode("utf-8", "replace")
    except subprocess.CalledProcessError as exc:
        return exc.returncode, exc.output.decode("utf-8", "replace")
    except OSError as exc:
        return 127, str(exc)


def repo_toplevel(src_dir):
    """返回 git 工作树根；非 git 工作树（源码分发 tar 包 / 矩阵副本）返回 None。

    语义：workspace_guard 校验的是「git 工作区卫生」（跟踪路径安全、worktree 位置、
    /tmp 引用）。源码分发副本没有 .git，上述检查不适用——按 N/A 显式报告并退出 0，
    由 run_all 的 N/A 解析口径记录（不是放行：CI 的 git 工作树上仍必须真跑）。
    """
    rc, out = _run(["git", "-C", src_dir, "rev-parse", "--show-toplevel"])
    if rc != 0:
        return None
    return os.path.normpath(out.strip())


def tracked_files(root):
    rc, out = _run(["git", "-C", root, "ls-files", "-z"])
    if rc != 0:
        raise SystemExit("workspace_guard: git ls-files failed: %s" % out.strip())
    return [p for p in out.split("\0") if p]


def read_text(path):
    try:
        with open(path, "rb") as handle:
            data = handle.read()
        if b"\0" in data[:4096]:
            return None
        return data.decode("utf-8", "replace")
    except (IOError, OSError):
        return None


def check_paths(root, files):
    """返回 [(kind, detail)] 违规列表：跟踪路径绝对化/越界/符号链接逃逸。"""
    bad = []
    real_root = os.path.realpath(root)
    for rel in files:
        if os.path.isabs(rel) or ".." in rel.split("/"):
            bad.append(("path", "%s（绝对路径或 .. 越界）" % rel))
            continue
        full = os.path.join(root, rel)
        if not os.path.lexists(full):
            continue
        if os.path.islink(full):
            target = os.path.realpath(full)
            if target != real_root and not target.startswith(real_root + os.sep):
                bad.append(("symlink", "%s -> %s（符号链接逃出仓库）" % (rel, target)))
    return bad


C_EXTS = set([".h", ".hpp", ".hh", ".hxx", ".c", ".cc", ".cpp", ".cxx",
               ".inl", ".ipp"])
HASH_EXTS = set([".py", ".sh", ".cmake", ".toml", ".json", ".yml", ".yaml"])


def strip_c_comments(text):
    """去掉 //、/* */ 注释，保留字符串/字符字面量（字面量里的 /tmp 仍会被判违规）。"""
    out = []
    i, n, state = 0, len(text), "code"
    while i < n:
        ch = text[i]
        if state == "code":
            if text.startswith("//", i):
                state = "line"
                i += 2
            elif text.startswith("/*", i):
                state = "block"
                i += 2
            elif ch in ('"', "'"):
                state = "str" if ch == '"' else "char"
                out.append(ch)
                i += 1
            else:
                out.append(ch)
                i += 1
        elif state == "line":
            if ch == "\n":
                state = "code"
                out.append(ch)
            i += 1
        elif state == "block":
            if text.startswith("*/", i):
                state = "code"
                i += 2
            else:
                i += 1
        else:
            quote = '"' if state == "str" else "'"
            if ch == "\\":
                out.append(text[i:i + 2])
                i += 2
            elif ch == quote:
                state = "code"
                out.append(ch)
                i += 1
            else:
                out.append(ch)
                i += 1
    return "".join(out)


def strip_hash_comments(text):
    return "\n".join(line.split("#", 1)[0] for line in text.splitlines())


def is_code_file(rel):
    name = rel.rsplit("/", 1)[-1]
    ext = os.path.splitext(name)[1].lower()
    return ext in C_EXTS or ext in HASH_EXTS or name == "CMakeLists.txt"


def scan_refs(root, files):
    """扫描 /tmp/ 引用。返回 (hard, warn, docs_warn, skipped_third_party)。

    判定：
      - 注释/文档里的 /tmp 引用不算"写代码到 /tmp"，记 WARN（迁移待办）；
      - 代码/CMake 的**非注释**行出现 /tmp → 视位置：include|tests|cross 与
        CMake 为 FAIL；src/tools 及其它顶层工具/配置为 WARN（基线项 R17）。
      - third_party/（vendored 上游）整体跳过。
    """
    hard, warn, docs = [], [], []
    skipped = 0
    for rel in files:
        ext = os.path.splitext(rel)[1].lower()
        if ext in BINARY_EXT:
            continue
        if rel.startswith("third_party/") or rel == "tools/workspace_guard.py":
            # vendored 上游 + 本工具自身：前者自带 /tmp 用例，后者文档必须说明
            # 规则的 /tmp 例外语义，均不参与引用扫描。
            skipped += 1
            continue
        text = read_text(os.path.join(root, rel))
        if text is None or "/tmp/" not in text:
            continue
        if is_code_file(rel):
            name = rel.rsplit("/", 1)[-1]
            if os.path.splitext(name)[1].lower() in HASH_EXTS or name == "CMakeLists.txt":
                body = strip_hash_comments(text)
            else:
                body = strip_c_comments(text)
            code_hits = [i + 1 for i, line in enumerate(body.splitlines())
                         if TMP_REF_RE.search(line)]
            cmt_hits = [i + 1 for i, line in enumerate(text.splitlines())
                        if TMP_REF_RE.search(line)]
            if code_hits:
                item = "%s:%s" % (rel, ",".join(str(n) for n in code_hits))
                if (name == "CMakeLists.txt"
                        or rel.startswith(("include/", "tests/",
                                           "src/cross/"))):
                    hard.append(item)
                else:
                    warn.append(item)
            elif cmt_hits:
                item = "%s:%s" % (rel, ",".join(str(n) for n in cmt_hits))
                warn.append(item)
        elif rel.startswith("docs/") or rel.startswith("reports/"):
            hits = [i + 1 for i, line in enumerate(text.splitlines())
                    if TMP_REF_RE.search(line)]
            if hits:
                docs.append("%s:%s" % (rel, ",".join(str(n) for n in hits)))
        else:
            hits = [i + 1 for i, line in enumerate(text.splitlines())
                    if TMP_REF_RE.search(line)]
            if hits:
                warn.append("%s:%s" % (rel, ",".join(str(n) for n in hits)))
    return hard, warn, docs, skipped


def check_worktrees(root):
    """返回 (hard, warn, entries)。硬规则：worktree 必须在桌面/tmp 工作区下。"""
    rc, out = _run(["git", "-C", root, "worktree", "list", "--porcelain"])
    if rc != 0:
        return [("worktree", "git worktree list 失败：%s" % out.strip())], [], []
    entries = []
    for block in out.split("\n\n"):
        path = None
        for line in block.splitlines():
            if line.startswith("worktree "):
                path = line[len("worktree "):].strip()
                break
        if path:
            entries.append(os.path.normpath(path))
    sandbox = os.path.normpath(root).startswith("/tmp/")
    hard, warn = [], []
    for path in entries:
        if path.startswith(WORKSPACE_ROOT + os.sep) or path == WORKSPACE_ROOT:
            continue
        if sandbox and (path == os.path.normpath(root)
                        or path.startswith(os.path.normpath(root) + os.sep)):
            warn.append("%s（沙箱副本 worktree；规则 1 沙箱例外条款，交付后应清理）" % path)
        else:
            hard.append(("worktree", "%s（worktree 逃出工作区 %s）" % (path, WORKSPACE_ROOT)))
    return hard, warn, entries


def dir_size(path):
    total = 0
    for base, _dirs, names in os.walk(path):
        for name in names:
            try:
                total += os.path.getsize(os.path.join(base, name))
            except OSError:
                pass
    return total


def fmt_size(num):
    for unit in ("B", "K", "M", "G"):
        if num < 1024 or unit == "G":
            return "%.1f%s" % (num, unit)
        num /= 1024.0
    return "%.1fG" % num


def scan_tmp(root, worktrees):
    """盘点 /tmp 未迁移交付物/源码副本/构建副本（只报告）。返回条目列表。"""
    active_prefixes = [w for w in worktrees if w.startswith("/tmp/")]
    entries = []

    def add(kind, path):
        size = dir_size(path) if os.path.isdir(path) else (
            os.path.getsize(path) if os.path.isfile(path) else 0)
        active = any(path.startswith(pref + os.sep) or path == pref
                     for pref in active_prefixes)
        entries.append({"kind": kind, "path": path, "size": size,
                        "active": active})

    for base, dirs, names in os.walk("/tmp"):
        depth = base[len("/tmp"):].count(os.sep)
        if depth >= 4:
            dirs[:] = []
        for name in names:
            if name.endswith((".patch", ".diff")) or name.startswith("fix_"):
                full = os.path.join(base, name)
                if base == "/tmp" or depth <= 3:
                    add("deliverable", full)
        for name in list(dirs):
            full = os.path.join(base, name)
            if depth >= 3:
                continue
            if name == "src" and depth >= 1:
                add("src-copy", full)
                dirs.remove(name)
            elif name in ("build", "build-cov", "build-tsan", "build-asan",
                          "build-ubsan") and depth >= 1:
                add("build-copy", full)
                dirs.remove(name)
    entries.sort(key=lambda e: -e["size"])
    return entries


# --------------------------------------------------------------------------
# selftest：合成用例验证检测逻辑（不依赖真实仓库）
# --------------------------------------------------------------------------
def selftest():
    ok = True

    def expect(name, cond):
        nonlocal ok
        if cond:
            print("[selftest] PASS %s" % name)
        else:
            print("[selftest] FAIL %s" % name)
            ok = False

    expect("tmp-ref-detect",
           bool(TMP_REF_RE.search("g++ /tmp/foo.cpp -o /tmp/foo")) and
           not TMP_REF_RE.search("std::tmp/foo") and
           not TMP_REF_RE.search("mytmp/foo"))
    # Windows 适配（task-55）：ntpath 对 "/a/b" 这类无盘符路径的 normpath/
    # isabs 与 POSIX 不同 → 断言必须用与实现相同的规范化口径，不能拿字面量比。
    _probe_repo = os.path.join(os.sep, "a", "b", "repo")
    expect("workspace-root-default",
           default_workspace_root(_probe_repo) ==
           os.path.normpath(os.path.dirname(os.path.abspath(_probe_repo))))
    expect("workspace-root-norm",
           os.path.normpath(os.path.join(os.sep, "a", "b", "..", "c")) ==
           os.path.normpath(os.path.join(os.sep, "a", "c")))

    with tempfile.TemporaryDirectory() as tmp:
        root = os.path.join(tmp, "repo")
        os.makedirs(os.path.join(root, "tests"))
        os.makedirs(os.path.join(root, "docs"))
        with open(os.path.join(root, "tests", "bad_test.cpp"), "w") as fh:
            fh.write("// /tmp/leak\nint x;\n")
        with open(os.path.join(root, "tests", "clean_test.cpp"), "w") as fh:
            fh.write("int x;\n")
        with open(os.path.join(root, "docs", "note.md"), "w") as fh:
            fh.write("来自 /tmp/scratch 的报告\n")
        files = ["tests/bad_test.cpp", "tests/clean_test.cpp",
                 "docs/note.md"]
        with open(os.path.join(root, "tests", "code_bad.cpp"), "w") as fh:
            fh.write('const char *p = "/tmp/leak";\n')
        files.append("tests/code_bad.cpp")
        hard, warn, docs, _skipped = scan_refs(root, files)
        expect("hard-ref", hard == ["tests/code_bad.cpp:1"])
        expect("comment-ref-warn", "tests/bad_test.cpp:1" in warn)
        expect("docs-warn", docs == ["docs/note.md:1"])
        # "/tmp/abs.cpp" 在 Windows 的 ntpath 下不是绝对路径（无盘符）；
        # 用平台绝对路径构造保证「绝对路径必须判 FAIL」在两端都成立。
        _abs_bad = os.path.join(os.path.abspath(os.sep), "abs.cpp")
        bad = check_paths(root, ["tests/bad_test.cpp", "../escape.cpp",
                                 _abs_bad])
        res = dict()
        for kind, _detail in bad:
            res[kind] = res.get(kind, 0) + 1
        expect("path-unsafe", res.get("path") == 2)
        # 工作树合规：合成 worktree 列表（不调用真实 git）
        expect("fmt-size", fmt_size(2048) == "2.0K")
    return 0 if ok else 1


# --------------------------------------------------------------------------
def main(argv=None):
    parser = argparse.ArgumentParser(description="宪法规则 1 工作区合规门禁")
    parser.add_argument("--repo", default=".", help="仓库根（默认 .；新布局含 include/cxx14、tools/）")
    parser.add_argument("--workspace-root", default=None,
                        help="合法工作区根（缺省：CXX14_WORKSPACE_ROOT，再缺省为仓库根父目录）")
    parser.add_argument("--gate", action="store_true", help="FAIL 时退出码 1")
    parser.add_argument("--selftest", action="store_true", help="检测逻辑自检")
    parser.add_argument("--scan-tmp", action="store_true", help="盘点 /tmp 未迁移遗留")
    parser.add_argument("--strict-docs", action="store_true",
                        help="docs/reports 中 /tmp 引用升级为 FAIL")
    parser.add_argument("--strict", action="store_true",
                        help="所有 /tmp 引用 WARN 升级为 FAIL（历史迁移完成后 CI 打开）")
    args = parser.parse_args(argv)

    if args.selftest:
        return selftest()

    src_dir = os.path.abspath(args.repo)
    if not os.path.isdir(src_dir):
        raise SystemExit("workspace_guard: --repo 不存在：%s" % src_dir)
    root = repo_toplevel(src_dir)
    if root is None:
        print("[workspace_guard] N/A：非 git 工作树（源码分发/矩阵副本），"
              "跳过 git 工作区卫生检查（CI 的 git 工作树上必须真跑）")
        return 0
    global WORKSPACE_ROOT
    WORKSPACE_ROOT = os.path.normpath(
        args.workspace_root
        or os.environ.get("CXX14_WORKSPACE_ROOT")
        or default_workspace_root(root))
    files = tracked_files(root)
    print("[workspace_guard] repo = %s（跟踪文件 %d）" % (root, len(files)))
    print("[workspace_guard] workspace-root = %s" % WORKSPACE_ROOT)

    hard_paths = check_paths(root, files)
    hard_wt, warn_wt, worktrees = check_worktrees(root)
    hard_refs, warn_refs, docs_refs, skipped_vendor = scan_refs(root, files)

    failures = []
    for kind, detail in hard_paths + hard_wt:
        failures.append((kind, detail))
    for item in hard_refs:
        failures.append(("tmp-ref", item))
    if args.strict_docs or args.strict:
        for item in docs_refs:
            failures.append(("tmp-ref-doc", item))
    if args.strict:
        for item in warn_refs:
            failures.append(("tmp-ref-warn", item))

    print("[workspace_guard] 源码内 /tmp 引用：FAIL %d / WARN(src/tools 基线 R17) %d"
          % (len(hard_refs), len(warn_refs)))
    shown = 0
    for item in warn_refs:
        if shown < 12:
            print("  WARN /tmp 引用（注释/工具/配置，迁移待办）：%s" % item)
        shown += 1
    if shown > 12:
        print("  WARN …… 另 %d 个文件（完整清单见 git 历史归档（workspace-guard.md））"
              % (shown - 12))
    print("[workspace_guard] docs/reports /tmp 引用：%d 处（迁移待办，--strict-docs 可升级 FAIL）"
          % len(docs_refs))
    for item in docs_refs:
        print("  WARN docs  /tmp 引用：%s（待迁移到桌面/tmp/probe 或 reports）" % item)
    print("[workspace_guard] worktree：%d 个（工作区外 %d WARN / %d FAIL）"
          % (len(worktrees), len(warn_wt), len(hard_wt)))
    for item in warn_wt:
        print("  WARN worktree：%s" % item)
    for kind, detail in failures:
        print("  FAIL %s：%s" % (kind, detail))

    if args.scan_tmp:
        entries = scan_tmp(root, worktrees)
        print("[workspace_guard] /tmp 盘点：%d 项（>1M 的按大小降序）" % len(entries))
        shown = 0
        for entry in entries:
            if entry["size"] >= 1024 * 1024 or shown < 15:
                print("  %-10s %8s  %-45s %s" % (
                    entry["kind"], fmt_size(entry["size"]),
                    entry["path"], "active" if entry["active"] else "stale"))
                shown += 1

    if failures:
        print("[workspace_guard] FAIL：%d 项违规" % len(failures))
        return 1 if args.gate else 0
    print("[workspace_guard] PASS：工作区合规（规则 1）")
    return 0


if __name__ == "__main__":
    sys.exit(main())
